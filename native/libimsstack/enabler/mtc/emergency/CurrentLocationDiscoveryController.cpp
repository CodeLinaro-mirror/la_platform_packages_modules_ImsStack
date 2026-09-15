/*
 * Copyright (C) 2023 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "CarrierConfig.h"
#include "ICoreService.h"
#include "IMessage.h"
#include "IPublication.h"
#include "ISession.h"
#include "ISipHeader.h"
#include "ISipMessage.h"
#include "ISipMessageBodyPart.h"
#include "ISipServerConnection.h"
#include "ImsTypeDef.h"
#include "RetryCmd.h"
#include "RetryTaskHelper.h"
#include "RetryTimer.h"
#include "ServiceTimer.h"
#include "ServiceTrace.h"
#include "SipStatusCode.h"
#include "call/IMtcCallContext.h"
#include "call/IMtcSession.h"
#include "configuration/MtcConfigurationProxy.h"
#include "emergency/CurrentLocationDiscoveryController.h"
#include "helper/MtcLocationObject.h"
#include "helper/MtcLocationRefresher.h"
#include "utility/IMessageUtils.h"
#include "utility/MessageUtil.h"

__IMS_TRACE_TAG_COM_MTC__;

LOCAL const AString STR_REQUEST_FOR_LOCATION_INFORMATION("requestForLocationInformation");
LOCAL const AString STR_PRESENCE("presence");
LOCAL constexpr IMS_SINT32 DEFAULT_REFRESH_TIMEOUT_MILLIS = 5000;
LOCAL constexpr IMS_SINT32 LOCATION_REFRESH_MARGIN_MILLIS = 1000;

class CurrentLocationDiscoveryController::LocationTransmissionCmd : public RetryCmd
{
public:
    explicit LocationTransmissionCmd(CurrentLocationDiscoveryController& objController) :
            m_objController(objController)
    {
    }
    ~LocationTransmissionCmd() override = default;

    IMS_RESULT ExecuteCmd() override
    {
        m_objController.SendPeriodicLocationUpdate();
        return IMS_SUCCESS;
    }

private:
    CurrentLocationDiscoveryController& m_objController;
};

PUBLIC
CurrentLocationDiscoveryController::CurrentLocationDiscoveryController(
        IN IMtcCallContext& objContext) :
        m_objContext(objContext),
        m_piPublication(IMS_NULL),
        m_pLocationTransmissionCmd(IMS_NULL),
        m_pLocationTransmissionTask(IMS_NULL),
        m_piLocationPreRefreshTimer(IMS_NULL),
        m_nLocationPreRefreshInterval(0),
        m_nLocationRefreshTimeout(0)
{
    IMS_TRACE_I("+CurrentLocationDiscoveryController", 0, 0, 0);

    UpdateLocationRefreshTimeout();
}

PUBLIC VIRTUAL
CurrentLocationDiscoveryController::~CurrentLocationDiscoveryController()
{
    IMS_TRACE_I("~CurrentLocationDiscoveryController", 0, 0, 0);

    m_objContext.GetLocationRefresher().RemoveListener(*this);

    DestroyPublication();

    if (m_pLocationTransmissionTask != IMS_NULL)
    {
        m_pLocationTransmissionTask->Terminate();

        RetryTimer* pTimer = m_pLocationTransmissionTask->SetTimer(IMS_NULL);
        delete pTimer;
    }

    StopLocationPreRefreshTimer();
}

PUBLIC GLOBAL
IMS_BOOL CurrentLocationDiscoveryController::IsCurrentLocationDiscoveryInfoReceived(
        IN const ISipServerConnection& objSipServerConnection)
{
    const ISipMessage* piSipMessage = objSipServerConnection.GetMessage();
    if (piSipMessage == IMS_NULL)
    {
        return IMS_FALSE;
    }

    ImsList<AString> lstHeaders = piSipMessage->GetHeaders(ISipHeader::INFO_PACKAGE);
    for (IMS_UINT32 i = 0; i < lstHeaders.GetSize(); i++)
    {
        if (lstHeaders.GetAt(i).Contains(MessageUtil::STR_PACKAGE_CURRENT_LOCATION_DISCOVERY))
        {
            return IMS_TRUE;
        }
    }

    return IMS_FALSE;
}

PUBLIC GLOBAL IMS_BOOL CurrentLocationDiscoveryController::IsPeriodicLocationDiscoveryRequired(
        IN IMS_BOOL bEmergency, IN IMS_SINT32 nMethod)
{
    return bEmergency && nMethod == ConfigEmergency::CALL_PERIODIC_LOCATION_DISCOVERY_METHOD_UPDATE;
}

PUBLIC
void CurrentLocationDiscoveryController::OnCurrentLocationDiscoveryInfoReceived(
        IN ISipServerConnection& objSipServerConnection)
{
    if (!m_objContext.GetConfigurationProxy().GetBoolean(
                ConfigEmergency::KEY_EMERGENCY_CALL_CURRENT_LOCATION_DISCOVERY_SUPPORTED_BOOL) ||
            !m_objContext.GetCallInfo().IsEmergency())
    {
        SendResponseForInfo(objSipServerConnection, SipStatusCode::SC_469);
        return;
    }

    const ISipMessage* piSipMessage = objSipServerConnection.GetMessage();
    IMS_BOOL bNeedToSendPublish = (piSipMessage != IMS_NULL) ?
            HasRequestForCurrentLocation(*piSipMessage) : IMS_FALSE;
    SendResponseForInfo(objSipServerConnection, SipStatusCode::SC_200);

    if (!bNeedToSendPublish)
    {
        return;
    }

    m_objContext.GetLocationRefresher().AddListener(*this);
    m_objContext.GetLocationRefresher().RequestUpdate(m_nLocationRefreshTimeout);
}

PUBLIC
void CurrentLocationDiscoveryController::StartPeriodicLocationDiscovery()
{
    if (m_pLocationTransmissionTask != IMS_NULL)
    {
        return;
    }

    IMS_SINT32 nPeriodicInterval = m_objContext.GetConfigurationProxy().GetInt(
            ConfigEmergency::KEY_CALL_PERIODIC_LOCATION_DISCOVERY_TIMER_MILLIS_INT);
    if (nPeriodicInterval <= 0)
    {
        return;
    }

    IMS_SINT32 nPreRefreshInterval =
            nPeriodicInterval - m_nLocationRefreshTimeout - LOCATION_REFRESH_MARGIN_MILLIS;
    m_nLocationPreRefreshInterval = (nPreRefreshInterval > 0) ? nPreRefreshInterval : 0;

    StartLocationPreRefreshTimer();

    m_pLocationTransmissionCmd = std::make_unique<LocationTransmissionCmd>(*this);
    m_pLocationTransmissionTask = std::make_unique<RetryTaskHelper>();
    m_pLocationTransmissionTask->SetCommand(m_pLocationTransmissionCmd.get());

    RetryTimer* pTimer = new RetryTimer(IMS_TRUE);
    pTimer->AddValue(nPeriodicInterval);
    m_pLocationTransmissionTask->SetTimer(pTimer);
    m_pLocationTransmissionTask->Start(RetryTaskHelper::START_TIMER);
}

// Callback invoked when asynchronous location refresh is completed for one-time
// on-demand location discovery (triggered by receiving SIP INFO in
// OnCurrentLocationDiscoveryInfoReceived). It unregisters the listener and
// transmits the SIP PUBLISH message with the updated location.
// Note: Periodic location discovery does not register this listener.
PUBLIC VIRTUAL void CurrentLocationDiscoveryController::LocationUpdate_OnCompleted()
{
    IMS_TRACE_I("LocationUpdate_OnCompleted", 0, 0, 0);

    m_objContext.GetLocationRefresher().RemoveListener(*this);
    SendCurrentLocationPublish();
}

// Callback invoked when the one-shot pre-refresh timer expires during periodic
// location discovery (StartPeriodicLocationDiscovery). It requests an asynchronous
// location fix in advance so that fresh location data is available before the next
// periodic SIP UPDATE transmission.
// Note: This timer is not used for on-demand location discovery.
PUBLIC VIRTUAL void CurrentLocationDiscoveryController::Timer_TimerExpired(IN ITimer* piTimer)
{
    IMS_TRACE_I("Timer_TimerExpired", 0, 0, 0);

    if (m_piLocationPreRefreshTimer == piTimer)
    {
        StopLocationPreRefreshTimer();
        RefreshLocation();
    }
}

PRIVATE
IMS_BOOL CurrentLocationDiscoveryController::HasRequestForCurrentLocation(
        IN const ISipMessage& objSipMessage)
{
    ImsList<ISipMessageBodyPart*> objBodyParts = objSipMessage.GetBodyParts();
    if (objBodyParts.IsEmpty())
    {
        return IMS_FALSE;
    }

    for (IMS_UINT32 i = 0; i < objBodyParts.GetSize(); i++)
    {
        const ISipMessageBodyPart* piBodyPart = objBodyParts.GetAt(i);
        if (piBodyPart == IMS_NULL)
        {
            continue;
        }

        const ByteArray& objContent = piBodyPart->GetContent();
        if (objContent.ToString().Contains(STR_REQUEST_FOR_LOCATION_INFORMATION))
        {
            return IMS_TRUE;
        }
    }

    return IMS_FALSE;
}

PRIVATE
void CurrentLocationDiscoveryController::SendResponseForInfo(
        IN ISipServerConnection& objSipServerConnection, IN IMS_UINT32 nResponseCode)
{
    objSipServerConnection.InitResponse(nResponseCode);
    objSipServerConnection.Send();
    objSipServerConnection.Close();
}

PRIVATE
void CurrentLocationDiscoveryController::SendCurrentLocationPublish()
{
    if (CreatePublication() == IMS_FALSE)
    {
        return;
    }

    SetLocationInformation();
    SendPublish();
}

PRIVATE
void CurrentLocationDiscoveryController::SetLocationInformation()
{
    IMessage* piMessage = m_piPublication->GetNextRequest();
    if (piMessage == IMS_NULL)
    {
        return;
    }

    MtcLocationObject(m_objContext).SetLocationToMessage(*piMessage);
}

PRIVATE
void CurrentLocationDiscoveryController::SendPublish()
{
    m_piPublication->Publish(ByteArray::ConstNull(), AString::ConstNull());
}

PRIVATE
IMS_BOOL CurrentLocationDiscoveryController::CreatePublication()
{
    if (m_piPublication != IMS_NULL)
    {
        return IMS_TRUE;
    }

    IMtcSession* pSession = m_objContext.GetSession();
    if (pSession == IMS_NULL)
    {
        return IMS_FALSE;
    }

    ISession& objSession = pSession->GetISession();
    m_piPublication = objSession.CreatePublication(STR_PRESENCE);

    if (m_piPublication == IMS_NULL)
    {
        return IMS_FALSE;
    }

    return IMS_TRUE;
}

PRIVATE
void CurrentLocationDiscoveryController::DestroyPublication()
{
    if (m_piPublication == IMS_NULL)
    {
        return;
    }

    m_piPublication->Destroy();
    m_piPublication = IMS_NULL;
}

PRIVATE
void CurrentLocationDiscoveryController::UpdateLocationRefreshTimeout()
{
    if (m_nLocationRefreshTimeout <= 0)
    {
        IMS_SINT32 nTimeout = m_objContext.GetConfigurationProxy().GetInt(
                ConfigEmergency::KEY_REFRESH_GEOLOCATION_TIMEOUT_MILLIS_INT);
        m_nLocationRefreshTimeout =
                (nTimeout > 0) ? nTimeout : DEFAULT_REFRESH_TIMEOUT_MILLIS;
    }
}

PRIVATE
void CurrentLocationDiscoveryController::StartLocationPreRefreshTimer()
{
    StopLocationPreRefreshTimer();

    m_piLocationPreRefreshTimer = TimerService::GetTimerService()->CreateTimer();
    m_piLocationPreRefreshTimer->SetTimer(m_nLocationPreRefreshInterval, this);
}

PRIVATE
void CurrentLocationDiscoveryController::StopLocationPreRefreshTimer()
{
    if (m_piLocationPreRefreshTimer != IMS_NULL)
    {
        m_piLocationPreRefreshTimer->KillTimer();
        TimerService::GetTimerService()->DestroyTimer(m_piLocationPreRefreshTimer);
        m_piLocationPreRefreshTimer = IMS_NULL;
    }
}

PRIVATE
void CurrentLocationDiscoveryController::SendPeriodicLocationUpdate()
{
    IMtcSession* pSession = m_objContext.GetSession();
    if (pSession == IMS_NULL)
    {
        return;
    }

    StartLocationPreRefreshTimer();
    pSession->Update(UpdateType::LOCATION, IMS_FALSE, SipMethod::UPDATE);
}

PRIVATE
void CurrentLocationDiscoveryController::RefreshLocation()
{
    m_objContext.GetLocationRefresher().RequestUpdate(m_nLocationRefreshTimeout);
}

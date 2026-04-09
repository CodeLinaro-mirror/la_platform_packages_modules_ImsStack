/*
 * Copyright (C) 2022 The Android Open Source Project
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

#include "audio/AudioController.h"

#include "ServiceTrace.h"
#include "audio/AudioNego.h"
#include "audio/AudioProfile.h"
#include "audio/AudioSession.h"
#include "config/AudioConfiguration.h"

__IMS_TRACE_TAG_MEDIA__;

PUBLIC
AudioController::AudioController() :
        m_pAudioSession(IMS_NULL),
        m_eMediaState(AudioSession::STATE_NONE),
        m_eCallState(EARLY_SESSION),
        m_objLocalAddr(IpAddress::IPv6NONE),
        m_nPort(0),
        m_bForceModify(IMS_FALSE)
{
}

PUBLIC
AudioController::~AudioController()
{
    ClearSession();
}

PUBLIC
void AudioController::SetCallSessionState(IN IMS_BOOL bConfirmed)
{
    if (bConfirmed)
    {
        m_eCallState = CONFIRMED_SESSION;
    }
    else
    {
        m_eCallState = EARLY_SESSION;
    }
}

PUBLIC
IMS_BOOL AudioController::SendDtmf(IN IMS_CHAR cDtmfCode)
{
    IMS_TRACE_D("SendDtmf(): code[%c]", cDtmfCode, 0, 0);

    if (m_pAudioSession != IMS_NULL && m_pAudioSession->GetState() == AudioSession::STATE_LIVE)
    {
        m_pAudioSession->SendDtmf(cDtmfCode);
    }

    return IMS_TRUE;
}

PUBLIC
IMS_BOOL AudioController::CreateSession(IN IMediaSessionListener* pListener,
        AudioConfiguration* pConfig, MEDIA_SERVICE_TYPE eServiceType)
{
    IMS_TRACE_D("CreateSession(): ServiceType[%d]", eServiceType, 0, 0);

    if (pListener == IMS_NULL || pConfig == IMS_NULL)
    {
        IMS_TRACE_E(0, "CreateSession(): invalid params", 0, 0, 0);
        return IMS_FALSE;
    }

    if (m_pAudioSession == IMS_NULL)
    {
        m_pAudioSession = new AudioSession();
    }

    m_pAudioSession->SetServiceType(eServiceType);
    m_pAudioSession->SetMediaSessionListener(pListener);
    m_pAudioSession->SetConfiguration(pConfig);

    return IMS_TRUE;
}

PUBLIC
IMS_BOOL AudioController::UpdateSession(
        IN IMS_UINT32 nAccessNetwork, IN std::shared_ptr<AudioNego> pNego)
{
    IMS_TRACE_I(
            "UpdateSession(): AccessNetwork[%d], callState[%d]", nAccessNetwork, m_eCallState, 0);

    if (pNego == IMS_NULL)
    {
        IMS_TRACE_E(0, "UpdateSession(): Invalid AudioNego", 0, 0, 0);
        return IMS_FALSE;
    }

    auto pNegotiatedProfile = static_cast<AudioProfile*>(pNego->GetNegotiatedNegoProfile());
    if (pNegotiatedProfile == IMS_NULL)
    {
        IMS_TRACE_E(0, "UpdateSession(): Invalid negotiated profile", 0, 0, 0);
        return IMS_FALSE;
    }

    UpdateAnbrEnabledConfig(pNegotiatedProfile->IsAnbrSupported());

    if (m_pAudioSession != IMS_NULL)
    {
        m_pAudioSession->ResetAnbrMode();
    }

    IMS_BOOL bRtpConfigChanged = UpdateRtpConfig(nAccessNetwork, pNego);
    IMS_BOOL bQualityThresholdUpdated = UpdateQualityThreshold(pNego);

    IMS_BOOL bResult = IMS_TRUE;
    if (bRtpConfigChanged)
    {
        bResult = ModifySession();
    }

    if (bQualityThresholdUpdated && bResult)
    {
        // SetMediaQuality only if ModifySession was successful or not needed.
        SetMediaQuality();
    }

    // The session update is considered successful if the RTP config didn't need modification,
    // or if it did and the modification was successful.
    return !bRtpConfigChanged || bResult;
}

PUBLIC
IMS_BOOL AudioController::OpenSession()
{
    IMS_TRACE_I("OpenSession(): port[%d]", m_nPort, 0, 0);

    if (m_nPort == 0)
    {
        return IMS_FALSE;
    }

    if (m_pAudioSession != IMS_NULL && m_eMediaState == AudioSession::STATE_NONE)
    {
        m_pAudioSession->SetLocalEndPoint(m_objLocalAddr, m_nPort);

        if (m_pAudioSession->Open())
        {
            m_eMediaState = AudioSession::STATE_IDLE;
            return IMS_TRUE;
        }
    }

    return IMS_FALSE;
}

PUBLIC
IMS_BOOL AudioController::ModifySession()
{
    IMS_TRACE_D("ModifySession()", 0, 0, 0);

    if (m_pAudioSession != IMS_NULL)
    {
        return m_pAudioSession->Modify();
    }

    IMS_TRACE_E(0, "ModifySession(): session is not found", 0, 0, 0);
    return IMS_FALSE;
}

PUBLIC
void AudioController::SetMediaPemType(IN MEDIA_PEM_TYPE ePemType)
{
    if (m_pAudioSession == nullptr)
    {
        IMS_TRACE_E(0, "SetMediaPemType(): session not found", 0, 0, 0);
        return;
    }

    m_pAudioSession->SetMediaPemType(ePemType);
}

PUBLIC
IMS_BOOL AudioController::SetMediaQuality()
{
    IMS_TRACE_D("SetMediaQuality()", 0, 0, 0);

    if (m_pAudioSession != IMS_NULL)
    {
        return m_pAudioSession->SetMediaQuality(m_eCallState);
    }

    IMS_TRACE_E(0, "SetMediaQuality(): session is not found", 0, 0, 0);
    return IMS_FALSE;
}

PUBLIC
IMS_BOOL AudioController::CloseSession()
{
    IMS_TRACE_I("CloseSession(): state[%d]", m_eMediaState, 0, 0);

    if (m_pAudioSession != IMS_NULL)
    {
        if (m_eMediaState != AudioSession::STATE_NONE && m_pAudioSession->Close())
        {
            m_eMediaState = AudioSession::STATE_NONE;
            ClearSession();
            return IMS_TRUE;
        }
    }

    return IMS_FALSE;
}

PUBLIC
void AudioController::HandleForkedSessionUpdate(IN IMS_UINTP nPrevNegoId)
{
    IMS_TRACE_D("HandleForkedSessionUpdate(): checking previous session [%" PFLS_x "]", nPrevNegoId,
            0, 0);

    if (m_pAudioSession != nullptr && m_pAudioSession->GetPemType() != MEDIA_PEM_TYPE::INACTIVE)
    {
        if (m_pAudioSession->UpdateDirectionToInactiveByPem())
        {
            ModifySession();
            m_bForceModify = IMS_TRUE;
        }
    }
}

PUBLIC
IMS_BOOL AudioController::UpdateRtpConfig(
        IN IMS_UINT32 nAccessNetwork, IN std::shared_ptr<AudioNego> pNego)
{
    IMS_TRACE_D("UpdateRtpConfig(): AccessNetwork[%d]", nAccessNetwork, 0, 0);

    if (pNego == IMS_NULL)
    {
        IMS_TRACE_E(0, "UpdateRtpConfig(): invalid param", 0, 0, 0);
        return IMS_FALSE;
    }

    if (m_pAudioSession != IMS_NULL)
    {
        IMS_BOOL bRtpConfigChanged = m_pAudioSession->UpdateRtpConfig(nAccessNetwork,
                static_cast<AudioProfile*>(pNego->GetNegotiatedLocalProfile()),
                static_cast<AudioProfile*>(pNego->GetNegotiatedPeerProfile()),
                static_cast<AudioProfile*>(pNego->GetNegotiatedNegoProfile()),
                m_eCallState == CONFIRMED_SESSION);

        if (m_bForceModify)
        {
            IMS_TRACE_D("UpdateRtpConfig(): force modify", 0, 0, 0);
            m_bForceModify = IMS_FALSE;
            return IMS_TRUE;
        }

        return bRtpConfigChanged;
    }

    IMS_TRACE_E(0, "UpdateRtpConfig(): session is not found", 0, 0, 0);
    return IMS_FALSE;
}

PUBLIC
IMS_BOOL AudioController::UpdateAnbrEnabledConfig(IN IMS_BOOL bAnbrEnabled)
{
    if (m_pAudioSession != IMS_NULL)
    {
        if (m_pAudioSession->IsAnbrEnabled() == bAnbrEnabled)
        {
            return IMS_TRUE;
        }
        else
        {
            return m_pAudioSession->UpdateAnbrEnabledConfig(bAnbrEnabled);
        }
    }

    IMS_TRACE_E(0, "UpdateAnbrEnabledConfig(): session is not found", 0, 0, 0);
    return IMS_FALSE;
}

PUBLIC
IMS_BOOL AudioController::NotifyAnbrReceived(
        IN IMS_UINT32 nAnbrMediaType, IN IMS_UINT32 nAnbrDirection, IN IMS_UINT32 nAnbrBitrate)
{
    IMS_TRACE_D("NotifyAnbrReceived(): anbr bitrate[%d]", nAnbrBitrate, 0, 0);

    if (m_pAudioSession != IMS_NULL && m_pAudioSession->GetState() != AudioSession::STATE_NONE)
    {
        return m_pAudioSession->NotifyAnbrReceived(nAnbrMediaType, nAnbrDirection, nAnbrBitrate);
    }

    return IMS_FALSE;
}

PUBLIC
IMS_BOOL AudioController::UpdateAccessNetwork(IN IMS_UINT32 accessNetwork)
{
    IMS_TRACE_I("UpdateAccessNetwork(): accessNetwork[%d]", accessNetwork, 0, 0);

    if (m_pAudioSession != IMS_NULL && m_pAudioSession->GetState() != AudioSession::STATE_NONE)
    {
        IMS_BOOL bResult = m_pAudioSession->SetAccessNetwork(accessNetwork);

        if (bResult)
        {
            m_pAudioSession->ResetAnbrMode();

            if (m_pAudioSession->GetState() != AudioSession::STATE_IDLE &&
                    m_pAudioSession->Modify())
            {
                bResult = m_pAudioSession->SetMediaQuality(m_eCallState);
            }
        }

        return bResult;
    }

    return IMS_FALSE;
}

PUBLIC
IMS_BOOL AudioController::UpdateLocalAddress(IN std::shared_ptr<AudioNego> pNego)
{
    if (pNego == IMS_NULL)
    {
        IMS_TRACE_E(0, "UpdateLocalAddress() - invalid parameter", 0, 0, 0);
        return IMS_FALSE;
    }

    m_objLocalAddr = pNego->GetLocalAddress();
    m_nPort = pNego->GetLocalPort();

    return IMS_TRUE;
}

PUBLIC
IMS_BOOL AudioController::UpdateQualityThreshold(IN std::shared_ptr<AudioNego> pNego)
{
    IMS_TRACE_I("UpdateQualityThreshold()", 0, 0, 0);

    if (m_pAudioSession != IMS_NULL && pNego != IMS_NULL)
    {
        auto pPeerProfile = static_cast<AudioProfile*>(pNego->GetNegotiatedPeerProfile());
        IMS_BOOL bEnableRtcp = IMS_TRUE;

        if (pPeerProfile != IMS_NULL && pPeerProfile->GetBandwidthRs() == 0 &&
                pPeerProfile->GetBandwidthRr() == 0)
        {
            bEnableRtcp = IMS_FALSE;
        }

        return m_pAudioSession->UpdateMediaQualityThreshold(m_eCallState, bEnableRtcp);
    }

    return IMS_FALSE;
}

PUBLIC
IMS_UINT32 AudioController::GetAudioSessionSize()
{
    return (m_pAudioSession != IMS_NULL) ? 1 : 0;
}

PUBLIC
IMS_BOOL AudioController::UpdateMediaDirection(MEDIA_DIRECTION eDirection, IMS_BOOL bRestore)
{
    IMS_BOOL bRet = IMS_FALSE;

    if (m_pAudioSession != IMS_NULL && m_pAudioSession->GetState() >= AudioSession::STATE_LIVE)
    {
        MEDIA_DIRECTION eTempDirection = eDirection;

        if (bRestore)
        {
            eTempDirection = m_pAudioSession->GetPrevDirection();

            if (eTempDirection == MEDIA_DIRECTION_INVALID)
            {
                eTempDirection = m_pAudioSession->GetDirection();
            }
        }

        IMS_TRACE_I("UpdateMediaDirection(): Restore[%d], PrevDirection[%d], TempDirection[%d]",
                bRestore, m_pAudioSession->GetPrevDirection(), eTempDirection);

        m_pAudioSession->SetDirection(eTempDirection);
        bRet = m_pAudioSession->Modify();

        if (bRestore)
        {
            m_pAudioSession->SetPrevDirection(MEDIA_DIRECTION_INVALID);
        }
    }

    return bRet;
}

PUBLIC void AudioController::SetNetworkToneTimer(IN IMS_UINT32 nTimer)
{
    if (m_pAudioSession != IMS_NULL)
    {
        m_pAudioSession->SetNetworkToneTimer(nTimer);
        m_pAudioSession->UpdateMediaQualityThreshold(
                m_eCallState, m_pAudioSession->GetEnabledRtcp());
        SetMediaQuality();
    }
}

PUBLIC IMS_SINT32 AudioController::GetInactivityTimer(IN InactivitytimerType eType)
{
    if (m_pAudioSession != IMS_NULL)
    {
        return m_pAudioSession->GetInactivityTimer(eType);
    }

    return -1;
}

PUBLIC IMS_BOOL AudioController::IsSessionOpened()
{
    if (m_pAudioSession == IMS_NULL)
    {
        return IMS_FALSE;
    }

    return m_eMediaState != AudioSession::STATE_NONE;
}

PRIVATE
AudioSession* AudioController::GetAudioSession()
{
    return m_pAudioSession;
}

PRIVATE
void AudioController::ClearSession()
{
    IMS_TRACE_D("ClearSession() session[%p]", m_pAudioSession, 0, 0);

    if (m_pAudioSession != IMS_NULL)
    {
        delete m_pAudioSession;
        m_pAudioSession = IMS_NULL;
    }
}

PUBLIC
MEDIA_DIRECTION AudioController::GetMediaDirection()
{
    if (m_pAudioSession != IMS_NULL)
    {
        return m_pAudioSession->GetDirection();
    }

    IMS_TRACE_E(0, "GetMediaDirection(): session is not found", 0, 0, 0);
    return MEDIA_DIRECTION_INVALID;
}

PUBLIC
IMS_BOOL AudioController::RequestRtpReceptionStats(IN IMS_UINT32 nReportingIntervalMs)
{
    IMS_TRACE_I("RequestRtpReceptionStats(): intervalMs[%d]", nReportingIntervalMs, 0, 0);

    if (m_pAudioSession != IMS_NULL)
    {
        return m_pAudioSession->RequestRtpReceptionStats(nReportingIntervalMs);
    }

    IMS_TRACE_E(0, "RequestRtpReceptionStats(): session is not found", 0, 0, 0);
    return IMS_FALSE;
}

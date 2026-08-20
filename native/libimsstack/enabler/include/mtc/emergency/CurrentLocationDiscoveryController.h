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

#ifndef CURRENT_LOCATION_DISCOVERY_CONTROLLER_H_
#define CURRENT_LOCATION_DISCOVERY_CONTROLLER_H_

#include "IPhoneInfoLocation.h"
#include "ITimer.h"
#include "ImsTypeDef.h"
#include <memory>

class IMessage;
class IMtcCallContext;
class IPublication;
class ISipMessage;
class ISipServerConnection;
class RetryTaskHelper;

class CurrentLocationDiscoveryController : public ILocationUpdateListener,
                                           public ITimerListener
{
public:
    explicit CurrentLocationDiscoveryController(IN IMtcCallContext& objContext);
    virtual ~CurrentLocationDiscoveryController() override;
    CurrentLocationDiscoveryController(IN const CurrentLocationDiscoveryController&) = delete;
    CurrentLocationDiscoveryController& operator=(
            IN const CurrentLocationDiscoveryController&) = delete;

    static IMS_BOOL IsCurrentLocationDiscoveryInfoReceived(
            IN const ISipServerConnection& objSipServerConnection);
    static IMS_BOOL IsPeriodicLocationDiscoveryRequired(
            IN IMS_BOOL bEmergency, IN IMS_SINT32 nMethod);

    virtual void OnCurrentLocationDiscoveryInfoReceived(
            IN ISipServerConnection& objSipServerConnection);
    virtual void StartPeriodicLocationDiscovery();

    // ILocationUpdateListener class
    void LocationUpdate_OnCompleted() override;

    // ITimerListener class
    void Timer_TimerExpired(IN ITimer* piTimer) override;

private:
    class LocationTransmissionCmd;

    static IMS_BOOL HasRequestForCurrentLocation(IN const ISipMessage& objSipMessage);
    void SendResponseForInfo(IN ISipServerConnection& objSipServerConnection,
            IN IMS_UINT32 nResponseCode);
    void SendCurrentLocationPublish();
    void SetLocationInformation();
    void SendPublish();
    IMS_BOOL CreatePublication();
    void DestroyPublication();

    void UpdateLocationRefreshTimeout();
    void StartLocationPreRefreshTimer();
    void StopLocationPreRefreshTimer();
    void SendPeriodicLocationUpdate();
    void RefreshLocation();

private:
    IMtcCallContext& m_objContext;
    IPublication* m_piPublication;
    std::unique_ptr<LocationTransmissionCmd> m_pLocationTransmissionCmd;
    std::unique_ptr<RetryTaskHelper> m_pLocationTransmissionTask;
    ITimer* m_piLocationPreRefreshTimer;
    IMS_SINT32 m_nLocationPreRefreshInterval;
    IMS_SINT32 m_nLocationRefreshTimeout;
};

#endif

/*
 * Copyright (C) 2026 The Android Open Source Project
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
#ifndef MOCK_SIP_FACTORY_PROXY_H_
#define MOCK_SIP_FACTORY_PROXY_H_

#include <gmock/gmock.h>

#include "SipFactoryProxy.h"

class MockSipFactoryProxy : public SipFactoryProxy
{
public:
    MockSipFactoryProxy() = default;
    ~MockSipFactoryProxy() override = default;

    MOCK_METHOD(SipIpSecState*, GetIpSecState, (IN IMS_SINT32 nSlotId), (override));
    MOCK_METHOD(SipMessageTracker*, GetMessageTracker, (IN IMS_SINT32 nSlotId), (override));
    MOCK_METHOD(SipPacketTracker*, GetPacketTracker, (IN IMS_SINT32 nSlotId), (override));
    MOCK_METHOD(SipRoutingRejectNotifier*, GetRoutingRejectNotifier, (IN IMS_SINT32 nSlotId),
            (override));
    MOCK_METHOD(SipRtConfigHelper*, GetRtConfigHelper, (IN IMS_SINT32 nSlotId), (override));
    MOCK_METHOD(SipTransportHelper*, GetTransportHelper, (IN IMS_SINT32 nSlotId), (override));
    MOCK_METHOD(void, SetTokenGenerator,
            (IN IMS_SINT32 nSlotId, IN ISipTokenGenerator* piTokenGenerator), (override));

    MOCK_METHOD(IMS_BOOL, IsIpSecStateEnabled, (IN IMS_SINT32 nSlotId), (const, override));
    MOCK_METHOD(IMS_BOOL, IsMessageTrackerEnabled, (IN IMS_SINT32 nSlotId), (const, override));
    MOCK_METHOD(IMS_BOOL, IsPacketTrackerEnabled, (IN IMS_SINT32 nSlotId), (const, override));
    MOCK_METHOD(
            IMS_BOOL, IsRoutingRejectNotifierEnabled, (IN IMS_SINT32 nSlotId), (const, override));
};

#endif

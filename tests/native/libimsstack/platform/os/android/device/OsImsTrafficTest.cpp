/*
 * Copyright (C) 2024 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHout WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "DeviceConfig.h"
#include "IImsRadio.h"
#include "ImsTypeDef.h"
#include "device/OsImsTraffic.h"

class NativeCommandsHandler
{
public:
    static void SetDeviceConfig(const __DeviceConfig& config) { DeviceConfig::SetConfig(config); }
};

class OsImsTrafficTest : public ::testing::Test
{
public:
    OsImsTraffic* m_pOsImsTraffic;

protected:
    virtual void SetUp() override
    {
        __DeviceConfig objConfig;
        objConfig.nSupportedSimCount = 2;
        objConfig.nActiveSimCount = 2;
        NativeCommandsHandler::SetDeviceConfig(objConfig);

        m_pOsImsTraffic = new OsImsTraffic();
        ASSERT_TRUE(m_pOsImsTraffic != nullptr);
    }

    virtual void TearDown() override
    {
        if (m_pOsImsTraffic)
        {
            delete m_pOsImsTraffic;
            m_pOsImsTraffic = nullptr;
        }
    }
};

TEST_F(OsImsTrafficTest, TrafficIsAllowedIfSimultaneousCallingIsSupported)
{
    // GIVEN
    m_pOsImsTraffic->SetSimultaneousCallingSupported(IMS_SLOT_0, IMS_TRUE);

    // WHEN & THEN
    EXPECT_TRUE(
            m_pOsImsTraffic->IsAllowed(IMS_SLOT_0, OsImsTraffic::TRAFFIC_PRIORITY_REGISTRATION));
}

TEST_F(OsImsTrafficTest, TrafficIsAllowedOverWlanDuringEmergencyInOtherSlot)
{
    // GIVEN: Slot 0 has an active emergency call, and Slot 1 is connected to WLAN
    m_pOsImsTraffic->Start(IMS_SLOT_0, IImsRadio::TRAFFIC_TYPE_EMERGENCY);
    m_pOsImsTraffic->SetWlan(IMS_SLOT_1, IMS_TRUE);

    // WHEN & THEN: Registration traffic on Slot 1 should be allowed over WLAN
    EXPECT_TRUE(m_pOsImsTraffic->IsAllowed(IMS_SLOT_1, IImsRadio::TRAFFIC_TYPE_REGISTRATION));
}

TEST_F(OsImsTrafficTest, TrafficIsNotAllowedOverCellularDuringEmergencyInOtherSlot)
{
    // GIVEN: Slot 0 has an active emergency call, and Slot 1 is NOT connected to WLAN
    m_pOsImsTraffic->Start(IMS_SLOT_0, IImsRadio::TRAFFIC_TYPE_EMERGENCY);
    m_pOsImsTraffic->SetWlan(IMS_SLOT_1, IMS_FALSE);

    // WHEN & THEN: Registration traffic on Slot 1 should be blocked over Cellular
    EXPECT_FALSE(m_pOsImsTraffic->IsAllowed(IMS_SLOT_1, IImsRadio::TRAFFIC_TYPE_REGISTRATION));
}

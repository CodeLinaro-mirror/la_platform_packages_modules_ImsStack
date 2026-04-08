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

#include "CarrierConfig.h"
#include "IMtsService.h"
#include "IMtsServiceState.h"
#include "MtsApp.h"
#include "MtsDef.h"
#include "PlatformContext.h"
#include "TestConfigService.h"
#include <gtest/gtest.h>

using ::testing::_;
using ::testing::Return;

namespace android
{

const IMS_SINT32 SLOT_ID = 0;

class MtsAppTest : public ::testing::Test
{
public:
    MtsApp* pMtsApp;
    TestConfigService objConfigService;

protected:
    virtual void SetUp() override
    {
        PlatformContext::GetInstance()->SetService(
                PlatformContext::SERVICE_CONFIG, &objConfigService);

        pMtsApp = new MtsApp(SLOT_ID);
    }

    virtual void TearDown() override
    {
        PlatformContext::GetInstance()->SetService(PlatformContext::SERVICE_CONFIG, IMS_NULL);

        delete pMtsApp;
    }
};

TEST_F(MtsAppTest, Constructor)
{
    ASSERT_NE(pMtsApp, nullptr);
}

TEST_F(MtsAppTest, GetSlotId)
{
    EXPECT_EQ(pMtsApp->GetSlotId(), SLOT_ID);
}

TEST_F(MtsAppTest, StartAndStop)
{
    pMtsApp->Start();

    pMtsApp->Stop();
    EXPECT_EQ(
            pMtsApp->GetService(MtsServiceType::NORMAL).GetIMtsServiceState()->GetImsRegConnected(),
            IMS_FALSE);
    EXPECT_EQ(pMtsApp->GetService(MtsServiceType::EMERGENCY)
                      .GetIMtsServiceState()
                      ->GetImsRegConnected(),
            IMS_FALSE);
}

TEST_F(MtsAppTest, ShouldUseEmergencyPdnForSmsReturnFalseWhenConfigIsEmpty)
{
    ImsVector<IMS_SINT32> objNetworkTypes;
    objNetworkTypes.Clear();
    ON_CALL(objConfigService.GetMockCarrierConfig(),
            GetIntArray(CarrierConfig::ImsSms::KEY_EMERGENCY_SMS_OVER_EMERGENCY_PDN_INT_ARRAY, _))
            .WillByDefault(Return(objNetworkTypes));

    EXPECT_EQ(pMtsApp->ShouldUseEmergencyPdnForSms(), IMS_FALSE);
}

TEST_F(MtsAppTest, ShouldUseEmergencyPdnForSmsReturnTrueWhenConfigMatchedWithCurrentNetwork)
{
    ImsVector<IMS_SINT32> objNetworkTypes;
    objNetworkTypes.Clear();
    objNetworkTypes.Add(CarrierConfig::ImsSms::NETWORK_TYPE_HOME);
    ON_CALL(objConfigService.GetMockCarrierConfig(),
            GetIntArray(CarrierConfig::ImsSms::KEY_EMERGENCY_SMS_OVER_EMERGENCY_PDN_INT_ARRAY, _))
            .WillByDefault(Return(objNetworkTypes));

    EXPECT_EQ(pMtsApp->ShouldUseEmergencyPdnForSms(), IMS_TRUE);

    objNetworkTypes.Add(CarrierConfig::ImsSms::NETWORK_TYPE_ROAMING);

    EXPECT_EQ(pMtsApp->ShouldUseEmergencyPdnForSms(), IMS_TRUE);
}

TEST_F(MtsAppTest, ShouldUseEmergencyPdnForSmsReturnFalseWhenConfigDoesNotMatchedWithCurrentNetwork)
{
    ImsVector<IMS_SINT32> objNetworkTypes;
    objNetworkTypes.Clear();
    objNetworkTypes.Add(CarrierConfig::ImsSms::NETWORK_TYPE_ROAMING);
    ON_CALL(objConfigService.GetMockCarrierConfig(),
            GetIntArray(CarrierConfig::ImsSms::KEY_EMERGENCY_SMS_OVER_EMERGENCY_PDN_INT_ARRAY, _))
            .WillByDefault(Return(objNetworkTypes));

    EXPECT_EQ(pMtsApp->ShouldUseEmergencyPdnForSms(), IMS_FALSE);
}

}  // namespace android

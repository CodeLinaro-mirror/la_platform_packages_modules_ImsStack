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
#include <gtest/gtest.h>

#include "PlatformContext.h"

#include "CarrierConfig.h"
#include "private/ConfigurationManager.h"
#include "private/SipConfig.h"

#include "SipFeatures.h"

#include "TestConfigService.h"

using ::testing::_;
using ::testing::Return;
using ::testing::StrEq;

namespace android
{

class SipFeaturesTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        PlatformContext::GetInstance()->SetService(
                PlatformContext::SERVICE_CONFIG, &m_objConfigService);
        ConfigurationManager::GetInstance()->Initialize();
    }

    void TearDown() override
    {
        PlatformContext::GetInstance()->SetService(PlatformContext::SERVICE_CONFIG, IMS_NULL);
    }

protected:
    TestConfigService m_objConfigService;
};

TEST_F(SipFeaturesTest, CheckFeatures)
{
    EXPECT_TRUE(SipFeatures::IsEventHeaderApplicableForRefer(IMS_SLOT_0));
    EXPECT_FALSE(SipFeatures::IsHeaderSessionIdRequired(IMS_SLOT_0));
    EXPECT_FALSE(SipFeatures::IsMultipleDialogUsagesRequiredForNonSharedDialog(IMS_SLOT_0));
    EXPECT_TRUE(SipFeatures::IsPaniHeaderForAckRequired(IMS_SLOT_0));
    EXPECT_TRUE(SipFeatures::IsSocketOptionRequiredForTcpMaxSeg(IMS_SLOT_0));
    EXPECT_TRUE(SipFeatures::IsReferSubHeaderSupported(IMS_SLOT_0));
    EXPECT_TRUE(SipFeatures::IsStandard2XXRetransmissionIntervalRequired(IMS_SLOT_0));
    EXPECT_FALSE(SipFeatures::IsTransportParameterIgnoredForIncomingRequestRouting(IMS_SLOT_0));
    EXPECT_FALSE(SipFeatures::IsTransportParameterIgnoredForRegBinding(IMS_SLOT_0));

    ON_CALL(m_objConfigService.GetMockCarrierConfig(),
            GetBoolean(StrEq(CarrierConfig::Ims::KEY_SUPPORT_SIP_SESSION_ID_HEADER_BOOL), _))
            .WillByDefault(Return(IMS_TRUE));
    ON_CALL(m_objConfigService.GetMockCarrierConfig(),
            GetBoolean(
                    StrEq(CarrierConfig::Ims::
                                    KEY_IGNORE_TRANSPORT_PARAMETER_FOR_CONTACT_URI_COMPARISON_BOOL),
                    _))
            .WillByDefault(Return(IMS_TRUE));
    const SipConfig* pSipConfig = ConfigurationManager::GetInstance()->GetSipConfig(IMS_SLOT_0);
    ASSERT_NE(pSipConfig, IMS_NULL);
    const_cast<SipConfig*>(pSipConfig)->Refresh();

    EXPECT_TRUE(SipFeatures::IsHeaderSessionIdRequired(IMS_SLOT_0));
    EXPECT_TRUE(SipFeatures::IsTransportParameterIgnoredForIncomingRequestRouting(IMS_SLOT_0));
    EXPECT_TRUE(SipFeatures::IsTransportParameterIgnoredForRegBinding(IMS_SLOT_0));
}

}  // namespace android

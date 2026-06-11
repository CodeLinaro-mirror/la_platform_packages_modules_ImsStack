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

#include "private/ConfigurationManager.h"
#include "private/SubscriberConfig.h"

#include "ISipErrorListener.h"
#include "SipAddress.h"
#include "SipUtils.h"
#include "RegFlow.h"
#include "RegParameter.h"
#define private   public
#define protected public
#include "Registration.h"
#undef private
#undef protected
#include "SipSecurityHeader.h"

#include "MockIRegistrationListener.h"
#include "MockISipClientConnection.h"
#include "MockISipConnection.h"
#include "MockISipGenericChallenge.h"
#include "MockRegObserver.h"
#include "TestConfigService.h"
#include "TestImsCoreContext.h"
#include "TestPhoneInfoService.h"
#include "TestThreadService.h"
#include "TestTimerService.h"
#include "TestUtilService.h"

using ::testing::_;
using ::testing::DoAll;
using ::testing::Return;
using ::testing::ReturnRef;
using ::testing::SetArgReferee;

namespace android
{
class RegistrationTest : public ::testing::Test
{
public:
    inline RegistrationTest() :
            m_pCoreContext(IMS_NULL),
            m_pRegistration(IMS_NULL),
            m_pConfigService(IMS_NULL)
    {
    }

protected:
    void SetUp() override
    {
        m_pCoreContext = new TestImsCoreContext();
        m_pConfigService = new TestConfigService();
        PlatformContext::GetInstance()->SetService(
                PlatformContext::SERVICE_CONFIG, m_pConfigService);

        PlatformContext::GetInstance()->SetService(
                PlatformContext::SERVICE_PHONE_INFO, &m_objPhoneInfoService);
        PlatformContext::GetInstance()->SetService(
                PlatformContext::SERVICE_THREAD, &m_objThreadService);
        PlatformContext::GetInstance()->SetService(
                PlatformContext::SERVICE_TIMER, &m_objTimerService);
        PlatformContext::GetInstance()->SetService(
                PlatformContext::SERVICE_UTIL, &m_objUtilService);

        // Mock PostMessageI to dispatch messages synchronously
        ON_CALL(m_objThreadService.GetMockThread(), PostMessageI(_))
                .WillByDefault(
                        [this](ImsMessage& objMsg)
                        {
                            if (m_pRegistration != IMS_NULL)
                            {
                                return m_pRegistration->DispatchMessage(objMsg);
                            }
                            return IMS_FALSE;
                        });

        // Set up default carrier config values if needed
        ON_CALL(m_pConfigService->GetMockCarrierConfig(), GetBoolean(_, _))
                .WillByDefault(Return(IMS_FALSE));

        // Setup device ID mock to return a valid IMEI (length >= 14)
        ON_CALL(m_objPhoneInfoService.GetMockDeviceInfo(), GetDeviceId(_, _))
                .WillByDefault(
                        DoAll(SetArgReferee<1>(AString("12345678901234")), Return(IMS_TRUE)));

        // Initialize ConfigurationManager first!
        ConfigurationManager* pConfigMngr = ConfigurationManager::GetInstance();
        pConfigMngr->Initialize();

        SubscriberConfig* pSubConfig = const_cast<SubscriberConfig*>(
                pConfigMngr->GetSubscriberConfig(SubscriberConfig::GetDefaultId(), IMS_SLOT_0));
        ASSERT_NE(pSubConfig, nullptr);

        pSubConfig->UpdateSubscriberInfo(DOMAIN, IMPI, IMPU);

        // Initialize SipUtils after ConfigurationManager is initialized!
        SipUtils::Init(IMS_SLOT_0);

        SipAddress objAor(IMPU);
        m_pRegistration = new Registration();
        ASSERT_TRUE(m_pRegistration->Create(1, objAor, IMS_FALSE));
    }

    void TearDown() override
    {
        if (m_pRegistration != IMS_NULL)
        {
            delete m_pRegistration;
            m_pRegistration = IMS_NULL;
        }

        if (m_pCoreContext != IMS_NULL)
        {
            delete m_pCoreContext;
            m_pCoreContext = IMS_NULL;
        }

        ConfigurationManager::GetInstance()->DestroyConfigs();
        PlatformContext::GetInstance()->SetService(PlatformContext::SERVICE_CONFIG, IMS_NULL);
        PlatformContext::GetInstance()->SetService(PlatformContext::SERVICE_PHONE_INFO, IMS_NULL);
        PlatformContext::GetInstance()->SetService(PlatformContext::SERVICE_THREAD, IMS_NULL);
        PlatformContext::GetInstance()->SetService(PlatformContext::SERVICE_TIMER, IMS_NULL);
        PlatformContext::GetInstance()->SetService(PlatformContext::SERVICE_UTIL, IMS_NULL);

        if (m_pConfigService != IMS_NULL)
        {
            delete m_pConfigService;
            m_pConfigService = IMS_NULL;
        }
    }

protected:
    static constexpr const IMS_CHAR* DOMAIN = "test.ims.com";
    static constexpr const IMS_CHAR* IMPI = "1234@test.ims.com";
    static constexpr const IMS_CHAR* IMPU = "sip:1234@test.ims.com";

protected:
    TestImsCoreContext* m_pCoreContext;
    Registration* m_pRegistration;
    TestConfigService* m_pConfigService;
    TestPhoneInfoService m_objPhoneInfoService;
    TestThreadService m_objThreadService;
    TestTimerService m_objTimerService;
    TestUtilService m_objUtilService;

    MockIRegistrationListener m_objListener;
    MockRegObserver m_objObserver;
    MockISipClientConnection m_objScc;
    MockISipGenericChallenge m_objChallenge;
};

TEST_F(RegistrationTest, RespondToChallenge_WithShortNonce_ReturnsFalseAndNotifiesFailure)
{
    m_pRegistration->SetListener(&m_objListener);
    m_pRegistration->AddObserver(&m_objObserver);

    // Set state to STATE_INIT to test transition to STATE_CREATED
    m_pRegistration->SetState(Registration::STATE_INIT);
    m_pRegistration->SetSubState(Registration::SUB_STATE_REGISTERING);

    // Mock ISipClientConnection and ISipGenericChallenge
    const AString strAlgorithm("AKAv1-MD5");
    // Base64 encoded nonce that is too short (< 32 bytes after decoding)
    // "YQ==" decodes to "a" (1 byte)
    const AString strShortNonceBase64("YQ==");
    const AString strRealm(DOMAIN);

    EXPECT_CALL(m_objScc, GetAuthenticationChallenge(_)).WillRepeatedly(Return(&m_objChallenge));
    EXPECT_CALL(m_objChallenge, GetAlgorithm()).WillRepeatedly(ReturnRef(strAlgorithm));
    EXPECT_CALL(m_objChallenge, GetNonce()).WillRepeatedly(ReturnRef(strShortNonceBase64));
    EXPECT_CALL(m_objChallenge, GetRealm()).WillRepeatedly(ReturnRef(strRealm));

    // We expect Registration_AuthenticationChallenged to be called, and we accept the challenge
    EXPECT_CALL(m_objListener, Registration_AuthenticationChallenged(_, _))
            .WillOnce(DoAll(SetArgReferee<1>(IMS_TRUE), Return()));

    // We expect the state to transition to STATE_CREATED
    // And observer to be notified with BINDING_RESULT_NOK
    EXPECT_CALL(m_objObserver, Update(Registration::BINDING_RESULT_NOK)).Times(1);

    // We expect Registration_StartFailed to be called with REASON_STATUS_CODE
    // due to CallListener(STATE_INIT, SUB_STATE_REGISTERING, REASON_STATUS_CODE)
    EXPECT_CALL(m_objListener, Registration_StartFailed(Registration::REASON_STATUS_CODE)).Times(1);

    // Trigger the response
    IMS_BOOL bResult = m_pRegistration->RespondToChallenge(&m_objScc);

    // Should return IMS_FALSE (0)
    EXPECT_FALSE(bResult);

    // Verify state transitioned back to STATE_CREATED
    EXPECT_EQ(Registration::STATE_CREATED, m_pRegistration->GetState());
    EXPECT_EQ(Registration::SUB_STATE_IDLE, m_pRegistration->GetSubState());
}

TEST_F(RegistrationTest, ErrorNotifyError_IncreasesCSeq)
{
    RegFlow* pRegFlow = m_pRegistration->GetRegFlow();
    ASSERT_NE(pRegFlow, nullptr);

    IMS_SINT32 nInitialCSeq = pRegFlow->IncreaseNGetCSeqValue(0);

    MockISipConnection objScc;
    EXPECT_CALL(objScc, Close()).Times(1);

    ISipErrorListener* piErrorListener = static_cast<ISipErrorListener*>(m_pRegistration);
    piErrorListener->Error_NotifyError(&objScc, 104, AString::ConstNull());

    IMS_SINT32 nFinalCSeq = pRegFlow->IncreaseNGetCSeqValue(0);

    // Verify that CSeq was incremented by 1
    EXPECT_EQ(nFinalCSeq, nInitialCSeq + 1);
}

TEST_F(RegistrationTest, RestoreSecurityHeaders_CallsRegParamRestore)
{
    IRegistration* piRegistration = m_pRegistration;
    RegParameter* pRegParam = static_cast<RegParameter*>(piRegistration->GetParameter());
    ASSERT_NE(pRegParam, nullptr);

    // Verify initially no security association is required
    EXPECT_FALSE(pRegParam->IsSecurityAssociationRequired());

    // Add a security client header to make it required
    SipSecurityHeader objHeader;
    IRegParameter* piRegParam = static_cast<IRegParameter*>(pRegParam);
    EXPECT_TRUE(piRegParam->AddSecurityClient(objHeader));
    EXPECT_TRUE(pRegParam->IsSecurityAssociationRequired());

    // Call RestoreSecurityHeaders on Registration
    m_pRegistration->RestoreSecurityHeaders();

    // Verify that the security client lists were cleared
    EXPECT_FALSE(pRegParam->IsSecurityAssociationRequired());
}

}  // namespace android

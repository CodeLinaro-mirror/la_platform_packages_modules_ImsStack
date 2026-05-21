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

#include "AString.h"
#include "AStringArray.h"
#include "CarrierConfig.h"
#include "IpAddress.h"
#include "PlatformContext.h"

#include "private/ConfigurationManager.h"

#include "ISipHeader.h"
#include "Sip.h"
#include "SipAddress.h"
#include "SipFactoryProxy.h"

#include "MockISipMessage.h"
#include "MockSipFactoryProxy.h"
#include "MockSipTransportHelper.h"
#include "TestConfigService.h"
#include "TestCoreService.h"
#include "TestThreadService.h"

using ::testing::_;
using ::testing::Eq;
using ::testing::Return;
using ::testing::ReturnRef;
using ::testing::StrEq;

namespace android
{

class ServiceTest : public ::testing::Test
{
public:
    inline ServiceTest() :
            m_pThreadService(new TestThreadService()),
            m_pConfigService(new TestConfigService()),
            m_pCoreService(IMS_NULL),
            m_pSipFactoryProxy(IMS_NULL),
            m_nPortS(39001),
            m_strUserInfo("1234")
    {
        AString strIpAddr("192.168.0.1");
        m_objIpAddress.Parse(strIpAddr);
        AString strContactAddress;
        strContactAddress.Sprintf(
                "sip:contact-%s@%s:%d", m_strUserInfo.GetStr(), strIpAddr.GetStr(), m_nPortS);
        m_objContactAddress.Create(strContactAddress);

        m_strImpu1.Sprintf("sip:%s@test.ims.com", m_strUserInfo.GetStr());
        m_strImpu2.Sprintf("tel:%s", m_strUserInfo.GetStr());
        m_objAssociatedUris.AddElement(m_strImpu1);
        m_objAssociatedUris.AddElement(m_strImpu2);
    }

protected:
    void SetUp() override
    {
        PlatformContext::GetInstance()->SetService(
                PlatformContext::SERVICE_THREAD, m_pThreadService);
        PlatformContext::GetInstance()->SetService(
                PlatformContext::SERVICE_CONFIG, m_pConfigService);

        m_pSipFactoryProxy = new MockSipFactoryProxy();
        SipFactoryProxy::SetInstance(m_pSipFactoryProxy);

        ON_CALL(*m_pSipFactoryProxy, GetTransportHelper(Eq(IMS_SLOT_0)))
                .WillByDefault(Return(&m_objSipTransportHelper));

        m_pCoreService = new TestCoreService();
    }

    void TearDown() override
    {
        delete m_pCoreService;

        SipFactoryProxy::SetInstance(IMS_NULL);
        PlatformContext::GetInstance()->SetService(PlatformContext::SERVICE_CONFIG, IMS_NULL);
        PlatformContext::GetInstance()->SetService(PlatformContext::SERVICE_THREAD, IMS_NULL);
    }

    void SetUpRegBinding()
    {
        MockIRegBinding& objRegBinding = m_pCoreService->GetMockRegBinding();
        ON_CALL(objRegBinding, GetPortUc).WillByDefault(Return(38001));
        ON_CALL(objRegBinding, GetPortUs).WillByDefault(Return(39001));
        ON_CALL(objRegBinding, GetPortFlowControl).WillByDefault(Return(Sip::PORT_UNSPECIFIED));
        ON_CALL(objRegBinding, GetTransportExt).WillByDefault(Return(Sip::TRANSPORT_EXT_TCP));
        ON_CALL(objRegBinding, GetIpAddress).WillByDefault(ReturnRef(m_objIpAddress));
        ON_CALL(objRegBinding, GetContactAddress).WillByDefault(ReturnRef(m_objContactAddress));
        ON_CALL(objRegBinding, GetContactAddressForOutgoingMessage).WillByDefault(Return(IMS_NULL));
        ON_CALL(objRegBinding, GetSecurityClients)
                .WillByDefault(ReturnRef(AStringArray::ConstNull()));
        ON_CALL(objRegBinding, GetSecurityVerifys)
                .WillByDefault(ReturnRef(AStringArray::ConstNull()));
        ON_CALL(objRegBinding, GetPublicGruu).WillByDefault(Return(IMS_NULL));
        ON_CALL(objRegBinding, GetTemporaryGruu).WillByDefault(Return(IMS_NULL));
        ON_CALL(objRegBinding, GetAssociatedUris).WillByDefault(ReturnRef(m_objAssociatedUris));
        ON_CALL(objRegBinding, GetSipProfile).WillByDefault(Return(IMS_NULL));
        ON_CALL(objRegBinding, IsEmergencyRegistration).WillByDefault(Return(IMS_FALSE));
        ON_CALL(objRegBinding, GetServiceRoutes).WillByDefault(ReturnRef(m_objServiceRoutes));
    }

protected:
    TestThreadService* m_pThreadService;
    TestConfigService* m_pConfigService;
    TestCoreService* m_pCoreService;
    MockSipFactoryProxy* m_pSipFactoryProxy;
    MockSipTransportHelper m_objSipTransportHelper;

    IMS_SINT32 m_nPortS;
    AString m_strUserInfo;
    AString m_strImpu1;
    AString m_strImpu2;
    AStringArray m_objAssociatedUris;
    IpAddress m_objIpAddress;
    SipAddress m_objContactAddress;
    AStringArray m_objServiceRoutes;
};

TEST_F(ServiceTest, ValidateRequestUri)
{
    ConfigurationManager::GetInstance()->Initialize();
    ConfigurationManager::GetInstance()->InitConfigs(IMS_SLOT_0);
    SetUpRegBinding();

    SipAddress objAor(m_strImpu1);
    m_pCoreService->MarkAsRegistrationActive(objAor);

    // Contact address
    SipAddress objRequestUri(m_objContactAddress);
    IMS_BOOL bResult = m_pCoreService->ValidateRequestUri(objRequestUri);
    EXPECT_TRUE(bResult);

    // IMPU1
    objRequestUri.Create(m_strImpu1);
    bResult = m_pCoreService->ValidateRequestUri(objRequestUri);
    EXPECT_TRUE(bResult);

    // IMPU2
    objRequestUri.Create(m_strImpu2);
    bResult = m_pCoreService->ValidateRequestUri(objRequestUri);
    EXPECT_TRUE(bResult);

    // "user-info" of IMPU1 & IP/port
    AString strTemp;
    strTemp.Sprintf(
            "sip:%s@%s:%d", m_strUserInfo.GetStr(), m_objIpAddress.ToString().GetStr(), m_nPortS);
    objRequestUri.Create(strTemp);
    bResult = m_pCoreService->ValidateRequestUri(objRequestUri);
    EXPECT_TRUE(bResult);

    // IP/port
    strTemp.Sprintf("sip:%s:%d", m_objIpAddress.ToString().GetStr(), m_nPortS);
    objRequestUri.Create(strTemp);
    bResult = m_pCoreService->ValidateRequestUri(objRequestUri);
    EXPECT_TRUE(bResult);

    // Unknown "user-info"
    strTemp.Sprintf("sip:5678@%s:%d", m_objIpAddress.ToString().GetStr(), m_nPortS);
    objRequestUri.Create(strTemp);
    bResult = m_pCoreService->ValidateRequestUri(objRequestUri);
    EXPECT_FALSE(bResult);

    // Unknown IP/port
    objRequestUri.Create("sip:192.168.0.5:5060");
    bResult = m_pCoreService->ValidateRequestUri(objRequestUri);
    EXPECT_FALSE(bResult);
}

TEST_F(ServiceTest, ValidateRequestUri_SkipValidation)
{
    ON_CALL(m_pConfigService->GetMockCarrierConfig(),
            GetBoolean(StrEq(CarrierConfig::Ims::KEY_SKIP_REQUEST_URI_VALIDATION_BOOL), _))
            .WillByDefault(Return(IMS_TRUE));

    ConfigurationManager::GetInstance()->Initialize();
    ConfigurationManager::GetInstance()->InitConfigs(IMS_SLOT_0);
    SetUpRegBinding();

    SipAddress objRequestUri("sip:user@ims.com");
    EXPECT_TRUE(m_pCoreService->ValidateRequestUri(objRequestUri));
}

TEST_F(ServiceTest, ValidateRequestUri_LooseMatchingInMidDialog)
{
    ConfigurationManager::GetInstance()->Initialize();
    ConfigurationManager::GetInstance()->InitConfigs(IMS_SLOT_0);
    SetUpRegBinding();

    SipAddress objAor(m_strImpu1);
    m_pCoreService->MarkAsRegistrationActive(objAor);

    // Mid-dialog request with same IP/port but unknown user info
    // This should now succeed due to loose matching for mid-dialog requests.
    AString strTemp;
    strTemp.Sprintf("sip:user@%s:%d", m_objIpAddress.ToString().GetStr(), m_nPortS);
    SipAddress objRequestUri(strTemp);

    IMS_BOOL bResult = m_pCoreService->ValidateRequestUri(objRequestUri, IMS_NULL, IMS_TRUE);
    EXPECT_TRUE(bResult);
}

TEST_F(ServiceTest, SetPPreferredIdentityHeader_CaseInsensitive)
{
    const AString strSipUri("SIP:user@test.com");
    const AString strTelUri("TEL:+12345");
    m_objAssociatedUris.RemoveAllElements();
    m_objAssociatedUris.AddElement(strSipUri);
    m_objAssociatedUris.AddElement(strTelUri);

    SetUpRegBinding();

    SipAddress objAor(m_strImpu1);
    m_pCoreService->MarkAsRegistrationActive(objAor);

    MockISipMessage objSipMsg;
    ISipMessage* piSipMsg = &objSipMsg;

    // PREFERRED_ID_SIP_TEL
    // Should match "SIP:user@test.com" as SIP and "TEL:+12345" as TEL (ignoring case)
    EXPECT_CALL(objSipMsg,
            AddHeader(
                    Eq(ISipHeader::P_PREFERRED_IDENTITY), Eq(strSipUri), Eq(AString::ConstNull())))
            .WillOnce(Return(IMS_SUCCESS));
    EXPECT_CALL(objSipMsg,
            AddHeader(
                    Eq(ISipHeader::P_PREFERRED_IDENTITY), Eq(strTelUri), Eq(AString::ConstNull())))
            .WillOnce(Return(IMS_SUCCESS));

    EXPECT_TRUE(m_pCoreService->TestSetPPreferredIdentityHeader(
            SipConfigV::PREFERRED_ID_SIP_TEL, piSipMsg));
}

TEST_F(ServiceTest, CloseClientInitiatedTcpConnection)
{
    SetUpRegBinding();

    SipAddress objAor(m_strImpu1);
    m_pCoreService->MarkAsRegistrationActive(objAor);

    // Should return early and not call DestroyTcpSocket
    EXPECT_CALL(m_objSipTransportHelper, DestroyTcpSocket(_, _, _, _, _)).Times(0);

    m_pCoreService->CloseClientInitiatedTcpConnection();

    // Should not call DestroyTcpSocket if host is not a numeric IP address
    m_objServiceRoutes.AddElement("<sip:ims.com:5060;lr>");

    EXPECT_CALL(m_objSipTransportHelper, DestroyTcpSocket(_, _, _, _, _)).Times(0);

    m_pCoreService->CloseClientInitiatedTcpConnection();

    // Expect DestroyTcpSocket to be called with correct parameters
    IpAddress objServerIp("192.168.0.5");
    m_objServiceRoutes.RemoveAllElements();
    m_objServiceRoutes.AddElement("<sip:192.168.0.5:5060;lr>");

    EXPECT_CALL(m_objSipTransportHelper,
            DestroyTcpSocket(Eq(m_objIpAddress), Eq(0), Eq(objServerIp), Eq(5060), Eq(IMS_FALSE)))
            .Times(1);

    m_pCoreService->CloseClientInitiatedTcpConnection();
}

}  // namespace android

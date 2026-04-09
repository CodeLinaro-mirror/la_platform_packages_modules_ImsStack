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

#include "IpAddress.h"
#include "PlatformContext.h"

#include "private/ConfigurationManager.h"

#include "Sip.h"
#include "SipFactoryProxy.h"
#include "SipTransport.h"
#include "SipStreamSocket.h"

#include "MockISipTransportListener.h"
#include "MockSipFactoryProxy.h"
#include "MockSipTransportHelper.h"
#include "TestNetworkService.h"

using ::testing::_;
using ::testing::Return;

namespace android
{

class TestSipStreamSocket : public SipStreamSocket
{
public:
    inline explicit TestSipStreamSocket(IMS_SINT32 nSlotId) :
            SipStreamSocket(nSlotId)
    {
    }
    ~TestSipStreamSocket() override = default;

    inline void SetForciblyClosedForTest(IMS_BOOL bClosed)
    {
        SipSocket::SetForciblyClosed(bClosed);
    }
};

class TestSipTransport : public SipTransport
{
public:
    inline TestSipTransport(IMS_SINT32 nSlotId, IMS_SINT32 nType) :
            SipTransport(nSlotId, nType)
    {
    }
    ~TestSipTransport() override = default;

    inline void NotifySocketErrorForTest(SipSocket* pSocket, IMS_SINT32 nErrorCode)
    {
        Socket_NotifyError(pSocket, nErrorCode);
    }
};

class SipTransportTest : public ::testing::Test
{
public:
    inline SipTransportTest() :
            m_pSipFactoryProxy(IMS_NULL)
    {
    }

protected:
    void SetUp() override
    {
        ConfigurationManager::GetInstance()->Initialize();
        PlatformContext::GetInstance()->SetService(
                PlatformContext::SERVICE_NETWORK, &m_objNetworkService);

        m_pSipFactoryProxy = new MockSipFactoryProxy();
        SipFactoryProxy::SetInstance(m_pSipFactoryProxy);
        ON_CALL(*m_pSipFactoryProxy, GetTransportHelper(_))
                .WillByDefault(Return(&m_objSipTransportHelper));
        ON_CALL(*m_pSipFactoryProxy, GetRtConfigHelper(_)).WillByDefault(Return(IMS_NULL));
    }

    void TearDown() override
    {
        SipFactoryProxy::SetInstance(IMS_NULL);
        PlatformContext::GetInstance()->SetService(PlatformContext::SERVICE_NETWORK, IMS_NULL);
    }

protected:
    TestNetworkService m_objNetworkService;
    MockSipFactoryProxy* m_pSipFactoryProxy;
    MockSipTransportHelper m_objSipTransportHelper;
};

TEST_F(SipTransportTest, SocketNotifyError_IgnoreWhenForciblyClosed)
{
    TestSipTransport objTransport(IMS_SLOT_0, SipTransport::TYPE_CLIENT);
    MockISipTransportListener objTransportListener;
    objTransport.SetListener(&objTransportListener);
    objTransport.SetTransportTuple(
            IpAddress("192.168.0.3"), 5060, 5070, Sip::PORT_UNSPECIFIED, Sip::TRANSPORT_EXT_IPSEC);

    TestSipStreamSocket* pSocket = new TestSipStreamSocket(IMS_SLOT_0);
    pSocket->SetForciblyClosedForTest(IMS_TRUE);

    ON_CALL(m_objSipTransportHelper, CreateStreamSocket(_, _)).WillByDefault(Return(pSocket));

    objTransport.SetIpAddress(IpAddress("192.168.0.1"), SipTransport::TA_NEAR);
    objTransport.SetProtocol(SipTransportAddress::PROTOCOL_TCP, SipTransport::TA_NEAR);
    objTransport.SetProtocol(SipTransportAddress::PROTOCOL_TCP, SipTransport::TA_FAR);

    ASSERT_TRUE(objTransport.ReserveResource());

    // Expect: No call to Transport_NotifyError
    EXPECT_CALL(objTransportListener, Transport_NotifyError(_, _)).Times(0);

    objTransport.NotifySocketErrorForTest(pSocket, SipSocket::ERROR_CLOSED);
}

TEST_F(SipTransportTest, SocketNotifyError_ReportWhenNotForciblyClosed)
{
    TestSipTransport objTransport(IMS_SLOT_0, SipTransport::TYPE_CLIENT);
    MockISipTransportListener objTransportListener;
    objTransport.SetListener(&objTransportListener);
    objTransport.SetTransportTuple(
            IpAddress("192.168.0.3"), 5060, 5070, Sip::PORT_UNSPECIFIED, Sip::TRANSPORT_EXT_IPSEC);

    TestSipStreamSocket* pSocket = new TestSipStreamSocket(IMS_SLOT_0);
    pSocket->SetForciblyClosedForTest(IMS_FALSE);

    ON_CALL(m_objSipTransportHelper, CreateStreamSocket(_, _)).WillByDefault(Return(pSocket));

    objTransport.SetIpAddress(IpAddress("192.168.0.1"), SipTransport::TA_NEAR);
    objTransport.SetProtocol(SipTransportAddress::PROTOCOL_TCP, SipTransport::TA_NEAR);
    objTransport.SetProtocol(SipTransportAddress::PROTOCOL_TCP, SipTransport::TA_FAR);

    ASSERT_TRUE(objTransport.ReserveResource());

    // Expect: Call to Transport_NotifyError
    EXPECT_CALL(objTransportListener, Transport_NotifyError(_, _)).Times(1);

    objTransport.NotifySocketErrorForTest(pSocket, SipSocket::ERROR_CLOSED);
}

}  // namespace android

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
#include "SipRtConfigHelper.h"
#include "SipStreamSocket.h"
#include "SipTransport.h"

#include "MockISipTransportListener.h"
#include "MockISocket.h"
#include "MockSipFactoryProxy.h"
#include "MockSipTransportHelper.h"
#include "TestNetworkService.h"

using ::testing::_;
using ::testing::Eq;
using ::testing::Invoke;
using ::testing::Return;

namespace android
{

class TestSipSocketForLoop : public SipSocket
{
public:
    inline TestSipSocketForLoop() :
            SipSocket(IMS_SLOT_0, SipSocketAddress::SOCKET_UDP)
    {
        SetState(STATE_CONNECTED);
    }
    ~TestSipSocketForLoop() override = default;

    inline IMS_SINT32 Send(IN const IMS_BYTE* pBuffer, IN IMS_SINT32 nBuffLen,
            IN IMS_UINT32 nPort = 0, IN const IpAddress& objIp = IpAddress::NONE) override
    {
        (void)pBuffer;
        (void)nBuffLen;
        (void)nPort;
        (void)objIp;
        return 0;  // EWOULDBLOCK / zero bytes sent
    }

    inline IMS_BOOL Connect() override { return IMS_TRUE; }
};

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

    inline void NotifySocketSendEnabledForTest(SipSocket* pSocket) { Socket_SendEnabled(pSocket); }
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
        ON_CALL(*m_pSipFactoryProxy, GetRtConfigHelper(_))
                .WillByDefault(Return(&m_objRtConfigHelper));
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
    SipRtConfigHelper m_objRtConfigHelper;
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

TEST_F(SipTransportTest, SocketSendEnabled_ConsecutiveZeroByteSent_ReleasesSocket)
{
    TestSipTransport objTransport(IMS_SLOT_0, SipTransport::TYPE_CLIENT);
    objTransport.SetTransportTuple(
            IpAddress("192.168.0.3"), 5060, 5070, Sip::PORT_UNSPECIFIED, Sip::TRANSPORT_EXT_UDP);

    TestSipSocketForLoop* pSocket = new TestSipSocketForLoop();
    ON_CALL(m_objSipTransportHelper, Create(_)).WillByDefault(Return(pSocket));

    objTransport.SetIpAddress(IpAddress("192.168.0.1"), SipTransport::TA_NEAR);
    objTransport.SetProtocol(SipTransportAddress::PROTOCOL_UDP, SipTransport::TA_NEAR);
    objTransport.SetProtocol(SipTransportAddress::PROTOCOL_UDP, SipTransport::TA_FAR);

    ASSERT_TRUE(objTransport.ReserveResource());

    // Send a test message
    const IMS_BYTE TEST_MSG[] = "MESSAGE sip:1234@test.ims.com SIP/2.0\r\n\r\n";
    ASSERT_TRUE(objTransport.SendToNetwork(TEST_MSG, sizeof(TEST_MSG), IMS_NULL, IMS_FALSE));

    // Expect: Socket should be destroyed after consecutive zero-progress writable event threshold
    // is exceeded.
    EXPECT_CALL(m_objSipTransportHelper, Destroy(Eq(pSocket), &objTransport)).Times(1);

    // Trigger Socket_SendEnabled (Threshold + 1) times to exceed the pre-defined threshold
    for (IMS_SINT32 i = 0; i < (SipTransport::ZERO_BYTE_SENT_THRESHOLD + 1); ++i)
    {
        objTransport.NotifySocketSendEnabledForTest(pSocket);
    }
}

TEST_F(SipTransportTest, UpdateClientPortIfChanged_NewActiveSa_SynchronizesClientPort)
{
    TestSipTransport objTransport(IMS_SLOT_0, SipTransport::TYPE_CLIENT);

    // Configure initially with a wrong/old client port (12345)
    objTransport.SetTransportTuple(
            IpAddress("192.168.0.3"), 5060, 12345, Sip::PORT_UNSPECIFIED, Sip::TRANSPORT_EXT_IPSEC);

    // Ensure initial port-c is 12345
    ASSERT_EQ(objTransport.GetPortC(), 12345);

    // Return the new protected client port 54321
    EXPECT_CALL(m_objNetworkService.GetMockIpSec(), GetLatestPortUc(_)).WillOnce(Return(54321));

    objTransport.SetIpAddress(IpAddress("192.168.0.1"), SipTransport::TA_NEAR);
    objTransport.SetProtocol(SipTransportAddress::PROTOCOL_UDP, SipTransport::TA_NEAR);
    objTransport.SetProtocol(SipTransportAddress::PROTOCOL_UDP, SipTransport::TA_FAR);

    objTransport.UpdateClientPortIfChanged();

    // Verify the local client port was successfully updated to 54321
    EXPECT_EQ(objTransport.GetPortC(), 54321);
}

TEST_F(SipTransportTest, NotifyTransactionTimeout_LogsDebugInfo)
{
    TestSipTransport objTransport(IMS_SLOT_0, SipTransport::TYPE_CLIENT);
    objTransport.SetTransportTuple(
            IpAddress("192.168.0.3"), 5060, 5070, Sip::PORT_UNSPECIFIED, Sip::TRANSPORT_EXT_IPSEC);

    MockISocket& objMockSocket = m_objNetworkService.GetMockSocket();

    ON_CALL(objMockSocket, Open(_, _)).WillByDefault(Return(ISocket::RESULT_SUCCESS));
    ON_CALL(objMockSocket, IsClosedOrBeingClosed()).WillByDefault(Return(IMS_FALSE));
    ON_CALL(objMockSocket, GetSocketId()).WillByDefault(Return(123));

    ISocket::TcpInfo objTcpInfo;
    objTcpInfo.nRetrans = 1;
    objTcpInfo.nRetransmits = 2;
    objTcpInfo.nRtoMillis = 3000;
    objTcpInfo.nBackoff = 3;
    ON_CALL(objMockSocket, GetTcpInfo()).WillByDefault(Return(objTcpInfo));

    ON_CALL(objMockSocket, GetSockName(_, _))
            .WillByDefault(Invoke(
                    [](IpAddress& objIp, IMS_UINT32& nPort)
                    {
                        objIp = IpAddress("192.168.0.3");
                        nPort = 5060;
                        return ISocket::RESULT_SUCCESS;
                    }));

    ON_CALL(m_objSipTransportHelper, CreateStreamSocket(_, _))
            .WillByDefault(Invoke(
                    [this](const SipSocketAddress& objSockAddr, const SipSocketAddress& objFarEnd)
                    {
                        return m_objSipTransportHelper.SipTransportHelper::CreateStreamSocket(
                                objSockAddr, objFarEnd);
                    }));

    objTransport.SetIpAddress(IpAddress("192.168.0.1"), SipTransport::TA_NEAR);
    objTransport.SetIpAddress(IpAddress("192.168.0.2"), SipTransport::TA_FAR);
    objTransport.SetPort(5060, SipTransport::TA_FAR);
    objTransport.SetProtocol(SipTransportAddress::PROTOCOL_TCP, SipTransport::TA_NEAR);
    objTransport.SetProtocol(SipTransportAddress::PROTOCOL_TCP, SipTransport::TA_FAR);

    ASSERT_TRUE(objTransport.ReserveResource());

    EXPECT_CALL(objMockSocket, GetTcpInfo()).Times(1);
    EXPECT_CALL(objMockSocket, GetSockName(_, _)).Times(1);

    objTransport.NotifyTransactionTimeout();
}

}  // namespace android

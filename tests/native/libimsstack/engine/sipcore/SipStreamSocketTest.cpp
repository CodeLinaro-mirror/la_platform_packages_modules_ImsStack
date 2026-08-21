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

#include "Sip.h"
#include "SipSocketAddress.h"
#include "SipStreamSocket.h"

#include "MockINetworkConnection.h"
#include "MockISocket.h"
#include "TestConfigService.h"
#include "TestNetworkService.h"

using ::testing::_;
using ::testing::Eq;
using ::testing::Invoke;
using ::testing::Return;
using ::testing::StrEq;

namespace android
{

class TestSipStreamSocket : public SipStreamSocket
{
public:
    TestSipStreamSocket(IMS_SINT32 nSlotId, IMS_SINT32 nType) :
            SipStreamSocket(nSlotId)
    {
        m_objSockAddr.SetType(nType);
    }
    ~TestSipStreamSocket() override = default;
    inline void SetSocket(ISocket* piSocket) { m_piSocket = piSocket; }
};

class SipStreamSocketTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        m_piConfigService = new TestConfigService();
        PlatformContext::GetInstance()->SetService(
                PlatformContext::SERVICE_CONFIG, m_piConfigService);
        PlatformContext::GetInstance()->SetService(
                PlatformContext::SERVICE_NETWORK, &m_objNetworkService);

        ConfigurationManager::GetInstance()->Initialize();
    }

    void TearDown() override
    {
        PlatformContext::GetInstance()->SetService(PlatformContext::SERVICE_NETWORK, IMS_NULL);
        PlatformContext::GetInstance()->SetService(PlatformContext::SERVICE_CONFIG, IMS_NULL);

        if (m_piConfigService != IMS_NULL)
        {
            delete m_piConfigService;
        }
    }

protected:
    TestConfigService* m_piConfigService;
    TestNetworkService m_objNetworkService;
};

TEST_F(SipStreamSocketTest, IsReusable_TcpClientOther_BypassesTcpChecksAndReturnsTrue)
{
    TestSipStreamSocket objStreamSocket(IMS_SLOT_0, SipStreamSocket::TYPE_TCP_CLIENT_OTHER);
    MockISocket objMockSocket;
    ON_CALL(objMockSocket, IsClosedOrBeingClosed()).WillByDefault(Return(IMS_FALSE));
    objStreamSocket.SetSocket(&objMockSocket);

    // Verify GetTcpInfo() is never called for server socket
    EXPECT_CALL(objMockSocket, GetTcpInfo()).Times(0);
    EXPECT_TRUE(objStreamSocket.IsReusable());

    objStreamSocket.SetSocket(IMS_NULL);
}

TEST_F(SipStreamSocketTest, IsReusable_HealthySocket_ReturnsTrue)
{
    MockISocket objMockSocket;
    ON_CALL(objMockSocket, Open(_, _)).WillByDefault(Return(ISocket::RESULT_SUCCESS));
    ON_CALL(objMockSocket, Bind(_, _)).WillByDefault(Return(ISocket::RESULT_SUCCESS));
    ON_CALL(objMockSocket, IsClosedOrBeingClosed()).WillByDefault(Return(IMS_FALSE));

    ISocket::TcpInfo objTcpInfo;
    objTcpInfo.nRetransmits = 0;
    objTcpInfo.nBackoff = 0;
    objTcpInfo.nRtoMillis = SipStreamSocket::MAX_RTO_MILLIS - 2500;
    ON_CALL(objMockSocket, GetTcpInfo()).WillByDefault(Return(objTcpInfo));

    m_objNetworkService.SetSocket(&objMockSocket);

    SipStreamSocket objStreamSocket(IMS_SLOT_0);
    ASSERT_TRUE(objStreamSocket.Create(IpAddress("192.168.1.1"), 38001));

    EXPECT_TRUE(objStreamSocket.IsReusable());
}

TEST_F(SipStreamSocketTest, IsReusable_ExcessiveRetransmits_ReturnsFalse)
{
    MockISocket objMockSocket;
    ON_CALL(objMockSocket, Open(_, _)).WillByDefault(Return(ISocket::RESULT_SUCCESS));
    ON_CALL(objMockSocket, Bind(_, _)).WillByDefault(Return(ISocket::RESULT_SUCCESS));
    ON_CALL(objMockSocket, IsClosedOrBeingClosed()).WillByDefault(Return(IMS_FALSE));

    ISocket::TcpInfo objTcpInfo;
    objTcpInfo.nRetransmits = SipStreamSocket::MAX_RETRANSMITS + 1;
    objTcpInfo.nBackoff = 0;
    objTcpInfo.nRtoMillis = SipStreamSocket::MAX_RTO_MILLIS - 2500;
    ON_CALL(objMockSocket, GetTcpInfo()).WillByDefault(Return(objTcpInfo));

    m_objNetworkService.SetSocket(&objMockSocket);

    SipStreamSocket objStreamSocket(IMS_SLOT_0);
    ASSERT_TRUE(objStreamSocket.Create(IpAddress("192.168.1.1"), 38001));

    EXPECT_FALSE(objStreamSocket.IsReusable());
}

TEST_F(SipStreamSocketTest, IsReusable_ExcessiveBackoff_ReturnsFalse)
{
    MockISocket objMockSocket;
    ON_CALL(objMockSocket, Open(_, _)).WillByDefault(Return(ISocket::RESULT_SUCCESS));
    ON_CALL(objMockSocket, Bind(_, _)).WillByDefault(Return(ISocket::RESULT_SUCCESS));
    ON_CALL(objMockSocket, IsClosedOrBeingClosed()).WillByDefault(Return(IMS_FALSE));

    ISocket::TcpInfo objTcpInfo;
    objTcpInfo.nRetransmits = SipStreamSocket::MAX_RETRANSMITS - 3;
    objTcpInfo.nBackoff = SipStreamSocket::MAX_BACKOFF + 1;
    objTcpInfo.nRtoMillis = SipStreamSocket::MAX_RTO_MILLIS - 1000;
    ON_CALL(objMockSocket, GetTcpInfo()).WillByDefault(Return(objTcpInfo));

    m_objNetworkService.SetSocket(&objMockSocket);

    SipStreamSocket objStreamSocket(IMS_SLOT_0);
    ASSERT_TRUE(objStreamSocket.Create(IpAddress("192.168.1.1"), 38001));

    EXPECT_FALSE(objStreamSocket.IsReusable());
}

TEST_F(SipStreamSocketTest, IsReusable_HighRto_ReturnsFalse)
{
    MockISocket objMockSocket;
    ON_CALL(objMockSocket, Open(_, _)).WillByDefault(Return(ISocket::RESULT_SUCCESS));
    ON_CALL(objMockSocket, Bind(_, _)).WillByDefault(Return(ISocket::RESULT_SUCCESS));
    ON_CALL(objMockSocket, IsClosedOrBeingClosed()).WillByDefault(Return(IMS_FALSE));

    ISocket::TcpInfo objTcpInfo;
    objTcpInfo.nRetransmits = SipStreamSocket::MAX_RETRANSMITS - 3;
    objTcpInfo.nBackoff = SipStreamSocket::MAX_BACKOFF - 2;
    objTcpInfo.nRtoMillis = SipStreamSocket::MAX_RTO_MILLIS + 500;
    ON_CALL(objMockSocket, GetTcpInfo()).WillByDefault(Return(objTcpInfo));

    m_objNetworkService.SetSocket(&objMockSocket);

    SipStreamSocket objStreamSocket(IMS_SLOT_0);
    ASSERT_TRUE(objStreamSocket.Create(IpAddress("192.168.1.1"), 38001));

    EXPECT_FALSE(objStreamSocket.IsReusable());
}

TEST_F(SipStreamSocketTest, IsReusable_ClosedSocket_ReturnsFalse)
{
    MockISocket objMockSocket;
    ON_CALL(objMockSocket, Open(_, _)).WillByDefault(Return(ISocket::RESULT_SUCCESS));
    ON_CALL(objMockSocket, Bind(_, _)).WillByDefault(Return(ISocket::RESULT_SUCCESS));
    ON_CALL(objMockSocket, IsClosedOrBeingClosed()).WillByDefault(Return(IMS_TRUE));

    m_objNetworkService.SetSocket(&objMockSocket);

    SipStreamSocket objStreamSocket(IMS_SLOT_0);
    ASSERT_TRUE(objStreamSocket.Create(IpAddress("192.168.1.1"), 38001));

    EXPECT_FALSE(objStreamSocket.IsReusable());
}

TEST_F(SipStreamSocketTest, IsReusable_PeerAcceptedSocket_ReturnsTrue)
{
    MockISocket objMockSocket;
    ON_CALL(objMockSocket, IsClosedOrBeingClosed()).WillByDefault(Return(IMS_FALSE));
    ON_CALL(objMockSocket, GetPeerName(_, _))
            .WillByDefault(Invoke(
                    [](OUT IpAddress& objAddr, OUT IMS_UINT32& nPort)
                    {
                        objAddr = IpAddress("192.168.1.2");
                        nPort = 5060;
                        return ISocket::RESULT_SUCCESS;
                    }));
    ON_CALL(objMockSocket, GetSockName(_, _))
            .WillByDefault(Invoke(
                    [](OUT IpAddress& objAddr, OUT IMS_UINT32& nPort)
                    {
                        objAddr = IpAddress("192.168.1.1");
                        nPort = 38001;
                        return ISocket::RESULT_SUCCESS;
                    }));

    ISocket::TcpInfo objTcpInfo;
    objTcpInfo.nRetransmits = SipStreamSocket::MAX_RETRANSMITS + 5;
    objTcpInfo.nBackoff = SipStreamSocket::MAX_BACKOFF + 5;
    objTcpInfo.nRtoMillis = SipStreamSocket::MAX_RTO_MILLIS + 7000;
    ON_CALL(objMockSocket, GetTcpInfo()).WillByDefault(Return(objTcpInfo));

    SipStreamSocket objStreamSocket(IMS_SLOT_0, &objMockSocket);
    EXPECT_TRUE(objStreamSocket.IsReusable());
}

}  // namespace android

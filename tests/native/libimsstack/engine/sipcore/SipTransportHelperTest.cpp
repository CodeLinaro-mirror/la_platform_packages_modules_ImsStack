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

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "IpAddress.h"
#include "PlatformContext.h"

#include "private/ConfigurationManager.h"

#include "SipError.h"
#include "SipPrivate.h"
#include "SipSocketAddress.h"
#include "SipStreamSocket.h"
#include "SipTransportHelper.h"

#include "MockISocket.h"
#include "TestNetworkService.h"
#include "TestThreadService.h"

using ::testing::_;
using ::testing::An;
using ::testing::Invoke;
using ::testing::Return;

namespace android
{

class SipTransportHelperTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        ConfigurationManager::GetInstance()->Initialize();
        SipPrivate::Init();

        PlatformContext::GetInstance()->SetService(
                PlatformContext::SERVICE_NETWORK, &m_objNetworkService);
        PlatformContext::GetInstance()->SetService(
                PlatformContext::SERVICE_THREAD, &m_objThreadService);
    }

    void TearDown() override
    {
        PlatformContext::GetInstance()->SetService(PlatformContext::SERVICE_NETWORK, IMS_NULL);
        PlatformContext::GetInstance()->SetService(PlatformContext::SERVICE_THREAD, IMS_NULL);
    }

    void VerifySocketReusability(IMS_BOOL bUnreusableSocket, IMS_BOOL bShouldCheckReusability,
            IMS_BOOL bExpectSocketReused)
    {
        MockISocket objMockSocket;

        ON_CALL(objMockSocket, Open(_, _)).WillByDefault(Return(ISocket::RESULT_SUCCESS));
        ON_CALL(objMockSocket, Bind(_, _)).WillByDefault(Return(ISocket::RESULT_SUCCESS));
        ON_CALL(objMockSocket, GetSockName(_, _))
                .WillByDefault(Invoke(
                        [](OUT IpAddress& objAddr, OUT IMS_UINT32& nPort)
                        {
                            objAddr = IpAddress("192.168.1.1");
                            nPort = 38001;
                            return ISocket::RESULT_SUCCESS;
                        }));
        ON_CALL(objMockSocket, IsClosedOrBeingClosed()).WillByDefault(Return(IMS_FALSE));

        ISocket::TcpInfo objTcpInfo;

        if (bUnreusableSocket)
        {
            // Simulate socket with high RTO (> MAX_RTO_MILLIS) indicating network blockage
            objTcpInfo.nRetransmits = SipStreamSocket::MAX_RETRANSMITS - 1;
            objTcpInfo.nBackoff = SipStreamSocket::MAX_BACKOFF - 1;
            objTcpInfo.nRtoMillis = SipStreamSocket::MAX_RTO_MILLIS + 2000;
        }
        else
        {
            // Healthy socket
            objTcpInfo.nRetransmits = 0;
            objTcpInfo.nBackoff = 0;
            objTcpInfo.nRtoMillis = SipStreamSocket::MAX_RTO_MILLIS - 100;
        }
        ON_CALL(objMockSocket, GetTcpInfo()).WillByDefault(Return(objTcpInfo));

        SipTransportHelper objHelper;

        m_objNetworkService.SetSocket(&objMockSocket);
        SipSocketAddress objNearAddr(SipSocketAddress::SOCKET_TCP_CLIENT, 38001, "192.168.1.1");
        SipSocketAddress objFarAddr(SipSocketAddress::SOCKET_TCP_CLIENT, 5060, "192.168.1.2");
        SipSocket* pSocket = objHelper.CreateStreamSocket(objNearAddr, objFarAddr);
        ASSERT_NE(pSocket, nullptr);

        SipSocket* pResultSocket =
                objHelper.OpenStreamSocket(objNearAddr, objFarAddr, bShouldCheckReusability);

        if (bExpectSocketReused)
        {
            EXPECT_EQ(pResultSocket, pSocket);
        }
        else
        {
            EXPECT_EQ(pResultSocket, nullptr);
        }
    }

protected:
    TestNetworkService m_objNetworkService;
    TestThreadService m_objThreadService;
};

TEST_F(SipTransportHelperTest, RemoveIpSecFromClosingStreamSockets_CleansUpClosedSockets)
{
    // Socket 1: Closed/closing socket -> RemoveIpSec should be called
    MockISocket objMockSocket1;
    MockISocket objMockSocket2;
    IMS_SINT32 nSocketId1 = 111;
    IMS_SINT32 nSocketId2 = 222;

    ON_CALL(objMockSocket1, Open(_, _)).WillByDefault(Return(ISocket::RESULT_SUCCESS));
    ON_CALL(objMockSocket1, Bind(_, _)).WillByDefault(Return(ISocket::RESULT_SUCCESS));
    ON_CALL(objMockSocket1, GetSockName(_, _))
            .WillByDefault(Invoke(
                    [](OUT IpAddress& objAddr, OUT IMS_UINT32& nPort)
                    {
                        objAddr = IpAddress("192.168.1.1");
                        nPort = 38001;
                        return ISocket::RESULT_SUCCESS;
                    }));
    ON_CALL(objMockSocket1, IsClosedOrBeingClosed()).WillByDefault(Return(IMS_TRUE));
    ON_CALL(objMockSocket1, GetSocketId()).WillByDefault(Return(nSocketId1));

    // Socket 2: Active socket -> RemoveIpSec should NOT be called
    ON_CALL(objMockSocket2, Open(_, _)).WillByDefault(Return(ISocket::RESULT_SUCCESS));
    ON_CALL(objMockSocket2, Bind(_, _)).WillByDefault(Return(ISocket::RESULT_SUCCESS));
    ON_CALL(objMockSocket2, GetSockName(_, _))
            .WillByDefault(Invoke(
                    [](OUT IpAddress& objAddr, OUT IMS_UINT32& nPort)
                    {
                        objAddr = IpAddress("192.168.1.1");
                        nPort = 38002;
                        return ISocket::RESULT_SUCCESS;
                    }));
    ON_CALL(objMockSocket2, IsClosedOrBeingClosed()).WillByDefault(Return(IMS_FALSE));
    ON_CALL(objMockSocket2, GetSocketId()).WillByDefault(Return(nSocketId2));

    ON_CALL(m_objNetworkService.GetMockIpSec(),
            ApplyIpSecTransform(
                    An<ISocket*>(), An<const SocketAddress&>(), An<const SocketAddress*>()))
            .WillByDefault(Return(IMS_TRUE));

    SipTransportHelper objHelper;

    // Setup network service to return objMockSocket1 first
    m_objNetworkService.SetSocket(&objMockSocket1);
    SipSocketAddress objNearAddr1(SipSocketAddress::SOCKET_TCP_CLIENT, 38001, "192.168.1.1");
    SipSocketAddress objFarAddr1(SipSocketAddress::SOCKET_TCP_CLIENT, 5060, "192.168.1.2");
    SipSocket* pSocket1 = objHelper.CreateStreamSocket(objNearAddr1, objFarAddr1);
    ASSERT_NE(pSocket1, nullptr);

    // Setup network service to return objMockSocket2 next
    m_objNetworkService.SetSocket(&objMockSocket2);
    SipSocketAddress objNearAddr2(SipSocketAddress::SOCKET_TCP_CLIENT, 38002, "192.168.1.1");
    SipSocketAddress objFarAddr2(SipSocketAddress::SOCKET_TCP_CLIENT, 5060, "192.168.1.3");
    SipSocket* pSocket2 = objHelper.CreateStreamSocket(objNearAddr2, objFarAddr2);
    ASSERT_NE(pSocket2, nullptr);

    // Expectations for RemoveIpSec
    // Expect RemoveIpSecTransforms only for socket 1 (since it is closed/closing)
    EXPECT_CALL(m_objNetworkService.GetMockIpSec(), RemoveIpSecTransforms(nSocketId1)).Times(1);
    EXPECT_CALL(m_objNetworkService.GetMockIpSec(), RemoveIpSecTransforms(nSocketId2)).Times(0);

    objHelper.RemoveIpSecFromClosingStreamSockets();
}

TEST_F(SipTransportHelperTest, LookupSocket_ReturnsLatestSocket)
{
    MockISocket objMockSocket1;
    MockISocket objMockSocket2;

    ON_CALL(objMockSocket1, Open(_, _)).WillByDefault(Return(ISocket::RESULT_SUCCESS));
    ON_CALL(objMockSocket1, Bind(_, _)).WillByDefault(Return(ISocket::RESULT_SUCCESS));

    ON_CALL(objMockSocket2, Open(_, _)).WillByDefault(Return(ISocket::RESULT_SUCCESS));
    ON_CALL(objMockSocket2, Bind(_, _)).WillByDefault(Return(ISocket::RESULT_SUCCESS));

    SipTransportHelper objHelper;

    m_objNetworkService.SetSocket(&objMockSocket1);
    SipSocketAddress objNearAddr(SipSocketAddress::SOCKET_TCP_CLIENT, 38001, "192.168.1.1");
    SipSocketAddress objFarAddr1(SipSocketAddress::SOCKET_TCP_CLIENT, 5060, "192.168.1.2");
    SipSocket* pSocket1 = objHelper.CreateStreamSocket(objNearAddr, objFarAddr1);
    ASSERT_NE(pSocket1, nullptr);

    m_objNetworkService.SetSocket(&objMockSocket2);
    SipSocketAddress objFarAddr2(SipSocketAddress::SOCKET_TCP_CLIENT, 5060, "192.168.1.3");
    SipSocket* pSocket2 = objHelper.CreateStreamSocket(objNearAddr, objFarAddr2);
    ASSERT_NE(pSocket2, nullptr);
    ASSERT_NE(pSocket1, pSocket2);

    SipStreamSocket* pStreamSocket = static_cast<SipStreamSocket*>(pSocket2);
    ASSERT_NE(pStreamSocket, nullptr);
    // Make the same destination address after creation
    pStreamSocket->SetFarEnd(objFarAddr1.GetIpAddress(), objFarAddr1.GetPort());

    // LookupSocket via Open(objFarAddr1) should return the latest socket (pSocket2)
    EXPECT_EQ(objHelper.Open(objFarAddr1), pSocket2);
}

TEST_F(SipTransportHelperTest, LookupStreamSocket_ReturnsLatestMatchingCandidate)
{
    MockISocket objMockSocket1;
    MockISocket objMockSocket2;

    ON_CALL(objMockSocket1, Open(_, _)).WillByDefault(Return(ISocket::RESULT_SUCCESS));
    ON_CALL(objMockSocket1, Bind(_, _)).WillByDefault(Return(ISocket::RESULT_SUCCESS));
    ON_CALL(objMockSocket1, GetSockName(_, _))
            .WillByDefault(Invoke(
                    [](OUT IpAddress& objAddr, OUT IMS_UINT32& nPort)
                    {
                        objAddr = IpAddress("192.168.1.1");
                        nPort = 38001;
                        return ISocket::RESULT_SUCCESS;
                    }));

    ON_CALL(objMockSocket2, Open(_, _)).WillByDefault(Return(ISocket::RESULT_SUCCESS));
    ON_CALL(objMockSocket2, Bind(_, _)).WillByDefault(Return(ISocket::RESULT_SUCCESS));
    ON_CALL(objMockSocket2, GetSockName(_, _))
            .WillByDefault(Invoke(
                    [](OUT IpAddress& objAddr, OUT IMS_UINT32& nPort)
                    {
                        objAddr = IpAddress("192.168.1.1");
                        nPort = 38002;
                        return ISocket::RESULT_SUCCESS;
                    }));

    SipTransportHelper objHelper;
    SipSocketAddress objFarAddr(SipSocketAddress::SOCKET_TCP_CLIENT, 5060, "192.168.1.2");

    m_objNetworkService.SetSocket(&objMockSocket1);
    SipSocketAddress objNearAddr1(SipSocketAddress::SOCKET_TCP_CLIENT, 38001, "192.168.1.1");
    SipSocket* pSocket1 = objHelper.CreateStreamSocket(objNearAddr1, objFarAddr);
    ASSERT_NE(pSocket1, nullptr);

    m_objNetworkService.SetSocket(&objMockSocket2);
    SipSocketAddress objNearAddr2(SipSocketAddress::SOCKET_TCP_CLIENT, 38002, "192.168.1.1");
    SipSocket* pSocket2 = objHelper.CreateStreamSocket(objNearAddr2, objFarAddr);
    ASSERT_NE(pSocket2, nullptr);

    // Look up with random port (port = 0) returns the latest candidate (pSocket2)
    SipSocketAddress objNearAddrRandom(SipSocketAddress::SOCKET_TCP_CLIENT, 0, "192.168.1.1");
    EXPECT_EQ(objHelper.OpenStreamSocket(objNearAddrRandom, objFarAddr), pSocket2);
}

TEST_F(SipTransportHelperTest, OpenStreamSocket_WithReusabilityCheck_UnusableSocket_ReturnsNull)
{
    VerifySocketReusability(/*bUnreusableSocket=*/IMS_TRUE, /*bShouldCheckReusability=*/IMS_TRUE,
            /*bExpectSocketReused=*/IMS_FALSE);
}

TEST_F(SipTransportHelperTest, OpenStreamSocket_WithoutReusabilityCheck_ReturnsUnusableSocket)
{
    VerifySocketReusability(/*bUnreusableSocket=*/IMS_TRUE, /*bShouldCheckReusability=*/IMS_FALSE,
            /*bExpectSocketReused=*/IMS_TRUE);
}

TEST_F(SipTransportHelperTest, OpenStreamSocket_WithReusabilityCheck_HealthySocket_ReturnsSocket)
{
    VerifySocketReusability(/*bUnreusableSocket=*/IMS_FALSE, /*bShouldCheckReusability=*/IMS_TRUE,
            /*bExpectSocketReused=*/IMS_TRUE);
}

TEST_F(SipTransportHelperTest,
        CreateStreamSocket_ForceCreateTrue_ExistingSocketExists_CreatesNewSocket)
{
    MockISocket objMockSocket1;
    MockISocket objMockSocket2;

    ON_CALL(objMockSocket1, Open(_, _)).WillByDefault(Return(ISocket::RESULT_SUCCESS));
    ON_CALL(objMockSocket1, Bind(_, _)).WillByDefault(Return(ISocket::RESULT_SUCCESS));
    ON_CALL(objMockSocket1, GetSockName(_, _))
            .WillByDefault(Invoke(
                    [](OUT IpAddress& objAddr, OUT IMS_UINT32& nPort)
                    {
                        objAddr = IpAddress("192.168.1.1");
                        nPort = 38001;
                        return ISocket::RESULT_SUCCESS;
                    }));
    ON_CALL(objMockSocket1, IsClosedOrBeingClosed()).WillByDefault(Return(IMS_FALSE));

    ON_CALL(objMockSocket2, Open(_, _)).WillByDefault(Return(ISocket::RESULT_SUCCESS));
    ON_CALL(objMockSocket2, Bind(_, _)).WillByDefault(Return(ISocket::RESULT_SUCCESS));
    ON_CALL(objMockSocket2, GetSockName(_, _))
            .WillByDefault(Invoke(
                    [](OUT IpAddress& objAddr, OUT IMS_UINT32& nPort)
                    {
                        objAddr = IpAddress("192.168.1.1");
                        nPort = 38002;
                        return ISocket::RESULT_SUCCESS;
                    }));
    ON_CALL(objMockSocket2, IsClosedOrBeingClosed()).WillByDefault(Return(IMS_FALSE));

    SipTransportHelper objHelper;

    SipSocketAddress objNearAddr(SipSocketAddress::SOCKET_TCP_CLIENT, 38001, "192.168.1.1");
    SipSocketAddress objFarAddr(SipSocketAddress::SOCKET_TCP_CLIENT, 5060, "192.168.1.2");

    // Pre-create socket 1
    m_objNetworkService.SetSocket(&objMockSocket1);
    SipSocket* pSocket1 =
            objHelper.CreateStreamSocket(objNearAddr, objFarAddr, /*bForceCreate=*/IMS_FALSE);
    ASSERT_NE(pSocket1, nullptr);

    // With bForceCreate = IMS_TRUE, a new socket is created even if matching socket exists
    m_objNetworkService.SetSocket(&objMockSocket2);
    SipSocket* pSocket2 =
            objHelper.CreateStreamSocket(objNearAddr, objFarAddr, /*bForceCreate=*/IMS_TRUE);
    ASSERT_NE(pSocket2, nullptr);
    EXPECT_NE(pSocket1, pSocket2);
    EXPECT_EQ(SipPrivate::GetLastError(), SipError::NO_ERROR);
}

TEST_F(SipTransportHelperTest, CreateStreamSocket_InvalidSocketType_ReturnsNullAndSetsError)
{
    SipTransportHelper objHelper;

    SipSocketAddress objInvalidNearAddr(SipSocketAddress::SOCKET_UDP, 5060, "192.168.1.1");
    SipSocketAddress objFarAddr(SipSocketAddress::SOCKET_TCP_CLIENT, 5060, "192.168.1.2");

    SipSocket* pSocket =
            objHelper.CreateStreamSocket(objInvalidNearAddr, objFarAddr, /*bForceCreate=*/IMS_TRUE);
    EXPECT_EQ(pSocket, nullptr);
    EXPECT_EQ(SipPrivate::GetLastError(), SipError::ILLEGAL_ARGUMENT);
}

}  // namespace android

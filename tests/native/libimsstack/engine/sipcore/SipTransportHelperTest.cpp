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

}  // namespace android

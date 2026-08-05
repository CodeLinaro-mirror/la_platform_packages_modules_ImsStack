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

#include <gtest/gtest.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <MediaResourceManager.h>

#include <config/MockMediaConfiguration.h>

const IMS_UINT32 RTP_PORT_START = 10000;
const IMS_UINT32 RTP_PORT_END = 20000;
const AString LOCAL_IP = "127.0.0.1";

using ::testing::Return;

class MediaResourceManagerTest : public ::testing::Test
{
public:
    std::shared_ptr<MediaResourceManager> m_pManager;
    std::shared_ptr<MockMediaConfiguration> m_pMediaConfiguration;

protected:
    virtual void SetUp() override
    {
        m_pManager = std::make_shared<MediaResourceManager>();
        m_pMediaConfiguration = std::make_shared<MockMediaConfiguration>(MEDIA_TYPE_AUDIO);
    }

    virtual void TearDown() override {}
};

TEST_F(MediaResourceManagerTest, testAcquireReleasePort)
{
    ON_CALL(*m_pMediaConfiguration, GetPortRtp()).WillByDefault(Return(RTP_PORT_START));
    ON_CALL(*m_pMediaConfiguration, GetPortRtpEnd()).WillByDefault(Return(RTP_PORT_END));

    IMS_UINT32 nPort = m_pManager->AcquireRtpPort(m_pMediaConfiguration.get());
    EXPECT_TRUE((nPort >= RTP_PORT_START) && (nPort <= RTP_PORT_END));

    EXPECT_EQ(m_pManager->ReleaseRtpPort(nPort), IMS_TRUE);
    EXPECT_EQ(m_pManager->ReleaseRtpPort(30000), IMS_FALSE);
}

TEST_F(MediaResourceManagerTest, testAcquirePortAvoidsSystemUsedPort)
{
    // Choose a port and bind it manually without SO_REUSEADDR
    IMS_UINT32 nTestPort = 50050;
    int hSocket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    ASSERT_GE(hSocket, 0);

    struct sockaddr_in stSockAddr;
    memset(&stSockAddr, 0, sizeof(stSockAddr));
    stSockAddr.sin_family = AF_INET;
    stSockAddr.sin_addr.s_addr = htonl(INADDR_ANY);
    stSockAddr.sin_port = htons((unsigned short)nTestPort);

    // Bind without SO_REUSEADDR to simulate mdnsd-like collision
    if (bind(hSocket, (struct sockaddr*)&stSockAddr, sizeof(stSockAddr)) < 0)
    {
        close(hSocket);
        GTEST_SKIP() << "Could not bind test port " << nTestPort << ", maybe it is already in use.";
    }

    // Try to acquire a port in a range that includes nTestPort
    IMS_UINT32 nPort = m_pManager->AcquireRtpPort(nTestPort, nTestPort + 2);

    // Verify it didn't pick nTestPort
    EXPECT_NE(nPort, nTestPort);
    EXPECT_EQ(nPort, nTestPort + 2);

    close(hSocket);
}

TEST_F(MediaResourceManagerTest, testAcquirePortFailsIfAllPortsUsed)
{
    // Range with only one possible even port: 50100
    IMS_UINT32 nTestPort = 50100;
    int hSocket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    ASSERT_GE(hSocket, 0);

    struct sockaddr_in stSockAddr;
    memset(&stSockAddr, 0, sizeof(stSockAddr));
    stSockAddr.sin_family = AF_INET;
    stSockAddr.sin_addr.s_addr = htonl(INADDR_ANY);
    stSockAddr.sin_port = htons((unsigned short)nTestPort);

    if (bind(hSocket, (struct sockaddr*)&stSockAddr, sizeof(stSockAddr)) < 0)
    {
        close(hSocket);
        GTEST_SKIP() << "Could not bind test port " << nTestPort;
    }

    // Try to acquire with range [50100, 50101] -> only 50100 is valid even port
    IMS_UINT32 nPort = m_pManager->AcquireRtpPort(nTestPort, nTestPort + 1);

    EXPECT_EQ(nPort, 0);

    close(hSocket);
}

TEST_F(MediaResourceManagerTest, testAcquirePortFailsIfOutOfRange)
{
    // Verifies that port acquisition fails if the requested range exceeds RTP_PORT_MAX
    IMS_UINT32 nPort = m_pManager->AcquireRtpPort(65536, 65538);
    EXPECT_EQ(nPort, 0);
}

TEST_F(MediaResourceManagerTest, testAcquirePortSwapsStartAndEnd)
{
    // Verifies that port acquisition works correctly even if start and end ports are swapped
    IMS_UINT32 nPort = m_pManager->AcquireRtpPort(20000, 10000);
    EXPECT_TRUE((nPort >= 10000) && (nPort <= 20000));
    EXPECT_EQ(nPort % 2, 0);  // RTP ports should be even
    m_pManager->ReleaseRtpPort(nPort);
}

TEST_F(MediaResourceManagerTest, testAcquirePortWrapsAroundToOddStartPort)
{
    // Verifies wrap-around logic when the start port is an odd number
    // Range: [50301, 50303]. Valid even ports in this range: 50302.
    IMS_UINT32 nTestPort = 50302;
    int hSocket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    ASSERT_GE(hSocket, 0);

    struct sockaddr_in stSockAddr;
    memset(&stSockAddr, 0, sizeof(stSockAddr));
    stSockAddr.sin_family = AF_INET;
    stSockAddr.sin_addr.s_addr = htonl(INADDR_ANY);
    stSockAddr.sin_port = htons((unsigned short)nTestPort);

    if (bind(hSocket, (struct sockaddr*)&stSockAddr, sizeof(stSockAddr)) < 0)
    {
        close(hSocket);
        GTEST_SKIP() << "Could not bind test port " << nTestPort;
    }

    // Try to acquire with range [50301, 50303]
    // It will try 50302, fail, increment to 50304, wrap to 50301, increment to 50302, and fail.
    IMS_UINT32 nPort = m_pManager->AcquireRtpPort(50301, 50303);

    // Since the only even port (50302) is bound, it should fail and return 0
    EXPECT_EQ(nPort, 0);

    close(hSocket);
}

TEST_F(MediaResourceManagerTest, testAcquirePortAvoidsSystemUsedRtcpPort)
{
    // Choose a port and bind its RTCP port (nPort + 1) manually
    IMS_UINT32 nTestPort = 50050;          // Candidate RTP port
    IMS_UINT32 nRtcpPort = nTestPort + 1;  // Corresponding RTCP port
    int hSocket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    ASSERT_GE(hSocket, 0);

    struct sockaddr_in stSockAddr;
    memset(&stSockAddr, 0, sizeof(stSockAddr));
    stSockAddr.sin_family = AF_INET;
    stSockAddr.sin_addr.s_addr = htonl(INADDR_ANY);
    stSockAddr.sin_port = htons((unsigned short)nRtcpPort);

    // Bind RTCP port without SO_REUSEADDR to simulate collision
    if (bind(hSocket, (struct sockaddr*)&stSockAddr, sizeof(stSockAddr)) < 0)
    {
        close(hSocket);
        GTEST_SKIP() << "Could not bind test RTCP port " << nRtcpPort;
    }

    // Try to acquire a port in a range that includes nTestPort [50050, 50052]
    IMS_UINT32 nPort = m_pManager->AcquireRtpPort(nTestPort, nTestPort + 2);

    // Verify it didn't pick nTestPort because its RTCP port was busy.
    // It should pick nTestPort + 2 (50052) instead.
    EXPECT_NE(nPort, nTestPort);
    EXPECT_EQ(nPort, nTestPort + 2);

    close(hSocket);
}

TEST_F(MediaResourceManagerTest, testAcquireSinglePortFailsIfInUse)
{
    IMS_UINT32 nTestPort = 50400;
    int hSocket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    ASSERT_GE(hSocket, 0);

    struct sockaddr_in stSockAddr;
    memset(&stSockAddr, 0, sizeof(stSockAddr));
    stSockAddr.sin_family = AF_INET;
    stSockAddr.sin_addr.s_addr = htonl(INADDR_ANY);
    stSockAddr.sin_port = htons((unsigned short)nTestPort);

    if (bind(hSocket, (struct sockaddr*)&stSockAddr, sizeof(stSockAddr)) < 0)
    {
        close(hSocket);
        GTEST_SKIP() << "Could not bind test port " << nTestPort;
    }

    // Single port requested [50400, 50400]
    IMS_UINT32 nPort = m_pManager->AcquireRtpPort(nTestPort, nTestPort);
    EXPECT_EQ(nPort, 0);

    close(hSocket);
}

TEST_F(MediaResourceManagerTest, testAcquireSinglePortFailsIfAlreadyAcquired)
{
    IMS_UINT32 nTestPort = 50410;

    IMS_UINT32 nPort1 = m_pManager->AcquireRtpPort(nTestPort, nTestPort);
    EXPECT_EQ(nPort1, nTestPort);

    // Second call for the same single port should fail
    IMS_UINT32 nPort2 = m_pManager->AcquireRtpPort(nTestPort, nTestPort);
    EXPECT_EQ(nPort2, 0);

    EXPECT_EQ(m_pManager->ReleaseRtpPort(nTestPort), IMS_TRUE);
}

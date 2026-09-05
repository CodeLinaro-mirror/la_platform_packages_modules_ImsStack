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

#include <MediaNegoUtil.h>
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

TEST_F(MediaResourceManagerTest, testAcquirePortCircularRoundRobinAllocation)
{
    // Verifies circular round-robin port allocation across successive calls:
    // Call#1 uses 50042, next call uses 50044, even if both calls ended next call uses 50046,
    // and after range end it wraps around to range start.
    IMS_UINT32 nStart = 50042;
    IMS_UINT32 nEnd = 50046;

    // Call#1 acquires port 50042
    IMS_UINT32 nPort1 = m_pManager->AcquireRtpPort(nStart, nEnd);
    EXPECT_EQ(nPort1, 50042u);

    // Call#2 acquires next port in round-robin: 50044
    IMS_UINT32 nPort2 = m_pManager->AcquireRtpPort(nStart, nEnd);
    EXPECT_EQ(nPort2, 50044u);

    // Both calls end
    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nPort1));
    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nPort2));

    // Even if both calls are ended, Call#3 still has to use 50046
    IMS_UINT32 nPort3 = m_pManager->AcquireRtpPort(nStart, nEnd);
    EXPECT_EQ(nPort3, 50046u);

    // Call#3 ends
    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nPort3));

    // Next call wraps around to port range start (50042) in circular way
    IMS_UINT32 nPort4 = m_pManager->AcquireRtpPort(nStart, nEnd);
    EXPECT_EQ(nPort4, 50042u);

    // Continuing circularly: 50044
    IMS_UINT32 nPort5 = m_pManager->AcquireRtpPort(nStart, nEnd);
    EXPECT_EQ(nPort5, 50044u);

    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nPort4));
    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nPort5));
}

TEST_F(MediaResourceManagerTest, testAcquirePortCircularSkipsActivePorts)
{
    // Verifies that circular allocation skips ports that are currently active
    IMS_UINT32 nStart = 50060;
    IMS_UINT32 nEnd = 50064;  // Ports: 50060, 50062, 50064

    IMS_UINT32 nPort1 = m_pManager->AcquireRtpPort(nStart, nEnd);
    EXPECT_EQ(nPort1, 50060u);

    IMS_UINT32 nPort2 = m_pManager->AcquireRtpPort(nStart, nEnd);
    EXPECT_EQ(nPort2, 50062u);

    IMS_UINT32 nPort3 = m_pManager->AcquireRtpPort(nStart, nEnd);
    EXPECT_EQ(nPort3, 50064u);

    // Call 2 and 3 end, but Call 1 (50060) remains active
    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nPort2));
    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nPort3));

    // Next call wraps around: 50060 is in use, so it skips 50060 and allocates 50062
    IMS_UINT32 nPort4 = m_pManager->AcquireRtpPort(nStart, nEnd);
    EXPECT_EQ(nPort4, 50062u);

    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nPort1));
    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nPort4));
}

TEST_F(MediaResourceManagerTest, testAcquirePortCircularWrapsWithOddRange)
{
    // Verifies circular allocation with odd start and end bounds: [50071, 50075] -> {50072, 50074}
    IMS_UINT32 nStart = 50071;
    IMS_UINT32 nEnd = 50075;

    IMS_UINT32 nPort1 = m_pManager->AcquireRtpPort(nStart, nEnd);
    EXPECT_EQ(nPort1, 50072u);

    IMS_UINT32 nPort2 = m_pManager->AcquireRtpPort(nStart, nEnd);
    EXPECT_EQ(nPort2, 50074u);

    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nPort1));
    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nPort2));

    // Wraps around to 50072
    IMS_UINT32 nPort3 = m_pManager->AcquireRtpPort(nStart, nEnd);
    EXPECT_EQ(nPort3, 50072u);
    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nPort3));
}

TEST_F(MediaResourceManagerTest, testAcquirePortCircularIndependentPerSessionType)
{
    // Verifies that multiple distinct session types (Audio, Video, and Text/RTT) maintain
    // their own independent circular round-robin state without interfering with each other.
    IMS_UINT32 nAudioStart = 50176, nAudioEnd = 50182;  // {50176, 50178, 50180, 50182}
    IMS_UINT32 nVideoStart = 1230, nVideoEnd = 1236;    // {1230, 1232, 1234, 1236}
    IMS_UINT32 nRttStart = 52736, nRttEnd = 52742;      // {52736, 52738, 52740, 52742}

    // Call #1: Audio, Video, RTT
    IMS_UINT32 nAudio1 =
            m_pManager->AcquireRtpPort(nAudioStart, nAudioEnd, IpAddress::NONE, MEDIA_TYPE_AUDIO);
    IMS_UINT32 nVideo1 =
            m_pManager->AcquireRtpPort(nVideoStart, nVideoEnd, IpAddress::NONE, MEDIA_TYPE_VIDEO);
    IMS_UINT32 nRtt1 =
            m_pManager->AcquireRtpPort(nRttStart, nRttEnd, IpAddress::NONE, MEDIA_TYPE_TEXT);
    EXPECT_EQ(nAudio1, 50176u);
    EXPECT_EQ(nVideo1, 1230u);
    EXPECT_EQ(nRtt1, 52736u);

    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nAudio1));
    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nVideo1));
    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nRtt1));

    // Call #2: Each stream advances independently in circular round-robin
    IMS_UINT32 nAudio2 =
            m_pManager->AcquireRtpPort(nAudioStart, nAudioEnd, IpAddress::NONE, MEDIA_TYPE_AUDIO);
    IMS_UINT32 nVideo2 =
            m_pManager->AcquireRtpPort(nVideoStart, nVideoEnd, IpAddress::NONE, MEDIA_TYPE_VIDEO);
    IMS_UINT32 nRtt2 =
            m_pManager->AcquireRtpPort(nRttStart, nRttEnd, IpAddress::NONE, MEDIA_TYPE_TEXT);
    EXPECT_EQ(nAudio2, 50178u);
    EXPECT_EQ(nVideo2, 1232u);
    EXPECT_EQ(nRtt2, 52738u);

    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nAudio2));
    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nVideo2));
    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nRtt2));

    // Call #3: Advances further
    IMS_UINT32 nAudio3 =
            m_pManager->AcquireRtpPort(nAudioStart, nAudioEnd, IpAddress::NONE, MEDIA_TYPE_AUDIO);
    IMS_UINT32 nVideo3 =
            m_pManager->AcquireRtpPort(nVideoStart, nVideoEnd, IpAddress::NONE, MEDIA_TYPE_VIDEO);
    IMS_UINT32 nRtt3 =
            m_pManager->AcquireRtpPort(nRttStart, nRttEnd, IpAddress::NONE, MEDIA_TYPE_TEXT);
    EXPECT_EQ(nAudio3, 50180u);
    EXPECT_EQ(nVideo3, 1234u);
    EXPECT_EQ(nRtt3, 52740u);

    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nAudio3));
    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nVideo3));
    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nRtt3));

    // Call #4: End of range
    IMS_UINT32 nAudio4 =
            m_pManager->AcquireRtpPort(nAudioStart, nAudioEnd, IpAddress::NONE, MEDIA_TYPE_AUDIO);
    IMS_UINT32 nVideo4 =
            m_pManager->AcquireRtpPort(nVideoStart, nVideoEnd, IpAddress::NONE, MEDIA_TYPE_VIDEO);
    IMS_UINT32 nRtt4 =
            m_pManager->AcquireRtpPort(nRttStart, nRttEnd, IpAddress::NONE, MEDIA_TYPE_TEXT);
    EXPECT_EQ(nAudio4, 50182u);
    EXPECT_EQ(nVideo4, 1236u);
    EXPECT_EQ(nRtt4, 52742u);

    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nAudio4));
    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nVideo4));
    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nRtt4));

    // Call #5: All independently wrap around to start of their respective ranges
    IMS_UINT32 nAudio5 =
            m_pManager->AcquireRtpPort(nAudioStart, nAudioEnd, IpAddress::NONE, MEDIA_TYPE_AUDIO);
    IMS_UINT32 nVideo5 =
            m_pManager->AcquireRtpPort(nVideoStart, nVideoEnd, IpAddress::NONE, MEDIA_TYPE_VIDEO);
    IMS_UINT32 nRtt5 =
            m_pManager->AcquireRtpPort(nRttStart, nRttEnd, IpAddress::NONE, MEDIA_TYPE_TEXT);
    EXPECT_EQ(nAudio5, 50176u);
    EXPECT_EQ(nVideo5, 1230u);
    EXPECT_EQ(nRtt5, 52736u);

    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nAudio5));
    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nVideo5));
    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nRtt5));
}

TEST_F(MediaResourceManagerTest, testAcquirePortCircularConfigPerSessionType)
{
    // Verifies that port allocation via MediaConfiguration properly routes session type
    // and allocates ports in a circular round-robin fashion per session type.
    auto pAudioConfig = std::make_shared<MockMediaConfiguration>(MEDIA_TYPE_AUDIO);
    ON_CALL(*pAudioConfig, GetPortRtp()).WillByDefault(Return(50176));
    ON_CALL(*pAudioConfig, GetPortRtpEnd()).WillByDefault(Return(50180));

    auto pVideoConfig = std::make_shared<MockMediaConfiguration>(MEDIA_TYPE_AUDIOVIDEO);
    ON_CALL(*pVideoConfig, GetPortRtp()).WillByDefault(Return(1230));
    ON_CALL(*pVideoConfig, GetPortRtpEnd()).WillByDefault(Return(1234));

    auto pTextConfig = std::make_shared<MockMediaConfiguration>(MEDIA_TYPE_TEXT);
    ON_CALL(*pTextConfig, GetPortRtp()).WillByDefault(Return(52736));
    ON_CALL(*pTextConfig, GetPortRtpEnd()).WillByDefault(Return(52740));

    // Call 1
    IMS_UINT32 nA1 = m_pManager->AcquireRtpPort(pAudioConfig.get());
    IMS_UINT32 nV1 = m_pManager->AcquireRtpPort(pVideoConfig.get());
    IMS_UINT32 nT1 = m_pManager->AcquireRtpPort(pTextConfig.get());
    EXPECT_EQ(nA1, 50176u);
    EXPECT_EQ(nV1, 1230u);
    EXPECT_EQ(nT1, 52736u);
    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nA1));
    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nV1));
    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nT1));

    // Call 2
    IMS_UINT32 nA2 = m_pManager->AcquireRtpPort(pAudioConfig.get());
    IMS_UINT32 nV2 = m_pManager->AcquireRtpPort(pVideoConfig.get());
    IMS_UINT32 nT2 = m_pManager->AcquireRtpPort(pTextConfig.get());
    EXPECT_EQ(nA2, 50178u);
    EXPECT_EQ(nV2, 1232u);
    EXPECT_EQ(nT2, 52738u);
    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nA2));
    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nV2));
    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nT2));

    // Call 3
    IMS_UINT32 nA3 = m_pManager->AcquireRtpPort(pAudioConfig.get());
    IMS_UINT32 nV3 = m_pManager->AcquireRtpPort(pVideoConfig.get());
    IMS_UINT32 nT3 = m_pManager->AcquireRtpPort(pTextConfig.get());
    EXPECT_EQ(nA3, 50180u);
    EXPECT_EQ(nV3, 1234u);
    EXPECT_EQ(nT3, 52740u);
    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nA3));
    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nV3));
    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nT3));

    // Call 4 - Wrap around
    IMS_UINT32 nA4 = m_pManager->AcquireRtpPort(pAudioConfig.get());
    IMS_UINT32 nV4 = m_pManager->AcquireRtpPort(pVideoConfig.get());
    IMS_UINT32 nT4 = m_pManager->AcquireRtpPort(pTextConfig.get());
    EXPECT_EQ(nA4, 50176u);
    EXPECT_EQ(nV4, 1230u);
    EXPECT_EQ(nT4, 52736u);
    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nA4));
    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nV4));
    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nT4));
}

TEST_F(MediaResourceManagerTest, testAcquirePortCircularDualSimDifferentRanges)
{
    // Verifies that when dual SIMs have different audio port ranges, both SIMs maintain
    // independent circular round-robin port allocation without resetting each other's cursor.
    IMS_UINT32 nSim1Start = 50042, nSim1End = 50046;  // {50042, 50044, 50046}
    IMS_UINT32 nSim2Start = 50176, nSim2End = 50180;  // {50176, 50178, 50180}

    // Call 1: SIM 1 and SIM 2 first calls
    IMS_UINT32 nPortSim1_1 = m_pManager->AcquireRtpPort(nSim1Start, nSim1End);
    IMS_UINT32 nPortSim2_1 = m_pManager->AcquireRtpPort(nSim2Start, nSim2End);
    EXPECT_EQ(nPortSim1_1, 50042u);
    EXPECT_EQ(nPortSim2_1, 50176u);
    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nPortSim1_1));
    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nPortSim2_1));

    // Call 2: Interleaved calls - each advances independently
    IMS_UINT32 nPortSim1_2 = m_pManager->AcquireRtpPort(nSim1Start, nSim1End);
    IMS_UINT32 nPortSim2_2 = m_pManager->AcquireRtpPort(nSim2Start, nSim2End);
    EXPECT_EQ(nPortSim1_2, 50044u);
    EXPECT_EQ(nPortSim2_2, 50178u);
    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nPortSim1_2));
    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nPortSim2_2));

    // Call 3: Both reach end of range
    IMS_UINT32 nPortSim1_3 = m_pManager->AcquireRtpPort(nSim1Start, nSim1End);
    IMS_UINT32 nPortSim2_3 = m_pManager->AcquireRtpPort(nSim2Start, nSim2End);
    EXPECT_EQ(nPortSim1_3, 50046u);
    EXPECT_EQ(nPortSim2_3, 50180u);
    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nPortSim1_3));
    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nPortSim2_3));

    // Call 4: Both wrap around to their respective start ports independently
    IMS_UINT32 nPortSim1_4 = m_pManager->AcquireRtpPort(nSim1Start, nSim1End);
    IMS_UINT32 nPortSim2_4 = m_pManager->AcquireRtpPort(nSim2Start, nSim2End);
    EXPECT_EQ(nPortSim1_4, 50042u);
    EXPECT_EQ(nPortSim2_4, 50176u);
    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nPortSim1_4));
    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nPortSim2_4));
}

TEST_F(MediaResourceManagerTest, testAcquirePortCircularSimSwapDifferentRanges)
{
    // Verifies that when a SIM swap occurs dynamically without rebooting the device,
    // switching to an operator with a different audio port range allocates circularly from
    // the new range, and swapping back preserves independent circular progression.
    IMS_UINT32 nOp1Start = 50042, nOp1End = 50046;  // {50042, 50044, 50046}
    IMS_UINT32 nOp2Start = 50176, nOp2End = 50180;  // {50176, 50178, 50180}

    // Operator 1 SIM active: Call 1 and Call 2
    IMS_UINT32 nOp1Port1 = m_pManager->AcquireRtpPort(nOp1Start, nOp1End);
    EXPECT_EQ(nOp1Port1, 50042u);
    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nOp1Port1));

    IMS_UINT32 nOp1Port2 = m_pManager->AcquireRtpPort(nOp1Start, nOp1End);
    EXPECT_EQ(nOp1Port2, 50044u);
    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nOp1Port2));

    // Dynamic SIM swap: Operator 2 SIM inserted without reboot
    // Operator 2 calls allocate smoothly across Operator 2's range
    IMS_UINT32 nOp2Port1 = m_pManager->AcquireRtpPort(nOp2Start, nOp2End);
    EXPECT_EQ(nOp2Port1, 50176u);
    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nOp2Port1));

    IMS_UINT32 nOp2Port2 = m_pManager->AcquireRtpPort(nOp2Start, nOp2End);
    EXPECT_EQ(nOp2Port2, 50178u);
    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nOp2Port2));

    IMS_UINT32 nOp2Port3 = m_pManager->AcquireRtpPort(nOp2Start, nOp2End);
    EXPECT_EQ(nOp2Port3, 50180u);
    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nOp2Port3));

    // Operator 2 wraps around
    IMS_UINT32 nOp2Port4 = m_pManager->AcquireRtpPort(nOp2Start, nOp2End);
    EXPECT_EQ(nOp2Port4, 50176u);
    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nOp2Port4));

    // Dynamic SIM swap back to Operator 1 without reboot
    // Operator 1 resumes from its last allocated position (50046) and wraps around
    IMS_UINT32 nOp1Port3 = m_pManager->AcquireRtpPort(nOp1Start, nOp1End);
    EXPECT_EQ(nOp1Port3, 50046u);
    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nOp1Port3));

    IMS_UINT32 nOp1Port4 = m_pManager->AcquireRtpPort(nOp1Start, nOp1End);
    EXPECT_EQ(nOp1Port4, 50042u);
    EXPECT_TRUE(m_pManager->ReleaseRtpPort(nOp1Port4));
}

TEST_F(MediaResourceManagerTest, testNormalizeSessionType)
{
    // Verifies MediaNegoUtil::NormalizeSessionType maps composite and individual media types
    // correctly
    EXPECT_EQ(MediaNegoUtil::NormalizeSessionType(MEDIA_TYPE_AUDIO), MEDIA_TYPE_AUDIO);
    EXPECT_EQ(MediaNegoUtil::NormalizeSessionType(MEDIA_TYPE_VIDEO), MEDIA_TYPE_VIDEO);
    EXPECT_EQ(MediaNegoUtil::NormalizeSessionType(MEDIA_TYPE_TEXT), MEDIA_TYPE_TEXT);
    EXPECT_EQ(MediaNegoUtil::NormalizeSessionType(MEDIA_TYPE_AUDIOVIDEO), MEDIA_TYPE_AUDIO);
    EXPECT_EQ(MediaNegoUtil::NormalizeSessionType(MEDIA_TYPE_AUDIOTEXT), MEDIA_TYPE_AUDIO);
    EXPECT_EQ(MediaNegoUtil::NormalizeSessionType(MEDIA_TYPE_VIDEOTEXT), MEDIA_TYPE_VIDEO);
    EXPECT_EQ(MediaNegoUtil::NormalizeSessionType(MEDIA_TYPE_AUDIOVIDEOTEXT), MEDIA_TYPE_AUDIO);
    EXPECT_EQ(MediaNegoUtil::NormalizeSessionType(MEDIA_TYPE_INVALID), MEDIA_TYPE_INVALID);
}

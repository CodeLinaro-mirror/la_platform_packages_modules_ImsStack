/*
 * Copyright (C) 2025 The Android Open Source Project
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

#include "MediaDef.h"
#include "config/ImsCodec.h"
#include "video/VideoProfile.h"
#include "video/VideoProfileGenerator.h"

#include "MockICoreService.h"
#include "MockMediaProfileFactory.h"
#include "config/MockCodecAvcConfig.h"
#include "config/MockCodecHevcConfig.h"
#include "config/MockVideoConfiguration.h"

using ::testing::_;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::ReturnRef;

/**
 * @brief Test fixture for the VideoProfileGenerator class.
 *
 * Sets up a common environment for testing the VideoProfileGenerator, including
 * the generator itself and mocks for its dependencies.
 */
class VideoProfileGeneratorTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        m_pGenerator = std::make_unique<VideoProfileGenerator>();
        m_pProfile = std::make_shared<VideoProfile>();
        m_pConfig = std::make_unique<NiceMock<MockVideoConfiguration>>();
        m_pIService = std::make_unique<NiceMock<MockICoreService>>();

        MockMediaProfileFactory::SetInstance(&m_objMediaProfileFactory);

        ON_CALL(m_objMediaProfileFactory, CreateProfile(_, _)).WillByDefault(Return(m_pProfile));

        // --- Set up default mock expectations for MediaProfileGenerator part ---
        ON_CALL(*m_pConfig, GetCodecConfigs()).WillByDefault(ReturnRef(m_lstCodecConfig));
        ON_CALL(*m_pConfig, GetAsBandwidthKbps()).WillByDefault(Return(1024));
        ON_CALL(*m_pConfig, GetRsBandwidthBps()).WillByDefault(Return(8000));
        ON_CALL(*m_pConfig, GetRrBandwidthBps()).WillByDefault(Return(6000));
        ON_CALL(*m_pConfig, GetRtcpIntervalOnActive()).WillByDefault(Return(5));
        ON_CALL(*m_pConfig, GetRtcpIntervalOnHold()).WillByDefault(Return(50));
        ON_CALL(*m_pConfig, GetPortRtp()).WillByDefault(Return(50000));
        ON_CALL(*m_pConfig, GetPortRtpEnd()).WillByDefault(Return(50100));

        // --- Set up default mock expectations for VideoProfileGenerator part ---
        ON_CALL(*m_pConfig, GetCvoId()).WillByDefault(Return(1));
        ON_CALL(*m_pConfig, IsVideoAvpfEnabled()).WillByDefault(Return(IMS_FALSE));
        ON_CALL(*m_pConfig, IsAvpfCapabilityNegotiationEnabled()).WillByDefault(Return(IMS_FALSE));
        ON_CALL(*m_pConfig, GetSdpOfferCapNegoForAvpf())
                .WillByDefault(Return(MediaConfiguration::CAPNEG_OFFER_NONE));

        m_objIpAddr = IpAddress(LOCAL_IP);
        ON_CALL(*m_pIService.get(), GetIpAddress()).WillByDefault(ReturnRef(m_objIpAddr));
    }

    virtual void TearDown() override { MockMediaProfileFactory::SetInstance(IMS_NULL); }

    MockMediaProfileFactory m_objMediaProfileFactory;
    IpAddress m_objIpAddr;
    ImsList<CodecConfig*> m_lstCodecConfig;
    std::shared_ptr<VideoProfile> m_pProfile;
    std::unique_ptr<VideoProfileGenerator> m_pGenerator;
    std::unique_ptr<NiceMock<MockVideoConfiguration>> m_pConfig;
    std::unique_ptr<NiceMock<MockICoreService>> m_pIService;

    const IMS_SINT32 SLOT_ID = 0;
    const AString LOCAL_IP = "127.0.0.1";
};

/**
 * @brief Verifies that a basic video profile is generated correctly when AVPF is disabled.
 */
TEST_F(VideoProfileGeneratorTest, SetProfileBasic)
{
    // Arrange
    EXPECT_CALL(*m_pConfig, IsVideoAvpfEnabled()).WillRepeatedly(Return(IMS_FALSE));

    // Act
    auto pBaseProfile = m_pGenerator->Generate(MEDIA_SERVICE_DEFAULT, m_pIService.get(),
            m_pConfig.get(), VideoProfileGeneratorTest::SLOT_ID);
    auto pProfile = std::static_pointer_cast<VideoProfile>(pBaseProfile);

    // Assert
    EXPECT_EQ(pProfile->GetBandwidthAs(), 1024);
    EXPECT_EQ(pProfile->GetBandwidthRs(), 8000);
    EXPECT_EQ(pProfile->GetBandwidthRr(), 6000);
    EXPECT_EQ(pProfile->GetRtcpInterval(), 50);
    EXPECT_EQ(pProfile->GetCvoId(), 1);
    EXPECT_EQ(pProfile->GetTransportType(), "RTP/AVP");
    EXPECT_FALSE(pProfile->IsAvpfSupported());
    EXPECT_FALSE(pProfile->IsCapaNegoForAvpfSupported());
}

/**
 * @brief Verifies that the transport type is correctly set to RTP/AVPF when AVPF is enabled.
 */
TEST_F(VideoProfileGeneratorTest, SetProfileAvpfEnabled)
{
    // Arrange
    EXPECT_CALL(*m_pConfig, IsVideoAvpfEnabled()).WillRepeatedly(Return(IMS_TRUE));
    EXPECT_CALL(*m_pConfig, IsAvpfCapabilityNegotiationEnabled()).WillRepeatedly(Return(IMS_FALSE));

    // Act
    auto pBaseProfile = m_pGenerator->Generate(MEDIA_SERVICE_DEFAULT, m_pIService.get(),
            m_pConfig.get(), VideoProfileGeneratorTest::SLOT_ID);
    auto pProfile = std::static_pointer_cast<VideoProfile>(pBaseProfile);

    // Assert
    EXPECT_TRUE(pProfile->IsAvpfSupported());
    EXPECT_EQ(pProfile->GetTransportType(), "RTP/AVPF");
    EXPECT_FALSE(pProfile->IsCapaNegoForAvpfSupported());
}

/**
 * @brief Verifies capability negotiation attributes are correctly generated for AVPF
 * when the 'without acap' option is used.
 */
TEST_F(VideoProfileGeneratorTest, SetProfileAvpfWithCapaNegoNoAcap)
{
    // Arrange
    EXPECT_CALL(*m_pConfig, IsVideoAvpfEnabled()).WillRepeatedly(Return(IMS_TRUE));
    EXPECT_CALL(*m_pConfig, IsAvpfCapabilityNegotiationEnabled()).WillRepeatedly(Return(IMS_TRUE));
    EXPECT_CALL(*m_pConfig, GetSdpOfferCapNegoForAvpf())
            .WillRepeatedly(Return(MediaConfiguration::CAPNEG_OFFER_WITHOUT_ACAP));

    // Act
    auto pBaseProfile = m_pGenerator->Generate(MEDIA_SERVICE_DEFAULT, m_pIService.get(),
            m_pConfig.get(), VideoProfileGeneratorTest::SLOT_ID);
    auto pProfile = std::static_pointer_cast<VideoProfile>(pBaseProfile);

    // Assert
    EXPECT_TRUE(pProfile->IsAvpfSupported());
    EXPECT_EQ(pProfile->GetTransportType(), "RTP/AVP");  // Base transport is AVP
    EXPECT_TRUE(pProfile->IsCapaNegoForAvpfSupported());
    EXPECT_EQ(pProfile->GetCapaNego().GetMapTcap().GetSize(), 1);
    EXPECT_EQ(pProfile->GetCapaNego().GetMapTcap().GetValue(1), "RTP/AVPF");
    EXPECT_EQ(pProfile->GetCapaNego().GetListPcfg().GetSize(), 1);
    EXPECT_EQ(pProfile->GetCapaNego().GetListPcfg().GetAt(0), "t=1");
    EXPECT_FALSE(pProfile->GetCapaNego().IsAttCapaInPcfg());
}

/**
 * @brief Verifies capability negotiation attributes are correctly generated for AVPF
 * when the 'with acap' option is used, including feedback mechanisms.
 */
TEST_F(VideoProfileGeneratorTest, SetProfileAvpfWithCapaNegoWithAcap)
{
    // Arrange
    EXPECT_CALL(*m_pConfig, IsVideoAvpfEnabled()).WillRepeatedly(Return(IMS_TRUE));
    EXPECT_CALL(*m_pConfig, IsAvpfCapabilityNegotiationEnabled()).WillRepeatedly(Return(IMS_TRUE));
    EXPECT_CALL(*m_pConfig, GetSdpOfferCapNegoForAvpf())
            .WillRepeatedly(Return(MediaConfiguration::CAPNEG_OFFER_WITH_ACAP));

    // Enable some feedback mechanisms to generate acap attributes
    EXPECT_CALL(*m_pConfig, IsVideoAvpfNackEnabled()).WillRepeatedly(Return(IMS_TRUE));
    EXPECT_CALL(*m_pConfig, IsVideoAvpfPliEnabled()).WillRepeatedly(Return(IMS_TRUE));

    // Act
    auto pBaseProfile = m_pGenerator->Generate(MEDIA_SERVICE_DEFAULT, m_pIService.get(),
            m_pConfig.get(), VideoProfileGeneratorTest::SLOT_ID);
    auto pProfile = std::static_pointer_cast<VideoProfile>(pBaseProfile);

    // Assert
    EXPECT_TRUE(pProfile->IsAvpfSupported());
    EXPECT_EQ(pProfile->GetTransportType(), "RTP/AVP");  // Base transport is AVP
    EXPECT_TRUE(pProfile->IsCapaNegoForAvpfSupported());

    // Check tcap
    EXPECT_EQ(pProfile->GetCapaNego().GetMapTcap().GetSize(), 1);
    EXPECT_EQ(pProfile->GetCapaNego().GetMapTcap().GetValue(1), "RTP/AVPF");

    // Check acap
    auto& acapMap = pProfile->GetCapaNego().GetMapAcap();
    EXPECT_EQ(acapMap.GetSize(), 2);
    EXPECT_EQ(acapMap.GetValue(1), "rtcp-fb:* nack");
    EXPECT_EQ(acapMap.GetValue(2), "rtcp-fb:* nack pli");

    // Check pcfg
    EXPECT_EQ(pProfile->GetCapaNego().GetListPcfg().GetSize(), 1);
    EXPECT_EQ(pProfile->GetCapaNego().GetListPcfg().GetAt(0), "t=1 a=1,2");
    EXPECT_TRUE(pProfile->GetCapaNego().IsAttCapaInPcfg());
}

/**
 * @brief Verifies that an AVC codec payload is correctly generated and added to the profile.
 */
TEST_F(VideoProfileGeneratorTest, CreateAvcPayload)
{
    // Arrange
    const IMS_SINT32 kPayloadNum = 97;
    const IMS_SINT32 kFrameRate = 30;
    const IMS_SINT32 kBitRate = 512000;
    const AString kProfileLevelId("42e01f");  // Baseline, Level 3.1
    const AString kStrSpropParameterSets("Z0LAFtoHgUaagQEBA8UKqA==,aM4NiA==");
    const AString kImageAttr("send [x=640,y=480] recv [x=640,y=480]");
    const AString kFrameSize("640x480");

    const auto pAvcConfig =
            std::make_unique<NiceMock<MockCodecAvcConfig>>(ImsCodec::VIDEO_AVC, kPayloadNum);
    ON_CALL(*pAvcConfig, GetCodec()).WillByDefault(Return(ImsCodec::VIDEO_AVC));
    ON_CALL(*pAvcConfig, GetPayloadType()).WillByDefault(Return(kPayloadNum));
    ON_CALL(*pAvcConfig, GetFramerate()).WillByDefault(Return(kFrameRate));
    ON_CALL(*pAvcConfig, GetResolutionWidth()).WillByDefault(Return(640));
    ON_CALL(*pAvcConfig, GetResolutionHeight()).WillByDefault(Return(480));
    ON_CALL(*pAvcConfig, GetBitrate()).WillByDefault(Return(kBitRate));
    ON_CALL(*pAvcConfig, GetProfileLevelId()).WillByDefault(testing::ReturnRef(kProfileLevelId));
    ON_CALL(*pAvcConfig, GetPacketizationMode()).WillByDefault(Return(1));
    ON_CALL(*pAvcConfig, GetIncludeSpropParameterSets()).WillByDefault(Return(IMS_TRUE));
    ON_CALL(*pAvcConfig, GetSpropParameterSets()).WillByDefault(ReturnRef(kStrSpropParameterSets));
    ON_CALL(*pAvcConfig, GetImageAttr()).WillByDefault(ReturnRef(kImageAttr));
    ON_CALL(*pAvcConfig, GetFrameSize()).WillByDefault(ReturnRef(kFrameSize));

    m_lstCodecConfig.Append(pAvcConfig.get());
    ON_CALL(*m_pConfig, GetCodecConfigs()).WillByDefault(testing::ReturnRef(m_lstCodecConfig));
    EXPECT_CALL(*m_pConfig, GetVideoSamplingRate()).WillRepeatedly(Return(90000));

    // Act
    auto pBaseProfile = m_pGenerator->Generate(MEDIA_SERVICE_DEFAULT, m_pIService.get(),
            m_pConfig.get(), VideoProfileGeneratorTest::SLOT_ID);
    auto pProfile = std::static_pointer_cast<VideoProfile>(pBaseProfile);

    // Assert
    ASSERT_EQ(pProfile->GetPayloadListSize(), 1);
    VideoProfile::Payload* pPayload = pProfile->GetPayloadAt(0);
    ASSERT_NE(pPayload, nullptr);

    // Check RtpMap
    EXPECT_EQ(pPayload->GetRtpMap().GetPayloadNumber(), kPayloadNum);
    EXPECT_TRUE(pPayload->GetRtpMap().GetPayloadType().EqualsIgnoreCase("H264"));
    EXPECT_EQ(pPayload->GetRtpMap().GetSamplingRate(), 90000);
    EXPECT_EQ(pPayload->GetImageAttr(), kImageAttr);
    EXPECT_TRUE(pPayload->IsImageAttrIncluded());
    EXPECT_FALSE(pPayload->IsFrameSizeIncluded());  // false if there is an image attributes

    // Check Fmtp
    auto pFmtp = std::static_pointer_cast<VideoProfile::AvcFmtp>(pPayload->GetFmtp());
    ASSERT_NE(pFmtp, nullptr);
    EXPECT_EQ(pFmtp->GetFramerate(), kFrameRate);
    EXPECT_EQ(pFmtp->GetResolution(), VIDEO_RESOLUTION_VGA_LS);
    EXPECT_EQ(pFmtp->GetBitrate(), kBitRate);
    EXPECT_EQ(pFmtp->GetProfileLevelId(), "42e01f");
    EXPECT_EQ(pFmtp->GetPacketizationMode(), 1);
    EXPECT_EQ(pFmtp->GetProfile(), AVC_PROFILE_CB);
    EXPECT_EQ(pFmtp->GetLevel(), 31);
    EXPECT_EQ(pFmtp->GetSpropParam(), kStrSpropParameterSets);
    EXPECT_TRUE(pFmtp->IsSpropParamVisible());

    // Check max framerate on profile
    EXPECT_EQ(pProfile->GetFrameRate(), kFrameRate);

    m_lstCodecConfig.Clear();
}

/**
 * @brief Verifies that an HEVC codec payload is correctly generated and added to the profile.
 */
TEST_F(VideoProfileGeneratorTest, CreateHevcPayload)
{
    // Arrange
    const IMS_SINT32 kPayloadNum = 98;
    const IMS_SINT32 kFrameRate = 30;
    const IMS_SINT32 kBitRate = 512000;
    const AString kStrSpropParameterSets(
            "AAAAAUABDAH//"
            "wFgAAADALAAAAMAAAMAWqxZ,AAAAAUIBAQFgAAADALAAAAMAAAMAWqAPCAKBZa7kyS7gC7QoSg==,"
            "AAAAAUQBwPPAAhA=");
    const AString kImageAttr("send [x=640,y=480] recv [x=640,y=480]");
    const AString kFrameSize("640x480");

    const auto pHevcConfig =
            std::make_unique<NiceMock<MockCodecHevcConfig>>(ImsCodec::VIDEO_HEVC, kPayloadNum);
    ON_CALL(*pHevcConfig, GetCodec()).WillByDefault(Return(ImsCodec::VIDEO_HEVC));
    ON_CALL(*pHevcConfig, GetPayloadType()).WillByDefault(Return(kPayloadNum));
    ON_CALL(*pHevcConfig, GetFramerate()).WillByDefault(Return(kFrameRate));
    ON_CALL(*pHevcConfig, GetResolutionWidth()).WillByDefault(Return(1280));
    ON_CALL(*pHevcConfig, GetResolutionHeight()).WillByDefault(Return(720));
    ON_CALL(*pHevcConfig, GetBitrate()).WillByDefault(Return(kBitRate));
    ON_CALL(*pHevcConfig, GetHevcProfile()).WillByDefault(Return(HEVC_PROFILE_MAIN));
    ON_CALL(*pHevcConfig, GetHevcLevel()).WillByDefault(Return(120));  // Level 4.0
    ON_CALL(*pHevcConfig, GetPacketizationMode()).WillByDefault(Return(1));
    ON_CALL(*pHevcConfig, GetSpropParameterSets()).WillByDefault(ReturnRef(kStrSpropParameterSets));
    ON_CALL(*pHevcConfig, GetImageAttr()).WillByDefault(ReturnRef(kImageAttr));
    ON_CALL(*pHevcConfig, GetFrameSize()).WillByDefault(ReturnRef(kFrameSize));

    m_lstCodecConfig.Append(pHevcConfig.get());
    ON_CALL(*m_pConfig, GetCodecConfigs()).WillByDefault(testing::ReturnRef(m_lstCodecConfig));
    EXPECT_CALL(*m_pConfig, GetVideoSamplingRate()).WillRepeatedly(Return(90000));

    // Act
    auto pBaseProfile = m_pGenerator->Generate(MEDIA_SERVICE_DEFAULT, m_pIService.get(),
            m_pConfig.get(), VideoProfileGeneratorTest::SLOT_ID);
    auto pProfile = std::static_pointer_cast<VideoProfile>(pBaseProfile);

    // Assert
    ASSERT_EQ(pProfile->GetPayloadListSize(), 1);
    VideoProfile::Payload* pPayload = pProfile->GetPayloadAt(0);
    ASSERT_NE(pPayload, nullptr);

    // Check RtpMap
    EXPECT_EQ(pPayload->GetRtpMap().GetPayloadNumber(), kPayloadNum);
    EXPECT_TRUE(pPayload->GetRtpMap().GetPayloadType().EqualsIgnoreCase("H265"));
    EXPECT_EQ(pPayload->GetRtpMap().GetSamplingRate(), 90000);
    EXPECT_EQ(pPayload->GetImageAttr(), kImageAttr);
    EXPECT_TRUE(pPayload->IsImageAttrIncluded());
    EXPECT_FALSE(pPayload->IsFrameSizeIncluded());  // false if there is an image attributes

    // Check Fmtp
    auto pFmtp = std::static_pointer_cast<VideoProfile::HevcFmtp>(pPayload->GetFmtp());
    ASSERT_NE(pFmtp, nullptr);
    EXPECT_EQ(pFmtp->GetFramerate(), kFrameRate);
    EXPECT_EQ(pFmtp->GetResolution(), VIDEO_RESOLUTION_HD_LS);
    EXPECT_EQ(pFmtp->GetBitrate(), kBitRate);
    EXPECT_EQ(pFmtp->GetPacketizationMode(), 1);
    EXPECT_EQ(pFmtp->GetProfile(), HEVC_PROFILE_MAIN);
    EXPECT_EQ(pFmtp->GetLevel(), 120);
    EXPECT_EQ(pFmtp->GetSpropParam(), kStrSpropParameterSets);
    EXPECT_TRUE(pFmtp->IsSpropParamVisible());

    // Check max framerate on profile
    EXPECT_EQ(pProfile->GetFrameRate(), kFrameRate);

    m_lstCodecConfig.Clear();
}

class TestVideoProfileGenerator : public VideoProfileGenerator
{
public:
    using VideoProfileGenerator::CreateAvcPayload;
    using VideoProfileGenerator::CreateCodecPayloads;
    using VideoProfileGenerator::CreateHevcPayload;
    using VideoProfileGenerator::SetAttributeCapability;
    using VideoProfileGenerator::SetAvpfFir;
    using VideoProfileGenerator::SetAvpfNack;
    using VideoProfileGenerator::SetAvpfPli;
    using VideoProfileGenerator::SetAvpfTmmbr;
    using VideoProfileGenerator::SetAvpfTrr;
    using VideoProfileGenerator::SetCapaNegoForAvpf;
    using VideoProfileGenerator::SetMaxProfileFrameRate;
    using VideoProfileGenerator::SetProfile;
    using VideoProfileGenerator::SetTransportCapability;
    using VideoProfileGenerator::SetVideoCodecFmtp;
    using VideoProfileGenerator::SetVideoCodecPayload;
};

/**
 * @brief Verifies that SetProfile fails when invalid/null arguments are passed.
 */
TEST_F(VideoProfileGeneratorTest, SetProfileInvalidArguments)
{
    TestVideoProfileGenerator testGenerator;

    EXPECT_FALSE(testGenerator.SetProfile(
            IMS_NULL, m_pConfig.get(), MEDIA_SERVICE_DEFAULT, m_pIService.get(), SLOT_ID));
    EXPECT_FALSE(testGenerator.SetProfile(
            m_pProfile.get(), IMS_NULL, MEDIA_SERVICE_DEFAULT, m_pIService.get(), SLOT_ID));
    EXPECT_FALSE(testGenerator.SetProfile(
            m_pProfile.get(), m_pConfig.get(), MEDIA_SERVICE_DEFAULT, IMS_NULL, SLOT_ID));
}

/**
 * @brief Verifies that SetTransportCapability handles null profile gracefully.
 */
TEST_F(VideoProfileGeneratorTest, SetTransportCapabilityNull)
{
    TestVideoProfileGenerator testGenerator;
    EXPECT_EQ(testGenerator.SetTransportCapability(IMS_NULL), 0);
}

/**
 * @brief Verifies that CreateCodecPayloads handles invalid arguments gracefully.
 */
TEST_F(VideoProfileGeneratorTest, CreateCodecPayloadsInvalidArguments)
{
    TestVideoProfileGenerator testGenerator;
    auto pAvcConfig = std::make_unique<NiceMock<MockCodecAvcConfig>>(ImsCodec::VIDEO_AVC, 97);

    testGenerator.CreateCodecPayloads(
            IMS_NULL, ImsCodec::VIDEO_AVC, pAvcConfig.get(), m_pConfig.get());
    testGenerator.CreateCodecPayloads(
            m_pProfile.get(), ImsCodec::VIDEO_AVC, IMS_NULL, m_pConfig.get());
    testGenerator.CreateCodecPayloads(
            m_pProfile.get(), ImsCodec::VIDEO_AVC, pAvcConfig.get(), IMS_NULL);

    EXPECT_EQ(m_pProfile->GetPayloadListSize(), 0);
}

/**
 * @brief Verifies that CreateCodecPayloads ignores out-of-range codecs.
 */
TEST_F(VideoProfileGeneratorTest, CreateCodecPayloadsOutOfRangeCodec)
{
    TestVideoProfileGenerator testGenerator;
    auto pAvcConfig = std::make_unique<NiceMock<MockCodecAvcConfig>>(ImsCodec::VIDEO_AVC, 97);

    testGenerator.CreateCodecPayloads(
            m_pProfile.get(), ImsCodec::VIDEO_NONE, pAvcConfig.get(), m_pConfig.get());
    EXPECT_EQ(m_pProfile->GetPayloadListSize(), 0);

    testGenerator.CreateCodecPayloads(
            m_pProfile.get(), ImsCodec::VIDEO_MAX, pAvcConfig.get(), m_pConfig.get());
    EXPECT_EQ(m_pProfile->GetPayloadListSize(), 0);

    testGenerator.CreateCodecPayloads(m_pProfile.get(), -1, pAvcConfig.get(), m_pConfig.get());
    EXPECT_EQ(m_pProfile->GetPayloadListSize(), 0);
}

/**
 * @brief Verifies that CreateAvcPayload handles invalid arguments and empty profile level id.
 */
TEST_F(VideoProfileGeneratorTest, CreateAvcPayloadInvalidAndEmptyProfileLevelId)
{
    TestVideoProfileGenerator testGenerator;
    auto pAvcConfig = std::make_unique<NiceMock<MockCodecAvcConfig>>(ImsCodec::VIDEO_AVC, 97);

    EXPECT_EQ(testGenerator.CreateAvcPayload(IMS_NULL, m_pConfig.get()), IMS_NULL);
    EXPECT_EQ(testGenerator.CreateAvcPayload(pAvcConfig.get(), IMS_NULL), IMS_NULL);

    // Empty profile level id returns IMS_NULL
    AString strEmpty = AString::ConstEmpty();
    ON_CALL(*pAvcConfig, GetProfileLevelId()).WillByDefault(testing::ReturnRef(strEmpty));
    EXPECT_EQ(testGenerator.CreateAvcPayload(pAvcConfig.get(), m_pConfig.get()), IMS_NULL);
}

/**
 * @brief Verifies AVC payload generation when sprop parameter sets are not included.
 */
TEST_F(VideoProfileGeneratorTest, CreateAvcPayloadWithoutSprop)
{
    TestVideoProfileGenerator testGenerator;
    const AString kProfileLevelId("42e01f");
    AString strEmpty = AString::ConstEmpty();
    auto pAvcConfig = std::make_unique<NiceMock<MockCodecAvcConfig>>(ImsCodec::VIDEO_AVC, 97);
    ON_CALL(*pAvcConfig, GetCodec()).WillByDefault(Return(ImsCodec::VIDEO_AVC));
    ON_CALL(*pAvcConfig, GetPayloadType()).WillByDefault(Return(97));
    ON_CALL(*pAvcConfig, GetProfileLevelId()).WillByDefault(testing::ReturnRef(kProfileLevelId));
    ON_CALL(*pAvcConfig, GetIncludeSpropParameterSets()).WillByDefault(Return(IMS_FALSE));
    ON_CALL(*pAvcConfig, GetImageAttr()).WillByDefault(testing::ReturnRef(strEmpty));
    ON_CALL(*pAvcConfig, GetFrameSize()).WillByDefault(testing::ReturnRef(strEmpty));

    VideoProfile::Payload* pPayload =
            testGenerator.CreateAvcPayload(pAvcConfig.get(), m_pConfig.get());
    ASSERT_NE(pPayload, IMS_NULL);

    auto pFmtp = std::static_pointer_cast<VideoProfile::AvcFmtp>(pPayload->GetFmtp());
    ASSERT_NE(pFmtp, nullptr);
    EXPECT_FALSE(pFmtp->IsSpropParamVisible());

    delete pPayload;
}

/**
 * @brief Verifies HEVC payload generation with default/empty parameters.
 */
TEST_F(VideoProfileGeneratorTest, CreateHevcPayloadInvalidAndDefaultValues)
{
    TestVideoProfileGenerator testGenerator;
    auto pHevcConfig = std::make_unique<NiceMock<MockCodecHevcConfig>>(ImsCodec::VIDEO_HEVC, 98);

    EXPECT_EQ(testGenerator.CreateHevcPayload(IMS_NULL, m_pConfig.get()), IMS_NULL);
    EXPECT_EQ(testGenerator.CreateHevcPayload(pHevcConfig.get(), IMS_NULL), IMS_NULL);

    AString strEmpty = AString::ConstEmpty();
    ON_CALL(*pHevcConfig, GetCodec()).WillByDefault(Return(ImsCodec::VIDEO_HEVC));
    ON_CALL(*pHevcConfig, GetPayloadType()).WillByDefault(Return(98));
    ON_CALL(*pHevcConfig, GetHevcProfile()).WillByDefault(Return(-1));
    ON_CALL(*pHevcConfig, GetHevcLevel()).WillByDefault(Return(-1));
    ON_CALL(*pHevcConfig, GetSpropParameterSets()).WillByDefault(testing::ReturnRef(strEmpty));
    ON_CALL(*pHevcConfig, GetImageAttr()).WillByDefault(testing::ReturnRef(strEmpty));
    ON_CALL(*pHevcConfig, GetFrameSize()).WillByDefault(testing::ReturnRef(strEmpty));

    VideoProfile::Payload* pPayload =
            testGenerator.CreateHevcPayload(pHevcConfig.get(), m_pConfig.get());
    ASSERT_NE(pPayload, IMS_NULL);

    auto pFmtp = std::static_pointer_cast<VideoProfile::HevcFmtp>(pPayload->GetFmtp());
    ASSERT_NE(pFmtp, nullptr);
    EXPECT_FALSE(pFmtp->IsProfileVisible());
    EXPECT_FALSE(pFmtp->IsLevelVisible());
    EXPECT_FALSE(pFmtp->IsSpropParamVisible());

    delete pPayload;
}

/**
 * @brief Verifies SetVideoCodecFmtp with null arguments and default packetization mode.
 */
TEST_F(VideoProfileGeneratorTest, SetVideoCodecFmtpNullAndDefaultMode)
{
    TestVideoProfileGenerator testGenerator;
    auto pAvcConfig = std::make_unique<NiceMock<MockCodecAvcConfig>>(ImsCodec::VIDEO_AVC, 97);
    auto pFmtp = std::make_shared<VideoProfile::AvcFmtp>();

    testGenerator.SetVideoCodecFmtp(IMS_NULL, m_pConfig.get(), pFmtp);
    testGenerator.SetVideoCodecFmtp(pAvcConfig.get(), IMS_NULL, pFmtp);
    testGenerator.SetVideoCodecFmtp(pAvcConfig.get(), m_pConfig.get(), nullptr);

    ON_CALL(*pAvcConfig, GetPacketizationMode()).WillByDefault(Return(-1));
    testGenerator.SetVideoCodecFmtp(pAvcConfig.get(), m_pConfig.get(), pFmtp);
    EXPECT_FALSE(pFmtp->IsPacketizationModeVisible());
}

/**
 * @brief Verifies SetVideoCodecPayload with null arguments and frame size attribute.
 */
TEST_F(VideoProfileGeneratorTest, SetVideoCodecPayloadNullAndFrameSize)
{
    TestVideoProfileGenerator testGenerator;
    auto pAvcConfig = std::make_unique<NiceMock<MockCodecAvcConfig>>(ImsCodec::VIDEO_AVC, 97);
    auto pPayload = std::make_unique<VideoProfile::Payload>();

    testGenerator.SetVideoCodecPayload(IMS_NULL, m_pConfig.get(), pPayload.get());
    testGenerator.SetVideoCodecPayload(pAvcConfig.get(), IMS_NULL, pPayload.get());
    testGenerator.SetVideoCodecPayload(pAvcConfig.get(), m_pConfig.get(), IMS_NULL);

    AString strEmpty = AString::ConstEmpty();
    AString strFrameSize = "640x480";
    ON_CALL(*pAvcConfig, GetImageAttr()).WillByDefault(testing::ReturnRef(strEmpty));
    ON_CALL(*pAvcConfig, GetFrameSize()).WillByDefault(testing::ReturnRef(strFrameSize));

    testGenerator.SetVideoCodecPayload(pAvcConfig.get(), m_pConfig.get(), pPayload.get());
    EXPECT_FALSE(pPayload->IsImageAttrIncluded());
    EXPECT_TRUE(pPayload->IsFrameSizeIncluded());
}

/**
 * @brief Verifies all AVPF feedback mechanism combinations in SetVideoCodecPayload.
 */
TEST_F(VideoProfileGeneratorTest, SetVideoCodecPayloadAllAvpfFeedback)
{
    TestVideoProfileGenerator testGenerator;
    auto pAvcConfig = std::make_unique<NiceMock<MockCodecAvcConfig>>(ImsCodec::VIDEO_AVC, 97);
    auto pPayload = std::make_unique<VideoProfile::Payload>();

    AString strEmpty = AString::ConstEmpty();
    ON_CALL(*pAvcConfig, GetImageAttr()).WillByDefault(testing::ReturnRef(strEmpty));
    ON_CALL(*pAvcConfig, GetFrameSize()).WillByDefault(testing::ReturnRef(strEmpty));

    EXPECT_CALL(*m_pConfig, IsVideoAvpfEnabled()).WillRepeatedly(Return(IMS_TRUE));
    EXPECT_CALL(*m_pConfig, IsVideoAvpfTrrEnabled()).WillRepeatedly(Return(IMS_TRUE));
    EXPECT_CALL(*m_pConfig, IsVideoAvpfNackEnabled()).WillRepeatedly(Return(IMS_TRUE));
    EXPECT_CALL(*m_pConfig, IsVideoAvpfTmmbrEnabled()).WillRepeatedly(Return(IMS_TRUE));
    EXPECT_CALL(*m_pConfig, IsVideoAvpfPliEnabled()).WillRepeatedly(Return(IMS_TRUE));
    EXPECT_CALL(*m_pConfig, IsVideoAvpfFirEnabled()).WillRepeatedly(Return(IMS_TRUE));
    EXPECT_CALL(*m_pConfig, GetRtcpIntervalOnHold()).WillRepeatedly(Return(50));

    testGenerator.SetVideoCodecPayload(pAvcConfig.get(), m_pConfig.get(), pPayload.get());

    EXPECT_TRUE(pPayload->GetRtcpFbAttr().IsTrrSupported());
    EXPECT_EQ(pPayload->GetRtcpFbAttr().GetTrrInt(), 50000);
    EXPECT_TRUE(pPayload->GetRtcpFbAttr().IsNackSupported());
    EXPECT_TRUE(pPayload->GetRtcpFbAttr().IsTmmbrSupported());
    EXPECT_EQ(pPayload->GetRtcpFbAttr().GetTmmbrSmaxPr(), 40);
    EXPECT_TRUE(pPayload->GetRtcpFbAttr().IsPliSupported());
    EXPECT_TRUE(pPayload->GetRtcpFbAttr().IsFirSupported());
}

/**
 * @brief Verifies SetAttributeCapability with null profile and individual feedback helper
 * functions.
 */
TEST_F(VideoProfileGeneratorTest, SetAttributeCapabilityNullAndIndividualMethods)
{
    TestVideoProfileGenerator testGenerator;

    EXPECT_EQ(testGenerator.SetAttributeCapability(IMS_NULL, m_pConfig.get()), 0);

    // Test individual helper methods with null arguments
    EXPECT_EQ(testGenerator.SetAvpfTrr(IMS_NULL, m_pConfig.get(), 0), 0);
    EXPECT_EQ(testGenerator.SetAvpfTrr(m_pProfile.get(), IMS_NULL, 0), 0);
    EXPECT_EQ(testGenerator.SetAvpfNack(IMS_NULL, m_pConfig.get(), 0), 0);
    EXPECT_EQ(testGenerator.SetAvpfNack(m_pProfile.get(), IMS_NULL, 0), 0);
    EXPECT_EQ(testGenerator.SetAvpfPli(IMS_NULL, m_pConfig.get(), 0), 0);
    EXPECT_EQ(testGenerator.SetAvpfPli(m_pProfile.get(), IMS_NULL, 0), 0);
    EXPECT_EQ(testGenerator.SetAvpfFir(IMS_NULL, m_pConfig.get(), 0), 0);
    EXPECT_EQ(testGenerator.SetAvpfFir(m_pProfile.get(), IMS_NULL, 0), 0);
    EXPECT_EQ(testGenerator.SetAvpfTmmbr(IMS_NULL, m_pConfig.get(), 0), 0);
    EXPECT_EQ(testGenerator.SetAvpfTmmbr(m_pProfile.get(), IMS_NULL, 0), 0);

    // Test enabled individual helpers
    EXPECT_CALL(*m_pConfig, IsVideoAvpfTrrEnabled()).WillRepeatedly(Return(IMS_TRUE));
    EXPECT_CALL(*m_pConfig, GetRtcpIntervalOnHold()).WillRepeatedly(Return(2));
    EXPECT_EQ(testGenerator.SetAvpfTrr(m_pProfile.get(), m_pConfig.get(), 0), 1);
    EXPECT_EQ(m_pProfile->GetCapaNego().GetMapAcap().GetValue(1), "rtcp-fb:* trr-int 2000");

    EXPECT_CALL(*m_pConfig, IsVideoAvpfFirEnabled()).WillRepeatedly(Return(IMS_TRUE));
    EXPECT_EQ(testGenerator.SetAvpfFir(m_pProfile.get(), m_pConfig.get(), 1), 2);
    EXPECT_EQ(m_pProfile->GetCapaNego().GetMapAcap().GetValue(2), "rtcp-fb:* ccm fir");

    EXPECT_CALL(*m_pConfig, IsVideoAvpfTmmbrEnabled()).WillRepeatedly(Return(IMS_TRUE));
    EXPECT_EQ(testGenerator.SetAvpfTmmbr(m_pProfile.get(), m_pConfig.get(), 2), 3);
    EXPECT_EQ(m_pProfile->GetCapaNego().GetMapAcap().GetValue(3), "rtcp-fb:* ccm tmmbr");
}

/**
 * @brief Verifies SetCapaNegoForAvpf with null profile and NONE option.
 */
TEST_F(VideoProfileGeneratorTest, SetCapaNegoForAvpfNullAndNone)
{
    TestVideoProfileGenerator testGenerator;

    testGenerator.SetCapaNegoForAvpf(IMS_NULL, MediaConfiguration::CAPNEG_OFFER_WITHOUT_ACAP, 1, 1);

    testGenerator.SetCapaNegoForAvpf(m_pProfile.get(), MediaConfiguration::CAPNEG_OFFER_NONE, 1, 1);
    EXPECT_FALSE(m_pProfile->IsCapaNegoForAvpfSupported());
}

/**
 * @brief Verifies SetMaxProfileFrameRate with null profile, empty payloads, and multiple payloads.
 */
TEST_F(VideoProfileGeneratorTest, SetMaxProfileFrameRateNullAndMultiplePayloads)
{
    TestVideoProfileGenerator testGenerator;

    testGenerator.SetMaxProfileFrameRate(IMS_NULL);

    auto pEmptyProfile = std::make_shared<VideoProfile>();
    testGenerator.SetMaxProfileFrameRate(pEmptyProfile.get());
    EXPECT_EQ(pEmptyProfile->GetFrameRate(), -1);

    // Payload with null fmtp
    auto pProfile = std::make_shared<VideoProfile>();
    auto* pPayloadNullFmtp = new VideoProfile::Payload();
    pProfile->AddPayload(pPayloadNullFmtp);

    // Payload with framerate 15
    auto* pPayload15 = new VideoProfile::Payload();
    auto pFmtp15 = std::make_shared<VideoProfile::AvcFmtp>();
    pFmtp15->SetFramerate(15);
    pPayload15->SetFmtp(pFmtp15);
    pProfile->AddPayload(pPayload15);

    // Payload with framerate 30
    auto* pPayload30 = new VideoProfile::Payload();
    auto pFmtp30 = std::make_shared<VideoProfile::AvcFmtp>();
    pFmtp30->SetFramerate(30);
    pPayload30->SetFmtp(pFmtp30);
    pProfile->AddPayload(pPayload30);

    // Payload with framerate 20 (lower than 30)
    auto* pPayload20 = new VideoProfile::Payload();
    auto pFmtp20 = std::make_shared<VideoProfile::AvcFmtp>();
    pFmtp20->SetFramerate(20);
    pPayload20->SetFmtp(pFmtp20);
    pProfile->AddPayload(pPayload20);

    testGenerator.SetMaxProfileFrameRate(pProfile.get());
    EXPECT_EQ(pProfile->GetFrameRate(), 30);
}

/**
 * @brief Verifies that SetProfile fails when SetCommonProfile fails due to port allocation failure.
 */
TEST_F(VideoProfileGeneratorTest, SetProfileCommonProfileFailure)
{
    TestVideoProfileGenerator testGenerator;

    EXPECT_CALL(*m_pConfig, GetPortRtp()).WillRepeatedly(Return(70000));
    EXPECT_CALL(*m_pConfig, GetPortRtpEnd()).WillRepeatedly(Return(70000));

    EXPECT_FALSE(testGenerator.SetProfile(
            m_pProfile.get(), m_pConfig.get(), MEDIA_SERVICE_DEFAULT, m_pIService.get(), SLOT_ID));
}

/**
 * @brief Verifies transport type is RTP/AVPF when AVPF is enabled and capability negotiation is
 * disabled.
 */
TEST_F(VideoProfileGeneratorTest, SetProfileAvpfWithoutCapaNegoTransportRtpAvpf)
{
    EXPECT_CALL(*m_pConfig, IsVideoAvpfEnabled()).WillRepeatedly(Return(IMS_TRUE));
    EXPECT_CALL(*m_pConfig, IsAvpfCapabilityNegotiationEnabled()).WillRepeatedly(Return(IMS_FALSE));

    auto pBaseProfile = m_pGenerator->Generate(MEDIA_SERVICE_DEFAULT, m_pIService.get(),
            m_pConfig.get(), VideoProfileGeneratorTest::SLOT_ID);
    auto pProfile = std::static_pointer_cast<VideoProfile>(pBaseProfile);

    ASSERT_NE(pProfile, nullptr);
    EXPECT_EQ(pProfile->GetTransportType(), "RTP/AVPF");
}

/**
 * @brief Verifies CreateCodecPayloads handles in-range unsupported video codecs.
 */
TEST_F(VideoProfileGeneratorTest, CreateCodecPayloadsUnsupportedCodec)
{
    TestVideoProfileGenerator testGenerator;
    auto pAvcConfig = std::make_unique<NiceMock<MockCodecAvcConfig>>(ImsCodec::VIDEO_AVC, 97);

    // Codec between VIDEO_NONE and VIDEO_MAX but not AVC/HEVC (e.g. 5)
    testGenerator.CreateCodecPayloads(m_pProfile.get(), 5, pAvcConfig.get(), m_pConfig.get());
    EXPECT_EQ(m_pProfile->GetPayloadListSize(), 0);
}

/**
 * @brief Verifies CreateAvcPayload when IncludeSpropParameterSets is true.
 */
TEST_F(VideoProfileGeneratorTest, CreateAvcPayloadIncludeSprop)
{
    TestVideoProfileGenerator testGenerator;
    const AString kProfileLevelId("42e01f");
    const AString kSprop("Z00AKp2oHgCJ+WbgICAoAAADAAgAAAMBlCA=,aO48gA==");
    AString strEmpty = AString::ConstEmpty();
    auto pAvcConfig = std::make_unique<NiceMock<MockCodecAvcConfig>>(ImsCodec::VIDEO_AVC, 97);
    ON_CALL(*pAvcConfig, GetCodec()).WillByDefault(Return(ImsCodec::VIDEO_AVC));
    ON_CALL(*pAvcConfig, GetPayloadType()).WillByDefault(Return(97));
    ON_CALL(*pAvcConfig, GetProfileLevelId()).WillByDefault(testing::ReturnRef(kProfileLevelId));
    ON_CALL(*pAvcConfig, GetIncludeSpropParameterSets()).WillByDefault(Return(IMS_TRUE));
    ON_CALL(*pAvcConfig, GetSpropParameterSets()).WillByDefault(testing::ReturnRef(kSprop));
    ON_CALL(*pAvcConfig, GetImageAttr()).WillByDefault(testing::ReturnRef(strEmpty));
    ON_CALL(*pAvcConfig, GetFrameSize()).WillByDefault(testing::ReturnRef(strEmpty));

    VideoProfile::Payload* pPayload =
            testGenerator.CreateAvcPayload(pAvcConfig.get(), m_pConfig.get());
    ASSERT_NE(pPayload, IMS_NULL);

    auto pFmtp = std::static_pointer_cast<VideoProfile::AvcFmtp>(pPayload->GetFmtp());
    ASSERT_NE(pFmtp, nullptr);
    EXPECT_TRUE(pFmtp->IsSpropParamVisible());
    EXPECT_EQ(pFmtp->GetSpropParam(), kSprop);

    delete pPayload;
}

/**
 * @brief Verifies CreateHevcPayload with valid profile, level, and sprop parameter sets.
 */
TEST_F(VideoProfileGeneratorTest, CreateHevcPayloadValidParams)
{
    TestVideoProfileGenerator testGenerator;
    const AString kSprop("test_hevc_sprop");
    AString strEmpty = AString::ConstEmpty();
    auto pHevcConfig = std::make_unique<NiceMock<MockCodecHevcConfig>>(ImsCodec::VIDEO_HEVC, 98);
    ON_CALL(*pHevcConfig, GetCodec()).WillByDefault(Return(ImsCodec::VIDEO_HEVC));
    ON_CALL(*pHevcConfig, GetPayloadType()).WillByDefault(Return(98));
    ON_CALL(*pHevcConfig, GetHevcProfile()).WillByDefault(Return(1));
    ON_CALL(*pHevcConfig, GetHevcLevel()).WillByDefault(Return(120));
    ON_CALL(*pHevcConfig, GetSpropParameterSets()).WillByDefault(testing::ReturnRef(kSprop));
    ON_CALL(*pHevcConfig, GetImageAttr()).WillByDefault(testing::ReturnRef(strEmpty));
    ON_CALL(*pHevcConfig, GetFrameSize()).WillByDefault(testing::ReturnRef(strEmpty));

    VideoProfile::Payload* pPayload =
            testGenerator.CreateHevcPayload(pHevcConfig.get(), m_pConfig.get());
    ASSERT_NE(pPayload, IMS_NULL);

    auto pFmtp = std::static_pointer_cast<VideoProfile::HevcFmtp>(pPayload->GetFmtp());
    ASSERT_NE(pFmtp, nullptr);
    EXPECT_TRUE(pFmtp->IsProfileVisible());
    EXPECT_TRUE(pFmtp->IsLevelVisible());
    EXPECT_TRUE(pFmtp->IsSpropParamVisible());

    delete pPayload;
}

/**
 * @brief Verifies SetVideoCodecFmtp with valid packetization mode.
 */
TEST_F(VideoProfileGeneratorTest, SetVideoCodecFmtpValidPacketization)
{
    TestVideoProfileGenerator testGenerator;
    auto pAvcConfig = std::make_unique<NiceMock<MockCodecAvcConfig>>(ImsCodec::VIDEO_AVC, 97);
    auto pFmtp = std::make_shared<VideoProfile::AvcFmtp>();

    ON_CALL(*pAvcConfig, GetPacketizationMode()).WillByDefault(Return(1));
    testGenerator.SetVideoCodecFmtp(pAvcConfig.get(), m_pConfig.get(), pFmtp);
    EXPECT_TRUE(pFmtp->IsPacketizationModeVisible());
    EXPECT_EQ(pFmtp->GetPacketizationMode(), 1);
}

/**
 * @brief Verifies SetVideoCodecPayload when neither ImageAttr nor FrameSize is set.
 */
TEST_F(VideoProfileGeneratorTest, SetVideoCodecPayloadNeitherImageAttrNorFrameSize)
{
    TestVideoProfileGenerator testGenerator;
    auto pAvcConfig = std::make_unique<NiceMock<MockCodecAvcConfig>>(ImsCodec::VIDEO_AVC, 97);
    auto pPayload = std::make_unique<VideoProfile::Payload>();

    AString strEmpty = AString::ConstEmpty();
    ON_CALL(*pAvcConfig, GetImageAttr()).WillByDefault(testing::ReturnRef(strEmpty));
    ON_CALL(*pAvcConfig, GetFrameSize()).WillByDefault(testing::ReturnRef(strEmpty));

    testGenerator.SetVideoCodecPayload(pAvcConfig.get(), m_pConfig.get(), pPayload.get());
    EXPECT_FALSE(pPayload->IsImageAttrIncluded());
    EXPECT_FALSE(pPayload->IsFrameSizeIncluded());
}

/**
 * @brief Verifies SetVideoCodecPayload when AVPF is disabled.
 */
TEST_F(VideoProfileGeneratorTest, SetVideoCodecPayloadAvpfDisabled)
{
    TestVideoProfileGenerator testGenerator;
    auto pAvcConfig = std::make_unique<NiceMock<MockCodecAvcConfig>>(ImsCodec::VIDEO_AVC, 97);
    auto pPayload = std::make_unique<VideoProfile::Payload>();

    AString strEmpty = AString::ConstEmpty();
    ON_CALL(*pAvcConfig, GetImageAttr()).WillByDefault(testing::ReturnRef(strEmpty));
    ON_CALL(*pAvcConfig, GetFrameSize()).WillByDefault(testing::ReturnRef(strEmpty));
    EXPECT_CALL(*m_pConfig, IsVideoAvpfEnabled()).WillRepeatedly(Return(IMS_FALSE));

    testGenerator.SetVideoCodecPayload(pAvcConfig.get(), m_pConfig.get(), pPayload.get());
    EXPECT_FALSE(pPayload->GetRtcpFbAttr().IsTrrSupported());
    EXPECT_FALSE(pPayload->GetRtcpFbAttr().IsNackSupported());
}

/**
 * @brief Verifies SetAttributeCapability when all AVPF feedback types are enabled.
 */
TEST_F(VideoProfileGeneratorTest, SetAttributeCapabilityEnabled)
{
    TestVideoProfileGenerator testGenerator;

    EXPECT_CALL(*m_pConfig, IsVideoAvpfTrrEnabled()).WillRepeatedly(Return(IMS_TRUE));
    EXPECT_CALL(*m_pConfig, GetRtcpIntervalOnHold()).WillRepeatedly(Return(2));
    EXPECT_CALL(*m_pConfig, IsVideoAvpfNackEnabled()).WillRepeatedly(Return(IMS_TRUE));
    EXPECT_CALL(*m_pConfig, IsVideoAvpfPliEnabled()).WillRepeatedly(Return(IMS_TRUE));
    EXPECT_CALL(*m_pConfig, IsVideoAvpfFirEnabled()).WillRepeatedly(Return(IMS_TRUE));
    EXPECT_CALL(*m_pConfig, IsVideoAvpfTmmbrEnabled()).WillRepeatedly(Return(IMS_TRUE));

    EXPECT_EQ(testGenerator.SetAttributeCapability(m_pProfile.get(), m_pConfig.get()), 5);
}

/**
 * @brief Verifies SetCapaNegoForAvpf with CAPNEG_OFFER_WITH_ACAP and multiple ACAP attributes.
 */
TEST_F(VideoProfileGeneratorTest, SetCapaNegoForAvpfWithAcapMultiple)
{
    TestVideoProfileGenerator testGenerator;

    testGenerator.SetCapaNegoForAvpf(
            m_pProfile.get(), MediaConfiguration::CAPNEG_OFFER_WITH_ACAP, 1, 3);
    EXPECT_TRUE(m_pProfile->IsCapaNegoForAvpfSupported());
    EXPECT_TRUE(m_pProfile->GetCapaNego().IsAttCapaInPcfg());
    ASSERT_GT(m_pProfile->GetCapaNego().GetListPcfg().GetSize(), 0u);
    EXPECT_EQ(m_pProfile->GetCapaNego().GetListPcfg().GetAt(0), "t=1 a=1,2,3");
}

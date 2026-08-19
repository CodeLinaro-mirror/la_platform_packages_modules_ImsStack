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
#include <memory>

#include "BaseNego.h"
#include "MediaDef.h"
#include "MediaEnvironment.h"
#include "MediaNegoUtil.h"
#include "audio/AudioProfile.h"
#include "config/AudioConfiguration.h"
#include "text/TextProfile.h"

#include "MockICoreService.h"
#include "MockISessionDescriptor.h"
#include "MockMediaProfileFactory.h"
#include "MockMediaProfileGenerator.h"
#include "MediaSdpGenerator.h"
#include "audio/MockAudioSdpGenerator.h"
#include "config/MockAudioConfiguration.h"
#include "config/MockMediaSessionConfig.h"
#include "config/MockMediaSessionConfigFactory.h"
#include "media/MockIMediaDescriptor.h"

using ::testing::_;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::ReturnRef;

class TestBaseNego : public BaseNego
{
public:
    explicit TestBaseNego(const IMS_SINT32 nSlotId = IMS_SLOT_0,
            const MEDIA_CONTENT_TYPE eType = MEDIA_TYPE_AUDIO) :
            BaseNego(nSlotId, eType)
    {
    }

    TestBaseNego(const TestBaseNego& obj) :
            BaseNego(obj)
    {
    }

    TestBaseNego& operator=(const TestBaseNego& obj)
    {
        BaseNego::operator=(obj);
        return *this;
    }

    void SetBaseProfileDirect(std::shared_ptr<MediaBaseProfile> pProfile)
    {
        m_pBaseProfile = pProfile;
    }

    void SetEnvironmentDirect(std::shared_ptr<MediaEnvironment> pEnvironment)
    {
        m_pEnvironment = pEnvironment;
    }

    using BaseNego::CheckArgument;
    using BaseNego::Copy;
    using BaseNego::CreateOaModel;
    using BaseNego::DestroyListOaModel;
    using BaseNego::GetLocalProfile;
    using BaseNego::GetMediaSessionConfig;
    using BaseNego::GetNegotiatedOaModel;
    using BaseNego::GetNegotiatedProfile;
    using BaseNego::GetPeerProfile;

    IMS_BOOL FormOffer(ISessionDescriptor*, IMediaDescriptor*, MEDIA_DIRECTION, IMS_BOOL) override
    {
        return IMS_TRUE;
    }

    IMS_BOOL FormAnswer(ISessionDescriptor*, IMediaDescriptor*, MEDIA_DIRECTION, IMS_BOOL) override
    {
        return IMS_TRUE;
    }

    IMS_BOOL FormReoffer(
            ISessionDescriptor*, IMediaDescriptor*, MEDIA_DIRECTION, IMS_BOOL, IMS_BOOL) override
    {
        return IMS_TRUE;
    }

    MEDIA_DIRECTION NegotiateOffer(ISessionDescriptor*, IMediaDescriptor*) override
    {
        return MEDIA_DIRECTION_SEND_RECEIVE;
    }

    MEDIA_DIRECTION NegotiateAnswer(ISessionDescriptor*, IMediaDescriptor*) override
    {
        return MEDIA_DIRECTION_SEND_RECEIVE;
    }
};

class BaseNegoTest : public ::testing::Test
{
public:
    std::unique_ptr<TestBaseNego> m_pNego;
    MockMediaProfileFactory m_objMediaProfileFactory;
    MockMediaSessionConfigFactory m_objConfigFactory;
    MockMediaSessionConfig m_objConfig;
    MockICoreService m_objICoreService;
    IpAddress m_objLocalIpAddress;
    std::shared_ptr<MediaEnvironment> m_pEnvironment;
    std::shared_ptr<MockMediaProfileGenerator> m_pMockProfileGenerator;
    std::unique_ptr<MockAudioConfiguration> m_pAudioConfig;

    const IMS_SINT32 DEFAULT_SLOT_ID = 0;
    const AString LOCAL_IP = "127.0.0.1";
    const IMS_UINT32 LOCAL_PORT = 10000;

protected:
    virtual void SetUp() override
    {
        MockMediaProfileFactory::SetInstance(&m_objMediaProfileFactory);
        MediaSessionConfigFactory::SetInstance(&m_objConfigFactory);

        m_objLocalIpAddress = IpAddress(LOCAL_IP);
        ON_CALL(m_objICoreService, GetIpAddress()).WillByDefault(ReturnRef(m_objLocalIpAddress));

        m_pEnvironment = std::make_shared<MediaEnvironment>(
                MEDIA_NETWORK_LTE, MEDIA_SERVICE_DEFAULT, &m_objICoreService);

        m_pNego = std::make_unique<TestBaseNego>(DEFAULT_SLOT_ID, MEDIA_TYPE_AUDIO);
        m_pMockProfileGenerator = std::make_shared<MockMediaProfileGenerator>();
        m_pNego->SetProfileGenerator(m_pMockProfileGenerator);

        m_pAudioConfig = std::make_unique<MockAudioConfiguration>();
        ON_CALL(m_objConfigFactory, FindMediaSessionConfig(_, _))
                .WillByDefault(Return(&m_objConfig));
    }

    virtual void TearDown() override
    {
        MockMediaProfileFactory::SetInstance(IMS_NULL);
        MediaSessionConfigFactory::SetInstance(IMS_NULL);
    }
};

/**
 * @brief Verifies default construction and initial state of BaseNego.
 */
TEST_F(BaseNegoTest, TestConstructorAndDestructor)
{
    EXPECT_EQ(m_pNego->GetLocalPort(), 0u);
    EXPECT_EQ(m_pNego->GetLocalAddress(), IpAddress::NONE);
    EXPECT_EQ(m_pNego->GetBaseProfile(), IMS_NULL);
    EXPECT_EQ(m_pNego->GetOaModelList().GetSize(), 0u);
    EXPECT_EQ(m_pNego->GetSlotId(), DEFAULT_SLOT_ID);

    TestBaseNego negoParam(1, MEDIA_TYPE_VIDEO);
    EXPECT_EQ(negoParam.GetSlotId(), 1);
}

/**
 * @brief Verifies destructor cleanup with active profile, non-zero port, and payloads.
 */
TEST_F(BaseNegoTest, TestDestructorWithPayloads)
{
    auto pNego = std::make_unique<TestBaseNego>(DEFAULT_SLOT_ID, MEDIA_TYPE_AUDIO);
    auto pProfile = std::make_shared<AudioProfile>();
    pProfile->SetIpAddress(m_objLocalIpAddress);
    pProfile->SetDataPort(LOCAL_PORT);

    auto* pPayload = new AudioProfile::Payload();
    pPayload->SetRtpMap(99, "AMR-WB", 16000, 1);
    pProfile->AddPayload(pPayload);
    pNego->SetBaseProfileDirect(pProfile);

    // Destructor is executed on reset
    pNego.reset();
}

/**
 * @brief Verifies copy constructor, assignment operator and self-assignment.
 */
TEST_F(BaseNegoTest, TestCopyConstructorAndAssignment)
{
    auto pProfile = std::make_shared<AudioProfile>();
    pProfile->SetDataPort(LOCAL_PORT);
    pProfile->SetIpAddress(m_objLocalIpAddress);
    m_pNego->SetBaseProfileDirect(pProfile);

    ON_CALL(m_objMediaProfileFactory, CreateProfile(_, _)).WillByDefault(Return(pProfile));

    // Copy construction
    TestBaseNego negoCopy(*m_pNego);
    EXPECT_EQ(negoCopy.GetSlotId(), m_pNego->GetSlotId());

    // Self-assignment
    *m_pNego = *m_pNego;
    EXPECT_NE(m_pNego->GetBaseProfile(), IMS_NULL);

    // Assignment when target already has a base profile
    TestBaseNego negoAssigned(1, MEDIA_TYPE_AUDIO);
    auto pTargetProfile = std::make_shared<AudioProfile>();
    pTargetProfile->SetDataPort(LOCAL_PORT + 4);
    negoAssigned.SetBaseProfileDirect(pTargetProfile);

    negoAssigned = *m_pNego;
    EXPECT_EQ(negoAssigned.GetSlotId(), m_pNego->GetSlotId());

    // Assignment from object with null base profile
    TestBaseNego negoNullSource(DEFAULT_SLOT_ID, MEDIA_TYPE_AUDIO);
    negoAssigned = negoNullSource;
    EXPECT_EQ(negoAssigned.GetBaseProfile(), IMS_NULL);
}

/**
 * @brief Verifies CreateProfiles with null arguments, existing profile release, and generator call.
 */
TEST_F(BaseNegoTest, TestCreateProfiles)
{
    // Null arguments should return early
    m_pNego->CreateProfiles(IMS_NULL, m_pAudioConfig.get());
    EXPECT_EQ(m_pNego->GetBaseProfile(), IMS_NULL);

    m_pNego->CreateProfiles(m_pEnvironment, IMS_NULL);
    EXPECT_EQ(m_pNego->GetBaseProfile(), IMS_NULL);

    // Existing profile with non-zero data port
    auto pProfile = std::make_shared<AudioProfile>();
    pProfile->SetDataPort(LOCAL_PORT);
    m_pNego->SetBaseProfileDirect(pProfile);

    auto pNewProfile = std::make_shared<AudioProfile>();
    pNewProfile->SetDataPort(LOCAL_PORT + 2);
    EXPECT_CALL(*m_pMockProfileGenerator, Generate(_, _, _, _)).WillOnce(Return(pNewProfile));

    m_pNego->CreateProfiles(m_pEnvironment, m_pAudioConfig.get());
    EXPECT_EQ(m_pNego->GetBaseProfile(), pNewProfile.get());

    // CreateProfiles when profile generator is null
    m_pNego->SetProfileGenerator(IMS_NULL);
    m_pNego->CreateProfiles(m_pEnvironment, m_pAudioConfig.get());
    EXPECT_EQ(m_pNego->GetBaseProfile(), IMS_NULL);
}

/**
 * @brief Verifies FormSdp dispatching across different NEGO_STATE values.
 */
TEST_F(BaseNegoTest, TestFormSdpStates)
{
    MockISessionDescriptor objSessionDescriptor;
    MockIMediaDescriptor objMediaDescriptor;

    EXPECT_TRUE(m_pNego->FormSdp(STATE_IDLE, &objSessionDescriptor, &objMediaDescriptor,
            MEDIA_DIRECTION_SEND_RECEIVE, IMS_FALSE, IMS_FALSE));
    EXPECT_TRUE(m_pNego->FormSdp(STATE_OFFER_RECEIVED, &objSessionDescriptor, &objMediaDescriptor,
            MEDIA_DIRECTION_SEND_RECEIVE, IMS_FALSE, IMS_FALSE));
    EXPECT_TRUE(m_pNego->FormSdp(STATE_NEGOTIATED, &objSessionDescriptor, &objMediaDescriptor,
            MEDIA_DIRECTION_SEND_RECEIVE, IMS_FALSE, IMS_FALSE));
    EXPECT_FALSE(m_pNego->FormSdp(STATE_OFFER_SENT, &objSessionDescriptor, &objMediaDescriptor,
            MEDIA_DIRECTION_SEND_RECEIVE, IMS_FALSE, IMS_FALSE));
}

/**
 * @brief Verifies NegotiateSdp dispatching across different NEGO_STATE values.
 */
TEST_F(BaseNegoTest, TestNegotiateSdpStates)
{
    MockISessionDescriptor objSessionDescriptor;
    MockIMediaDescriptor objMediaDescriptor;
    MEDIA_DIRECTION eDirection;

    m_pNego->NegotiateSdp(STATE_IDLE, &objSessionDescriptor, &objMediaDescriptor, eDirection);
    EXPECT_EQ(eDirection, MEDIA_DIRECTION_SEND_RECEIVE);

    m_pNego->NegotiateSdp(STATE_NEGOTIATED, &objSessionDescriptor, &objMediaDescriptor, eDirection);
    EXPECT_EQ(eDirection, MEDIA_DIRECTION_SEND_RECEIVE);

    m_pNego->NegotiateSdp(STATE_OFFER_SENT, &objSessionDescriptor, &objMediaDescriptor, eDirection);
    EXPECT_EQ(eDirection, MEDIA_DIRECTION_SEND_RECEIVE);

    m_pNego->NegotiateSdp(
            STATE_OFFER_RECEIVED, &objSessionDescriptor, &objMediaDescriptor, eDirection);
    EXPECT_EQ(eDirection, MEDIA_DIRECTION_INVALID);
}

/**
 * @brief Verifies CleanupIncompleteOaModels correctly prunes trailing incomplete models.
 */
TEST_F(BaseNegoTest, TestCleanupIncompleteOaModels)
{
    // Empty list does nothing
    m_pNego->CleanupIncompleteOaModels();
    EXPECT_EQ(m_pNego->GetOaModelList().GetSize(), 0u);

    // Complete OA model is kept
    auto pCompleteModel = std::make_shared<BaseNego::OaModel>();
    pCompleteModel->pLocalProfile = std::make_shared<AudioProfile>();
    pCompleteModel->pPeerProfile = std::make_shared<AudioProfile>();
    pCompleteModel->pNegotiatedProfile = std::make_shared<AudioProfile>();
    m_pNego->GetOaModelList().Append(pCompleteModel);

    m_pNego->CleanupIncompleteOaModels();
    EXPECT_EQ(m_pNego->GetOaModelList().GetSize(), 1u);

    // Incomplete OA model at end is removed
    auto pIncompleteModel = std::make_shared<BaseNego::OaModel>();
    pIncompleteModel->pLocalProfile = std::make_shared<AudioProfile>();
    m_pNego->GetOaModelList().Append(pIncompleteModel);
    EXPECT_EQ(m_pNego->GetOaModelList().GetSize(), 2u);

    m_pNego->CleanupIncompleteOaModels();
    EXPECT_EQ(m_pNego->GetOaModelList().GetSize(), 1u);
}

/**
 * @brief Verifies negotiation profile getters without and with valid OA model.
 */
TEST_F(BaseNegoTest, TestGettersWithAndWithoutOaModel)
{
    // Without OA model
    EXPECT_EQ(m_pNego->GetNegotiatedRemoteAddress(), IpAddress::NONE);
    EXPECT_EQ(m_pNego->GetRemotePort(), MEDIA_PORT_INVALID);
    EXPECT_EQ(m_pNego->GetNegotiatedLocalProfile(), IMS_NULL);
    EXPECT_EQ(m_pNego->GetNegotiatedNegoProfile(), IMS_NULL);
    EXPECT_EQ(m_pNego->GetNegotiatedPeerProfile(), IMS_NULL);
    EXPECT_EQ(m_pNego->GetNegotiatedDirection(), MEDIA_DIRECTION_INVALID);
    EXPECT_EQ(m_pNego->GetNegotiatedRtpPort(), -1);
    EXPECT_EQ(m_pNego->GetNegotiatedBandwidth(), -1);
    EXPECT_EQ(m_pNego->GetNegotiatedPayload(), IMS_NULL);

    // With complete OA model
    auto pLocalProfile = std::make_shared<AudioProfile>();
    pLocalProfile->SetBandwidthAs(30);
    pLocalProfile->SetDataPort(LOCAL_PORT);

    auto pPeerProfile = std::make_shared<AudioProfile>();
    pPeerProfile->SetIpAddress(m_objLocalIpAddress);
    pPeerProfile->SetDataPort(LOCAL_PORT + 2);

    auto pNegoProfile = std::make_shared<AudioProfile>();
    pNegoProfile->SetDirection(MEDIA_DIRECTION_SEND_RECEIVE);
    pNegoProfile->SetDataPort(LOCAL_PORT);
    pNegoProfile->SetBandwidthAs(40);

    auto* pPayload = new AudioProfile::Payload();
    pPayload->SetRtpMap(99, "AMR-WB", 16000, 1);
    pNegoProfile->AddPayload(pPayload);

    auto pOaModel = std::make_shared<BaseNego::OaModel>();
    pOaModel->pLocalProfile = pLocalProfile;
    pOaModel->pPeerProfile = pPeerProfile;
    pOaModel->pNegotiatedProfile = pNegoProfile;
    m_pNego->GetOaModelList().Append(pOaModel);

    EXPECT_EQ(m_pNego->GetNegotiatedRemoteAddress(), m_objLocalIpAddress);
    EXPECT_EQ(m_pNego->GetRemotePort(), (IMS_SINT32)(LOCAL_PORT + 2));
    EXPECT_EQ(m_pNego->GetNegotiatedLocalProfile(), pLocalProfile.get());
    EXPECT_EQ(m_pNego->GetNegotiatedNegoProfile(), pNegoProfile.get());
    EXPECT_EQ(m_pNego->GetNegotiatedPeerProfile(), pPeerProfile.get());
    EXPECT_EQ(m_pNego->GetNegotiatedDirection(), MEDIA_DIRECTION_SEND_RECEIVE);
    EXPECT_EQ(m_pNego->GetNegotiatedRtpPort(), (IMS_SINT32)LOCAL_PORT);
    EXPECT_EQ(m_pNego->GetNegotiatedBandwidth(), 40);
    EXPECT_EQ(m_pNego->GetNegotiatedPayload(), pPayload);
}

/**
 * @brief Verifies GetNegotiatedPayload handling when payload list is empty or index > 0.
 */
TEST_F(BaseNegoTest, TestGetNegotiatedPayloadEdgeCases)
{
    auto pLocalProfile = std::make_shared<AudioProfile>();
    auto* pLocalPayload = new AudioProfile::Payload();
    pLocalPayload->SetRtpMap(99, "AMR-WB", 16000, 1);
    pLocalProfile->AddPayload(pLocalPayload);

    auto pPeerProfile = std::make_shared<AudioProfile>();
    auto pNegoProfile = std::make_shared<AudioProfile>();
    pNegoProfile->SetDataPort(0);

    auto pOaModel = std::make_shared<BaseNego::OaModel>();
    pOaModel->pLocalProfile = pLocalProfile;
    pOaModel->pPeerProfile = pPeerProfile;
    pOaModel->pNegotiatedProfile = pNegoProfile;
    m_pNego->GetOaModelList().Append(pOaModel);

    EXPECT_NE(m_pNego->GetNegotiatedPayload(), IMS_NULL);

    // Empty payloads with DataPort != 0 returns null
    pNegoProfile->DeletePayloads();
    pNegoProfile->SetDataPort(LOCAL_PORT);
    EXPECT_EQ(m_pNego->GetNegotiatedPayload(), IMS_NULL);

    // Negotiated payload index > 0
    auto* pPayload0 = new AudioProfile::Payload();
    pPayload0->SetRtpMap(97, "AMR", 8000, 1);
    auto* pPayload1 = new AudioProfile::Payload();
    pPayload1->SetRtpMap(99, "AMR-WB", 16000, 1);
    pNegoProfile->AddPayload(pPayload0);
    pNegoProfile->AddPayload(pPayload1);
    pNegoProfile->SetNegotiatedPayloadIndex(1);

    EXPECT_EQ(m_pNego->GetNegotiatedPayload(), pPayload1);

    // Negotiated profile is null
    pOaModel->pNegotiatedProfile = IMS_NULL;
    EXPECT_EQ(m_pNego->GetNegotiatedPayload(), IMS_NULL);
}

/**
 * @brief Verifies GetNegotiatedBandwidth edge cases and fallback to local profile.
 */
TEST_F(BaseNegoTest, TestGetNegotiatedBandwidthFallback)
{
    // OA model list with null local profile
    auto pNullLocalModel = std::make_shared<BaseNego::OaModel>();
    m_pNego->GetOaModelList().Append(pNullLocalModel);
    EXPECT_EQ(m_pNego->GetNegotiatedBandwidth(), -1);
    m_pNego->DestroyListOaModel();

    // Fallback to local profile when negotiated profile is null
    auto pLocalProfile = std::make_shared<AudioProfile>();
    pLocalProfile->SetBandwidthAs(25);

    auto pOaModel = std::make_shared<BaseNego::OaModel>();
    pOaModel->pLocalProfile = pLocalProfile;
    m_pNego->GetOaModelList().Append(pOaModel);

    EXPECT_EQ(m_pNego->GetNegotiatedBandwidth(), 25);
}

/**
 * @brief Verifies GetNegotiatedOaModel scanning multiple models.
 */
TEST_F(BaseNegoTest, TestGetNegotiatedOaModelMultipleModels)
{
    // Model 0: Incomplete
    auto pModel0 = std::make_shared<BaseNego::OaModel>();
    pModel0->pLocalProfile = std::make_shared<AudioProfile>();
    m_pNego->GetOaModelList().Append(pModel0);

    // Model 1: Complete
    auto pModel1 = std::make_shared<BaseNego::OaModel>();
    pModel1->pLocalProfile = std::make_shared<AudioProfile>();
    pModel1->pPeerProfile = std::make_shared<AudioProfile>();
    pModel1->pNegotiatedProfile = std::make_shared<AudioProfile>();
    m_pNego->GetOaModelList().Append(pModel1);

    // Model 2: Incomplete
    auto pModel2 = std::make_shared<BaseNego::OaModel>();
    pModel2->pLocalProfile = std::make_shared<AudioProfile>();
    m_pNego->GetOaModelList().Append(pModel2);

    EXPECT_EQ(m_pNego->GetNegotiatedOaModel(), pModel1);
}

/**
 * @brief Verifies SetLocalPort with null base profile, zero port, non-zero port, and port failure.
 */
TEST_F(BaseNegoTest, TestSetLocalPort)
{
    // Without base profile
    EXPECT_FALSE(m_pNego->SetLocalPort(LOCAL_PORT));

    // With base profile
    auto pProfile = std::make_shared<AudioProfile>();
    pProfile->SetIpAddress(m_objLocalIpAddress);
    m_pNego->SetBaseProfileDirect(pProfile);

    // Set port to 0
    EXPECT_TRUE(m_pNego->SetLocalPort(0));
    EXPECT_EQ(pProfile->GetDataPort(), 0u);
    EXPECT_EQ(pProfile->GetControlPort(), 0u);

    // Set port to non-zero (success)
    EXPECT_TRUE(m_pNego->SetLocalPort(LOCAL_PORT));
    EXPECT_NE(pProfile->GetDataPort(), 0u);
    EXPECT_EQ(pProfile->GetControlPort(), pProfile->GetDataPort() + 1);

    // Set port failure when port is already in use
    const IMS_UINT32 kUsedPort = LOCAL_PORT + 20;
    MediaNegoUtil::AcquireRtpPort(DEFAULT_SLOT_ID, kUsedPort, m_objLocalIpAddress);
    EXPECT_FALSE(m_pNego->SetLocalPort(kUsedPort));
    EXPECT_EQ(pProfile->GetDataPort(), 0u);
    EXPECT_EQ(pProfile->GetControlPort(), 0u);
    MediaNegoUtil::ReleaseRtpPort(DEFAULT_SLOT_ID, kUsedPort);
}

/**
 * @brief Verifies SetSdpGenerator and SetProfileGenerator.
 */
TEST_F(BaseNegoTest, TestSetGenerators)
{
    m_pNego->SetSdpGenerator(IMS_NULL);
    m_pNego->SetProfileGenerator(IMS_NULL);
}

/**
 * @brief Verifies Copy method with null parameter, valid source nego, and port failure.
 */
TEST_F(BaseNegoTest, TestCopyMethod)
{
    m_pNego->Copy(IMS_NULL);

    TestBaseNego sourceNego(DEFAULT_SLOT_ID, MEDIA_TYPE_AUDIO);
    auto pProfile = std::make_shared<AudioProfile>();
    pProfile->SetIpAddress(m_objLocalIpAddress);
    pProfile->SetDataPort(LOCAL_PORT);
    sourceNego.SetBaseProfileDirect(pProfile);

    ON_CALL(m_objMediaProfileFactory, CreateProfile(_, _)).WillByDefault(Return(pProfile));

    // Copy when destination already has a base profile
    auto pExistingProfile = std::make_shared<AudioProfile>();
    pExistingProfile->SetDataPort(LOCAL_PORT + 6);
    m_pNego->SetBaseProfileDirect(pExistingProfile);

    m_pNego->Copy(&sourceNego);
    EXPECT_NE(m_pNego->GetBaseProfile(), IMS_NULL);
    EXPECT_EQ(m_pNego->GetOaModelList().GetSize(), 1u);

    // Copy failure when port allocation fails
    const IMS_UINT32 kCollisionPort = LOCAL_PORT + 30;
    MediaNegoUtil::AcquireRtpPort(DEFAULT_SLOT_ID, kCollisionPort, m_objLocalIpAddress);
    auto pCollisionProfile = std::make_shared<AudioProfile>();
    pCollisionProfile->SetIpAddress(m_objLocalIpAddress);
    pCollisionProfile->SetDataPort(kCollisionPort);
    sourceNego.SetBaseProfileDirect(pCollisionProfile);
    ON_CALL(m_objMediaProfileFactory, CreateProfile(_, _)).WillByDefault(Return(pCollisionProfile));

    m_pNego->Copy(&sourceNego);
    EXPECT_EQ(m_pNego->GetBaseProfile()->GetDataPort(), 0u);
    MediaNegoUtil::ReleaseRtpPort(DEFAULT_SLOT_ID, kCollisionPort);
}

/**
 * @brief Verifies CreateOaModel with null factory profile, valid direction, invalid direction,
 * disable flag, and text type.
 */
TEST_F(BaseNegoTest, TestCreateOaModel)
{
    // Factory returns null
    ON_CALL(m_objMediaProfileFactory, CreateProfile(_, _)).WillByDefault(Return(nullptr));
    EXPECT_EQ(m_pNego->CreateOaModel(MEDIA_DIRECTION_SEND_RECEIVE, IMS_FALSE), IMS_NULL);

    // Valid profile
    auto pProfile = std::make_shared<AudioProfile>();
    pProfile->SetDataPort(LOCAL_PORT);
    pProfile->SetControlPort(LOCAL_PORT + 1);
    m_pNego->SetBaseProfileDirect(pProfile);

    ON_CALL(m_objMediaProfileFactory, CreateProfile(_, _)).WillByDefault(Return(pProfile));

    auto pOaModel = m_pNego->CreateOaModel(MEDIA_DIRECTION_SEND, IMS_FALSE);
    ASSERT_NE(pOaModel, IMS_NULL);
    EXPECT_EQ(pOaModel->pLocalProfile->GetDirection(), MEDIA_DIRECTION_SEND);

    // Invalid direction should not modify direction
    auto pInvalidDirModel = m_pNego->CreateOaModel(MEDIA_DIRECTION_INVALID, IMS_FALSE);
    ASSERT_NE(pInvalidDirModel, IMS_NULL);

    auto pDisabledModel = m_pNego->CreateOaModel(MEDIA_DIRECTION_INACTIVE, IMS_TRUE);
    ASSERT_NE(pDisabledModel, IMS_NULL);
    EXPECT_EQ(pDisabledModel->pLocalProfile->GetDataPort(), 0u);
    EXPECT_EQ(pDisabledModel->pLocalProfile->GetControlPort(), 0u);

    // Text type does not call SetRtcpRsRr
    TestBaseNego textNego(DEFAULT_SLOT_ID, MEDIA_TYPE_TEXT);
    auto pTextProfile = std::make_shared<TextProfile>();
    textNego.SetBaseProfileDirect(pTextProfile);
    ON_CALL(m_objMediaProfileFactory, CreateProfile(_, _)).WillByDefault(Return(pTextProfile));
    auto pTextOaModel = textNego.CreateOaModel(MEDIA_DIRECTION_SEND_RECEIVE, IMS_FALSE);
    ASSERT_NE(pTextOaModel, IMS_NULL);
}

/**
 * @brief Verifies CheckArgument validates null descriptors, null profile, and invalid directions.
 */
TEST_F(BaseNegoTest, TestCheckArgument)
{
    MockISessionDescriptor objSessionDescriptor;
    MockIMediaDescriptor objMediaDescriptor;

    // Null base profile
    EXPECT_FALSE(m_pNego->CheckArgument(
            &objSessionDescriptor, &objMediaDescriptor, MEDIA_DIRECTION_SEND_RECEIVE));

    auto pProfile = std::make_shared<AudioProfile>();
    m_pNego->SetBaseProfileDirect(pProfile);

    // Null descriptors
    EXPECT_FALSE(
            m_pNego->CheckArgument(IMS_NULL, &objMediaDescriptor, MEDIA_DIRECTION_SEND_RECEIVE));
    EXPECT_FALSE(
            m_pNego->CheckArgument(&objSessionDescriptor, IMS_NULL, MEDIA_DIRECTION_SEND_RECEIVE));

    // Invalid direction
    EXPECT_FALSE(m_pNego->CheckArgument(
            &objSessionDescriptor, &objMediaDescriptor, MEDIA_DIRECTION_INVALID));

    // Valid arguments
    EXPECT_TRUE(m_pNego->CheckArgument(
            &objSessionDescriptor, &objMediaDescriptor, MEDIA_DIRECTION_SEND_RECEIVE));
}

/**
 * @brief Verifies GetMediaSessionConfig with null and valid environment.
 */
TEST_F(BaseNegoTest, TestGetMediaSessionConfig)
{
    m_pNego->SetEnvironmentDirect(IMS_NULL);
    EXPECT_EQ(m_pNego->GetMediaSessionConfig(), IMS_NULL);

    m_pNego->SetEnvironmentDirect(m_pEnvironment);
    EXPECT_EQ(m_pNego->GetMediaSessionConfig(), &m_objConfig);
}

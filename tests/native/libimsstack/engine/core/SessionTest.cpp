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

#include "PlatformContext.h"

#include "CarrierConfig.h"
#include "private/ConfigurationManager.h"
#include "private/SipConfig.h"

#include "CoreService.h"
#include "IMessage.h"
#include "ImsCore.h"
#include "MockISipDialog.h"
#include "MockIReasonHeaderSetter.h"
#include "MockISipClientConnection.h"
#include "SdpOaState.h"
#include "Session.h"
#include "SessionRefreshHelper.h"
#include "SipError.h"
#include "SipHeaderName.h"
#include "SipMessage.h"
#include "SipMethod.h"
#include "SipPrivate.h"

#include "TestConfigService.h"
#include "TestCoreBase.h"
#include "TestCoreService.h"
#include "media/Media.h"

using ::testing::_;
using ::testing::An;
using ::testing::Eq;
using ::testing::Invoke;
using ::testing::Return;
using ::testing::ReturnRef;

namespace android
{

class TestSessionRefreshHelper : public SessionRefreshHelper
{
public:
    inline TestSessionRefreshHelper(Service* pService, IRefreshable* piRefreshable) :
            SessionRefreshHelper(pService, piRefreshable)
    {
    }

    inline void RefreshCompleted(ISipClientConnection* piScc, IMS_SINT32 nCode /*= 0*/) override
    {
        SessionRefreshHelper::RefreshCompleted(piScc, nCode);
    }

    inline void SetRefreshConnection(ISipClientConnection* piScc) { SetConnection(piScc); }
};

class TestSession : public Session
{
public:
    inline explicit TestSession(IN Service* pService) :
            Session(pService),
            m_pTestRefreshHelper(IMS_NULL),
            m_pForkedSession(IMS_NULL)
    {
    }
    inline ~TestSession() override
    {
        if (m_pForkedSession != IMS_NULL)
        {
            delete m_pForkedSession;
        }
    }

    inline Session* GetForkedSession() const { return m_pForkedSession; }
    inline SessionRefreshHelper* CreateRefreshHelper() override
    {
        if (m_pTestRefreshHelper == IMS_NULL)
        {
            m_pTestRefreshHelper = new TestSessionRefreshHelper(GetService(), this);
        }

        return m_pTestRefreshHelper;
    }

    inline void RefreshCompleted(ISipClientConnection* piScc, IMS_SINT32 nCode /*= 0*/)
    {
        m_pTestRefreshHelper->RefreshCompleted(piScc, nCode);
    }

    inline void SetRefreshConnection(ISipClientConnection* piScc)
    {
        m_pTestRefreshHelper->SetRefreshConnection(piScc);
    }

    inline void SetTerminationReasonForTest(IN IMS_SINT32 nReason)
    {
        SetTerminationReason(nReason);
    }
    inline void SetStateForTest(IN IMS_SINT32 nState) { SetState(nState); }
    inline void SendRequestToByeInternalForTest() { SendRequestToByeInternal(); }
    inline void CreateDialog(IN const ISipConnection* piSc) { CheckNCreateDialog(piSc); }
    inline void NotifySipForkedResponseForTest(
            IN ISipClientConnection* piScc, IN ISipClientConnection* piForkedScc)
    {
        UpdateRequestOnSent(IMessage::SESSION_START, piScc);
        NotifySipForkedResponse(piScc, piForkedScc);
    }

    inline IMS_BOOL NotifySipRequestForTest(IN ISipServerConnection* piSsc)
    {
        return NotifySipRequest(piSsc);
    }

    inline IMS_BOOL Dialog_NotifyRequestForTest(IN ISipServerConnection* piSsc)
    {
        return Dialog_NotifyRequest(piSsc);
    }

    inline IMS_SINT32 GetOfferAnswerStateForTest() const
    {
        return GetOfferAnswerState();
    }
    inline void UpdateOfferAnswerStateOnMessageReceivedForTest(const ISipMessage* piSipMsg)
    {
        UpdateOfferAnswerStateOnMessageReceived(piSipMsg);
    }
    inline IMS_BOOL UpdateMediaForTest(IN IMS_SINT32 nTrigger)
    {
        return UpdateMedia(nTrigger);
    }

    inline void DispatchMessageForTest(IN const ImsMessage& objMsg)
    {
        switch (objMsg.GetName())
        {
            case AMSG_SESSION_FORKED_RESPONSE_RECEIVED:
                m_pForkedSession = reinterpret_cast<Session*>(objMsg.nLparam);
                break;
            default:
                break;
        }
    }

    inline IMS_BOOL CheckNSetSdpBodyPartForTest(IN_OUT ISipMessage*& piSipMsg)
    {
        return CheckNSetSdpBodyPart(piSipMsg);
    }

    inline void UpdateRequestOnReceivedForTest(
            IN IMS_SINT32 nServiceMethod, IN ISipServerConnection* piSsc)
    {
        UpdateRequestOnReceived(nServiceMethod, piSsc);
    }

public:
    TestSessionRefreshHelper* m_pTestRefreshHelper;
    Session* m_pForkedSession;
};

class SessionTest : public TestCoreBase
{
public:
    inline SessionTest() :
            TestCoreBase(),
            m_nMsgCount(1),
            m_pForkedSipMsg(IMS_NULL),
            m_pSession(IMS_NULL),
            m_pConfigService(IMS_NULL)
    {
    }
    inline ~SessionTest() override
    {
        if (m_pForkedSipMsg != IMS_NULL)
        {
            delete m_pForkedSipMsg;
        }

        if (m_pSession != IMS_NULL)
        {
            delete m_pSession;
        }
    }

protected:
    virtual void SetUp() override
    {
        m_pConfigService = new TestConfigService();
        PlatformContext::GetInstance()->SetService(
                PlatformContext::SERVICE_CONFIG, m_pConfigService);

        ON_CALL(m_pConfigService->GetMockCarrierConfig(), AddListener(_)).WillByDefault(Return());
        ON_CALL(m_pConfigService->GetMockCarrierConfig(), RemoveListener(_))
                .WillByDefault(Return());
        ON_CALL(m_pConfigService->GetMockCarrierConfig(), GetBoolean(_, _))
                .WillByDefault(Return(IMS_TRUE));
        ON_CALL(m_pConfigService->GetMockCarrierConfig(), GetInt(_, _))
                .WillByDefault(Invoke(
                        [](::testing::Unused, IMS_SINT32 nDefaultValue)
                        {
                            return nDefaultValue;
                        }));

        TestCoreBase::SetUp();

        m_pSession = new TestSession(GetCoreService());

        ON_CALL(m_pThreadService->GetMockThread(), PostMessageI(An<ImsMessage&>()))
                .WillByDefault(Invoke(
                        [&](IN ImsMessage& objMsg)
                        {
                            m_pSession->DispatchMessageForTest(objMsg);
                            return IMS_TRUE;
                        }));

        InitMethod(m_pSession);
    }

    virtual void TearDown() override
    {
        if (m_pSession != IMS_NULL)
        {
            delete m_pSession;
            m_pSession = IMS_NULL;
        }

        SipPrivate::SetLastError(SipError::NO_ERROR);
        TestCoreBase::TearDown();

        PlatformContext::GetInstance()->SetService(PlatformContext::SERVICE_CONFIG, IMS_NULL);
        if (m_pConfigService != IMS_NULL)
        {
            delete m_pConfigService;
            m_pConfigService = IMS_NULL;
        }
    }

    void SetUpForkedClientConnection()
    {
        if (m_pForkedSipMsg == IMS_NULL)
        {
            m_pForkedSipMsg = new sipcore::SipMessage(ISipMessage::TYPE_RESPONSE);
            m_pForkedSipMsg->SetMethod(SipMethod(SipMethod::INVITE));
            m_pForkedSipMsg->SetStatusCode(183);
        }
        ON_CALL(m_objForkedScc, Close()).WillByDefault(Return());
        ON_CALL(m_objForkedScc, SetErrorListener(_)).WillByDefault(Return());
        ON_CALL(m_objForkedScc, SetListener(_)).WillByDefault(Return());
        ON_CALL(m_objForkedScc, GetDialog()).WillByDefault(Return(&m_objForkedDialog));
        ON_CALL(m_objForkedScc, GetMessage()).WillByDefault(Return(m_pForkedSipMsg));
        ON_CALL(m_objForkedScc, GetMethod()).WillByDefault(ReturnRef(m_pForkedSipMsg->GetMethod()));
        ON_CALL(m_objForkedScc, Receive)
                .WillByDefault(Invoke(
                        [&]()
                        {
                            if (m_nMsgCount > 0)
                            {
                                m_nMsgCount--;
                                return IMS_SUCCESS;
                            }
                            SipPrivate::SetLastError(SipError::NO_MESSAGE);
                            return IMS_FAILURE;
                        }));

        ON_CALL(m_objForkedDialog, Clone()).WillByDefault(Return(&m_objForkedDialog));
        ON_CALL(m_objForkedDialog, GetState()).WillByDefault(Return(ISipDialog::STATE_EARLY));
        ON_CALL(m_objForkedDialog, Destroy()).WillByDefault(Return());
    }

protected:
    IMS_SINT32 m_nMsgCount;
    sipcore::SipMessage* m_pForkedSipMsg;
    MockISipDialog m_objForkedDialog;
    MockISipClientConnection m_objForkedScc;
    TestSession* m_pSession;
    TestConfigService* m_pConfigService;
};

TEST_F(SessionTest, SetConfiguration)
{
    EXPECT_EQ(Session::CONFIG_IGNORE_SDP_IN_SUBSEQUENT_RESPONSE |
                    Session::CONFIG_IGNORE_SUBSEQUENT_SDP_ANSWER_IN_PREVIEW_MODE,
            m_pSession->GetConfiguration());

    m_pSession->SetConfiguration(
            m_pSession->GetConfiguration() | Session::CONFIG_NOTIFY_100_TRYING_RESPONSE_RECEIVED);

    EXPECT_TRUE(m_pSession->IsConfigurationSet(Session::CONFIG_IGNORE_SDP_IN_SUBSEQUENT_RESPONSE));
    EXPECT_TRUE(
            m_pSession->IsConfigurationSet(Session::CONFIG_NOTIFY_100_TRYING_RESPONSE_RECEIVED));
    EXPECT_TRUE(m_pSession->IsConfigurationSet(
            Session::CONFIG_IGNORE_SUBSEQUENT_SDP_ANSWER_IN_PREVIEW_MODE));
    EXPECT_EQ(Session::CONFIG_IGNORE_SDP_IN_SUBSEQUENT_RESPONSE |
                    Session::CONFIG_NOTIFY_100_TRYING_RESPONSE_RECEIVED |
                    Session::CONFIG_IGNORE_SUBSEQUENT_SDP_ANSWER_IN_PREVIEW_MODE,
            m_pSession->GetConfiguration());

    m_pSession->SetConfiguration(m_pSession->GetConfiguration() &
            (~Session::CONFIG_NOTIFY_100_TRYING_RESPONSE_RECEIVED));

    EXPECT_EQ(Session::CONFIG_IGNORE_SDP_IN_SUBSEQUENT_RESPONSE |
                    Session::CONFIG_IGNORE_SUBSEQUENT_SDP_ANSWER_IN_PREVIEW_MODE,
            m_pSession->GetConfiguration());
}

TEST_F(SessionTest, IsSessionRefreshInProgress)
{
    EXPECT_FALSE(m_pSession->IsSessionRefreshInProgress());

    MockISipClientConnection* pScc = new MockISipClientConnection();
    m_pSession->SetRefreshConnection(pScc);

    EXPECT_TRUE(m_pSession->IsSessionRefreshInProgress());

    m_pSession->RefreshCompleted(pScc, 1);
    m_pSession->SetRefreshConnection(IMS_NULL);

    EXPECT_FALSE(m_pSession->IsSessionRefreshInProgress());

    delete pScc;
}

TEST_F(SessionTest, SendRequestToByeInternal)
{
    SetUpClientConnection(IMS_TRUE);
    ON_CALL(GetScc(), SetExtensionTokenForViaBranch(_)).WillByDefault(Return());
    ON_CALL(GetSipMsg(), GetType()).WillByDefault(Return(ISipMessage::TYPE_REQUEST));

    MockIReasonHeaderSetter objReasonHeaderSetter;
    m_pSession->SetReasonHeaderSetter(&objReasonHeaderSetter);
    m_pSession->SetStateForTest(Session::STATE_ESTABLISHED);
    m_pSession->SetTerminationReasonForTest(Session::TERMINATION_REASON_REFRESH_TIMEOUT);
    EXPECT_CALL(objReasonHeaderSetter,
            ReasonHeaderSetter_SetHeader(_, Session::TERMINATION_REASON_REFRESH_TIMEOUT))
            .WillOnce(Return());

    m_pSession->SendRequestToByeInternalForTest();
}

TEST_F(SessionTest, CreateTransaction)
{
    SetUpClientConnection(IMS_TRUE);

    // Create a SIP dialog
    SetUpDialog(ISipDialog::STATE_CONFIRMED);
    m_pSession->CreateDialog(&GetScc());

    AString strServiceRoute("sip:192.168.0.1");
    AStringArray objServiceRoutes;
    objServiceRoutes.AddElement(strServiceRoute);
    ON_CALL(GetCoreService()->GetMockRegBinding(), GetServiceRoutes())
            .WillByDefault(ReturnRef(objServiceRoutes));
    ON_CALL(GetSipMsg(), GetType()).WillByDefault(Return(ISipMessage::TYPE_REQUEST));

    EXPECT_CALL(GetScc(), SetImplicitRouteHeader(Eq(strServiceRoute))).WillOnce(Return());

    SipMethod objMethod(SipMethod::INFO);
    const ISipClientConnection* piScc = m_pSession->CreateTransaction(objMethod);

    ASSERT_TRUE(piScc != nullptr);
}

TEST_F(SessionTest, NotifySipForkedResponse)
{
    SipMethod objMethod(SipMethod::INVITE);
    SetMethodForSipConnection(objMethod);
    SetUpClientConnection(IMS_TRUE);
    SetUpForkedClientConnection();

    m_pSession->SetConfiguration(m_pSession->GetConfiguration() | Session::CONFIG_SUPPORT_PREVIEW);
    m_pSession->NotifySipForkedResponseForTest(&GetScc(), &m_objForkedScc);

    const Session* pForkedSession = m_pSession->GetForkedSession();
    ASSERT_TRUE(pForkedSession != IMS_NULL);
    ASSERT_EQ(m_pSession->GetConfiguration(), pForkedSession->GetConfiguration());
}

TEST_F(SessionTest, CheckNSetSdpBodyPartWithContentLength)
{
    EXPECT_CALL(m_objSipMsg, CreateSdpBodyPart()).WillOnce(Return(&m_objSipMsgBodyPart));
    EXPECT_CALL(m_objSipMsgBodyPart, SetHeader(ISipMessageBodyPart::CONTENT_TYPE, _, _))
            .WillOnce(Return());
    EXPECT_CALL(m_objSipMsgBodyPart, SetContent(_)).WillOnce(Return());
    EXPECT_CALL(m_objSipMsgBodyPart,
            SetHeader(ISipMessageBodyPart::CONTENT_UNKNOWN, _,
                    AString(SipHeaderName::CONTENT_LENGTH)))
            .WillOnce(Return());

    m_pSession->CreateMedia(ImsCore::MEDIA_STREAM, Media::DIRECTION_SEND_RECEIVE);
    ISipMessage* pSipMsg = &m_objSipMsg;
    m_pSession->CheckNSetSdpBodyPartForTest(pSipMsg);
}

TEST_F(SessionTest, CheckNSetSdpBodyPartWithoutContentLength)
{
    ON_CALL(m_pConfigService->GetMockCarrierConfig(),
            GetBoolean(
                    CarrierConfig::Ims::KEY_ADD_CONTENT_LENGTH_FOR_SDP_IN_MULTIPART_BODY_BOOL, _))
            .WillByDefault(Return(IMS_FALSE));
    const SipConfig* pSipConfig = ConfigurationManager::GetInstance()->GetSipConfig(IMS_SLOT_0);
    if (pSipConfig != IMS_NULL)
    {
        const_cast<SipConfig*>(pSipConfig)->Refresh();
    }

    EXPECT_CALL(m_objSipMsg, CreateSdpBodyPart()).WillOnce(Return(&m_objSipMsgBodyPart));
    EXPECT_CALL(m_objSipMsgBodyPart, SetHeader(ISipMessageBodyPart::CONTENT_TYPE, _, _))
            .WillOnce(Return());
    EXPECT_CALL(m_objSipMsgBodyPart, SetContent(_)).WillOnce(Return());
    EXPECT_CALL(m_objSipMsgBodyPart,
            SetHeader(ISipMessageBodyPart::CONTENT_UNKNOWN, _,
                    AString(SipHeaderName::CONTENT_LENGTH)))
            .Times(0);

    m_pSession->CreateMedia(ImsCore::MEDIA_STREAM, Media::DIRECTION_SEND_RECEIVE);
    ISipMessage* pSipMsg = &m_objSipMsg;
    m_pSession->CheckNSetSdpBodyPartForTest(pSipMsg);
}

TEST_F(SessionTest, UpdateMediaOnOfferReceived_InconsistentStateTest)
{
    m_pSession->SetStateForTest(Session::STATE_INITIATED);

    // Simulate receiving an INVITE request with SDP
    // We need to mock a request to make UpdateOfferAnswerState treat it as an Offer
    SipMethod objInviteMethod(SipMethod::INVITE);
    MockISipMessage objInviteReq;

    ON_CALL(objInviteReq, GetType()).WillByDefault(Return(ISipMessage::TYPE_REQUEST));
    ON_CALL(objInviteReq, GetMethod()).WillByDefault(ReturnRef(objInviteMethod));

    // Simulate having an SDP BodyPart, which will cause the state machine to enter OFFER_RECEIVED
    MockISipMessageBodyPart objSdpBody;
    ON_CALL(objInviteReq, GetSdpBodyPart()).WillByDefault(Return(&objSdpBody));

    m_pSession->UpdateOfferAnswerStateOnMessageReceivedForTest(&objInviteReq);
    ASSERT_EQ(m_pSession->GetOfferAnswerStateForTest(), SdpOaState::STATE_OFFER_RECEIVED);

    // Do not call HandleSdpOfferAnswer (this step is supposed to create the ProposalView)
    // Expected no crash
    EXPECT_FALSE(m_pSession->UpdateMediaForTest(0));
}

TEST_F(SessionTest, NotifySipRequest_HandleRequestToInvite_SdpFails_DoesNotCloseConnection)
{
    SetUpServerConnection();

    SipMethod objInviteMethod(SipMethod::INVITE);
    SetMethodForSipConnection(objInviteMethod);
    ON_CALL(GetSsc(), GetMethod()).WillByDefault(ReturnRef(objInviteMethod));
    ON_CALL(GetSipMsg(), GetMethod()).WillByDefault(ReturnRef(objInviteMethod));
    ON_CALL(GetSipMsg(), GetType()).WillByDefault(Return(ISipMessage::TYPE_REQUEST));

    // Mock body par
    ON_CALL(GetSipMsg(), GetSdpBodyPart()).WillByDefault(Return(&GetSipMsgBodyPart()));

    // Invalid SDP to trigger SdpOfferAnswer failure
    ByteArray objInvalidSdp("invalid sdp");
    ON_CALL(GetSipMsgBodyPart(), GetContent()).WillByDefault(ReturnRef(objInvalidSdp));

    // Send failure to trigger the second failure block in HandleRequestToInvite
    ON_CALL(GetSsc(), Send()).WillByDefault(Return(IMS_FAILURE));

    // Expect that Close() is NOT called on the SIP connection during NotifySipRequest
    EXPECT_CALL(GetSsc(), Close()).Times(0);

    // NotifySipRequest, which should fail (return IMS_FALSE)
    IMS_BOOL bResult = m_pSession->NotifySipRequestForTest(&GetSsc());
    EXPECT_FALSE(bResult);

    // Destroy, which should also NOT close the SIP connection because it was cleared
    m_pSession->Destroy();
}

TEST_F(SessionTest, HandleRequestToUpdate_InEstablishingState_WithSdp_TriggersEarlyAck)
{
    SetUpServerConnection();
    SetUpDialog(ISipDialog::STATE_EARLY);
    ON_CALL(GetSsc(), GetDialog()).WillByDefault(Return(&GetDialog()));

    // 1. Setup session in MT Establishing state with previous initial INVITE request
    m_pSession->SetStateForTest(Session::STATE_ESTABLISHING);

    SipMethod objInviteMethod(SipMethod::INVITE);
    SetMethodForSipConnection(objInviteMethod);
    ON_CALL(GetSsc(), GetMethod()).WillByDefault(ReturnRef(objInviteMethod));
    ON_CALL(GetSipMsg(), GetMethod()).WillByDefault(ReturnRef(objInviteMethod));
    ON_CALL(GetSipMsg(), GetType()).WillByDefault(Return(ISipMessage::TYPE_REQUEST));
    m_pSession->UpdateRequestOnReceivedForTest(IMessage::SESSION_START, &GetSsc());

    // 2. Incoming UPDATE request with SDP
    const AString strSdp("v=0\r\n"
                         "o=SIP-UE 10000 10000 IN IP4 192.168.0.1\r\n"
                         "s=-\r\n"
                         "c=IN IP4 192.168.0.1\r\n"
                         "t=0 0\r\n"
                         "m=audio 50010 RTP/AVP 110\r\n"
                         "a=rtpmap:110 AMR-WB/16000/1\r\n"
                         "a=sendrecv\r\n");
    const ByteArray objSdp(strSdp);
    SipMethod objUpdateMethod(SipMethod::UPDATE);
    SetMethodForSipConnection(objUpdateMethod);
    ON_CALL(GetSsc(), GetMethod()).WillByDefault(ReturnRef(objUpdateMethod));
    ON_CALL(GetSipMsg(), GetMethod()).WillByDefault(ReturnRef(objUpdateMethod));
    ON_CALL(GetSipMsg(), GetType()).WillByDefault(Return(ISipMessage::TYPE_REQUEST));
    ON_CALL(GetSipMsg(), GetSdpBodyPart()).WillByDefault(Return(&GetSipMsgBodyPart()));
    ON_CALL(GetSipMsgBodyPart(), GetContent()).WillByDefault(ReturnRef(objSdp));

    // Handle incoming UPDATE via Dialog_NotifyRequest
    IMS_BOOL bResult = m_pSession->Dialog_NotifyRequestForTest(&GetSsc());
    EXPECT_TRUE(bResult);

    // State transitioned from ESTABLISHING to ESTABLISHED (Early-ACK) and then to RENEGOTIATING
    // (for UPDATE)
    EXPECT_EQ(m_pSession->GetState(), Session::STATE_RENEGOTIATING);
}

TEST_F(SessionTest, HandleRequestToUpdate_InEstablishingState_SdpLess_HandlesAsSessionRefresh)
{
    SetUpServerConnection();
    SetUpDialog(ISipDialog::STATE_EARLY);
    ON_CALL(GetSsc(), GetDialog()).WillByDefault(Return(&GetDialog()));

    // 1. Setup session in Establishing state
    m_pSession->SetStateForTest(Session::STATE_ESTABLISHING);

    // 2. Incoming SDP-less UPDATE request
    SipMethod objUpdateMethod(SipMethod::UPDATE);
    SetMethodForSipConnection(objUpdateMethod);
    ON_CALL(GetSsc(), GetMethod()).WillByDefault(ReturnRef(objUpdateMethod));
    ON_CALL(GetSipMsg(), GetMethod()).WillByDefault(ReturnRef(objUpdateMethod));
    ON_CALL(GetSipMsg(), GetType()).WillByDefault(Return(ISipMessage::TYPE_REQUEST));
    ON_CALL(GetSipMsg(), GetSdpBodyPart()).WillByDefault(Return(IMS_NULL));

    // Handle incoming SDP-less UPDATE via Dialog_NotifyRequest
    IMS_BOOL bResult = m_pSession->Dialog_NotifyRequestForTest(&GetSsc());
    EXPECT_TRUE(bResult);

    // State remains in ESTABLISHING without early state transition
    EXPECT_EQ(m_pSession->GetState(), Session::STATE_ESTABLISHING);
}

TEST_F(SessionTest, HandleRequestToAck_InRenegotiatingState_ClosesSessionStart)
{
    SetUpServerConnection();
    SetUpDialog(ISipDialog::STATE_CONFIRMED);
    ON_CALL(GetSsc(), GetDialog()).WillByDefault(Return(&GetDialog()));

    // 1. Session is in STATE_RENEGOTIATING (due to in-flight UPDATE)
    m_pSession->SetStateForTest(Session::STATE_RENEGOTIATING);

    // 2. Incoming late ACK for initial 200 OK
    SipMethod objAckMethod(SipMethod::ACK);
    SetMethodForSipConnection(objAckMethod);
    ON_CALL(GetSsc(), GetMethod()).WillByDefault(ReturnRef(objAckMethod));
    ON_CALL(GetSipMsg(), GetMethod()).WillByDefault(ReturnRef(objAckMethod));
    ON_CALL(GetSipMsg(), GetType()).WillByDefault(Return(ISipMessage::TYPE_REQUEST));

    // Handle incoming ACK via Dialog_NotifyRequest
    IMS_BOOL bResult = m_pSession->Dialog_NotifyRequestForTest(&GetSsc());
    EXPECT_TRUE(bResult);

    // State remains in RENEGOTIATING so in-flight UPDATE can complete
    EXPECT_EQ(m_pSession->GetState(), Session::STATE_RENEGOTIATING);
}

}  // namespace android

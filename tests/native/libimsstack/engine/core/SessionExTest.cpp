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

#include "CoreService.h"
#include "ISipMessage.h"
#include "ImsCoreContext.h"
#include "ReliableProvResponseHelper.h"
#include "SessionEx.h"
#include "SessionRefreshHelper.h"
#include "SipError.h"
#include "SipMessage.h"
#include "SipMethod.h"
#include "SipStatusCode.h"

#include "MockIImsCoreContext.h"
#include "MockISipClientConnection.h"
#include "MockISipDialog.h"
#include "TestCoreBase.h"
#include "util/MockICancellableMethodManager.h"

using ::testing::_;
using ::testing::Eq;
using ::testing::Return;
using ::testing::ReturnRef;

namespace android
{

class MockSessionRefreshHelper : public SessionRefreshHelper
{
public:
    MockSessionRefreshHelper(IN Service* pService, IN IRefreshable* piRefreshable) :
            SessionRefreshHelper(pService, piRefreshable)
    {
    }
    MOCK_METHOD(IMS_RESULT, SendRefreshRequest, (IN ISipClientConnection * piScc), (override));

    void SetConnectionForTest(ISipClientConnection* piScc) { SetConnection(piScc); }
};

class TestSessionEx : public SessionEx
{
public:
    inline explicit TestSessionEx(IN Service* pService) :
            SessionEx(pService),
            m_pMockRefreshHelper(IMS_NULL)
    {
        m_pMockRefreshHelper = new MockSessionRefreshHelper(pService, this);
    }

    SessionRefreshHelper* CreateRefreshHelper() override
    {
        if (m_pMockRefreshHelper != IMS_NULL)
        {
            return m_pMockRefreshHelper;
        }
        return SessionEx::CreateRefreshHelper();
    }

    // Expose protected members for testing
    using SessionEx::AddCancellableMethod;
    using SessionEx::GetRprHelper;
    using SessionEx::HandlePendingRpr;
    using SessionEx::NotifySipError;
    using SessionEx::NotifySipResponse;
    using SessionEx::RemoveCancellableMethod;
    using SessionEx::SendRequestToChallenge;
    using SessionEx::SetRprHelper;
    using SessionEx::SetState;
    using SessionEx::UpdateRequestOnReceived;

public:
    MockSessionRefreshHelper* m_pMockRefreshHelper;
};

class SessionExTest : public TestCoreBase
{
public:
    inline SessionExTest() :
            TestCoreBase(),
            m_pSession(IMS_NULL),
            m_objInviteMethod(SipMethod(SipMethod::INVITE))
    {
    }
    inline ~SessionExTest() override
    {
        if (m_pSession != IMS_NULL)
        {
            delete m_pSession;
        }
    }

protected:
    void SetUp() override
    {
        TestCoreBase::SetUp();
        m_pSession = new TestSessionEx(GetCoreService());
        InitMethod(m_pSession);
    }

    void TearDown() override
    {
        ImsCoreContext::GetInstance()->SetImsCoreContext(IMS_NULL);

        if (m_pSession != IMS_NULL)
        {
            delete m_pSession;
            m_pSession = IMS_NULL;
        }
        TestCoreBase::TearDown();
    }

    void SetUpMessageForRpr(
            MockISipMessage& objSipMsg, const AString& strRSeq, const AString& strCSeq)
    {
        ON_CALL(objSipMsg, GetMethod()).WillByDefault(ReturnRef(m_objInviteMethod));
        ON_CALL(objSipMsg, GetType()).WillByDefault(Return(ISipMessage::TYPE_RESPONSE));
        ON_CALL(objSipMsg, IsMessageRpr()).WillByDefault(Return(IMS_TRUE));
        ON_CALL(objSipMsg, GetStatusCode()).WillByDefault(Return(SipStatusCode::SC_183));
        ON_CALL(objSipMsg, GetHeader(Eq(ISipHeader::RSEQ), _, _)).WillByDefault(Return(strRSeq));
        ON_CALL(objSipMsg, GetHeader(Eq(ISipHeader::CSEQ), _, _)).WillByDefault(Return(strCSeq));
    }

    void SetUpSccForRpr(
            MockISipClientConnection& objScc, MockISipMessage& objSipMsg, const AString& strRSeq)
    {
        ON_CALL(objScc, GetMethod()).WillByDefault(ReturnRef(m_objInviteMethod));
        ON_CALL(objScc, GetStatusCode()).WillByDefault(Return(SipStatusCode::SC_183));
        ON_CALL(objScc, GetMessage()).WillByDefault(Return(&objSipMsg));
        ON_CALL(objScc, GetDialog()).WillByDefault(Return(&GetDialog()));
        SetUpMessageForRpr(objSipMsg, strRSeq, "1 INVITE");
    }

protected:
    TestSessionEx* m_pSession;
    SipMethod m_objInviteMethod;
};

TEST_F(SessionExTest, NotifySipResponse_InviteFinalFailureClearsPendingRprsInPrackSent)
{
    SetUpClientConnection();
    SetMethodForSipConnection(m_objInviteMethod);

    MockISipClientConnection& objScc = GetScc();
    MockISipMessage& objSipMsg = GetSipMsg();
    SetUpMessageForRpr(objSipMsg, "1", "1 INVITE");

    // Receive first RPR
    m_pSession->NotifySipResponse(&objScc);

    ReliableProvResponseHelper* pRprHelper = m_pSession->GetRprHelper();
    ASSERT_NE(pRprHelper, IMS_NULL);

    // Simulate PRACK_SENT state
    sipcore::SipMessage objPrack(ISipMessage::TYPE_REQUEST);
    objPrack.SetMethod(SipMethod(SipMethod::PRACK));
    pRprHelper->UpdateOnMessageSent(&objPrack);
    ASSERT_EQ(pRprHelper->GetState(), ReliableProvResponseHelper::STATE_PRACK_SENT);

    // Add a pending RPR (RPR 2)
    MockISipClientConnection objSccForRpr;
    MockISipMessage objSipMsgForRpr;
    SetUpSccForRpr(objSccForRpr, objSipMsgForRpr, "2");
    pRprHelper->AddPendingRpr(&objSccForRpr);

    // Simulate 422 response for INVITE
    ON_CALL(objScc, GetStatusCode()).WillByDefault(Return(SipStatusCode::SC_422));
    ON_CALL(objSipMsg, GetType()).WillByDefault(Return(ISipMessage::TYPE_RESPONSE));
    ON_CALL(objSipMsg, IsMessageRpr()).WillByDefault(Return(IMS_FALSE));

    m_pSession->NotifySipResponse(&objScc);

    // Expect that the helper state is reset to IDLE and the pending RPR is cleared
    EXPECT_EQ(pRprHelper->GetState(), ReliableProvResponseHelper::STATE_IDLE);
    EXPECT_EQ(pRprHelper->RemovePendingRpr(), IMS_NULL);

    TearDownClientConnection();
}

TEST_F(SessionExTest, NotifySipResponse_InviteFinalFailureClearsPendingRprsInRprReceived)
{
    SetUpClientConnection();
    SetMethodForSipConnection(m_objInviteMethod);

    // Create helper manually and set to m_pSession
    ReliableProvResponseHelper* pRprHelper = new ReliableProvResponseHelper(IMS_TRUE);
    m_pSession->SetRprHelper(pRprHelper);

    // Simulate STATE_RPR_RECEIVED state
    MockISipMessage objSipMsgForRpr1;
    SetUpMessageForRpr(objSipMsgForRpr1, "1", "1 INVITE");
    pRprHelper->UpdateOnMessageReceived(&objSipMsgForRpr1);
    ASSERT_EQ(pRprHelper->GetState(), ReliableProvResponseHelper::STATE_RPR_RECEIVED);

    // Add a pending RPR (RPR 2)
    MockISipClientConnection objSccForRpr2;
    MockISipMessage objSipMsgForRpr2;
    SetUpSccForRpr(objSccForRpr2, objSipMsgForRpr2, "2");
    pRprHelper->AddPendingRpr(&objSccForRpr2);

    // Simulate 422 response for INVITE
    MockISipClientConnection& objScc = GetScc();
    ON_CALL(objScc, GetStatusCode()).WillByDefault(Return(SipStatusCode::SC_422));
    MockISipMessage& objSipMsg = GetSipMsg();
    ON_CALL(objSipMsg, GetType()).WillByDefault(Return(ISipMessage::TYPE_RESPONSE));
    ON_CALL(objSipMsg, IsMessageRpr()).WillByDefault(Return(IMS_FALSE));

    m_pSession->NotifySipResponse(&objScc);

    // Expect that the pending RPR is cleared
    EXPECT_EQ(pRprHelper->RemovePendingRpr(), IMS_NULL);

    TearDownClientConnection();
}

TEST_F(SessionExTest, NotifySipResponse_AddPendingRprWhenPrackSent)
{
    SetUpClientConnection();
    SetMethodForSipConnection(m_objInviteMethod);

    MockISipClientConnection& objScc = GetScc();
    ON_CALL(objScc, GetStatusCode()).WillByDefault(Return(SipStatusCode::SC_183));

    MockISipMessage& objSipMsg = GetSipMsg();
    SetUpMessageForRpr(objSipMsg, "1", "1 INVITE");

    // RPR received
    m_pSession->NotifySipResponse(&objScc);

    ReliableProvResponseHelper* pRprHelper = m_pSession->GetRprHelper();
    ASSERT_NE(pRprHelper, IMS_NULL);

    // Simulate PRACK_SENT state
    sipcore::SipMessage objPrack(ISipMessage::TYPE_REQUEST);
    objPrack.SetMethod(SipMethod(SipMethod::PRACK));
    pRprHelper->UpdateOnMessageSent(&objPrack);
    ASSERT_EQ(pRprHelper->GetState(), ReliableProvResponseHelper::STATE_PRACK_SENT);

    // Second RPR received
    SetUpSccForRpr(objScc, objSipMsg, "2");

    // RPR should be added as a pending RPR
    m_pSession->NotifySipResponse(&objScc);

    EXPECT_EQ(pRprHelper->RemovePendingRpr(), &objScc);

    TearDownClientConnection();
}

TEST_F(SessionExTest, NotifySipResponse_AbortPrackOnFinalInviteResponse)
{
    SetUpClientConnection();
    SetMethodForSipConnection(m_objInviteMethod);

    MockISipClientConnection& objScc = GetScc();
    MockISipMessage& objSipMsg = GetSipMsg();
    SetUpMessageForRpr(objSipMsg, "1", "1 INVITE");

    m_pSession->NotifySipResponse(&objScc);

    ReliableProvResponseHelper* pRprHelper = m_pSession->GetRprHelper();
    ASSERT_NE(pRprHelper, IMS_NULL);

    // Simulate PRACK_SENT state
    sipcore::SipMessage objPrack(ISipMessage::TYPE_REQUEST);
    objPrack.SetMethod(SipMethod(SipMethod::PRACK));
    pRprHelper->UpdateOnMessageSent(&objPrack);

    // 200 OK for INVITE is received
    ON_CALL(objScc, GetStatusCode()).WillByDefault(Return(SipStatusCode::SC_200));
    ON_CALL(objSipMsg, GetType()).WillByDefault(Return(ISipMessage::TYPE_RESPONSE));
    ON_CALL(objSipMsg, IsMessageRpr()).WillByDefault(Return(IMS_FALSE));

    m_pSession->NotifySipResponse(&objScc);

    // PRACK should be aborted (state becomes IDLE)
    EXPECT_EQ(pRprHelper->GetState(), ReliableProvResponseHelper::STATE_IDLE);

    TearDownClientConnection();
}

TEST_F(SessionExTest, NotifySipError_PrackErrorAndHandlePendingRpr)
{
    SetUpClientConnection();
    SetMethodForSipConnection(SipMethod(SipMethod::PRACK));

    ReliableProvResponseHelper* pRprHelper = new ReliableProvResponseHelper(IMS_TRUE);
    m_pSession->SetRprHelper(pRprHelper);

    sipcore::SipMessage objPrack(ISipMessage::TYPE_REQUEST);
    objPrack.SetMethod(SipMethod(SipMethod::PRACK));
    pRprHelper->UpdateOnMessageSent(&objPrack);

    // Add a pending RPR
    MockISipClientConnection objSccForRpr;
    MockISipMessage objSipMsgForRpr;
    SetUpSccForRpr(objSccForRpr, objSipMsgForRpr, "2");
    pRprHelper->AddPendingRpr(&objSccForRpr);

    m_pSession->NotifySipError(
            &GetScc(), SipError::TRANSACTION_TIMER_EXPIRED, AString("Transaction Timer Expired"));

    // PRACK state should be reset, and then the pending RPR is processed (RPR_RECEIVED)
    EXPECT_EQ(pRprHelper->GetState(), ReliableProvResponseHelper::STATE_RPR_RECEIVED);
    EXPECT_EQ(pRprHelper->RemovePendingRpr(), IMS_NULL);

    TearDownClientConnection();
}

TEST_F(SessionExTest, SendRequestToChallenge_UpdateInEarlyStateIdle_RoutesToSessionRefresh)
{
    SetUpClientConnection();
    MockISipClientConnection& objScc = GetScc();

    SipMethod objUpdateMethod(SipMethod::UPDATE);
    ON_CALL(objScc, GetMethod()).WillByDefault(ReturnRef(objUpdateMethod));

    // Set the SIP client connection for the refresh helper
    m_pSession->m_pMockRefreshHelper->SetConnectionForTest(&objScc);

    // Expect that the refresh helper is called
    EXPECT_CALL(*(m_pSession->m_pMockRefreshHelper), SendRefreshRequest(&objScc))
            .WillOnce(Return(IMS_SUCCESS));

    // Expect Send() on connection NOT to be called directly from SessionEx
    EXPECT_CALL(objScc, Send()).Times(0);

    IMS_BOOL bResult = m_pSession->SendRequestToChallenge(&objScc);
    EXPECT_TRUE(bResult);

    TearDownClientConnection();
}

TEST_F(SessionExTest, RespondToPrack_SuccessWhenEstablishedAndHelperNull)
{
    SetUpServerConnection();

    // Set method for SIP server connection to PRACK
    SipMethod objPrackMethod(SipMethod::PRACK);
    SetMethodForSipConnection(objPrackMethod);
    // Re-setup server connection to apply the method
    SetUpServerConnection();

    // Associate the server connection with IMessage::SESSION_PRACK
    ASSERT_TRUE(m_pSession->UpdateRequestOnReceived(IMessage::SESSION_PRACK, &GetSsc()));

    // Set state to ESTABLISHED
    m_pSession->SetState(Session::STATE_ESTABLISHED);

    // Set RprHelper to null
    m_pSession->SetRprHelper(IMS_NULL);

    // Call RespondToPrack
    IMS_RESULT nResult = m_pSession->RespondToPrack(SipStatusCode::SC_200);

    EXPECT_EQ(nResult, IMS_SUCCESS);

    TearDownServerConnection();
}

TEST_F(SessionExTest, AddCancellableMethod)
{
    MockIImsCoreContext objMockImsCoreContext;
    MockICancellableMethodManager objMockCmm;

    EXPECT_CALL(objMockImsCoreContext, GetCancellableMethodManager(m_pSession->GetSlotId()))
            .Times(1)
            .WillOnce(Return(&objMockCmm));
    EXPECT_CALL(objMockCmm, AddMethod(m_pSession->GetName(), m_pSession)).Times(1);

    ImsCoreContext::GetInstance()->SetImsCoreContext(&objMockImsCoreContext);

    m_pSession->AddCancellableMethod();
}

TEST_F(SessionExTest, RemoveCancellableMethod)
{
    MockIImsCoreContext objMockImsCoreContext;
    MockICancellableMethodManager objMockCmm;

    EXPECT_CALL(objMockImsCoreContext, GetCancellableMethodManager(m_pSession->GetSlotId()))
            .Times(1)
            .WillOnce(Return(&objMockCmm));
    EXPECT_CALL(objMockCmm, RemoveMethod(m_pSession->GetName())).Times(1);

    ImsCoreContext::GetInstance()->SetImsCoreContext(&objMockImsCoreContext);

    m_pSession->RemoveCancellableMethod();
}

TEST_F(SessionExTest, AddAndRemoveCancellableMethod_WithNullManager_DoesNotCrash)
{
    MockIImsCoreContext objMockImsCoreContext;

    EXPECT_CALL(objMockImsCoreContext, GetCancellableMethodManager(_))
            .WillRepeatedly(Return(nullptr));

    ImsCoreContext::GetInstance()->SetImsCoreContext(&objMockImsCoreContext);

    EXPECT_NO_FATAL_FAILURE(m_pSession->AddCancellableMethod());
    EXPECT_NO_FATAL_FAILURE(m_pSession->RemoveCancellableMethod());
}

}  // namespace android

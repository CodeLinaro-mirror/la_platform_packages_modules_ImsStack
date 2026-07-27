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

#include "AString.h"
#include "ImsNew.h"
#include "PlatformContext.h"

#include "private/ConfigurationManager.h"

#include "SipClientConnection.h"
#include "SipClientTransactionState.h"
#include "SipClientTransport.h"
#include "SipMessage.h"
#include "SipMethod.h"
#include "SipSocket.h"
#include "SipSocketAddress.h"
#include "msg/SipMsgUtil.h"

#include "TestTimerService.h"

using ::testing::_;
using ::testing::Invoke;
using ::testing::Return;

namespace android
{

namespace
{
class TestSipClientTransport : public SipClientTransport
{
public:
    explicit TestSipClientTransport(IMS_SINT32 nSlotId) :
            SipClientTransport(nSlotId)
    {
    }

    void TriggerClosedByPeerError()
    {
        NotifyTransportError(
                SipSocket::ERROR_CLOSED, SipSocketAddress::SOCKET_TCP_CLIENT, IMS_FALSE);
    }
};

class TestSipClientTransactionState : public SipClientTransactionState
{
public:
    explicit TestSipClientTransactionState(IMS_SINT32 nSlotId) :
            SipClientTransactionState(nSlotId)
    {
    }

    void SetTestTransport(SipTransport* pTransport)
    {
        if (m_pTransport != IMS_NULL)
        {
            delete m_pTransport;
        }
        m_pTransport = pTransport;
    }

    MOCK_METHOD(IMS_BOOL, FormMessage, (), (override));
    MOCK_METHOD(IMS_BOOL, Send, (IN SipTimerValues * pTimerValues), (override));
    MOCK_METHOD(IMS_RESULT, RetransmitMessage, (), (override));
};
}  // namespace

class SipClientConnectionTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        ConfigurationManager::GetInstance()->Initialize();
        ConfigurationManager::GetInstance()->InitConfigs(IMS_SLOT_0);

        SipMsgUtil::Init();

        // Register TestTimerService
        PlatformContext::GetInstance()->SetService(
                PlatformContext::SERVICE_TIMER, &m_objTimerService);

        m_pCtState = new TestSipClientTransactionState(IMS_SLOT_0);
        m_pCtState->AddReference();

        m_pTransport = new TestSipClientTransport(IMS_SLOT_0);
        m_pCtState->SetTestTransport(m_pTransport);
    }

    void TearDown() override
    {
        if (m_pCtState != IMS_NULL)
        {
            while (m_pCtState->IsShared())
            {
                m_pCtState->RemoveReference();
            }
            m_pCtState->RemoveReference();
        }
        PlatformContext::GetInstance()->SetService(PlatformContext::SERVICE_TIMER, IMS_NULL);
        ConfigurationManager::GetInstance()->DestroyConfigs();
    }

protected:
    TestTimerService m_objTimerService;
    TestSipClientTransactionState* m_pCtState;
    TestSipClientTransport* m_pTransport;
};

// Test that TCP connection monitoring timer is started for an outgoing request
// and retransmission is triggered on TCP close (error 104) before timer expires.
TEST_F(SipClientConnectionTest, InviteTcpCloseBeforeTimerExpires_TriggersRetransmit)
{
    // Setup transport as TCP
    m_pTransport->SetProtocol(SipTransportAddress::PROTOCOL_TCP, SipTransport::TA_FAR);

    // INVITE transaction
    const SipMethod objInviteMethod(SipMethod::INVITE);
    SipClientConnection objScc(m_pCtState);

    objScc.InitRequest(objInviteMethod.ToString(), IMS_NULL);

    // Set T1 timer value (e.g., 500ms)
    SipTimerValues objTimerValues;
    objTimerValues.SetValue(SipTimerValues::TIMER_T1, 500);
    objScc.SetTransactionTimerValues(objTimerValues);

    // Expect the timer to be started when Send() executes
    ITimerListener* piTimerListener = IMS_NULL;
    EXPECT_CALL(m_objTimerService.GetMockTimer(), SetTimer(500, _))
            .WillOnce(Invoke(
                    [&piTimerListener](IMS_SINT64 /*nDuration*/, ITimerListener* piListener)
                    {
                        piTimerListener = piListener;
                        return 1;
                    }));

    EXPECT_CALL(*m_pCtState, FormMessage()).WillOnce(Return(IMS_TRUE));
    EXPECT_CALL(*m_pCtState, Send(_)).WillOnce(Return(IMS_TRUE));
    EXPECT_EQ(IMS_SUCCESS, objScc.Send());
    ASSERT_NE(piTimerListener, IMS_NULL);

    EXPECT_CALL(*m_pCtState, RetransmitMessage()).WillOnce(Return(IMS_SUCCESS));
    EXPECT_CALL(m_objTimerService.GetMockTimer(), KillTimer()).Times(1);

    // Simulate TCP close by peer (error 104)
    m_pTransport->TriggerClosedByPeerError();
}

// Test that TCP connection monitoring timer is started for an outgoing request
// and retransmission is NOT triggered if the timer has expired.
TEST_F(SipClientConnectionTest, InviteTcpCloseAfterTimerExpires_DoesNotTriggerRetransmit)
{
    // Setup transport as TCP
    m_pTransport->SetProtocol(SipTransportAddress::PROTOCOL_TCP, SipTransport::TA_FAR);

    // INVITE transaction
    const SipMethod objInviteMethod(SipMethod::INVITE);
    SipClientConnection objScc(m_pCtState);

    objScc.InitRequest(objInviteMethod.ToString(), IMS_NULL);

    SipTimerValues objTimerValues;
    objTimerValues.SetValue(SipTimerValues::TIMER_T1, 500);
    objScc.SetTransactionTimerValues(objTimerValues);

    ITimerListener* piTimerListener = IMS_NULL;
    EXPECT_CALL(m_objTimerService.GetMockTimer(), SetTimer(500, _))
            .WillOnce(Invoke(
                    [&piTimerListener](IMS_SINT64 /*nDuration*/, ITimerListener* piListener)
                    {
                        piTimerListener = piListener;
                        return 1;
                    }));

    EXPECT_CALL(*m_pCtState, FormMessage()).WillOnce(Return(IMS_TRUE));
    EXPECT_CALL(*m_pCtState, Send(_)).WillOnce(Return(IMS_TRUE));
    EXPECT_EQ(IMS_SUCCESS, objScc.Send());
    ASSERT_NE(piTimerListener, IMS_NULL);

    // Simulate timer expiration
    EXPECT_CALL(m_objTimerService.GetMockTimer(), KillTimer()).Times(1);
    piTimerListener->Timer_TimerExpired(&m_objTimerService.GetMockTimer());

    // Should NOT trigger retransmission
    EXPECT_CALL(*m_pCtState, RetransmitMessage()).Times(0);

    // Simulate TCP close by peer (error 104)
    m_pTransport->TriggerClosedByPeerError();
}

TEST_F(SipClientConnectionTest, AckRequest_DoesNotStartTcpMonitoringTimer)
{
    // Setup transport as TCP
    m_pTransport->SetProtocol(SipTransportAddress::PROTOCOL_TCP, SipTransport::TA_FAR);

    const SipMethod objInviteMethod(SipMethod::INVITE);
    SipClientConnection objScc(m_pCtState);

    objScc.InitRequest(objInviteMethod.ToString(), IMS_NULL);

    // Simulate ACK request
    sipcore::SipMessage* pSipMsg = static_cast<sipcore::SipMessage*>(objScc.GetMessage());
    ASSERT_NE(pSipMsg, IMS_NULL);
    const SipMethod objAckMethod(SipMethod::ACK);
    pSipMsg->SetMethod(objAckMethod);

    SipTimerValues objTimerValues;
    objTimerValues.SetValue(SipTimerValues::TIMER_T1, 500);
    objScc.SetTransactionTimerValues(objTimerValues);

    // Send ACK request - TCP monitoring timer should NOT be started for ACK
    EXPECT_CALL(m_objTimerService.GetMockTimer(), SetTimer(500, _)).Times(0);
    EXPECT_CALL(*m_pCtState, FormMessage()).WillOnce(Return(IMS_TRUE));
    EXPECT_CALL(*m_pCtState, Send(_)).WillOnce(Return(IMS_TRUE));
    EXPECT_EQ(IMS_SUCCESS, objScc.Send());

    // Should NOT trigger retransmission
    EXPECT_CALL(*m_pCtState, RetransmitMessage()).Times(0);

    // Simulate TCP close by peer (error 104)
    m_pTransport->TriggerClosedByPeerError();
}

}  // namespace android

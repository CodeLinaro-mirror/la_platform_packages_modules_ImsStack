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

#include "msg/SipAddrSpec.h"
#include "msg/SipMsgUtil.h"

#include "ISipHeader.h"
#include "SipClientTransactionState.h"
#include "SipClientTransport.h"
#include "SipMethod.h"
#include "SipProfile.h"
#include "SipStack.h"

using ::testing::_;
using ::testing::Return;

MATCHER_P(IsSameAddrSpec, pExpectedAddrSpec, "")
{
    SipAddrSpec* pAddrSpec = static_cast<SipAddrSpec*>(arg);
    SipUri* pSipUri = pAddrSpec->GetSipUri();
    SipUri* pExpectedSipUri = pExpectedAddrSpec->GetSipUri();

    IMS_BOOL bIsSameAddrSpec = pSipUri->GetPort() == pExpectedSipUri->GetPort() &&
            AString::Compare(pSipUri->GetHost(), pExpectedSipUri->GetHost()) == 0;

    pSipUri->SipDelete();
    pExpectedSipUri->SipDelete();
    return bIsSameAddrSpec;
}

namespace android
{

namespace
{
class MockSipClientTransport : public SipClientTransport
{
public:
    explicit MockSipClientTransport(IMS_SINT32 nSlotId) :
            SipClientTransport(nSlotId)
    {
    }

    MOCK_METHOD5(UpdateDestinationInfo,
            IMS_BOOL(::SipMessage* pSipMsg, const SipProfile* pProfile, IMS_BOOL bRoutingLr,
                    SipAddrSpec* pImplicitRoute, const IpAddress* pImplicitDstAddress));
};

class TestSipClientTransactionState : public SipClientTransactionState
{
public:
    explicit TestSipClientTransactionState(IMS_SINT32 nSlotId) :
            SipClientTransactionState(nSlotId)
    {
    }

    void SetMockTransport(IN SipTransport* pTransport)
    {
        if (m_pTransport != IMS_NULL)
        {
            delete m_pTransport;
        }
        m_pTransport = pTransport;
    }
};
}  // namespace

class SipClientTransactionStateTest : public ::testing::Test
{
public:
    inline SipClientTransactionStateTest() :
            m_pCtState(IMS_NULL)
    {
    }

protected:
    void SetUp() override
    {
        SipMsgUtil::Init();

        m_pCtState = new TestSipClientTransactionState(IMS_SLOT_0);
        m_pCtState->AddReference();
    }

    void TearDown() override
    {
        if (m_pCtState != IMS_NULL)
        {
            m_pCtState->RemoveReference();
        }
    }

protected:
    TestSipClientTransactionState* m_pCtState;
};

TEST_F(SipClientTransactionStateTest, UpdateRouteDetails_StrictRouting_RemovesTopmostHeader)
{
    // Given a message with multiple Route headers, where the first is a strict router (no ;lr)
    ::SipMessage* pSipMsg = SipStack::CreateMessage(::SipMessage::REQ_TYPE);
    const AString strReqUri("<sip:user@ims.com>");
    SipAddrSpec* pUri = SipStack::DecodeAddrSpec(strReqUri);
    SipStack::SetRequestUri(pUri, pSipMsg);
    SipStack::FreeAddrSpec(pUri);

    AString strRoute1("sip:p1@ims.com");  // Strict router
    AString strRoute2("<sip:p2@ims.com;lr>");

    SipHeaderBase* pHdr1 =
            SipStack::DecodeHeader(SipHeaderBase::ROUTE, AString::ConstNull(), strRoute1);
    SipStack::AppendHeader(pHdr1, pSipMsg);
    SipStack::FreeHeader(pHdr1);

    SipHeaderBase* pHdr2 =
            SipStack::DecodeHeader(SipHeaderBase::ROUTE, AString::ConstNull(), strRoute2);
    SipStack::AppendHeader(pHdr2, pSipMsg);
    SipStack::FreeHeader(pHdr2);

    m_pCtState->UpdateMessage(pSipMsg);
    SipStack::FreeMessage(pSipMsg);

    // When UpdateRouteDetails is called
    IMS_BOOL bResult = m_pCtState->UpdateRouteDetails(SipMethod(SipMethod::INVITE));

    // Then it should succeed
    EXPECT_TRUE(bResult);
    EXPECT_TRUE(m_pCtState->IsTargetUpdated());

    // The topmost Route header should be removed (because it was strict) and
    // the Request-URI is added at the end of Route header list
    ::SipMessage* pUpdatedSipMsg = m_pCtState->GetMessage();
    EXPECT_EQ(2, SipStack::GetHeaderCount(pUpdatedSipMsg, ISipHeader::ROUTE));

    // Route index: 0
    AString strValue = SipStack::GetHeaderAsString(pUpdatedSipMsg, ISipHeader::ROUTE, IMS_TRUE, 0);
    EXPECT_EQ(strRoute2, strValue);

    // Route index: 1
    strValue = SipStack::GetHeaderAsString(pUpdatedSipMsg, ISipHeader::ROUTE, IMS_TRUE, 1);
    EXPECT_EQ(strReqUri, strValue);

    pUri = SipStack::GetRequestUri(pUpdatedSipMsg);
    ASSERT_NE(pUri, IMS_NULL);

    // Request-URI
    strValue = AString::ConstNull();
    SipStack::EncodeAddrSpec(pUri, IMS_TRUE, strValue);
    EXPECT_EQ(strRoute1, strValue);

    SipStack::FreeAddrSpec(pUri);
}

TEST_F(SipClientTransactionStateTest, UpdateRouteDetails_LooseRouting_PreservesRouteHeader)
{
    // Given a message with multiple Route headers, where the first is a loose router (;lr)
    ::SipMessage* pSipMsg = SipStack::CreateMessage(::SipMessage::REQ_TYPE);
    AString strReqUri("sip:user@ims.com");
    SipAddrSpec* pUri = SipStack::DecodeAddrSpec(strReqUri);
    SipStack::SetRequestUri(pUri, pSipMsg);
    SipStack::FreeAddrSpec(pUri);

    const AString strRoute1("<sip:p1@ims.com;lr>");
    const AString strRoute2("<sip:p2@ims.com;lr>");

    SipHeaderBase* pHdr1 =
            SipStack::DecodeHeader(SipHeaderBase::ROUTE, AString::ConstNull(), strRoute1);
    SipStack::AppendHeader(pHdr1, pSipMsg);
    SipStack::FreeHeader(pHdr1);

    SipHeaderBase* pHdr2 =
            SipStack::DecodeHeader(SipHeaderBase::ROUTE, AString::ConstNull(), strRoute2);
    SipStack::AppendHeader(pHdr2, pSipMsg);
    SipStack::FreeHeader(pHdr2);

    m_pCtState->UpdateMessage(pSipMsg);
    SipStack::FreeMessage(pSipMsg);

    // When UpdateRouteDetails is called
    IMS_BOOL bResult = m_pCtState->UpdateRouteDetails(SipMethod(SipMethod::INVITE));

    // Then it should succeed
    EXPECT_TRUE(bResult);
    EXPECT_FALSE(m_pCtState->IsTargetUpdated());

    // And the topmost Route header should be PRESERVED (because it was loose)
    ::SipMessage* pUpdatedSipMsg = m_pCtState->GetMessage();
    EXPECT_EQ(2, SipStack::GetHeaderCount(pUpdatedSipMsg, ISipHeader::ROUTE));

    // Route index: 0
    AString strValue = SipStack::GetHeaderAsString(pUpdatedSipMsg, ISipHeader::ROUTE, IMS_TRUE, 0);
    EXPECT_EQ(strRoute1, strValue);

    // Route index: 1
    strValue = SipStack::GetHeaderAsString(pUpdatedSipMsg, ISipHeader::ROUTE, IMS_TRUE, 1);
    EXPECT_EQ(strRoute2, strValue);

    pUri = SipStack::GetRequestUri(pUpdatedSipMsg);
    ASSERT_NE(pUri, IMS_NULL);

    // Request-URI
    strValue = AString::ConstNull();
    SipStack::EncodeAddrSpec(pUri, IMS_TRUE, strValue);
    EXPECT_EQ(strReqUri, strValue);

    SipStack::FreeAddrSpec(pUri);
}

TEST_F(SipClientTransactionStateTest, UpdateTransportDetails_DefaultLr)
{
    MockSipClientTransport* pTransport = new MockSipClientTransport(IMS_SLOT_0);
    m_pCtState->SetMockTransport(pTransport);

    EXPECT_CALL(*pTransport, UpdateDestinationInfo(_, _, IMS_TRUE, IMS_NULL, _))
            .WillOnce(Return(IMS_TRUE));

    IMS_BOOL bResult = m_pCtState->UpdateTransportDetails();
    EXPECT_TRUE(bResult);
}

TEST_F(SipClientTransactionStateTest, UpdateTransportDetails_ImplicitRouteByNoRoute)
{
    MockSipClientTransport* pTransport = new MockSipClientTransport(IMS_SLOT_0);
    m_pCtState->SetMockTransport(pTransport);

    ::SipMessage* pSipMsg = SipStack::CreateMessage(::SipMessage::REQ_TYPE);
    m_pCtState->UpdateMessage(pSipMsg);
    SipStack::FreeMessage(pSipMsg);

    // Set routing type to TARGET_NO_ROUTE (when no Route header)
    m_pCtState->UpdateRouteDetails(SipMethod(SipMethod::INVITE));

    const AString strImplicitRoute("sip:192.168.0.1:5060");
    m_pCtState->SetImplicitRouteHeader(strImplicitRoute);
    SipAddrSpec* pAddrSpec = SipStack::DecodeAddrSpec(strImplicitRoute);

    EXPECT_CALL(*pTransport, UpdateDestinationInfo(_, _, IMS_FALSE, IsSameAddrSpec(pAddrSpec), _))
            .WillOnce(Return(IMS_TRUE));

    IMS_BOOL bResult = m_pCtState->UpdateTransportDetails();
    EXPECT_TRUE(bResult);

    SipStack::FreeAddrSpec(pAddrSpec);
}

TEST_F(SipClientTransactionStateTest, UpdateTransportDetails_ImplicitRouteByIpSec)
{
    MockSipClientTransport* pTransport = new MockSipClientTransport(IMS_SLOT_0);
    m_pCtState->SetMockTransport(pTransport);

    ::SipMessage* pSipMsg = SipStack::CreateMessage(::SipMessage::REQ_TYPE);
    m_pCtState->UpdateMessage(pSipMsg);

    // Set routing type to TARGET_LR
    const AString strRoute("<sip:192.168.0.2:5080;lr>");
    SipHeaderBase* pHdr =
            SipStack::DecodeHeader(SipHeaderBase::ROUTE, AString::ConstNull(), strRoute);
    SipStack::AppendHeader(pHdr, pSipMsg);
    SipStack::FreeHeader(pHdr);
    SipStack::FreeMessage(pSipMsg);
    m_pCtState->UpdateRouteDetails(SipMethod(SipMethod::INVITE));

    const AString strImplicitRoute("sip:192.168.0.1:5060");
    m_pCtState->SetImplicitRouteHeader(strImplicitRoute);
    SipAddrSpec* pAddrSpec = SipStack::DecodeAddrSpec(strImplicitRoute);

    // Enable IPSec
    pTransport->SetTransportTuple(
            IpAddress("192.168.0.3"), 5060, 5060, Sip::PORT_UNSPECIFIED, Sip::TRANSPORT_EXT_IPSEC);

    // bRoutingLr should be set to IMS_TRUE, and pImplicitRoute should be set
    EXPECT_CALL(*pTransport, UpdateDestinationInfo(_, _, IMS_TRUE, IsSameAddrSpec(pAddrSpec), _))
            .WillOnce(Return(IMS_TRUE));

    IMS_BOOL bResult = m_pCtState->UpdateTransportDetails();
    EXPECT_TRUE(bResult);

    SipStack::FreeAddrSpec(pAddrSpec);
}

TEST_F(SipClientTransactionStateTest, UpdateTransportDetails_ImplicitRouteByConfig)
{
    MockSipClientTransport* pTransport = new MockSipClientTransport(IMS_SLOT_0);
    m_pCtState->SetMockTransport(pTransport);

    ::SipMessage* pSipMsg = SipStack::CreateMessage(::SipMessage::REQ_TYPE);
    m_pCtState->UpdateMessage(pSipMsg);

    // Set routing type to TARGET_LR
    const AString strRoute("<sip:192.168.0.2:5080;lr>");
    SipHeaderBase* pHdr =
            SipStack::DecodeHeader(SipHeaderBase::ROUTE, AString::ConstNull(), strRoute);
    SipStack::AppendHeader(pHdr, pSipMsg);
    SipStack::FreeHeader(pHdr);
    SipStack::FreeMessage(pSipMsg);
    m_pCtState->UpdateRouteDetails(SipMethod(SipMethod::INVITE));

    const AString strImplicitRoute("sip:192.168.0.1:5060");
    m_pCtState->SetImplicitRouteHeader(strImplicitRoute);
    SipAddrSpec* pAddrSpec = SipStack::DecodeAddrSpec(strImplicitRoute);

    SipProfile* pProfile = new SipProfile();
    pProfile->SetSipFeatureCaps(
            ISipConfig::SIP_FEATURE_CAPS_USE_IMPLICIT_ROUTE_FOR_OUTGOING_REQUEST);
    m_pCtState->SetSipProfile(pProfile);

    // bRoutingLr should be set to IMS_TRUE, and pImplicitRoute should be set
    EXPECT_CALL(*pTransport, UpdateDestinationInfo(_, _, IMS_TRUE, IsSameAddrSpec(pAddrSpec), _))
            .WillOnce(Return(IMS_TRUE));

    IMS_BOOL bResult = m_pCtState->UpdateTransportDetails();
    EXPECT_TRUE(bResult);

    SipStack::FreeAddrSpec(pAddrSpec);
}

TEST_F(SipClientTransactionStateTest, InitRequest_InviteMethod_EnablesSocketReusabilityCheck)
{
    ::SipMessage* pSipMsg = SipStack::CreateMessage(::SipMessage::REQ_TYPE);
    m_pCtState->UpdateMessage(pSipMsg);

    EXPECT_FALSE(m_pCtState->GetSipTransport()->IsSocketReusabilityCheckEnabled());

    EXPECT_TRUE(m_pCtState->InitRequest(SipMethod(SipMethod::INVITE)));

    EXPECT_TRUE(m_pCtState->GetSipTransport()->IsSocketReusabilityCheckEnabled());
}

TEST_F(SipClientTransactionStateTest,
        InitRequest_NonInviteMethod_KeepsSocketReusabilityCheckDisabled)
{
    ::SipMessage* pSipMsg = SipStack::CreateMessage(::SipMessage::REQ_TYPE);
    m_pCtState->UpdateMessage(pSipMsg);

    EXPECT_FALSE(m_pCtState->GetSipTransport()->IsSocketReusabilityCheckEnabled());

    EXPECT_TRUE(m_pCtState->InitRequest(SipMethod(SipMethod::REGISTER)));

    EXPECT_FALSE(m_pCtState->GetSipTransport()->IsSocketReusabilityCheckEnabled());
}

}  // namespace android

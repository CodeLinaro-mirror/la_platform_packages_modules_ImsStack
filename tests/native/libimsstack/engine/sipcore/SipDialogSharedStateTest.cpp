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

#include "ISipHeader.h"
#include "SipDialogEx.h"
#include "SipDialogState.h"
#include "SipMessageInfo.h"
#include "SipMethod.h"
#include "SipStack.h"
#include "StaticSip.h"

namespace android
{

class SipDialogSharedStateTest : public ::testing::Test
{
protected:
    void SetUp() override { StaticSip::Initialize(); }
    void TearDown() override { StaticSip::Uninitialize(); }

    ::SipMessage* CreateReferMessage(const AString& strCallId, IMS_UINT32 nCSeq)
    {
        ::SipMessage* pMsg = SipStack::CreateMessage(SipStack::SIP_MESSAGE_REQUEST);
        SipStack::SetMethod(SipMethod(SipMethod::REFER), pMsg);

        // Set Call-ID
        SipHeaderBase* pCallIdHdr = SipStack::DecodeHeader(ISipHeader::CALL_ID, strCallId);
        SipStack::SetHeader(pCallIdHdr, pMsg);
        SipStack::FreeHeaderEx(pCallIdHdr);

        // Set CSeq
        AString strCSeq;
        strCSeq.Sprintf("%d REFER", nCSeq);
        SipHeaderBase* pCSeqHdr = SipStack::DecodeHeader(ISipHeader::CSEQ, strCSeq);
        SipStack::SetHeader(pCSeqHdr, pMsg);
        SipStack::FreeHeaderEx(pCSeqHdr);

        // Set From
        SipHeaderBase* pFromHdr =
                SipStack::DecodeHeader(ISipHeader::FROM, "<sip:1111@ims.com>;tag=123");
        SipStack::SetHeader(pFromHdr, pMsg);
        SipStack::FreeHeaderEx(pFromHdr);

        // Set To
        SipHeaderBase* pToHdr =
                SipStack::DecodeHeader(ISipHeader::TO, "<sip:2222@ims.com>;tag=456");
        SipStack::SetHeader(pToHdr, pMsg);
        SipStack::FreeHeaderEx(pToHdr);

        // Set Via
        SipHeaderBase* pViaHdr = SipStack::DecodeHeader(
                ISipHeader::VIA, "SIP/2.0/UDP 192.168.0.1:5060;branch=z9hG4bK123");
        SipStack::SetHeader(pViaHdr, pMsg);
        SipStack::FreeHeaderEx(pViaHdr);

        // Set Event (This is for a test purpose even if the actual REFER doesn't have it)
        SipHeaderBase* pEventHdr = SipStack::DecodeHeader(ISipHeader::EVENT, "refer");
        SipStack::SetHeader(pEventHdr, pMsg);
        SipStack::FreeHeaderEx(pEventHdr);

        return pMsg;
    }
};

TEST_F(SipDialogSharedStateTest, RemoveDialog_RemovesCorrectInstance)
{
    AString strCallId("test-call-id");
    RcPtr<SipDialogState> pDState(new SipDialogState(IMS_FALSE));  // Callee

    ::SipMessage* pInitMsg = CreateReferMessage(strCallId, 100);
    ASSERT_TRUE(pDState->InitDialogDetails(pInitMsg));
    SipStack::FreeMessage(pInitMsg);

    const SipMethod objReferMethod(SipMethod::REFER);
    // Create first REFER message (CSeq 100)
    ::SipMessage* pMsg1 = CreateReferMessage(strCallId, 100);
    SipMessageInfo objMsgInfo1(
            IMS_SLOT_0, objReferMethod, pMsg1, SipMessageInfo::DIRECTION_INCOMING);

    // Create second REFER message (CSeq 100) - Duplicate CSeq to simulate the UAF trigger
    ::SipMessage* pMsg2 = CreateReferMessage(strCallId, 100);
    SipMessageInfo objMsgInfo2(
            IMS_SLOT_0, objReferMethod, pMsg2, SipMessageInfo::DIRECTION_INCOMING);

    // Create Dialog Usages (they will be added to pDState's shared state)
    RcPtr<SipDialogEx> pDialogEx1(SipDialogEx::CreateDialog(pDState.Get(), objMsgInfo1));
    RcPtr<SipDialogEx> pDialogEx2(SipDialogEx::CreateDialog(pDState.Get(), objMsgInfo2));

    ASSERT_NE(pDialogEx1.Get(), IMS_NULL);
    ASSERT_NE(pDialogEx2.Get(), IMS_NULL);
    ASSERT_NE(pDialogEx1.Get(), pDialogEx2.Get());  // They must be different instances

    // Both should be in the shared state.
    EXPECT_TRUE(pDialogEx1->Equals(pDialogEx2.Get()));  // They are "equal" by value

    // Destroy the second dialog usage.
    // This should call RemoveDialog(pDialogEx2).
    pDialogEx2 = IMS_NULL;

    // Verify that the first dialog usage is STILL in the shared state.
    // If the bug was present, pDialogEx1 would have been removed instead of pDialogEx2.
    SipDialogEx* pResult = pDState->GetDialogUsage(objMsgInfo1);

    // If the bug is fixed, pResult should be pDialogEx1.
    EXPECT_EQ(pResult, pDialogEx1.Get());

    SipStack::FreeMessage(pMsg1);
    SipStack::FreeMessage(pMsg2);
}

}  // namespace android

/*
 * Copyright (C) 2023 The Android Open Source Project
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

#include "ImsStrLib.h"

#include "SipTimerContext.h"
#include "msg/SipMsgUtil.h"
#include "txn/SipTxn.h"
#include "txn/SipTxnTimerValues.h"

#include "ISipHeader.h"
#include "SipParameter.h"
#include "SipStack.h"

namespace android
{

class SipStackTest : public ::testing::Test
{
protected:
    virtual void SetUp() override { SipMsgUtil::Init(); }

    virtual void TearDown() override {}

    static SipParameter* FindParameter(
            const ImsList<SipParameter*>& objParams, const AString& strName)
    {
        for (IMS_UINT32 i = 0; i < objParams.GetSize(); ++i)
        {
            SipParameter* pParam = objParams.GetAt(i);
            if (pParam != nullptr && pParam->GetName() == strName)
            {
                return pParam;
            }
        }
        return nullptr;
    }

    static void FreeParameters(ImsList<SipParameter*>& objParams)
    {
        for (IMS_UINT32 i = 0; i < objParams.GetSize(); ++i)
        {
            delete objParams.GetAt(i);
        }
        objParams.Clear();
    }
};

TEST_F(SipStackTest, DisplayBadHeaders)
{
    const SIP_CHAR acMsg[] = {"INVITE sip:user@example.com SIP/2.0\r\n"
                              "Max-Forwards: 254\r\n"
                              "To: sip:j.user@example.com\r\n"
                              "From: sip:caller@example.net;tag=32394234\r\n"
                              "Call-ID: ncl.0ha0isndaksdj2193423r542w35\r\n"
                              "CSeq: 0 INVITE\r\n"
                              "Via: SIP/2.0/UDP 192.0.2.53;branch=z9hG4bKkdjuw\r\n"
                              "Contact: sip:caller@example53.example.net\r\n"
                              "Date: Fri, 01 Jan 2010 16:00:00 EST\r\n"
                              "Content-Length: 0\r\n"
                              "\r\n"};

    ::SipMessage* pSipMsg = new ::SipMessage();
    SIP_BOOL bResult = pSipMsg->Decode(acMsg, IMS_StrLen(acMsg));

    EXPECT_EQ(SIP_TRUE, bResult);
    EXPECT_EQ(1, pSipMsg->GetBadHeaderCount());  // Date is a bad header.

    SipStack::DisplayBadHeaders(pSipMsg);

    // Checks whether the bad header list is kept or not.
    EXPECT_EQ(1, pSipMsg->GetBadHeaderCount());

    pSipMsg->SipDelete();
}

TEST_F(SipStackTest, SetTimerValues)
{
    SipTimerValues objTv;
    IMS_UINT32 nT1 = 3000;
    IMS_UINT32 nT2 = 16000;
    IMS_UINT32 nTB = 32000;
    IMS_UINT32 nTD = 64000;
    IMS_UINT32 nTF = 8000;
    IMS_UINT32 nTH = 192000;
    IMS_UINT32 nTI = 64000;
    IMS_UINT32 nTJ = 64000;
    IMS_UINT32 nTK = 32000;

    objTv.SetValue(SipTimerValues::TIMER_T1, nT1);
    objTv.SetValue(SipTimerValues::TIMER_T2, nT2);
    objTv.SetValue(SipTimerValues::TIMER_B, nTB);
    objTv.SetValue(SipTimerValues::TIMER_D, nTD);
    objTv.SetValue(SipTimerValues::TIMER_F, nTF);
    objTv.SetValue(SipTimerValues::TIMER_H, nTH);
    objTv.SetValue(SipTimerValues::TIMER_I, nTI);
    objTv.SetValue(SipTimerValues::TIMER_J, nTJ);
    objTv.SetValue(SipTimerValues::TIMER_K, nTK);

    SipTxnContext objTxnContext;
    const SipTxnTimerValues* pTxnTimerValues = objTxnContext.m_pSipTimerContext->m_pTxnSipTxnTimers;
    SipTxnContext* pTxnContext = &objTxnContext;
    SipStack::SetTimerValues(&objTv, pTxnContext);

    EXPECT_EQ(nT1, pTxnTimerValues->GetTimerValue(SipTxn::TIMER_T1));
    EXPECT_EQ(nT1, pTxnTimerValues->GetTimerValue(SipTxn::TIMER_A));
    EXPECT_EQ(nT1, pTxnTimerValues->GetTimerValue(SipTxn::TIMER_E));
    EXPECT_EQ(nT1, pTxnTimerValues->GetTimerValue(SipTxn::TIMER_G));
    EXPECT_EQ(nT1 * 64, pTxnTimerValues->GetTimerValue(SipTxn::TIMER_M));

    EXPECT_EQ(nT2, pTxnTimerValues->GetTimerValue(SipTxn::TIMER_T2));
    EXPECT_EQ(nT2 + 1000, pTxnTimerValues->GetTimerValue(SipTxn::TIMER_T4));

    EXPECT_EQ(nTB, pTxnTimerValues->GetTimerValue(SipTxn::TIMER_B));
    EXPECT_EQ(nTD, pTxnTimerValues->GetTimerValue(SipTxn::TIMER_D));
    EXPECT_EQ(nTF, pTxnTimerValues->GetTimerValue(SipTxn::TIMER_F));
    EXPECT_EQ(nTH, pTxnTimerValues->GetTimerValue(SipTxn::TIMER_H));
    EXPECT_EQ(nTI, pTxnTimerValues->GetTimerValue(SipTxn::TIMER_I));
    EXPECT_EQ(nTJ, pTxnTimerValues->GetTimerValue(SipTxn::TIMER_J));
    EXPECT_EQ(nTK, pTxnTimerValues->GetTimerValue(SipTxn::TIMER_K));
}

TEST_F(SipStackTest, AppendHeader_WithNullHeader_SetsInvalidParamError)
{
    // This test verifies that calling a public API with invalid parameters
    // correctly triggers the internal SIPStackError function, and the error
    // can be retrieved via GetLastError.
    ::SipMessage* pMessage = SipStack::CreateMessage(::SipMessage::REQ_TYPE);
    ASSERT_NE(pMessage, nullptr);

    // When AppendHeader is called with a null header
    IMS_BOOL bResult = SipStack::AppendHeader(nullptr, pMessage);

    // Then the operation should fail
    EXPECT_FALSE(bResult);
    // And the last error should be EERR_INVALIDPARAM
    EXPECT_EQ(SipStack::GetLastError(), EERR_INVALIDPARAM);

    SipStack::FreeMessage(pMessage);
}

TEST_F(SipStackTest, EncodeAddrSpec_AddressWithoutParameters_EncodesUriOnly)
{
    // Given an address specification without any parameters
    const char* pszSipUri = "sip:user@example.com";
    SipAddrSpec* pAddrSpec = SipStack::DecodeAddrSpec(AString(pszSipUri));
    ASSERT_NE(pAddrSpec, nullptr);
    AString strEncodedAddr;

    // When encoding with the parameters flag set to false
    IMS_BOOL bResult = SipStack::EncodeAddrSpec(pAddrSpec, IMS_FALSE, strEncodedAddr);

    // Then the encoding succeeds and contains only the base URI
    EXPECT_TRUE(bResult);
    EXPECT_STREQ(pszSipUri, strEncodedAddr.GetStr());

    // When encoding with the parameters flag set to true (but no params exist)
    bResult = SipStack::EncodeAddrSpec(pAddrSpec, IMS_TRUE, strEncodedAddr);

    // Then the encoding still succeeds and contains only the base URI
    EXPECT_TRUE(bResult);
    EXPECT_STREQ(pszSipUri, strEncodedAddr.GetStr());

    SipStack::FreeAddrSpec(pAddrSpec);
}

TEST_F(SipStackTest, EncodeAddrSpec_AddressWithParameters_EncodesUriWithParameter)
{
    // Given an address specification with parameters
    const char* pszSipUri = "sip:user@example.com";
    const char* pszSipUriWithParam = "sip:user@example.com;transport=udp";
    SipAddrSpec* pAddrSpec = SipStack::DecodeAddrSpec(AString(pszSipUriWithParam));
    ASSERT_NE(pAddrSpec, nullptr);
    AString strEncodedAddr;

    // When encoding with the parameters flag set to false
    IMS_BOOL bResult = SipStack::EncodeAddrSpec(pAddrSpec, IMS_FALSE, strEncodedAddr);

    // Then the encoding succeeds and does not include the parameters
    EXPECT_TRUE(bResult);
    EXPECT_STREQ(pszSipUri, strEncodedAddr.GetStr());

    // When encoding with the parameters flag set to true
    bResult = SipStack::EncodeAddrSpec(pAddrSpec, IMS_TRUE, strEncodedAddr);

    // Then the encoding succeeds and includes the parameters
    EXPECT_TRUE(bResult);
    EXPECT_STREQ(pszSipUriWithParam, strEncodedAddr.GetStr());

    SipStack::FreeAddrSpec(pAddrSpec);
}

TEST_F(SipStackTest, EncodeAddrSpec_NullAddress_ReturnsFalseAndSetsError)
{
    // Given a null address specification
    AString strEncodedAddr;

    // When trying to encode it
    IMS_BOOL bResult = SipStack::EncodeAddrSpec(nullptr, IMS_TRUE, strEncodedAddr);

    // Then the operation fails and the correct error is set
    EXPECT_FALSE(bResult);
    EXPECT_EQ(SipStack::GetLastError(), EERR_INVALIDPARAM);
}

TEST_F(SipStackTest, CorrectMessageBody_MultipartWithoutBoundary_AddsBoundaryParameter)
{
    // Given a message with multiple bodies and a Content-Type header without a boundary
    ::SipMessage* pMessage = SipStack::CreateMessage(::SipMessage::REQ_TYPE);
    ASSERT_NE(pMessage, nullptr);
    SipMsgBody* pBody1 = SipStack::CreateMessageBody();
    SipStack::AppendMessageBody(pBody1, pMessage);
    SipStack::FreeMessageBody(pBody1);
    SipMsgBody* pBody2 = SipStack::CreateMessageBody();
    SipStack::AppendMessageBody(pBody2, pMessage);
    SipStack::FreeMessageBody(pBody2);

    SipHeaderBase* pContentType = SipStack::DecodeHeader(
            SipHeaderBase::CONTENT_TYPE, AString::ConstNull(), AString("multipart/mixed"));
    ASSERT_NE(pContentType, nullptr);
    SipStack::SetHeader(pContentType, pMessage);
    SipStack::FreeHeader(pContentType);

    // When CorrectMessageBody is called
    IMS_BOOL bResult = SipStack::CorrectMessageBody(pMessage);
    EXPECT_TRUE(bResult);

    // Then a boundary parameter should be added to the Content-Type header
    SipHeaderBase* pHeader = SipStack::GetHeader(pMessage, SipHeaderBase::CONTENT_TYPE);
    ASSERT_NE(pHeader, nullptr);
    AString strBoundary = SipStack::GetParameter(pHeader, AString("boundary"));
    EXPECT_NE(0, strBoundary.GetLength());
    SipStack::FreeHeader(pHeader);

    SipStack::FreeMessage(pMessage);
}

TEST_F(SipStackTest, CorrectMessageBody_MultipartWithBoundary_PreservesBoundaryParameter)
{
    // Given a message with multiple bodies and a Content-Type header that already has a boundary
    ::SipMessage* pMessage = SipStack::CreateMessage(::SipMessage::REQ_TYPE);
    ASSERT_NE(pMessage, nullptr);
    SipMsgBody* pBody1 = SipStack::CreateMessageBody();
    SipStack::AppendMessageBody(pBody1, pMessage);
    SipStack::FreeMessageBody(pBody1);
    SipMsgBody* pBody2 = SipStack::CreateMessageBody();
    SipStack::AppendMessageBody(pBody2, pMessage);
    SipStack::FreeMessageBody(pBody2);

    const char* pszContentTypeWithBoundary = "multipart/mixed;boundary=myboundary";
    SipHeaderBase* pContentType = SipStack::DecodeHeader(
            SipHeaderBase::CONTENT_TYPE, AString::ConstNull(), AString(pszContentTypeWithBoundary));
    ASSERT_NE(pContentType, nullptr);
    SipStack::SetHeader(pContentType, pMessage);
    SipStack::FreeHeader(pContentType);

    // When CorrectMessageBody is called
    IMS_BOOL bResult = SipStack::CorrectMessageBody(pMessage);
    EXPECT_TRUE(bResult);

    // Then the existing boundary parameter should be preserved
    SipHeaderBase* pHeader = SipStack::GetHeader(pMessage, SipHeaderBase::CONTENT_TYPE);
    ASSERT_NE(pHeader, nullptr);
    AString strBoundary = SipStack::GetParameter(pHeader, AString("boundary"));
    EXPECT_STREQ("myboundary", strBoundary.GetStr());
    SipStack::FreeHeader(pHeader);

    SipStack::FreeMessage(pMessage);
}

TEST_F(SipStackTest, RemoveHeader_WithIndex_RemovesCorrectHeader)
{
    // Given a message with multiple Route headers
    ::SipMessage* pMessage = SipStack::CreateMessage(::SipMessage::REQ_TYPE);
    ASSERT_NE(pMessage, nullptr);
    EXPECT_EQ(pMessage->GetHdrList(SipHeaderBase::ROUTE), nullptr);

    const AString strRoute1("<sip:p1@ims.com;lr>");
    const AString strRoute2("<sip:p2@ims.com;lr>");

    SipHeaderBase* pHdr1 =
            SipStack::DecodeHeader(SipHeaderBase::ROUTE, AString::ConstNull(), strRoute1);
    SipStack::AppendHeader(pHdr1, pMessage);
    SipStack::FreeHeader(pHdr1);

    SipHeaderBase* pHdr2 =
            SipStack::DecodeHeader(SipHeaderBase::ROUTE, AString::ConstNull(), strRoute2);
    SipStack::AppendHeader(pHdr2, pMessage);
    SipStack::FreeHeader(pHdr2);

    EXPECT_EQ(2, SipStack::GetHeaderCount(pMessage, SipHeaderBase::ROUTE));

    // When RemoveHeader is called with index 0
    SipStack::RemoveHeader(SipHeaderBase::ROUTE, 0, pMessage);

    // Then the first Route header is removed and the second remains
    EXPECT_EQ(1, SipStack::GetHeaderCount(pMessage, SipHeaderBase::ROUTE));
    EXPECT_NE(pMessage->GetHdrList(SipHeaderBase::ROUTE), nullptr);

    AString strValue = SipStack::GetHeaderAsString(pMessage, SipHeaderBase::ROUTE, IMS_TRUE);
    EXPECT_EQ(strRoute2, strValue);

    // When RemoveHeader is called with index 0
    SipStack::RemoveHeader(SipHeaderBase::ROUTE, 0, pMessage);

    // No Route headers
    EXPECT_EQ(0, SipStack::GetHeaderCount(pMessage, SipHeaderBase::ROUTE));
    EXPECT_EQ(pMessage->GetHdrList(SipHeaderBase::ROUTE), nullptr);

    SipStack::FreeMessage(pMessage);
}

TEST_F(SipStackTest, RemoveHeader_WithIndex_NonExistentHeader_DoesNothing)
{
    // Given a message without any Route headers
    ::SipMessage* pMessage = SipStack::CreateMessage(::SipMessage::REQ_TYPE);
    ASSERT_NE(pMessage, nullptr);

    // When RemoveHeader is called for Route header
    SipStack::RemoveHeader(SipHeaderBase::ROUTE, 0, pMessage);

    // Then the message remains unchanged and no crash occurs
    EXPECT_EQ(0, SipStack::GetHeaderCount(pMessage, SipHeaderBase::ROUTE));

    SipStack::FreeMessage(pMessage);
}

TEST_F(SipStackTest, RemoveHeader_WithIndex_SingleHeader_RemovesHeader)
{
    // Given a message with a non-list header (e.g., To)
    ::SipMessage* pMessage = SipStack::CreateMessage(::SipMessage::REQ_TYPE);
    ASSERT_NE(pMessage, nullptr);
    const AString strTo("sip:user@ims.com");
    SipHeaderBase* pTo = SipStack::DecodeHeader(SipHeaderBase::TO, AString::ConstNull(), strTo);
    SipStack::SetHeader(pTo, pMessage);
    SipStack::FreeHeader(pTo);

    EXPECT_EQ(1, SipStack::GetHeaderCount(pMessage, SipHeaderBase::TO));

    // When RemoveHeader is called with index 0
    SipStack::RemoveHeader(SipHeaderBase::TO, 0, pMessage);

    // Then the header is removed
    EXPECT_EQ(0, SipStack::GetHeaderCount(pMessage, SipHeaderBase::TO));

    SipStack::FreeMessage(pMessage);
}

TEST_F(SipStackTest, SipAddressRecursionLimit)
{
    // 1. A normal non-recursive URI header component should succeed.
    AString strNormalHeaders("Route=sip:alice@example.com");
    ImsList<ISipHeader*> objNormalHeaders;
    EXPECT_EQ(SipStack::DecodeHeaderComponent(strNormalHeaders, objNormalHeaders), IMS_TRUE);
    ASSERT_EQ(1, objNormalHeaders.GetSize());
    ISipHeader* pNormalHdr = objNormalHeaders.GetAt(0);
    ASSERT_NE(pNormalHdr, nullptr);
    EXPECT_EQ(AString("Route"), pNormalHdr->GetName());

    // Clean up normal headers
    for (IMS_UINT32 i = 0; i < objNormalHeaders.GetSize(); ++i)
    {
        objNormalHeaders.GetAt(i)->Destroy();
    }
    objNormalHeaders.Clear();

    // 2. A nested header with depth 2 should succeed.
    AString strNestedHeaders("Route=sip:alice@example.com?Route=sip:bob@example.com");
    ImsList<ISipHeader*> objNestedHeaders;
    EXPECT_EQ(SipStack::DecodeHeaderComponent(strNestedHeaders, objNestedHeaders), IMS_TRUE);
    ASSERT_EQ(1, objNestedHeaders.GetSize());
    ISipHeader* pNestedHdr = objNestedHeaders.GetAt(0);
    ASSERT_NE(pNestedHdr, nullptr);
    EXPECT_EQ(AString("Route"), pNestedHdr->GetName());

    // Clean up nested headers
    for (IMS_UINT32 i = 0; i < objNestedHeaders.GetSize(); ++i)
    {
        objNestedHeaders.GetAt(i)->Destroy();
    }
    objNestedHeaders.Clear();

    // 3. A recursively nested URI header with depth 6.
    // Under depth limit 3, this recurses exactly up to depth 3 structurally.
    // Beyond depth 3, it falls back to raw value decoding (using SetValueRaw) to halt recursion,
    // allowing the entire parse to complete successfully with zero process crash!
    AString strDeepHeaders1("Route=sip:b@x.com"
                            "%3FRoute%3Dsip:c@x.com"
                            "%253FRoute%253Dsip:d@x.com"
                            "%25253FRoute%25253Dsip:e@x.com"
                            "%2525253FRoute%2525253Dsip:f@x.com"
                            "%252525253FRoute%252525253Dsip:g@x.com");
    ImsList<ISipHeader*> objDeepHeaders1;
    EXPECT_EQ(SipStack::DecodeHeaderComponent(strDeepHeaders1, objDeepHeaders1), IMS_TRUE);
    ASSERT_EQ(1, objDeepHeaders1.GetSize());
    ISipHeader* pDeepHdr1 = objDeepHeaders1.GetAt(0);
    ASSERT_NE(pDeepHdr1, nullptr);

    // Verify comparison safety under recursive bypass:
    AString strDeepHeaders2("Route=sip:b@x.com"
                            "%3FRoute%3Dsip:c@x.com"
                            "%253FRoute%253Dsip:d@x.com"
                            "%25253FRoute%25253Dsip:e@x.com"
                            "%2525253FRoute%2525253Dsip:f@x.com"
                            "%252525253FRoute%252525253Dsip:h@x.com");  // slightly different
    ImsList<ISipHeader*> objDeepHeaders2;
    EXPECT_EQ(SipStack::DecodeHeaderComponent(strDeepHeaders2, objDeepHeaders2), IMS_TRUE);
    ASSERT_EQ(1, objDeepHeaders2.GetSize());
    ISipHeader* pDeepHdr2 = objDeepHeaders2.GetAt(0);
    ASSERT_NE(pDeepHdr2, nullptr);

    // This comparison navigates nested values, falls back to raw string equals on the depth limit,
    // and returns IMS_FALSE safely without process crash (SIGSEGV).
    EXPECT_EQ(pDeepHdr1->Equals(pDeepHdr2), IMS_FALSE);

    // Clean up deep headers
    for (IMS_UINT32 i = 0; i < objDeepHeaders1.GetSize(); ++i)
    {
        objDeepHeaders1.GetAt(i)->Destroy();
    }
    for (IMS_UINT32 i = 0; i < objDeepHeaders2.GetSize(); ++i)
    {
        objDeepHeaders2.GetAt(i)->Destroy();
    }
}

TEST_F(SipStackTest, ExtractParameters_ReasonHeaderWithCommaInQuotes_PreservesFullQuotedText)
{
    // Given a Reason header with quoted text containing a comma
    const AString strReasonHdr("Q.850;cause=31;text=\"Normal, unspecified\"");
    SipHeaderBase* pHeader =
            SipStack::DecodeHeader(SipHeaderBase::REASON, AString::ConstNull(), strReasonHdr);
    ASSERT_NE(pHeader, nullptr);

    // When ExtractParameters is called
    ImsList<SipParameter*> objParams = SipStack::ExtractParameters(pHeader);

    // Then the text parameter preserves the full quoted value without splitting by comma
    EXPECT_EQ(2, objParams.GetSize());

    const SipParameter* pCauseParam = FindParameter(objParams, "cause");
    ASSERT_NE(pCauseParam, nullptr);
    EXPECT_STREQ("31", pCauseParam->GetValue().GetStr());

    const SipParameter* pTextParam = FindParameter(objParams, "text");
    ASSERT_NE(pTextParam, nullptr);
    EXPECT_EQ(1, pTextParam->GetValues().GetCount());
    EXPECT_STREQ("\"Normal, unspecified\"", pTextParam->GetValue().GetStr());

    FreeParameters(objParams);
    SipStack::FreeHeader(pHeader);
}

TEST_F(SipStackTest, ExtractParameters_MultipleReasonHeadersInMessage_PreservesQuotedTextForEach)
{
    // Given a SIP message containing multiple comma-separated Reason values
    const SIP_CHAR acMsg[] = {"SIP/2.0 603 Declined\r\n"
                              "Via: SIP/2.0/UDP 192.0.2.53;branch=z9hG4bKkdjuw\r\n"
                              "To: sip:j.user@example.com\r\n"
                              "From: sip:caller@example.net;tag=32394234\r\n"
                              "Call-ID: ncl.0ha0isndaksdj2193423r542w35\r\n"
                              "CSeq: 1 INVITE\r\n"
                              "Reason: Q.850;cause=53;text=\"CC_CB_BAR_BAOC_INTL\","
                              "SIP;cause=603;text=\"Call completed elsewhere, user busy\"\r\n"
                              "Content-Length: 0\r\n"
                              "\r\n"};

    ::SipMessage* pMessage = nullptr;
    IMS_BOOL bResult = SipStack::DecodeMessage(
            reinterpret_cast<const IMS_BYTE*>(acMsg), IMS_StrLen(acMsg), 0, pMessage);
    ASSERT_TRUE(bResult);
    ASSERT_NE(pMessage, nullptr);

    // When retrieving both Reason headers from the message
    IMS_SINT32 nReasonCount = SipStack::GetHeaderCount(pMessage, SipHeaderBase::REASON);
    ASSERT_EQ(2, nReasonCount);

    SipHeaderBase* pHdr1 = SipStack::GetHeader(pMessage, SipHeaderBase::REASON, 0);
    ASSERT_NE(pHdr1, nullptr);
    ImsList<SipParameter*> objParams1 = SipStack::ExtractParameters(pHdr1);

    SipHeaderBase* pHdr2 = SipStack::GetHeader(pMessage, SipHeaderBase::REASON, 1);
    ASSERT_NE(pHdr2, nullptr);
    ImsList<SipParameter*> objParams2 = SipStack::ExtractParameters(pHdr2);

    // Then each Reason header's parameters are preserved accurately
    const SipParameter* pCause1 = FindParameter(objParams1, "cause");
    ASSERT_NE(pCause1, nullptr);
    EXPECT_STREQ("53", pCause1->GetValue().GetStr());

    const SipParameter* pText1 = FindParameter(objParams1, "text");
    ASSERT_NE(pText1, nullptr);
    EXPECT_EQ(1, pText1->GetValues().GetCount());
    EXPECT_STREQ("\"CC_CB_BAR_BAOC_INTL\"", pText1->GetValue().GetStr());

    const SipParameter* pCause2 = FindParameter(objParams2, "cause");
    ASSERT_NE(pCause2, nullptr);
    EXPECT_STREQ("603", pCause2->GetValue().GetStr());

    const SipParameter* pText2 = FindParameter(objParams2, "text");
    ASSERT_NE(pText2, nullptr);
    EXPECT_EQ(1, pText2->GetValues().GetCount());
    EXPECT_STREQ("\"Call completed elsewhere, user busy\"", pText2->GetValue().GetStr());

    FreeParameters(objParams1);
    FreeParameters(objParams2);
    SipStack::FreeHeader(pHdr1);
    SipStack::FreeHeader(pHdr2);
    SipStack::FreeMessage(pMessage);
}

TEST_F(SipStackTest, ExtractParameters_ReasonHeaderWithoutQuotes_PreservesText)
{
    // Given a Reason header with an unquoted text parameter
    const AString strReasonHdr("Q.850;cause=16;text=Normal_call_clearing");
    SipHeaderBase* pHeader =
            SipStack::DecodeHeader(SipHeaderBase::REASON, AString::ConstNull(), strReasonHdr);
    ASSERT_NE(pHeader, nullptr);

    // When ExtractParameters is called
    ImsList<SipParameter*> objParams = SipStack::ExtractParameters(pHeader);

    // Then the text parameter value is preserved
    EXPECT_EQ(2, objParams.GetSize());

    const SipParameter* pCauseParam = FindParameter(objParams, "cause");
    ASSERT_NE(pCauseParam, nullptr);
    EXPECT_STREQ("16", pCauseParam->GetValue().GetStr());

    const SipParameter* pTextParam = FindParameter(objParams, "text");
    ASSERT_NE(pTextParam, nullptr);
    EXPECT_EQ(1, pTextParam->GetValues().GetCount());
    EXPECT_STREQ("Normal_call_clearing", pTextParam->GetValue().GetStr());

    FreeParameters(objParams);
    SipStack::FreeHeader(pHeader);
}

TEST_F(SipStackTest, ExtractParameters_ContactHeaderWithFeatureTags_SplitsCommaSeparatedValues)
{
    // Given a Contact header with multi-valued feature tags containing commas
    const AString strContactHdr("<sip:user@example.com>;+sip.methods=\"INVITE,BYE\"");
    SipHeaderBase* pHeader =
            SipStack::DecodeHeader(SipHeaderBase::CONTACT, AString::ConstNull(), strContactHdr);
    ASSERT_NE(pHeader, nullptr);

    // When ExtractParameters is called on a non-Reason header
    ImsList<SipParameter*> objParams = SipStack::ExtractParameters(pHeader);

    // Then the feature tag values are split by comma into multiple values
    const SipParameter* pMethodsParam = FindParameter(objParams, "+sip.methods");
    ASSERT_NE(pMethodsParam, nullptr);
    EXPECT_EQ(2, pMethodsParam->GetValues().GetCount());
    EXPECT_STREQ("INVITE", pMethodsParam->GetValues().GetElementAt(0).GetStr());
    EXPECT_STREQ("BYE", pMethodsParam->GetValues().GetElementAt(1).GetStr());

    FreeParameters(objParams);
    SipStack::FreeHeader(pHeader);
}

}  // namespace android

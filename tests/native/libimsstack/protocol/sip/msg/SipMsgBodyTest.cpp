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

#include "AString.h"
#include "msg/SipContentTypeHeader.h"
#include "msg/SipMsgBody.h"
#include "msg/SipUnknownHeader.h"
#include "platform/SipString.h"

namespace android
{

class SipMsgBodyTest : public ::testing::Test
{
protected:
    virtual void SetUp() override {}

    virtual void TearDown() override {}

    AString GenerateNestedMime(SIP_UINT32 nDepth)
    {
        AString strMime;
        for (SIP_UINT32 i = 1; i < nDepth; ++i)
        {
            AString strPart;
            strPart.Sprintf(
                    "Content-Type: multipart/mixed;boundary=b%02u\r\n\r\n--b%02u\r\n", i, i);
            strMime.Append(strPart);
        }
        // Leaf
        strMime.Append("Content-Type: text/plain\r\n\r\nLeaf\r\n");
        for (SIP_UINT32 i = nDepth - 1; i >= 1; --i)
        {
            AString strPart;
            strPart.Sprintf("--b%02u--\r\n", i);
            strMime.Append(strPart);
        }
        return strMime;
    }
};

TEST_F(SipMsgBodyTest, EncodeSingleMsgBody)
{
    SipMsgBody* pMessageBody = new SipMsgBody();
    ASSERT_TRUE(pMessageBody != nullptr);

    const SIP_INT32 BUFFER_SIZE = 4096;
    SIP_CHAR aBuffer[BUFFER_SIZE] = {
            0,
    };

    SipBuffer objSipBuffer1(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_FALSE, pMessageBody->EncodeSingleMsgBody(objSipBuffer1));

    EXPECT_EQ(SIP_FALSE, pMessageBody->SetMsgBuffer(nullptr, 0));

    EXPECT_EQ(SIP_TRUE, pMessageBody->SetMsgBuffer("This is single body", 19));

    memset(aBuffer, 0, BUFFER_SIZE);
    SipBuffer objSipBuffer2(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_TRUE, pMessageBody->EncodeSingleMsgBody(objSipBuffer2));

    EXPECT_STREQ("This is single body", objSipBuffer2.GetCharBuffer());

    pMessageBody->SipDelete();

    pMessageBody = new SipMsgBody();
    ASSERT_TRUE(pMessageBody != nullptr);
    memset(aBuffer, 0, BUFFER_SIZE);

    EXPECT_EQ(SIP_TRUE, pMessageBody->SetMsgBuffer("", 0));

    memset(aBuffer, 0, BUFFER_SIZE);
    SipBuffer objSipBuffer3(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_TRUE, pMessageBody->EncodeSingleMsgBody(objSipBuffer3));

    EXPECT_STREQ("", objSipBuffer3.GetCharBuffer());

    pMessageBody->SipDelete();
}

TEST_F(SipMsgBodyTest, DecodeSingleMsgBody)
{
    SipMsgBody* pMessageBody = new SipMsgBody();
    ASSERT_TRUE(pMessageBody != nullptr);

    SIP_CHAR* pDecodeBody = SIP_NULL;

    EXPECT_EQ(SIP_FALSE, pMessageBody->GetMsgBuffer(&pDecodeBody));

    const SIP_CHAR* pSingleBody = "This is a single body,\r\n\
and no headers and boundary present\r\n";
    SIP_INT32 nLen = SipPf_Strlen(pSingleBody);

    EXPECT_EQ(SIP_TRUE, pMessageBody->DecodeSingleMsgBody(pSingleBody, pSingleBody + nLen));
    EXPECT_EQ(SIP_TRUE, pMessageBody->GetMsgBuffer(&pDecodeBody));
    EXPECT_EQ(nLen, pMessageBody->GetBufferLength());

    EXPECT_STREQ(pSingleBody, pDecodeBody);

    delete[] pDecodeBody;
    pMessageBody->SipDelete();
}

TEST_F(SipMsgBodyTest, EncodeMIMEMsgBody)
{
    SipMsgBody* pEmptyMessageBody = new SipMsgBody();
    ASSERT_TRUE(pEmptyMessageBody != nullptr);

    const SIP_INT32 BUFFER_SIZE = 4096;
    SIP_CHAR aBuffer[BUFFER_SIZE] = {
            0,
    };
    SipBuffer objSipBuffer1(aBuffer, BUFFER_SIZE);

    /* Empty message body, fail */
    EXPECT_EQ(SIP_FALSE, pEmptyMessageBody->EncodeMIMEMsgBody(objSipBuffer1));

    pEmptyMessageBody->SipDelete();

    /* Level - 1 Start */
    SipMsgBody* pMessageBodyLevel1 = new SipMsgBody(SipMsgBody::MULTI_PART_BODY);
    ASSERT_TRUE(pMessageBodyLevel1 != nullptr);

    /* Level - 1 Headers */
    SipContentTypeHeader* pContentTypeHeader = reinterpret_cast<SipContentTypeHeader*>(
            SipContentTypeHeader::GetNewObj(SipHeaderBase::CONTENT_TYPE, nullptr));
    ASSERT_TRUE(pContentTypeHeader != nullptr);
    EXPECT_EQ(SIP_TRUE, pContentTypeHeader->Decode("multipart/mixed;boundary=abcxz", 30));
    EXPECT_EQ(SIP_TRUE, pMessageBodyLevel1->SetMimeHdr(pContentTypeHeader));
    pContentTypeHeader->SipDelete();

    /* Level - 2 Start */
    SipMsgBody* pMessageBodyLevel2 = new SipMsgBody(SipMsgBody::MULTI_PART_BODY);
    ASSERT_TRUE(pMessageBodyLevel2 != nullptr);

    /* Level - 2 Headers */
    pContentTypeHeader = reinterpret_cast<SipContentTypeHeader*>(
            SipContentTypeHeader::GetNewObj(SipHeaderBase::CONTENT_TYPE, nullptr));
    ASSERT_TRUE(pContentTypeHeader != nullptr);
    EXPECT_EQ(SIP_TRUE, pContentTypeHeader->Decode("application/test;boundary=12345", 31));
    EXPECT_EQ(SIP_TRUE, pMessageBodyLevel2->SetMimeHdr(pContentTypeHeader));
    pContentTypeHeader->SipDelete();

    /* Level - 2 Message body 1 */
    SipMsgBody* pMessageLevel2 = new SipMsgBody();
    ASSERT_TRUE(pMessageLevel2 != nullptr);
    EXPECT_EQ(SIP_TRUE, pMessageLevel2->SetMsgBuffer("level2 - message body 1", 23));
    SipMsgBodyList* pMsgBobyList = pMessageBodyLevel2->GetMessageBodyList();
    ASSERT_TRUE(pMsgBobyList != nullptr);
    EXPECT_EQ(SIP_TRUE, pMsgBobyList->AddBody(pMessageLevel2));
    pMessageLevel2->SipDelete();

    /* Level - 2 Message body 2 */
    pMessageLevel2 = new SipMsgBody();
    ASSERT_TRUE(pMessageLevel2 != nullptr);
    EXPECT_EQ(SIP_TRUE, pMessageLevel2->SetMsgBuffer("level2 - message body 2", 23));
    EXPECT_EQ(SIP_TRUE, pMsgBobyList->AddBody(pMessageLevel2));
    pMessageLevel2->SipDelete();
    pMsgBobyList->SipDelete();

    /* Set level - 2 message body to Level - 1 message body */
    pMsgBobyList = pMessageBodyLevel1->GetMessageBodyList();
    EXPECT_EQ(SIP_TRUE, pMsgBobyList->AddBody(pMessageBodyLevel2));
    /* Level - 2 End */

    /* Level - 1 Message body 1 */
    SipMsgBody* pMessageLevel1 = new SipMsgBody();
    ASSERT_TRUE(pMessageLevel1 != nullptr);
    EXPECT_EQ(SIP_TRUE, pMessageLevel1->SetMsgBuffer("level1 - message body 1", 23));
    pMsgBobyList = pMessageBodyLevel1->GetMessageBodyList();
    ASSERT_TRUE(pMsgBobyList != nullptr);
    EXPECT_EQ(SIP_TRUE, pMsgBobyList->AddBody(pMessageLevel1));
    pMessageLevel1->SipDelete();

    /* Level - 1 Message body 2 */
    pMessageLevel1 = new SipMsgBody();
    ASSERT_TRUE(pMessageLevel1 != nullptr);

    SipUnknownHeader* pUnknownHeader = reinterpret_cast<SipUnknownHeader*>(
            SipUnknownHeader::GetNewObj(SipHeaderBase::UNKNOWN, nullptr));
    ASSERT_TRUE(pUnknownHeader != nullptr);
    pUnknownHeader->SetHeaderName("UnknownHeaderName1");
    pUnknownHeader->SetHeaderValue("UnknownHeaderValue1");
    EXPECT_EQ(SIP_TRUE, pMessageLevel1->SetMimeHdr(pUnknownHeader));
    pUnknownHeader->SipDelete();

    EXPECT_EQ(SIP_TRUE, pMessageLevel1->SetMsgBuffer("level1 - message body 2", 23));
    pMsgBobyList = pMessageBodyLevel1->GetMessageBodyList();
    ASSERT_TRUE(pMsgBobyList != nullptr);
    EXPECT_EQ(SIP_TRUE, pMsgBobyList->AddBody(pMessageLevel1));
    pMessageLevel1->SipDelete();
    pMsgBobyList->SipDelete();

    memset(aBuffer, 0, BUFFER_SIZE);
    SipBuffer objSipBuffer2(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_TRUE, pMessageBodyLevel1->EncodeMIMEMsgBody(objSipBuffer2));

    const SIP_CHAR* pMessage = "--abcxz\r\n\
Content-Type: application/test;boundary=12345\r\n\
\r\n\
--12345\r\n\
\r\n\
level2 - message body 1\r\n\
--12345\r\n\
\r\n\
level2 - message body 2\r\n\
--12345--\r\n\
\r\n\
--abcxz\r\n\
\r\n\
level1 - message body 1\r\n\
--abcxz\r\n\
UnknownHeaderName1: UnknownHeaderValue1\r\n\
\r\n\
level1 - message body 2\r\n\
--abcxz--\r\n";

    EXPECT_STREQ(pMessage, objSipBuffer2.GetCharBuffer());

    pMessageBodyLevel1->SipDelete();
}

TEST_F(SipMsgBodyTest, EncodeBody)
{
    SipMsgBody* pMessageBody = new SipMsgBody();
    ASSERT_TRUE(pMessageBody != nullptr);

    const SIP_INT32 BUFFER_SIZE = 4096;
    SIP_CHAR aBuffer[BUFFER_SIZE] = {
            0,
    };

    /* Empty message body, fail */
    SipBuffer objSipBuffer1(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_FALSE, pMessageBody->EncodeBody(objSipBuffer1));

    EXPECT_EQ(SIP_TRUE, pMessageBody->SetMsgBuffer("single body", 11));
    memset(aBuffer, 0, BUFFER_SIZE);

    SipBuffer objSipBuffer2(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_TRUE, pMessageBody->EncodeBody(objSipBuffer2));

    EXPECT_STREQ("single body", pMessageBody->GetBuffer());
    pMessageBody->SipDelete();

    pMessageBody = new SipMsgBody(SipMsgBody::MULTI_PART_BODY);
    ASSERT_TRUE(pMessageBody != nullptr);

    SipContentTypeHeader* pContentTypeHeader = reinterpret_cast<SipContentTypeHeader*>(
            SipContentTypeHeader::GetNewObj(SipHeaderBase::CONTENT_TYPE, nullptr));
    ASSERT_TRUE(pContentTypeHeader != nullptr);
    EXPECT_EQ(SIP_TRUE, pContentTypeHeader->Decode("multipart/mixed;boundary=abcxz", 30));
    EXPECT_EQ(SIP_TRUE, pMessageBody->SetMimeHdr(pContentTypeHeader));
    pContentTypeHeader->SipDelete();

    SipMsgBody* pBody1 = new SipMsgBody();
    ASSERT_TRUE(pBody1 != nullptr);

    pContentTypeHeader = reinterpret_cast<SipContentTypeHeader*>(
            SipContentTypeHeader::GetNewObj(SipHeaderBase::CONTENT_TYPE, nullptr));
    ASSERT_TRUE(pContentTypeHeader != nullptr);
    EXPECT_EQ(SIP_TRUE, pContentTypeHeader->Decode("application/sdp", 15));
    EXPECT_EQ(SIP_TRUE, pBody1->SetMimeHdr(pContentTypeHeader));
    pContentTypeHeader->SipDelete();

    EXPECT_EQ(SIP_TRUE, pBody1->IsMessageBodySDP());

    EXPECT_EQ(SIP_TRUE, pBody1->SetMsgBuffer("sdp message body", 16));

    SipMsgBodyList* pMsgBobyList = pMessageBody->GetMessageBodyList();
    ASSERT_TRUE(pMsgBobyList != nullptr);
    EXPECT_EQ(SIP_TRUE, pMsgBobyList->AddBody(pBody1));
    pBody1->SipDelete();
    pMsgBobyList->SipDelete();
    memset(aBuffer, 0, BUFFER_SIZE);

    SipBuffer objSipBuffer3(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_TRUE, pMessageBody->EncodeBody(objSipBuffer3));

    const SIP_CHAR* pMsg = "\r\nContent-Type: multipart/mixed;boundary=abcxz\r\n\
\r\n\
--abcxz\r\n\
Content-Type: application/sdp\r\n\
\r\n\
sdp message body\r\n\
--abcxz--\r\n";

    EXPECT_STREQ(pMsg, objSipBuffer3.GetCharBuffer());

    pMessageBody->SipDelete();
}

TEST_F(SipMsgBodyTest, DecodeMIMEMsgBody)
{
    SipMsgBody* pMessageBody = new SipMsgBody();
    ASSERT_TRUE(pMessageBody != nullptr);

    EXPECT_EQ(SIP_FALSE, pMessageBody->DecodeMIMEMsgBody(nullptr, nullptr));
    EXPECT_EQ(0, pMessageBody->GetUnknownHdrCount());
    EXPECT_TRUE(pMessageBody->GetContentType() == nullptr);
    EXPECT_TRUE(pMessageBody->GetMimeHdr(SipHeaderBase::CONTENT_TYPE, 0) == nullptr);
    EXPECT_TRUE(pMessageBody->GetContentEncoding() == nullptr);
    EXPECT_TRUE(pMessageBody->GetContentDisposition() == nullptr);

    const SIP_CHAR* pMessage = "Content-Type: multipart/mixed;boundary=abcxz\r\n\
\r\n\
--abcxz\r\n\
Content-Type: multipart/mixed;boundary=12345\r\n\
\r\n\
--12345\r\n\
Content-Type: application/test\r\n\
\r\n\
level2 - message body 1\r\n\
--12345\r\n\
Content-Type: application/sdp\r\n\
\r\n\
level2 - message body 2\r\n\
--12345--\r\n\
\r\n\
--abcxz\r\n\
Content-Type: application/sdp\r\n\
Content-Encoding: en\r\n\
Content-Disposition: alert\r\n\
\r\n\
level1 - message body 1\r\n\
--abcxz\r\n\
Content-Type: application/sdp\r\n\
UnknownHeaderName1: UnknownHeaderValue1\r\n\
\r\n\
level1 - message body 2\r\n\
--abcxz--\r\n";
    SIP_INT32 nLen = SipPf_Strlen(pMessage);

    EXPECT_EQ(SIP_TRUE, pMessageBody->DecodeMIMEMsgBody(pMessage, pMessage + nLen));

    SipContentTypeHeader* pContentTypeHeader = pMessageBody->GetContentType();

    ASSERT_TRUE(pContentTypeHeader != nullptr);

    EXPECT_STREQ("multipart", pContentTypeHeader->GetMediaType());
    EXPECT_STREQ("mixed", pContentTypeHeader->GetSubMediaType());

    SIP_CHAR* pBoundary = pContentTypeHeader->GetBoundary();
    EXPECT_STREQ("abcxz", pBoundary);
    delete[] pBoundary;

    pContentTypeHeader->SipDelete();

    SipMsgBodyList* pMsgBobyList = pMessageBody->GetMessageBodyList();
    ASSERT_TRUE(pMsgBobyList != nullptr);

    EXPECT_EQ(3, pMsgBobyList->GetMsgBodyCount());

    /* level - 2, boundary 12345, start */
    SipMsgBody* pBody1 = pMsgBobyList->GetBodyByIndex(0);
    ASSERT_TRUE(pBody1 != nullptr);

    pContentTypeHeader = pBody1->GetContentType();

    ASSERT_TRUE(pContentTypeHeader != nullptr);

    EXPECT_STREQ("multipart", pContentTypeHeader->GetMediaType());
    EXPECT_STREQ("mixed", pContentTypeHeader->GetSubMediaType());

    pBoundary = pContentTypeHeader->GetBoundary();
    EXPECT_STREQ("12345", pBoundary);
    delete[] pBoundary;

    pContentTypeHeader->SipDelete();

    SipMsgBodyList* pBobyList1 = pBody1->GetMessageBodyList();
    ASSERT_TRUE(pBobyList1 != nullptr);

    EXPECT_EQ(2, pBobyList1->GetMsgBodyCount());

    SipMsgBody* pInnerBody1 = pBobyList1->GetBodyByIndex(0);
    ASSERT_TRUE(pInnerBody1 != nullptr);

    pContentTypeHeader = reinterpret_cast<SipContentTypeHeader*>(
            pInnerBody1->GetMimeHdr(SipHeaderBase::CONTENT_TYPE, 0));
    ASSERT_TRUE(pContentTypeHeader != nullptr);

    EXPECT_STREQ("application", pContentTypeHeader->GetMediaType());
    EXPECT_STREQ("test", pContentTypeHeader->GetSubMediaType());

    EXPECT_TRUE(pInnerBody1->GetMimeHdr(SipHeaderBase::CONTENT_DISPOSITION, 0) == nullptr);
    EXPECT_TRUE(pInnerBody1->GetMimeHdr(SipHeaderBase::CONTENT_ENCODING, 0) == nullptr);
    EXPECT_TRUE(pInnerBody1->GetMimeHdr(SipHeaderBase::TYPE_INVALID, 0) == nullptr);

    pContentTypeHeader->SipDelete();

    EXPECT_STREQ("level2 - message body 1", pInnerBody1->GetBuffer());
    pInnerBody1->SipDelete();

    SipMsgBody* pInnerBody2 = pBobyList1->GetBodyByIndex(1);
    ASSERT_TRUE(pInnerBody2 != nullptr);

    EXPECT_STREQ("level2 - message body 2", pInnerBody2->GetBuffer());
    pInnerBody2->SipDelete();
    pBobyList1->SipDelete();
    pBody1->SipDelete();
    /* level - 2, boundary 12345, end */

    SipMsgBody* pBody2 = pMsgBobyList->GetBodyByIndex(1);
    ASSERT_TRUE(pBody2 != nullptr);

    const SipMsgBodyList* pBobyList2 = pBody2->GetMessageBodyList();
    ASSERT_TRUE(pBobyList2 == nullptr);

    SipHeaderBase* pContentEncodingHeader = pBody2->GetContentEncoding();
    ASSERT_TRUE(pContentEncodingHeader != nullptr);
    EXPECT_STREQ("en", pContentEncodingHeader->GetValue());
    pContentEncodingHeader->SipDelete();

    SipHeaderBase* pContentDispositionHeader = pBody2->GetContentDisposition();
    ASSERT_TRUE(pContentDispositionHeader != nullptr);
    EXPECT_STREQ("alert", pContentDispositionHeader->GetValue());
    pContentDispositionHeader->SipDelete();

    EXPECT_STREQ("level1 - message body 1", pBody2->GetBuffer());
    pBody2->SipDelete();

    SipMsgBody* pBody3 = pMsgBobyList->GetBodyByIndex(2);
    ASSERT_TRUE(pBody3 != nullptr);

    const SipMsgBodyList* pBobyList3 = pBody3->GetMessageBodyList();
    ASSERT_TRUE(pBobyList3 == nullptr);

    EXPECT_STREQ("level1 - message body 2", pBody3->GetBuffer());

    EXPECT_EQ(1, pBody3->GetUnknownHdrCount());

    SipUnknownHeader* pUnknownHdr =
            reinterpret_cast<SipUnknownHeader*>(pBody3->GetMimeHdr(SipHeaderBase::UNKNOWN, 0));

    EXPECT_STREQ("UnknownHeaderName1", pUnknownHdr->GetHeaderName());
    EXPECT_STREQ("UnknownHeaderValue1", pUnknownHdr->GetHeaderValue());

    pUnknownHdr->SipDelete();

    pBody3->SipDelete();

    pMessageBody->SipDelete();

    /* No headers and only message body - single body , success */
    pMessageBody = new SipMsgBody();
    ASSERT_TRUE(pMessageBody != nullptr);

    pMessage = "\r\nlevel1 - message body with no headers\r\n";
    nLen = SipPf_Strlen(pMessage);

    EXPECT_EQ(SIP_TRUE, pMessageBody->DecodeMIMEMsgBody(pMessage, pMessage + nLen));

    pMsgBobyList = pMessageBody->GetMessageBodyList();
    ASSERT_TRUE(pMsgBobyList == nullptr);

    EXPECT_STREQ(pMessage, pMessageBody->GetBuffer());
    pMessageBody->SipDelete();

    /* No proper headers end, fail */
    pMessageBody = new SipMsgBody();
    ASSERT_TRUE(pMessageBody != nullptr);

    pMessage = "Content-Type: multipart/mixed;boundary=abcxz\r\n";
    nLen = SipPf_Strlen(pMessage);

    EXPECT_EQ(SIP_FALSE, pMessageBody->DecodeMIMEMsgBody(pMessage, pMessage + nLen - 1));
    pMessageBody->SipDelete();

    /* No crlf, fail */
    pMessageBody = new SipMsgBody();
    ASSERT_TRUE(pMessageBody != nullptr);

    pMessage = "Content-Type: multipart/mixed;boundary=abcxz";
    nLen = SipPf_Strlen(pMessage);

    EXPECT_EQ(SIP_FALSE, pMessageBody->DecodeMIMEMsgBody(pMessage, pMessage + nLen - 1));
    pMessageBody->SipDelete();

    /* Boundary "abcxz" is defined but never found in the body, fail */
    pMessageBody = new SipMsgBody();
    ASSERT_TRUE(pMessageBody != nullptr);

    pMessage = "Content-Type: multipart/mixed;boundary=abcxz\r\n\r\n--abcxz\r\nContent-Type: "
               "text/plain\r\n\r\nIncomplete body";
    nLen = SipPf_Strlen(pMessage);

    EXPECT_EQ(SIP_FALSE, pMessageBody->DecodeMIMEMsgBody(pMessage, pMessage + nLen));

    pMessageBody->SipDelete();
}

TEST_F(SipMsgBodyTest, DecodeMIMEMsgBodyWithDeepNesting)
{
    for (SIP_UINT32 nDepth = 2; nDepth <= SipMsgBody::MIME_DECODE_MAX_DEPTH + 4; ++nDepth)
    {
        AString strMime = GenerateNestedMime(nDepth);
        SipMsgBody* pMessageBody = new SipMsgBody();
        ASSERT_TRUE(pMessageBody != nullptr);
        SIP_INT32 nLen = strMime.GetLength();
        SIP_BOOL bExpected = (nDepth <= SipMsgBody::MIME_DECODE_MAX_DEPTH) ? SIP_TRUE : SIP_FALSE;

        SIP_BOOL bResult =
                pMessageBody->DecodeMIMEMsgBody(strMime.GetStr(), strMime.GetStr() + nLen);

        EXPECT_EQ(bExpected, bResult) << "Failed at depth " << nDepth << ", bResult=" << bResult
                                      << ", bExpected=" << bExpected;

        pMessageBody->SipDelete();
    }
}

}  // namespace android

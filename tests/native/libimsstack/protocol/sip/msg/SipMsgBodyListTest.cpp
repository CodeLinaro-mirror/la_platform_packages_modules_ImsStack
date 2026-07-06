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

#include "msg/SipMsgBody.h"
#include "platform/SipString.h"

namespace android
{

class SipMsgBodyListTest : public ::testing::Test
{
public:
protected:
    virtual void SetUp() override {}

    virtual void TearDown() override {}
};

TEST_F(SipMsgBodyListTest, GetEncodedMessageBody)
{
    SipMsgBodyList* pList = new SipMsgBodyList();
    ASSERT_TRUE(pList != nullptr);

    SIP_UINT32 nLen = 0;

    const SIP_INT32 BUFFER_SIZE = 4096;
    SIP_CHAR aBuffer[BUFFER_SIZE] = {
            0,
    };

    /* No message body, success */
    SipBuffer objSipBuffer1(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_TRUE, pList->GetEncodedMessageBody(objSipBuffer1, nullptr));
    nLen = objSipBuffer1.GetLength();

    SipMsgBody* pMessageBody = new SipMsgBody();
    ASSERT_TRUE(pMessageBody != nullptr);

    EXPECT_EQ(SIP_TRUE, pMessageBody->SetMsgBuffer("This is body1", 13));
    EXPECT_EQ(SIP_TRUE, pList->AddBody(pMessageBody));

    pMessageBody->SipDelete();

    memset(aBuffer, 0, BUFFER_SIZE);
    SipBuffer objSipBuffer2(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_TRUE, pList->GetEncodedMessageBody(objSipBuffer2));
    nLen = objSipBuffer2.GetLength();

    EXPECT_STREQ("This is body1", objSipBuffer2.GetCharBuffer());
    EXPECT_EQ(13, nLen);

    pMessageBody = new SipMsgBody();
    ASSERT_TRUE(pMessageBody != nullptr);

    EXPECT_EQ(SIP_TRUE, pMessageBody->SetMsgBuffer("This is body2", 13));
    EXPECT_EQ(SIP_TRUE, pList->AddBody(pMessageBody));

    pMessageBody->SipDelete();

    nLen = 0;
    memset(aBuffer, 0, BUFFER_SIZE);

    SipBuffer objSipBuffer3(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_TRUE, pList->GetEncodedMessageBody(objSipBuffer3, "unique-boundary-1"));
    nLen = objSipBuffer3.GetLength();

    const SIP_CHAR* pMsg = "--unique-boundary-1\r\n\
\r\n\
This is body1\r\n\
--unique-boundary-1\r\n\
\r\n\
This is body2\r\n\
--unique-boundary-1--\r\n";

    EXPECT_STREQ(pMsg, objSipBuffer3.GetCharBuffer());
    EXPECT_EQ(nLen, SipPf_Strlen(pMsg));

    pList->SipDelete();

    // Message body with null character inside buffer (same buffer as previous example with extra
    // '\0')
    pList = new SipMsgBodyList();
    ASSERT_TRUE(pList != nullptr);

    pMessageBody = new SipMsgBody();
    ASSERT_TRUE(pMessageBody != nullptr);

    EXPECT_EQ(SIP_TRUE, pMessageBody->SetMsgBuffer("This is body1", 13));
    EXPECT_EQ(SIP_TRUE, pList->AddBody(pMessageBody));

    pMessageBody->SipDelete();

    pMessageBody = new SipMsgBody();
    ASSERT_TRUE(pMessageBody != nullptr);

    EXPECT_EQ(SIP_TRUE, pMessageBody->SetMsgBuffer("This is \0body2", 14));  // '\0' introduces
    EXPECT_EQ(SIP_TRUE, pList->AddBody(pMessageBody));

    pMessageBody->SipDelete();

    memset(aBuffer, 0, BUFFER_SIZE);
    SipBuffer objSipBuffer4(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_TRUE, pList->GetEncodedMessageBody(objSipBuffer4));
    nLen = objSipBuffer4.GetLength();

    nLen = 0;
    memset(aBuffer, 0, BUFFER_SIZE);

    SipBuffer objSipBuffer5(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_TRUE, pList->GetEncodedMessageBody(objSipBuffer5, "unique-boundary-1"));
    nLen = objSipBuffer5.GetLength();

    const SIP_CHAR* pNullCharMsg = "--unique-boundary-1\r\n\
\r\n\
This is body1\r\n\
--unique-boundary-1\r\n\
\r\n\
This is \0body2\r\n\
--unique-boundary-1--\r\n";

    // pNullCharMsg length = pMsg + 1 (extra '\0' character)
    EXPECT_TRUE(memcmp(pNullCharMsg, objSipBuffer5.GetCharBuffer(), SipPf_Strlen(pMsg) + 1) == 0);
    EXPECT_EQ(nLen, SipPf_Strlen(pMsg) + 1);

    pList->SipDelete();
}

TEST_F(SipMsgBodyListTest, DecodeSingleBody)
{
    SipMsgBodyList* pList = new SipMsgBodyList();
    ASSERT_TRUE(pList != nullptr);

    const SIP_CHAR* pSingleBody = "This is a single body,\r\n\
and no headers and boundary present\r\n";
    SIP_INT32 nLen = SipPf_Strlen(pSingleBody);

    EXPECT_EQ(SIP_TRUE, pList->DecodeSingleBody(pSingleBody, pSingleBody + nLen));

    EXPECT_EQ(1, pList->GetMsgBodyCount());

    SipMsgBody* pMessageBody = pList->GetBodyByIndex(0);
    ASSERT_TRUE(pMessageBody != nullptr);

    EXPECT_STREQ(pSingleBody, pMessageBody->GetBuffer());

    pMessageBody->SipDelete();

    pMessageBody = pList->GetBodyByIndex(1);
    ASSERT_TRUE(pMessageBody == nullptr);
}

TEST_F(SipMsgBodyListTest, DecodeMIMEBody)
{
    SipMsgBodyList* pList = new SipMsgBodyList();
    ASSERT_TRUE(pList != nullptr);

    EXPECT_EQ(SIP_FALSE, pList->DecodeMIMEBody(nullptr, nullptr, nullptr));

    const SIP_CHAR* pMsg = "\r\n--unique-boundary\r\n\
Content-Type: application/body1\r\n\
\r\n\
Test body 1\r\n\
--unique-boundary\r\n\
Content-Type: application/body2\r\n\
\r\n\
Test body 2\r\n\
--unique-boundary--\r\n";

    SIP_UINT32 nLen = SipPf_Strlen(pMsg);

    EXPECT_EQ(SIP_TRUE, pList->DecodeMIMEBody(pMsg, pMsg + nLen, "unique-boundary"));

    EXPECT_EQ(2, pList->GetMsgBodyCount());

    SipMsgBody* pMessageBody = pList->GetBodyByIndex(0);
    ASSERT_TRUE(pMessageBody != nullptr);

    EXPECT_STREQ("Test body 1", pMessageBody->GetBuffer());

    pMessageBody->SipDelete();

    pMessageBody = pList->GetBodyByIndex(1);
    ASSERT_TRUE(pMessageBody != nullptr);

    EXPECT_STREQ("Test body 2", pMessageBody->GetBuffer());

    pMessageBody->SipDelete();
    pList->SipDelete();

    /* boundary mismatch, fail */
    pList = new SipMsgBodyList();
    ASSERT_TRUE(pList != nullptr);

    pMsg = "--unique-boundary\r\n\
Content-Type: application/body1\r\n\
\r\n\
Test body 1\r\n\
--unique-boundary\r\n\
Content-Type: application/body2\r\n\
\r\n\
Test body 2\r\n\
--unique-boundary--\r\n";

    nLen = SipPf_Strlen(pMsg);

    EXPECT_EQ(SIP_FALSE, pList->DecodeMIMEBody(pMsg, pMsg + nLen, "mismatch-boundary"));

    pList->SipDelete();

    /* No CRLF present, fail */
    pList = new SipMsgBodyList();
    ASSERT_TRUE(pList != nullptr);

    pMsg = "--unique-boundary";

    nLen = SipPf_Strlen(pMsg);

    EXPECT_EQ(SIP_FALSE, pList->DecodeMIMEBody(pMsg, pMsg + nLen, "unique-boundary"));

    pList->SipDelete();

    pList = new SipMsgBodyList();
    ASSERT_TRUE(pList != nullptr);

    pMsg = "--unique-boundary\r\nContent-Type: text/plain\r\n\r\nIncomplete part";
    nLen = SipPf_Strlen(pMsg);

    EXPECT_EQ(SIP_FALSE, pList->DecodeMIMEBody(pMsg, pMsg + nLen, "unique-boundary"));

    pList->SipDelete();

    pList = new SipMsgBodyList();
    ASSERT_TRUE(pList != nullptr);

    pMsg = "--unique-boundary\r\n--unique-boundary--\r\n";
    nLen = SipPf_Strlen(pMsg);

    EXPECT_EQ(SIP_FALSE, pList->DecodeMIMEBody(pMsg, pMsg + nLen, "unique-boundary"));

    pList->SipDelete();
}

TEST_F(SipMsgBodyListTest, DecodeMIMEBody_BoundarySafety)
{
    SipMsgBodyList* pList = new SipMsgBodyList();
    ASSERT_TRUE(pList != nullptr);
    const SIP_CHAR* pszBoundary = "boundary";
    const SIP_CHAR* pMsg = SIP_NULL;

    // Case 1: Input ends immediately after CRLF (length 2)
    pMsg = "\r\n";
    EXPECT_EQ(SIP_FALSE, pList->DecodeMIMEBody(pMsg, pMsg + 2, pszBoundary));

    // Case 2: Input has only partial boundary marker (length 3)
    pMsg = "\r\n-";
    EXPECT_EQ(SIP_FALSE, pList->DecodeMIMEBody(pMsg, pMsg + 3, pszBoundary));

    // Case 3: Input has consecutive CRLFs but ends before boundary (length 4)
    pMsg = "\r\n\r\n";
    EXPECT_EQ(SIP_FALSE, pList->DecodeMIMEBody(pMsg, pMsg + 4, pszBoundary));

    // Case 4: Incomplete CRLF at the end of SkipConsecutiveCrlf
    pMsg = "\r\n\r";
    EXPECT_EQ(SIP_FALSE, pList->DecodeMIMEBody(pMsg, pMsg + 3, pszBoundary));

    // Case 5: Incomplete CRLF after boundary
    pMsg = "\r\n--boundary\r";
    EXPECT_EQ(SIP_FALSE, pList->DecodeMIMEBody(pMsg, pMsg + 13, pszBoundary));

    // Case 6: No CRLF after boundary
    pMsg = "\r\n--boundary";
    EXPECT_EQ(SIP_FALSE, pList->DecodeMIMEBody(pMsg, pMsg + 12, pszBoundary));

    // Case 7: Incomplete CRLF in headers
    pMsg = "\r\n--boundary\r\nHeader: value\r--boundary--\r\n";
    EXPECT_EQ(SIP_FALSE, pList->DecodeMIMEBody(pMsg, pMsg + SipPf_Strlen(pMsg), pszBoundary));

    // Case 8: Empty input
    pMsg = "";
    EXPECT_EQ(SIP_FALSE, pList->DecodeMIMEBody(pMsg, pMsg, pszBoundary));

    // Case 9: 1 byte input
    pMsg = "-";
    EXPECT_EQ(SIP_FALSE, pList->DecodeMIMEBody(pMsg, pMsg + 1, pszBoundary));

    pList->SipDelete();
}

}  // namespace android

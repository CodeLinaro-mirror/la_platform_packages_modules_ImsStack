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

#include "SipAbnfUtil.h"
#include "msg/SipAddrSpec.h"
#include "msg/SipRequestLine.h"

namespace android
{

class SipRequestLineTest : public ::testing::Test
{
public:
protected:
    virtual void SetUp() override {}

    virtual void TearDown() override {}
};

TEST_F(SipRequestLineTest, CopyConstructor)
{
    SipRequestLine* pRequestLine = new SipRequestLine();
    ASSERT_TRUE(pRequestLine != nullptr);

    pRequestLine->SetSipVersion(SIP_SIPVER);
    pRequestLine->SetMethod("INVITE");

    SipAddrSpec* pSipAddrSpec = new SipAddrSpec();
    ASSERT_TRUE(pSipAddrSpec != nullptr);

    EXPECT_EQ(SIP_TRUE, pSipAddrSpec->Decode("sip:user@host", 13));

    pRequestLine->SetReqUri(pSipAddrSpec);
    pSipAddrSpec->SipDelete();

    pSipAddrSpec = new SipAddrSpec();
    ASSERT_TRUE(pSipAddrSpec != nullptr);

    EXPECT_EQ(SIP_TRUE, pSipAddrSpec->Decode("sip:user@host", 13));

    /* Calling SetReqUri again to verify already set uri is deleted and assigned new uri */
    pRequestLine->SetReqUri(pSipAddrSpec);
    pSipAddrSpec->SipDelete();

    SipRequestLine* pCopyRequestLine = new SipRequestLine(*pRequestLine);
    ASSERT_TRUE(pCopyRequestLine != nullptr);

    pRequestLine->SipDelete();

    pSipAddrSpec = pCopyRequestLine->GetReqUri();
    SipUri* pSipUri = pSipAddrSpec->GetSipUri();
    EXPECT_STREQ("user", pSipUri->GetUser());
    EXPECT_STREQ("host", pSipUri->GetHost());

    pSipUri->SipDelete();
    pSipAddrSpec->SipDelete();
    pCopyRequestLine->SipDelete();
}

TEST_F(SipRequestLineTest, Encode)
{
    const SIP_INT32 BUFFER_SIZE = 4096;
    SIP_CHAR aBuffer[BUFFER_SIZE] = {
            0,
    };

    SipRequestLine* pRequestLine = new SipRequestLine();
    ASSERT_TRUE(pRequestLine != nullptr);

    /* Empty request line, fail */
    SipBuffer objSipBuffer1(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_FALSE, pRequestLine->Encode(objSipBuffer1));

    /* Only method set and no addrspec and sip version, fail */
    pRequestLine->SetMethod("INVITE");
    memset(aBuffer, 0, BUFFER_SIZE);
    SipBuffer objSipBuffer2(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_FALSE, pRequestLine->Encode(objSipBuffer2));

    SipAddrSpec* pSipAddrSpec = new SipAddrSpec();
    ASSERT_TRUE(pSipAddrSpec != nullptr);

    /* method and addrspec present and no sip version, fail */
    pRequestLine->SetReqUri(pSipAddrSpec);
    memset(aBuffer, 0, BUFFER_SIZE);
    SipBuffer objSipBuffer3(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_FALSE, pRequestLine->Encode(objSipBuffer3));

    pRequestLine->SipDelete();

    pSipAddrSpec = new SipAddrSpec();
    ASSERT_TRUE(pSipAddrSpec != nullptr);

    EXPECT_EQ(SIP_TRUE, pSipAddrSpec->Decode("sip:user@host", 13));

    pRequestLine = new SipRequestLine("INVITE", pSipAddrSpec, SIP_SIPVER);
    ASSERT_TRUE(pRequestLine != nullptr);

    /* method, addrspec and sip version present, success */
    memset(aBuffer, 0, BUFFER_SIZE);
    SipBuffer objSipBuffer4(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_TRUE, pRequestLine->Encode(objSipBuffer4));
    EXPECT_STREQ("INVITE sip:user@host SIP/2.0", objSipBuffer4.GetCharBuffer());

    pRequestLine->SipDelete();
}

TEST_F(SipRequestLineTest, Decode)
{
    SipRequestLine* pRequestLine = new SipRequestLine();
    ASSERT_TRUE(pRequestLine != nullptr);

    EXPECT_EQ(SIP_FALSE, pRequestLine->Decode("", 0));

    EXPECT_EQ(SIP_FALSE, pRequestLine->Decode("MESSAGE", 7));

    EXPECT_EQ(SIP_FALSE, pRequestLine->Decode("MESSAGE sip:abcd", 16));

    pRequestLine->SipDelete();

    pRequestLine = new SipRequestLine();
    ASSERT_TRUE(pRequestLine != nullptr);

    EXPECT_EQ(SIP_TRUE, pRequestLine->Decode("MESSAGE sip:abcd SIP/2.0", 24));

    pRequestLine->SipDelete();
}

}  // namespace android

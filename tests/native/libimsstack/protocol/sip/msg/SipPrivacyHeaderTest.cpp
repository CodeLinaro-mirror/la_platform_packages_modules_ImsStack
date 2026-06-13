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

#include "AStringBuffer.h"
#include "msg/SipPrivacyHeader.h"

namespace android
{

class SipPrivacyHeaderTest : public ::testing::Test
{
public:
protected:
    virtual void SetUp() override {}

    virtual void TearDown() override {}
};

TEST_F(SipPrivacyHeaderTest, CopyConstructor)
{
    SipPrivacyHeader* pHeader = reinterpret_cast<SipPrivacyHeader*>(
            SipPrivacyHeader::GetNewObj(SipHeaderBase::PRIVACY, nullptr));
    ASSERT_TRUE(pHeader != nullptr);

    EXPECT_EQ(SIP_TRUE, pHeader->AddPrivacy("id"));

    SipPrivacyHeader* pCopyHeader = reinterpret_cast<SipPrivacyHeader*>(
            SipPrivacyHeader::GetNewObj(SipHeaderBase::PRIVACY, pHeader));
    ASSERT_TRUE(pCopyHeader != nullptr);

    pHeader->SipDelete();

    pCopyHeader->SipDelete();
}

TEST_F(SipPrivacyHeaderTest, IsValidHeader)
{
    SipPrivacyHeader* pHeader = reinterpret_cast<SipPrivacyHeader*>(
            SipPrivacyHeader::GetNewObj(SipHeaderBase::PRIVACY, nullptr));
    ASSERT_TRUE(pHeader != nullptr);

    /* empty Privacy not allowed */
    EXPECT_EQ(SIP_FALSE, pHeader->IsValidHeader());

    /* Add Privacy value */
    EXPECT_EQ(SIP_TRUE, pHeader->AddPrivacy("user"));
    EXPECT_EQ(SIP_TRUE, pHeader->IsValidHeader());
    pHeader->SipDelete();
}

TEST_F(SipPrivacyHeaderTest, AddPrivacy)
{
    SipPrivacyHeader* pHeader = reinterpret_cast<SipPrivacyHeader*>(
            SipPrivacyHeader::GetNewObj(SipHeaderBase::PRIVACY, nullptr));
    ASSERT_TRUE(pHeader != nullptr);

    /* empty PRIVACY not allowed */
    EXPECT_EQ(SIP_FALSE, pHeader->AddPrivacy(SIP_NULL));

    /* Add Privacy value */
    EXPECT_EQ(SIP_TRUE, pHeader->AddPrivacy("none"));

    pHeader->SipDelete();
}

TEST_F(SipPrivacyHeaderTest, EncodeHdr)
{
    const SIP_INT32 BUFFER_SIZE = 4096;
    SIP_CHAR aBuffer[BUFFER_SIZE] = {
            0,
    };

    SipPrivacyHeader* pHeader = reinterpret_cast<SipPrivacyHeader*>(
            SipPrivacyHeader::GetNewObj(SipHeaderBase::PRIVACY, nullptr));
    ASSERT_TRUE(pHeader != nullptr);

    /* Empty privacy value not allowed */
    SipBuffer objSipBuffer1(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_FALSE, pHeader->Encode(objSipBuffer1));

    /* Encode valid value */
    EXPECT_EQ(SIP_TRUE, pHeader->AddPrivacy("user"));
    EXPECT_EQ(SIP_TRUE, pHeader->Encode(objSipBuffer1));

    EXPECT_STREQ("user", objSipBuffer1.GetCharBuffer());
    pHeader->SipDelete();

    pHeader = reinterpret_cast<SipPrivacyHeader*>(
            SipPrivacyHeader::GetNewObj(SipHeaderBase::PRIVACY, nullptr));
    ASSERT_TRUE(pHeader != nullptr);

    EXPECT_EQ(SIP_TRUE, pHeader->AddPrivacy("id"));
    EXPECT_EQ(SIP_TRUE, pHeader->AddPrivacy("session"));
    memset(aBuffer, 0, BUFFER_SIZE);
    SipBuffer objSipBuffer2(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_TRUE, pHeader->Encode(objSipBuffer2));
    EXPECT_STREQ("id;session", objSipBuffer2.GetCharBuffer());

    pHeader->SipDelete();
}

TEST_F(SipPrivacyHeaderTest, Encode)
{
    AStringBuffer objBuffer(512);

    SipPrivacyHeader* pHeader = reinterpret_cast<SipPrivacyHeader*>(
            SipPrivacyHeader::GetNewObj(SipHeaderBase::PRIVACY, nullptr));
    ASSERT_TRUE(pHeader != nullptr);

    /* Empty privacy value not allowed */
    EXPECT_EQ(SIP_FALSE, pHeader->Encode(objBuffer, SIP_TRUE));

    /* Encode valid value */
    EXPECT_EQ(SIP_TRUE, pHeader->AddPrivacy("user"));
    EXPECT_EQ(SIP_TRUE, pHeader->Encode(objBuffer, SIP_TRUE));
    EXPECT_STREQ("user", objBuffer.GetCharString());
    pHeader->SipDelete();

    pHeader = reinterpret_cast<SipPrivacyHeader*>(
            SipPrivacyHeader::GetNewObj(SipHeaderBase::PRIVACY, nullptr));
    ASSERT_TRUE(pHeader != nullptr);
    objBuffer = AString::ConstNull();

    EXPECT_EQ(SIP_TRUE, pHeader->AddPrivacy("id"));
    EXPECT_EQ(SIP_TRUE, pHeader->AddPrivacy("session"));
    EXPECT_EQ(SIP_TRUE, pHeader->Encode(objBuffer, SIP_TRUE));
    EXPECT_STREQ("id;session", objBuffer.GetCharString());

    pHeader->SipDelete();
}

TEST_F(SipPrivacyHeaderTest, Decode)
{
    SipPrivacyHeader* pHeader = reinterpret_cast<SipPrivacyHeader*>(
            SipPrivacyHeader::GetNewObj(SipHeaderBase::PRIVACY, nullptr));
    ASSERT_TRUE(pHeader != nullptr);

    /* Empty header not allowed for privacy*/
    EXPECT_EQ(SIP_FALSE, pHeader->Decode(SIP_NULL, 0));

    /* Empty value after ; not allowed for privacy*/
    EXPECT_EQ(SIP_FALSE, pHeader->Decode("user;", 5));
    pHeader->SipDelete();

    pHeader = reinterpret_cast<SipPrivacyHeader*>(
            SipPrivacyHeader::GetNewObj(SipHeaderBase::PRIVACY, nullptr));
    /* Decode ; value */
    EXPECT_EQ(SIP_TRUE, pHeader->Decode(";", 1));
    const SIP_INT32 BUFFER_SIZE = 4096;
    SIP_CHAR aBuffer[BUFFER_SIZE] = {
            0,
    };
    memset(aBuffer, 0, BUFFER_SIZE);
    SipBuffer objSipBuffer1(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_FALSE, pHeader->Encode(objSipBuffer1));
    pHeader->SipDelete();

    pHeader = reinterpret_cast<SipPrivacyHeader*>(
            SipPrivacyHeader::GetNewObj(SipHeaderBase::PRIVACY, nullptr));

    /* Decode valid value */
    EXPECT_EQ(SIP_TRUE, pHeader->Decode("history", 7));
    memset(aBuffer, 0, BUFFER_SIZE);
    SipBuffer objSipBuffer2(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_TRUE, pHeader->Encode(objSipBuffer2));
    EXPECT_STREQ("history", objSipBuffer2.GetCharBuffer());
    pHeader->SipDelete();

    pHeader = reinterpret_cast<SipPrivacyHeader*>(
            SipPrivacyHeader::GetNewObj(SipHeaderBase::PRIVACY, nullptr));
    /* Decode more than one value */
    EXPECT_EQ(SIP_TRUE, pHeader->Decode("user;header;id", 14));
    memset(aBuffer, 0, BUFFER_SIZE);
    SipBuffer objSipBuffer3(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_TRUE, pHeader->Encode(objSipBuffer3));
    EXPECT_STREQ("user;header;id", objSipBuffer3.GetCharBuffer());
    pHeader->SipDelete();
}

}  // namespace android

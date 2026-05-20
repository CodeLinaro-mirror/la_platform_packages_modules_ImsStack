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
#include "msg/SipWarningHeader.h"

namespace android
{

class SipWarningHeaderTest : public ::testing::Test
{
protected:
    virtual void SetUp() override {}

    virtual void TearDown() override {}

    void VerifyWarningEncode(SipWarningHeader* pHeader, const SIP_CHAR* pszExpected)
    {
        const SIP_INT32 BUFFER_SIZE = 256;
        SIP_CHAR aBuffer[BUFFER_SIZE] = {0};

        SipBuffer objSipBuffer(aBuffer, BUFFER_SIZE);
        EXPECT_EQ(SIP_TRUE, pHeader->Encode(objSipBuffer));
        EXPECT_STREQ(pszExpected, objSipBuffer.GetCharBuffer());

        AStringBuffer objValue(256);
        EXPECT_EQ(SIP_TRUE, pHeader->Encode(objValue, SIP_TRUE));
        EXPECT_STREQ(pszExpected, objValue.GetCharString());
    }
};

TEST_F(SipWarningHeaderTest, Encode)
{
    SipWarningHeader* pHeader = reinterpret_cast<SipWarningHeader*>(
            SipWarningHeader::GetNewObj(SipHeaderBase::WARNING, nullptr));
    ASSERT_TRUE(pHeader != nullptr);

    const SIP_INT32 BUFFER_SIZE = 256;
    SIP_CHAR aBuffer[BUFFER_SIZE] = {0};

    SipBuffer objSipBuffer1(aBuffer, BUFFER_SIZE);
    AStringBuffer objValue(256);

    EXPECT_EQ(SIP_FALSE, pHeader->Encode(objSipBuffer1));
    EXPECT_EQ(SIP_FALSE, pHeader->Encode(objValue, SIP_FALSE));

    pHeader->SetWarnCode(99);
    memset(aBuffer, 0, BUFFER_SIZE);
    SipBuffer objSipBuffer2(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_FALSE, pHeader->Encode(objSipBuffer2));
    EXPECT_EQ(SIP_FALSE, pHeader->Encode(objValue, SIP_FALSE));

    pHeader->SetWarnCode(1000);
    memset(aBuffer, 0, BUFFER_SIZE);
    SipBuffer objSipBuffer3(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_FALSE, pHeader->Encode(objSipBuffer3));
    EXPECT_EQ(SIP_FALSE, pHeader->Encode(objValue, SIP_FALSE));

    pHeader->SetWarnCode(300);
    memset(aBuffer, 0, BUFFER_SIZE);
    SipBuffer objSipBuffer4(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_FALSE, pHeader->Encode(objSipBuffer4));
    EXPECT_EQ(SIP_FALSE, pHeader->Encode(objValue, SIP_FALSE));

    pHeader->SetWarnAgent("Warn-Agent");
    memset(aBuffer, 0, BUFFER_SIZE);
    SipBuffer objSipBuffer5(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_FALSE, pHeader->Encode(objSipBuffer5));
    EXPECT_EQ(SIP_FALSE, pHeader->Encode(objValue, SIP_FALSE));

    pHeader->SetWarnText("\"Warn-Text\"");
    VerifyWarningEncode(pHeader, "300 Warn-Agent \"Warn-Text\"");
    pHeader->SipDelete();

    pHeader = reinterpret_cast<SipWarningHeader*>(
            SipWarningHeader::GetNewObj(SipHeaderBase::WARNING, nullptr));
    ASSERT_TRUE(pHeader != nullptr);

    pHeader->SetWarnCode(300);
    pHeader->SetWarnAgent("Warn-Agent");
    pHeader->SetWarnText("\"Warn Text\"");
    VerifyWarningEncode(pHeader, "300 Warn-Agent \"Warn Text\"");

    pHeader->SetWarnText("Warn Text");
    VerifyWarningEncode(pHeader, "300 Warn-Agent \"Warn Text\"");

    pHeader->SetWarnText("W");
    VerifyWarningEncode(pHeader, "300 Warn-Agent \"W\"");

    pHeader->SetWarnText("");
    VerifyWarningEncode(pHeader, "300 Warn-Agent \"\"");

    pHeader->SetWarnText(SIP_NULL);
    VerifyWarningEncode(pHeader, "300 Warn-Agent \"\"");

    pHeader->SipDelete();
}

TEST_F(SipWarningHeaderTest, Decode)
{
    SipWarningHeader* pHeader = reinterpret_cast<SipWarningHeader*>(
            SipWarningHeader::GetNewObj(SipHeaderBase::WARNING, nullptr));
    ASSERT_TRUE(pHeader != nullptr);

    EXPECT_EQ(SIP_FALSE, pHeader->Decode("", 0));

    EXPECT_EQ(SIP_FALSE, pHeader->Decode("no-delimiter-space", 18));

    pHeader->SipDelete();

    pHeader = reinterpret_cast<SipWarningHeader*>(
            SipWarningHeader::GetNewObj(SipHeaderBase::WARNING, nullptr));
    ASSERT_TRUE(pHeader != nullptr);

    EXPECT_EQ(SIP_FALSE, pHeader->Decode("99 code-less-than-3digit", 24));

    pHeader->SipDelete();

    pHeader = reinterpret_cast<SipWarningHeader*>(
            SipWarningHeader::GetNewObj(SipHeaderBase::WARNING, nullptr));
    ASSERT_TRUE(pHeader != nullptr);

    EXPECT_EQ(SIP_FALSE, pHeader->Decode("1234 code-more-than-3digit", 26));

    pHeader->SipDelete();

    pHeader = reinterpret_cast<SipWarningHeader*>(
            SipWarningHeader::GetNewObj(SipHeaderBase::WARNING, nullptr));
    ASSERT_TRUE(pHeader != nullptr);

    EXPECT_EQ(SIP_FALSE, pHeader->Decode("301 no-warn-text", 16));

    pHeader->SipDelete();

    pHeader = reinterpret_cast<SipWarningHeader*>(
            SipWarningHeader::GetNewObj(SipHeaderBase::WARNING, nullptr));
    ASSERT_TRUE(pHeader != nullptr);

    EXPECT_EQ(SIP_FALSE, pHeader->Decode("301 warn-agent wrong-warn-test", 30));

    pHeader->SipDelete();

    pHeader = reinterpret_cast<SipWarningHeader*>(
            SipWarningHeader::GetNewObj(SipHeaderBase::WARNING, nullptr));
    ASSERT_TRUE(pHeader != nullptr);

    EXPECT_EQ(SIP_FALSE, pHeader->Decode("301 warn-agent \"wrong-warn-test", 31));

    pHeader->SipDelete();

    pHeader = reinterpret_cast<SipWarningHeader*>(
            SipWarningHeader::GetNewObj(SipHeaderBase::WARNING, nullptr));
    ASSERT_TRUE(pHeader != nullptr);

    EXPECT_EQ(SIP_FALSE, pHeader->Decode("301 warn-agent wrong-warn-test\"", 31));

    pHeader->SipDelete();

    pHeader = reinterpret_cast<SipWarningHeader*>(
            SipWarningHeader::GetNewObj(SipHeaderBase::WARNING, nullptr));
    ASSERT_TRUE(pHeader != nullptr);

    EXPECT_EQ(SIP_TRUE, pHeader->Decode("301 warn-agent \"warn-text\"", 26));

    EXPECT_EQ(301, pHeader->GetWarnCode());
    EXPECT_STREQ("warn-agent", pHeader->GetWarnAgent());
    EXPECT_STREQ("\"warn-text\"", pHeader->GetWarnText());

    pHeader->SipDelete();
}

}  // namespace android

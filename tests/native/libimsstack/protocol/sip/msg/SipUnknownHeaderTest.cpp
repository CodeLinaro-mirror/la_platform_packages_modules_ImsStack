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
#include "msg/SipHeaders.h"
#include "msg/SipUnknownHeader.h"

namespace android
{

class SipUnknownHeaderTest : public ::testing::Test
{
public:
protected:
    virtual void SetUp() override {}

    virtual void TearDown() override {}
};

TEST_F(SipUnknownHeaderTest, Constructor)
{
    SipUnknownHeader* pUnknownHeader = new SipUnknownHeader();
    ASSERT_TRUE(pUnknownHeader != nullptr);

    pUnknownHeader->SetHdrType(SipHeaderBase::UNKNOWN);
    EXPECT_EQ(SipHeaderBase::UNKNOWN, pUnknownHeader->GetHdrType());

    pUnknownHeader->SipDelete();
}
TEST_F(SipUnknownHeaderTest, Encode)
{
    const SIP_INT32 BUFFER_SIZE = 4096;
    SIP_CHAR aBuffer[BUFFER_SIZE] = {
            0,
    };

    AStringBuffer objBuffer(256);

    SipUnknownHeader* pUnknownHeader = reinterpret_cast<SipUnknownHeader*>(
            SipHeaders::CreateCoreHdrObj(SipHeaderBase::UNKNOWN));
    ASSERT_TRUE(pUnknownHeader != nullptr);

    pUnknownHeader->SetHeaderValue("UnknownHeaderValue");
    SipBuffer objSipBuffer1(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_FALSE, pUnknownHeader->Encode(objSipBuffer1));
    EXPECT_EQ(SIP_FALSE, pUnknownHeader->Encode(objBuffer, SIP_FALSE));
    EXPECT_EQ(SIP_FALSE, pUnknownHeader->IsValidHeader());

    pUnknownHeader->SetHeaderName("UnknownHeaderName");
    memset(aBuffer, 0, BUFFER_SIZE);
    SipBuffer objSipBuffer2(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_TRUE, pUnknownHeader->Encode(objSipBuffer2));
    EXPECT_EQ(SIP_TRUE, pUnknownHeader->Encode(objBuffer, SIP_FALSE));
    EXPECT_STREQ("UnknownHeaderName: UnknownHeaderValue", objSipBuffer2.GetCharBuffer());
    EXPECT_STREQ("UnknownHeaderName: UnknownHeaderValue", objBuffer.GetCharString());
    pUnknownHeader->SipDelete();
    memset(aBuffer, 0, BUFFER_SIZE);
    objBuffer = AString::ConstNull();

    pUnknownHeader =
            static_cast<SipUnknownHeader*>(SipHeaders::CreateCoreHdrObj(SipHeaderBase::UNKNOWN));
    ASSERT_TRUE(pUnknownHeader != nullptr);
    pUnknownHeader->SetHeaderName("UnknownHeaderName");
    memset(aBuffer, 0, BUFFER_SIZE);
    SipBuffer objSipBuffer3(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_TRUE, pUnknownHeader->Encode(objSipBuffer3));
    EXPECT_EQ(SIP_TRUE, pUnknownHeader->Encode(objBuffer, SIP_TRUE));
    EXPECT_STREQ("UnknownHeaderName: ", objSipBuffer3.GetCharBuffer());
    EXPECT_STREQ("UnknownHeaderName: ", objBuffer.GetCharString());
    pUnknownHeader->SipDelete();
}

}  // namespace android

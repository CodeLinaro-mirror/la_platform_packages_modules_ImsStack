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
#include "msg/SipDateHeader.h"
#include "platform/SipString.h"

namespace android
{

class SipDateHeaderTest : public ::testing::Test
{
public:
protected:
    virtual void SetUp() override {}

    virtual void TearDown() override {}
};

TEST_F(SipDateHeaderTest, Encode)
{
    SipDateHeader* pHeader =
            static_cast<SipDateHeader*>(SipDateHeader::GetNewObj(SipHeaderBase::DATE, nullptr));
    ASSERT_TRUE(pHeader != nullptr);

    const SIP_INT32 BUFFER_SIZE = 256;
    SIP_CHAR aBuffer[BUFFER_SIZE] = {
            0,
    };

    AStringBuffer objValue(256);

    EXPECT_EQ(SIP_FALSE, pHeader->Encode(objValue, SIP_FALSE));

    SipBuffer objSipBuffer1(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_FALSE, pHeader->Encode(objSipBuffer1));

    pHeader->SetDate(35);
    EXPECT_EQ(SIP_FALSE, pHeader->Encode(objValue, SIP_FALSE));
    memset(aBuffer, 0, BUFFER_SIZE);
    SipBuffer objSipBuffer2(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_FALSE, pHeader->Encode(objSipBuffer2));

    pHeader->SetDate(25);

    objValue = AString::ConstNull();

    pHeader->SetMonth(SipDateHeader::UNKNOWN_MONTH);
    objValue = AString::ConstNull();
    EXPECT_EQ(SIP_FALSE, pHeader->Encode(objValue, SIP_FALSE));

    pHeader->SetMonth(SipDateHeader::JANUARY);
    memset(aBuffer, 0, BUFFER_SIZE);
    SipBuffer objSipBuffer3(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_FALSE, pHeader->Encode(objSipBuffer3));

    objValue = AString::ConstNull();

    pHeader->SetYear(999);
    EXPECT_EQ(SIP_FALSE, pHeader->Encode(objValue, SIP_FALSE));
    memset(aBuffer, 0, BUFFER_SIZE);
    SipBuffer objSipBuffer4(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_FALSE, pHeader->Encode(objSipBuffer4));

    pHeader->SetYear(2050);

    objValue = AString::ConstNull();

    pHeader->SetWkDay(SipDateHeader::UNKNOWN_DAY);
    EXPECT_EQ(SIP_FALSE, pHeader->Encode(objValue, SIP_FALSE));

    pHeader->SetWkDay(SipDateHeader::MONDAY);
    memset(aBuffer, 0, BUFFER_SIZE);
    SipBuffer objSipBuffer5(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_TRUE, pHeader->Encode(objSipBuffer5));

    EXPECT_EQ(SIP_TRUE, pHeader->Encode(objValue, SIP_FALSE));

    EXPECT_STREQ("Mon, 25 Jan 2050 00:00:00 GMT", objValue.GetCharString());
    EXPECT_STREQ("Mon, 25 Jan 2050 00:00:00 GMT", objSipBuffer5.GetCharBuffer());

    objValue = AString::ConstNull();

    pHeader->SetHour(24);
    pHeader->SetMinute(60);
    pHeader->SetSecond(62);
    objValue = AString::ConstNull();
    EXPECT_EQ(SIP_TRUE, pHeader->Encode(objValue, SIP_FALSE));
    EXPECT_STREQ("Mon, 25 Jan 2050 00:00:00 GMT", objValue.GetCharString());

    pHeader->SetMinute(45);
    pHeader->SetHour(21);
    pHeader->SetSecond(30);

    memset(aBuffer, 0, BUFFER_SIZE);
    SipBuffer objSipBuffer6(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_TRUE, pHeader->Encode(objSipBuffer6));

    EXPECT_STREQ("Mon, 25 Jan 2050 21:45:30 GMT", objSipBuffer6.GetCharBuffer());

    pHeader->SipDelete();
}

TEST_F(SipDateHeaderTest, Decode)
{
    SipDateHeader* pHeader =
            static_cast<SipDateHeader*>(SipDateHeader::GetNewObj(SipHeaderBase::DATE, nullptr));
    ASSERT_TRUE(pHeader != nullptr);

    EXPECT_EQ(SIP_FALSE, pHeader->Decode("", 0));

    /* Only month present, fail */
    EXPECT_EQ(SIP_FALSE, pHeader->Decode("Mon", 3));
    pHeader->SipDelete();

    pHeader = static_cast<SipDateHeader*>(SipDateHeader::GetNewObj(SipHeaderBase::DATE, nullptr));
    ASSERT_TRUE(pHeader != nullptr);

    /* Only month and date present, fail */
    EXPECT_EQ(SIP_FALSE, pHeader->Decode("Mon, 25", 7));
    pHeader->SipDelete();

    pHeader = static_cast<SipDateHeader*>(SipDateHeader::GetNewObj(SipHeaderBase::DATE, nullptr));
    ASSERT_TRUE(pHeader != nullptr);

    /* Only month, date and month present, fail */
    EXPECT_EQ(SIP_FALSE, pHeader->Decode("Tue, 25 Jan ", 12));
    pHeader->SipDelete();

    pHeader = static_cast<SipDateHeader*>(SipDateHeader::GetNewObj(SipHeaderBase::DATE, nullptr));
    ASSERT_TRUE(pHeader != nullptr);

    /* time missing, fail */
    EXPECT_EQ(SIP_FALSE, pHeader->Decode("Wed, 25 Feb 2050", 16));
    pHeader->SipDelete();

    pHeader = static_cast<SipDateHeader*>(SipDateHeader::GetNewObj(SipHeaderBase::DATE, nullptr));
    ASSERT_TRUE(pHeader != nullptr);

    /* minutes and seconds missing, fail */
    EXPECT_EQ(SIP_FALSE, pHeader->Decode("Thu, 25 Mar 2050 21", 19));
    pHeader->SipDelete();

    pHeader = static_cast<SipDateHeader*>(SipDateHeader::GetNewObj(SipHeaderBase::DATE, nullptr));
    ASSERT_TRUE(pHeader != nullptr);

    /* seconds missing, fail */
    EXPECT_EQ(SIP_FALSE, pHeader->Decode("Fri, 25 Apr 2050 21:45", 22));
    pHeader->SipDelete();

    pHeader = static_cast<SipDateHeader*>(SipDateHeader::GetNewObj(SipHeaderBase::DATE, nullptr));
    ASSERT_TRUE(pHeader != nullptr);

    /* time zone GMT missinf, fail */
    EXPECT_EQ(SIP_FALSE, pHeader->Decode("Sat, 25 May 2050 21:45:30", 25));
    pHeader->SipDelete();

    pHeader = static_cast<SipDateHeader*>(SipDateHeader::GetNewObj(SipHeaderBase::DATE, nullptr));
    ASSERT_TRUE(pHeader != nullptr);

    /* Timezone other than GMT, fail */
    EXPECT_EQ(SIP_FALSE, pHeader->Decode("Sun, 25 Jun 2050 21:45:30 IST", 29));
    pHeader->SipDelete();

    pHeader = static_cast<SipDateHeader*>(SipDateHeader::GetNewObj(SipHeaderBase::DATE, nullptr));
    ASSERT_TRUE(pHeader != nullptr);

    /* Invalid weekday, fail */
    EXPECT_EQ(SIP_FALSE, pHeader->Decode("Son, 25 Jul 2050 21:45:30 GMT", 29));
    pHeader->SipDelete();

    pHeader = static_cast<SipDateHeader*>(SipDateHeader::GetNewObj(SipHeaderBase::DATE, nullptr));
    ASSERT_TRUE(pHeader != nullptr);

    /* Invalid weekday, fail */
    EXPECT_EQ(SIP_FALSE, pHeader->Decode("Min, 25 Jul 2050 21:45:30 GMT", 29));
    pHeader->SipDelete();

    pHeader = static_cast<SipDateHeader*>(SipDateHeader::GetNewObj(SipHeaderBase::DATE, nullptr));
    ASSERT_TRUE(pHeader != nullptr);

    /* Invalid weekday, fail */
    EXPECT_EQ(SIP_FALSE, pHeader->Decode("Teu, 25 Jul 2050 21:45:30 GMT", 29));
    pHeader->SipDelete();

    pHeader = static_cast<SipDateHeader*>(SipDateHeader::GetNewObj(SipHeaderBase::DATE, nullptr));
    ASSERT_TRUE(pHeader != nullptr);

    /* Invalid weekday, fail */
    EXPECT_EQ(SIP_FALSE, pHeader->Decode("Win, 25 Jul 2050 21:45:30 GMT", 29));
    pHeader->SipDelete();

    pHeader = static_cast<SipDateHeader*>(SipDateHeader::GetNewObj(SipHeaderBase::DATE, nullptr));
    ASSERT_TRUE(pHeader != nullptr);

    /* Invalid weekday, fail */
    EXPECT_EQ(SIP_FALSE, pHeader->Decode("Fir, 25 Jul 2050 21:45:30 GMT", 29));
    pHeader->SipDelete();

    pHeader = static_cast<SipDateHeader*>(SipDateHeader::GetNewObj(SipHeaderBase::DATE, nullptr));
    ASSERT_TRUE(pHeader != nullptr);

    /* invalid month, fail */
    EXPECT_EQ(SIP_FALSE, pHeader->Decode("Mon, 25 Aal 2050 21:45:30 GMT", 29));
    pHeader->SipDelete();

    pHeader = static_cast<SipDateHeader*>(SipDateHeader::GetNewObj(SipHeaderBase::DATE, nullptr));
    ASSERT_TRUE(pHeader != nullptr);

    /* invalid year, fail */
    EXPECT_EQ(SIP_FALSE, pHeader->Decode("Tue, 25 Aug 999 21:45:30 GMT", 28));
    pHeader->SipDelete();

    pHeader = static_cast<SipDateHeader*>(SipDateHeader::GetNewObj(SipHeaderBase::DATE, nullptr));
    ASSERT_TRUE(pHeader != nullptr);

    /* invalid date & year, fail */
    EXPECT_EQ(SIP_FALSE,
            pHeader->Decode("Tue, 9999999999 Aug 9999999999 21:45:30 GMT",
                    SipPf_Strlen("Tue, 9999999999 Aug 9999999999 21:45:30 GMT")));
    pHeader->SipDelete();

    pHeader = static_cast<SipDateHeader*>(SipDateHeader::GetNewObj(SipHeaderBase::DATE, nullptr));
    ASSERT_TRUE(pHeader != nullptr);

    /* Invalid hour, fail */
    EXPECT_EQ(SIP_FALSE, pHeader->Decode("Wed, 25 Sep 2050 25:45:30 GMT", 29));
    pHeader->SipDelete();

    pHeader = static_cast<SipDateHeader*>(SipDateHeader::GetNewObj(SipHeaderBase::DATE, nullptr));
    ASSERT_TRUE(pHeader != nullptr);

    /* Invalid minutes, fail */
    EXPECT_EQ(SIP_FALSE, pHeader->Decode("Thu, 25 Oct 2050 21:64:30 GMT", 29));
    pHeader->SipDelete();

    pHeader = static_cast<SipDateHeader*>(SipDateHeader::GetNewObj(SipHeaderBase::DATE, nullptr));
    ASSERT_TRUE(pHeader != nullptr);

    /* Invalid seconds, fail */
    EXPECT_EQ(SIP_FALSE, pHeader->Decode("Fri, 25 Nov 2050 21:45:70 GMT", 29));
    pHeader->SipDelete();

    pHeader = static_cast<SipDateHeader*>(SipDateHeader::GetNewObj(SipHeaderBase::DATE, nullptr));
    ASSERT_TRUE(pHeader != nullptr);

    EXPECT_EQ(SIP_TRUE, pHeader->Decode("Sat, 25 Dec 2050 21:45:30 GMT", 29));

    EXPECT_EQ(25, pHeader->GetDate());
    EXPECT_EQ(SipDateHeader::DECEMBER, pHeader->GetMonth());
    EXPECT_EQ(2050, pHeader->GetYear());
    EXPECT_EQ(21, pHeader->GetHour());
    EXPECT_EQ(45, pHeader->GetMinute());
    EXPECT_EQ(30, pHeader->GetSecond());
    EXPECT_EQ(SipDateHeader::SATURDAY, pHeader->GetWkDay());

    SipDateHeader* pCopyHeader =
            static_cast<SipDateHeader*>(SipDateHeader::GetNewObj(SipHeaderBase::DATE, pHeader));
    ASSERT_TRUE(pCopyHeader != nullptr);

    pHeader->SipDelete();

    AStringBuffer objValue(256);

    EXPECT_EQ(SIP_TRUE, pCopyHeader->Encode(objValue, SIP_FALSE));

    EXPECT_STREQ("Sat, 25 Dec 2050 21:45:30 GMT", objValue.GetCharString());

    pCopyHeader->SipDelete();
}

}  // namespace android
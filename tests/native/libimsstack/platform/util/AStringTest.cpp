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

#include "AString.h"
#include "ImsLib.h"

#define STR_IMS_LLONG_MIN  "-9223372036854775808"
#define STR_IMS_LLONG_MAX  "9223372036854775807"
#define STR_IMS_ULLONG_MAX "18446744073709551615"

namespace android
{

class AStringTest : public ::testing::Test
{
};

TEST_F(AStringTest, SetNumber_Int64)
{
    AString str;

    // Positive
    str.SetNumber(static_cast<IMS_SINT64>(123456789));
    EXPECT_STREQ(str.GetStr(), "123456789");

    // Negative
    str.SetNumber(static_cast<IMS_SINT64>(-123456789));
    EXPECT_STREQ(str.GetStr(), "-123456789");

    // Zero
    str.SetNumber(static_cast<IMS_SINT64>(0));
    EXPECT_STREQ(str.GetStr(), "0");

    // Min value
    str.SetNumber(static_cast<IMS_SINT64>(IMS_LLONG_MIN));
    EXPECT_STREQ(str.GetStr(), STR_IMS_LLONG_MIN);

    // Max value
    str.SetNumber(static_cast<IMS_SINT64>(IMS_LLONG_MAX));
    EXPECT_STREQ(str.GetStr(), STR_IMS_LLONG_MAX);
}

TEST_F(AStringTest, SetNumber_WithBase)
{
    AString str;

    str.SetNumber(static_cast<IMS_SINT64>(-255), 16);
    EXPECT_STREQ(str.MakeLower().GetStr(), "ffffffffffffff01");

    str.SetNumber(static_cast<IMS_SINT64>(-255), 10);
    EXPECT_STREQ(str.GetStr(), "-255");

    str.SetNumber(static_cast<IMS_SINT64>(-255), 2);
    EXPECT_STREQ(str.GetStr(), "1111111111111111111111111111111111111111111111111111111100000001");
}

TEST_F(AStringTest, ToInt64)
{
    IMS_BOOL bOk = IMS_FALSE;

    // Positive
    EXPECT_EQ(AString("123456789").ToInt64(&bOk), 123456789);
    EXPECT_TRUE(bOk);

    // Negative
    EXPECT_EQ(AString("-123456789").ToInt64(&bOk), -123456789);
    EXPECT_TRUE(bOk);

    // Min value
    EXPECT_EQ(AString(STR_IMS_LLONG_MIN).ToInt64(&bOk), IMS_LLONG_MIN);
    EXPECT_TRUE(bOk);
}

TEST_F(AStringTest, ToUInt64)
{
    IMS_BOOL bOk = IMS_FALSE;

    // Positive
    EXPECT_EQ(AString("123456789").ToUInt64(&bOk), 123456789);
    EXPECT_TRUE(bOk);

    // Max value
    EXPECT_EQ(AString(STR_IMS_ULLONG_MAX).ToUInt64(&bOk), IMS_ULLONG_MAX);
    EXPECT_TRUE(bOk);

    // Negative: undefined and returns 0
    EXPECT_EQ(AString("-1").ToUInt64(&bOk), 0);
    EXPECT_FALSE(bOk);
}

TEST_F(AStringTest, AppendWithLength)
{
    AString str("Hello");
    str.Append(" World!!!", 6);
    EXPECT_STREQ(str.GetStr(), "Hello World");
    EXPECT_EQ(str.GetLength(), 11);
}

TEST_F(AStringTest, Replace_Overflow)
{
    // Create a string of 1023 'a's to fill the match buffer in one iteration
    AString str(1023, 'a');
    AString strOld("a");
    // Create a 2.1MB string of 'b's
    AString strNew(2100000, 'b');

    // nNumOfMatch = 1023
    // nNewSize - nOldSize = 2100000 - 1 = 2099999
    // 1023 * 2099999 = 2,148,298,977 (overflows IMS_SINT32)

    AString strCopy = str;
    str.Replace(strOld, strNew);

    // Should return unchanged due to overflow detection
    EXPECT_EQ(str, strCopy);
}

TEST_F(AStringTest, Insert_Overflow)
{
    AString str("Hello");
    AString strInsert("World");

    // nOffset = IMS_INT_MAX - 2
    // nCount = 5 (length of "World")
    // IMS_MAX(nOffset, nOldLen) + nCount = (IMS_INT_MAX - 2) + 5 = IMS_INT_MAX + 3 (overflow)

    AString strCopy = str;
    str.Insert(IMS_INT_MAX - 2, strInsert);

    // Should return unchanged due to overflow detection
    EXPECT_EQ(str, strCopy);
}

TEST_F(AStringTest, ToBase64_Basic)
{
    AString str("Hello World");
    AString strBase64 = str.ToBase64();
    EXPECT_STREQ(strBase64.GetStr(), "SGVsbG8gV29ybGQ=");
}

TEST_F(AStringTest, FromBase64_Basic)
{
    AString strBase64("SGVsbG8gV29ybGQ=");
    AString str = AString::FromBase64(strBase64);
    EXPECT_STREQ(str.GetStr(), "Hello World");
}

TEST_F(AStringTest, ToUtf8_Basic)
{
    AString str("Hello World");
    AString strUtf8 = str.ToUtf8();
    EXPECT_STREQ(strUtf8.GetStr(), "Hello World");
}

TEST_F(AStringTest, ToUtf8_Extended)
{
    // Char 0x80 (128) -> UTF-8: 0xC2 0x80
    const IMS_CHAR acInput[] = {static_cast<IMS_CHAR>(0x80), '\0'};
    AString str(acInput);
    AString strUtf8 = str.ToUtf8();

    EXPECT_EQ(strUtf8.GetLength(), 2);
    EXPECT_EQ(static_cast<IMS_UCHAR>(strUtf8[0]), 0xC2);
    EXPECT_EQ(static_cast<IMS_UCHAR>(strUtf8[1]), 0x80);
}

}  // namespace android

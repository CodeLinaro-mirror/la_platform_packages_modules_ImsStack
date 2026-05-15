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

#include "ByteArray.h"
#include "ImsIsim.h"

namespace android
{

TEST(ImsIsimTest, IsValidAuthResponse_EmptyResponse)
{
    ByteArray objEmpty;
    EXPECT_FALSE(ImsIsim::IsValidAuthResponse(objEmpty));
}

TEST(ImsIsimTest, IsValidAuthResponse_InvalidTag)
{
    const IMS_BYTE byData[] = {0x00};
    ByteArray objBa(byData, sizeof(byData));
    EXPECT_FALSE(ImsIsim::IsValidAuthResponse(objBa));
}

TEST(ImsIsimTest, IsValidAuthResponse_Auth_Valid)
{
    const IMS_BYTE byData[] = {
            0xDB,                    // Tag
            0x02, 0x11, 0x22,        // L=2, V=1122
            0x03, 0x33, 0x44, 0x55,  // L=3, V=334455
            0x01, 0x66               // L=1, V=66
    };
    ByteArray objBa(byData, sizeof(byData));
    EXPECT_TRUE(ImsIsim::IsValidAuthResponse(objBa));
}

TEST(ImsIsimTest, IsValidAuthResponse_ResLen_TooShort)
{
    const IMS_BYTE byData[] = {
            0xDB  // Tag only
    };
    ByteArray objBa(byData, sizeof(byData));
    EXPECT_FALSE(ImsIsim::IsValidAuthResponse(objBa));
}

TEST(ImsIsimTest, IsValidAuthResponse_Res_TooShort)
{
    const IMS_BYTE byData[] = {
            0xDB, 0x05, 0x11, 0x22  // L=5, but only 2 bytes value
    };
    ByteArray objBa(byData, sizeof(byData));
    EXPECT_FALSE(ImsIsim::IsValidAuthResponse(objBa));
}

TEST(ImsIsimTest, IsValidAuthResponse_CkLen_TooShort)
{
    const IMS_BYTE byData[] = {
            0xDB, 0x02, 0x11, 0x22
            // Missing len2
    };
    ByteArray objBa(byData, sizeof(byData));
    EXPECT_FALSE(ImsIsim::IsValidAuthResponse(objBa));
}

TEST(ImsIsimTest, IsValidAuthResponse_Ck_TooShort)
{
    const IMS_BYTE byData[] = {
            0xDB, 0x02, 0x11, 0x22, 0x05, 0x33, 0x44  // L=5, but only 2 bytes value
    };
    ByteArray objBa(byData, sizeof(byData));
    EXPECT_FALSE(ImsIsim::IsValidAuthResponse(objBa));
}

TEST(ImsIsimTest, IsValidAuthResponse_IkLen_TooShort)
{
    const IMS_BYTE byData[] = {
            0xDB, 0x02, 0x11, 0x22, 0x03, 0x33, 0x44, 0x55
            // Missing len3
    };
    ByteArray objBa(byData, sizeof(byData));
    EXPECT_FALSE(ImsIsim::IsValidAuthResponse(objBa));
}

TEST(ImsIsimTest, IsValidAuthResponse_Ik_TooShort)
{
    const IMS_BYTE byData[] = {
            0xDB, 0x02, 0x11, 0x22, 0x03, 0x33, 0x44, 0x55, 0x05,
            0x66  // L=5, but only 1 byte value
    };
    ByteArray objBa(byData, sizeof(byData));
    EXPECT_FALSE(ImsIsim::IsValidAuthResponse(objBa));
}

TEST(ImsIsimTest, IsValidAuthResponse_Auts_Valid)
{
    const IMS_BYTE byData[] = {
            0xDC,                         // Tag
            0x04, 0x11, 0x22, 0x33, 0x44  // L=4, V=11223344
    };
    ByteArray objBa(byData, sizeof(byData));
    EXPECT_TRUE(ImsIsim::IsValidAuthResponse(objBa));
}

TEST(ImsIsimTest, IsValidAuthResponse_Auts_TooShortForLen)
{
    const IMS_BYTE byData[] = {
            0xDC  // Tag only
    };
    ByteArray objBa(byData, sizeof(byData));
    EXPECT_FALSE(ImsIsim::IsValidAuthResponse(objBa));
}

TEST(ImsIsimTest, IsValidAuthResponse_Auts_TooShortForValue)
{
    const IMS_BYTE byData[] = {
            0xDC, 0x05, 0x11, 0x22  // L=5, but only 2 bytes value
    };
    ByteArray objBa(byData, sizeof(byData));
    EXPECT_FALSE(ImsIsim::IsValidAuthResponse(objBa));
}

}  // namespace android

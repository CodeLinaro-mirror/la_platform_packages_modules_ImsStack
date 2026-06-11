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

#include "SdpMedia.h"

namespace android
{

class SdpMediaTest : public ::testing::Test
{
};

TEST_F(SdpMediaTest, Decode_Normal)
{
    SdpMedia objMedia;
    AString strValue("audio 33000 RTP/AVP 126 127 96");
    EXPECT_TRUE(objMedia.Decode(strValue));
    EXPECT_EQ(objMedia.GetPort(), 33000);
    EXPECT_EQ(objMedia.GetFormats().GetCount(), 3);
}

TEST_F(SdpMediaTest, Decode_TrailingSpace)
{
    SdpMedia objMedia;
    AString strValue("audio 33000 RTP/AVP 126 127 96 ");
    EXPECT_TRUE(objMedia.Decode(strValue));
    EXPECT_EQ(objMedia.GetFormats().GetCount(), 3);
}

TEST_F(SdpMediaTest, Decode_Malformed)
{
    SdpMedia objMedia;
    EXPECT_FALSE(objMedia.Decode(AString::ConstEmpty()));
    AString strSpaces("   ");
    EXPECT_FALSE(objMedia.Decode(strSpaces));
}

TEST_F(SdpMediaTest, Decode_InvalidPort)
{
    SdpMedia objMedia;
    // Port too large for uint16_t
    EXPECT_FALSE(objMedia.Decode(AString("audio 70000 RTP/AVP 126")));
    // Negative port
    EXPECT_FALSE(objMedia.Decode(AString("audio -1 RTP/AVP 126")));
    // Non-digit port
    EXPECT_FALSE(objMedia.Decode(AString("audio 12a3 RTP/AVP 126")));
    // Empty port
    EXPECT_FALSE(objMedia.Decode(AString("audio  RTP/AVP 126")));
}

TEST_F(SdpMediaTest, Decode_MultiplePorts)
{
    SdpMedia objMedia;
    AString strValue("audio 33000/2 RTP/AVP 126");
    EXPECT_TRUE(objMedia.Decode(strValue));
    EXPECT_EQ(objMedia.GetPort(), 33000);
    EXPECT_EQ(objMedia.GetNumOfPort(), 2);

    // Invalid number of ports
    EXPECT_FALSE(objMedia.Decode(AString("audio 33000/2a RTP/AVP 126")));
    EXPECT_FALSE(objMedia.Decode(AString("audio 33000/ RTP/AVP 126")));
    EXPECT_FALSE(objMedia.Decode(AString("audio /2 RTP/AVP 126")));
}
}  // namespace android
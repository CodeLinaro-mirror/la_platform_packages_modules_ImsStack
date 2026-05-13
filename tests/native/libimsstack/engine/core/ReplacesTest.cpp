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

#include "Replaces.h"

namespace android
{

class ReplacesTest : public ::testing::Test
{
protected:
    void SetUp() override {}
    void TearDown() override {}
};

TEST_F(ReplacesTest, ToStringOrderToTagBeforeFromTagRaw)
{
    Replaces objReplaces("callid123", "fromtag456", "totag789", IMS_FALSE);
    AString strResult = objReplaces.ToString(IMS_FALSE);
    EXPECT_TRUE(strResult.Equals("callid123;to-tag=totag789;from-tag=fromtag456"));
}

TEST_F(ReplacesTest, ToStringOrderToTagBeforeFromTagPercentEncoded)
{
    Replaces objReplaces("callid123", "fromtag456", "totag789", IMS_FALSE);
    AString strResult = objReplaces.ToString(IMS_TRUE);
    EXPECT_TRUE(strResult.Equals("callid123%3Bto-tag%3Dtotag789%3Bfrom-tag%3Dfromtag456"));
}

TEST_F(ReplacesTest, ParseAndToStringKeepOrderToTagBeforeFromTag)
{
    Replaces objReplaces;
    IMS_BOOL bSuccess = objReplaces.Create("callid987;from-tag=from456;to-tag=to789");
    EXPECT_TRUE(bSuccess);

    AString strResult = objReplaces.ToString(IMS_FALSE);
    EXPECT_TRUE(strResult.Equals("callid987;to-tag=to789;from-tag=from456"));
}

}  // namespace android

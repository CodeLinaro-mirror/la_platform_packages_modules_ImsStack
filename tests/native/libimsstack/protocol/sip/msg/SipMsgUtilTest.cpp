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

#include "msg/SipAddrSpec.h"
#include "msg/SipMsgUtil.h"

namespace android
{

class SipMsgUtilTest : public ::testing::Test
{
protected:
    void SetUp() override {}
    void TearDown() override {}
};

TEST(SipMsgUtilTest, GetUriType_CaseInsensitive)
{
    const SIP_CHAR* pszSipUpper = "SIP";
    EXPECT_EQ(SipUri::SCHEME_SIP, SipMsgUtil::GetUriType(pszSipUpper, pszSipUpper + 2));

    const SIP_CHAR* pszMixed = "Sip";
    EXPECT_EQ(SipUri::SCHEME_SIP, SipMsgUtil::GetUriType(pszMixed, pszMixed + 2));

    const SIP_CHAR* pszSipsUpper = "SIPS";
    EXPECT_EQ(SipUri::SCHEME_SIPS, SipMsgUtil::GetUriType(pszSipsUpper, pszSipsUpper + 3));

    const SIP_CHAR* pszSipsMixed = "Sips";
    EXPECT_EQ(SipUri::SCHEME_SIPS, SipMsgUtil::GetUriType(pszSipsMixed, pszSipsMixed + 3));
}

}  // namespace android

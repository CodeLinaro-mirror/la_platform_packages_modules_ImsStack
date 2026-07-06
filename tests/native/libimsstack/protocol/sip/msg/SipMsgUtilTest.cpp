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
#include "platform/SipString.h"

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

TEST(SipMsgUtilTest, FindMsgBodyEnd_BoundarySafety)
{
    SIP_BOOL bBodyEnd = SIP_FALSE;
    const SIP_CHAR* pszBoundary = "boundary";
    const SIP_CHAR* pMsg = SIP_NULL;
    const SIP_CHAR* pResult = SIP_NULL;

    // Case 1: Valid next part boundary
    pMsg = "\r\n--boundary\r\nNextPart";
    bBodyEnd = SIP_FALSE;
    pResult = SipMsgUtil::FindMsgBodyEnd(pMsg, pMsg + SipPf_Strlen(pMsg), pszBoundary, bBodyEnd);
    EXPECT_EQ(pMsg, pResult);
    EXPECT_EQ(SIP_FALSE, bBodyEnd);

    // Case 2: Valid closing boundary
    pMsg = "\r\n--boundary--\r\n";
    bBodyEnd = SIP_FALSE;
    pResult = SipMsgUtil::FindMsgBodyEnd(pMsg, pMsg + SipPf_Strlen(pMsg), pszBoundary, bBodyEnd);
    EXPECT_EQ(pMsg, pResult);
    EXPECT_EQ(SIP_TRUE, bBodyEnd);

    // Case 3: Truncated closing boundary (ends with single hyphen)
    pMsg = "\r\n--boundary-";
    bBodyEnd = SIP_FALSE;
    pResult = SipMsgUtil::FindMsgBodyEnd(pMsg, pMsg + SipPf_Strlen(pMsg), pszBoundary, bBodyEnd);
    EXPECT_EQ(SIP_NULL, pResult);

    // Case 4: Truncated boundary (ends exactly at boundary name)
    pMsg = "\r\n--boundary";
    bBodyEnd = SIP_FALSE;
    pResult = SipMsgUtil::FindMsgBodyEnd(pMsg, pMsg + SipPf_Strlen(pMsg), pszBoundary, bBodyEnd);
    EXPECT_EQ(SIP_NULL, pResult);

    // Case 5: Short input
    pMsg = "\r\n--";
    bBodyEnd = SIP_FALSE;
    pResult = SipMsgUtil::FindMsgBodyEnd(pMsg, pMsg + SipPf_Strlen(pMsg), pszBoundary, bBodyEnd);
    EXPECT_EQ(SIP_NULL, pResult);

    // Case 6: pStartPt >= pEndPt
    bBodyEnd = SIP_FALSE;
    pResult = SipMsgUtil::FindMsgBodyEnd(pMsg, pMsg, pszBoundary, bBodyEnd);
    EXPECT_EQ(SIP_NULL, pResult);
}

}  // namespace android

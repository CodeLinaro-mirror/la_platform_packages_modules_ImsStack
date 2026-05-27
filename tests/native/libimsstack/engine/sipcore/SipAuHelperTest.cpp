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

#include "ImsTypeDef.h"
#include "ISipHeader.h"
#include "ISipMessage.h"
#include "SipAuHelper.h"
#include "SipMessage.h"

class SipAuHelperTest : public ::testing::Test
{
protected:
    void SetUp() override {}
    void TearDown() override {}
};

TEST_F(SipAuHelperTest, SetChallenges_DigestScheme_Succeeds)
{
    SipAuHelper objAuHelper;

    // 1. Create a response SIP message
    sipcore::SipMessage objSipMsg(ISipMessage::TYPE_RESPONSE);

    // 2. Set WWW-Authenticate header with Digest scheme
    objSipMsg.SetHeader(
            ISipHeader::WWW_AUTHENTICATE, "Digest realm=\"ims.example.com\", nonce=\"1234567890\"");

    // 3. Call SetChallenges
    IMS_BOOL bResult = objAuHelper.SetChallenges(objSipMsg.GetMessage());
    EXPECT_TRUE(bResult);
    EXPECT_TRUE(objAuHelper.IsChallengePresent());
}

TEST_F(SipAuHelperTest, SetChallenges_BasicScheme_FailsToRegisterChallenge)
{
    SipAuHelper objAuHelper;

    // 1. Create a response SIP message
    sipcore::SipMessage objSipMsg(ISipMessage::TYPE_RESPONSE);

    // 2. Set WWW-Authenticate header with Basic scheme
    objSipMsg.SetHeader(ISipHeader::WWW_AUTHENTICATE, "Basic realm=\"ims.example.com\"");

    // 3. Call SetChallenges
    // It should return IMS_FALSE because it rejects Basic scheme.
    IMS_BOOL bResult = objAuHelper.SetChallenges(objSipMsg.GetMessage());
    EXPECT_FALSE(bResult);
    EXPECT_FALSE(objAuHelper.IsChallengePresent());
}

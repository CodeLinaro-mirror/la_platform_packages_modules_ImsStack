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

#include "ReliableProvResponseHelper.h"
#include "SipMessage.h"
#include "SipMethod.h"

#include "MockISipClientConnection.h"

namespace android
{

class ReliableProvResponseHelperTest : public testing::Test
{
protected:
    void SetUp() override {}
    void TearDown() override {}
};

TEST_F(ReliableProvResponseHelperTest, HandlePendingRprs)
{
    ReliableProvResponseHelper objRprHelper(IMS_TRUE);
    MockISipClientConnection objScc1;
    MockISipClientConnection objScc2;

    // Initially empty
    EXPECT_EQ(objRprHelper.RemovePendingRpr(), IMS_NULL);

    // Add one
    objRprHelper.AddPendingRpr(&objScc1);
    // Add another
    objRprHelper.AddPendingRpr(&objScc2);

    // Remove first
    EXPECT_EQ(objRprHelper.RemovePendingRpr(), &objScc1);
    // Remove second
    EXPECT_EQ(objRprHelper.RemovePendingRpr(), &objScc2);
    // Now empty
    EXPECT_EQ(objRprHelper.RemovePendingRpr(), IMS_NULL);
}

TEST_F(ReliableProvResponseHelperTest, GetState)
{
    ReliableProvResponseHelper objRprHelper(IMS_TRUE);
    EXPECT_EQ(objRprHelper.GetState(), ReliableProvResponseHelper::STATE_IDLE);

    // Simulate sending an RPR (response sequence increment)
    sipcore::SipMessage objInviteRes(ISipMessage::TYPE_RESPONSE);
    objInviteRes.SetMethod(SipMethod(SipMethod::INVITE));
    objRprHelper.UpdateOnMessageSent(&objInviteRes);
    EXPECT_EQ(objRprHelper.GetState(), ReliableProvResponseHelper::STATE_RPR_SENT);

    // Simulate sending PRACK
    sipcore::SipMessage objPrackReq(ISipMessage::TYPE_REQUEST);
    objPrackReq.SetMethod(SipMethod(SipMethod::PRACK));
    objRprHelper.UpdateOnMessageSent(&objPrackReq);
    EXPECT_EQ(objRprHelper.GetState(), ReliableProvResponseHelper::STATE_PRACK_SENT);

    // Simulate receiving PRACK response
    sipcore::SipMessage objPrackRes(ISipMessage::TYPE_RESPONSE);
    objPrackRes.SetMethod(SipMethod(SipMethod::PRACK));
    objRprHelper.UpdateOnMessageReceived(&objPrackRes);
    EXPECT_EQ(objRprHelper.GetState(), ReliableProvResponseHelper::STATE_IDLE);
}

}  // namespace android

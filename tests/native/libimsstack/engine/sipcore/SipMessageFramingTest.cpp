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

#include "SipMessageFraming.h"

namespace android
{

class SipMessageFramingTest : public ::testing::Test
{
protected:
    virtual void SetUp() override {}

    virtual void TearDown() override {}
};

TEST_F(SipMessageFramingTest, NormalMessage)
{
    SipMessageFraming objFraming;
    const ByteArray objMsg("SIP/2.0 200 OK\r\n"
                           "Via: SIP/2.0/TCP client.anc.com:5060;branch=z9hG4bK74bf9\r\n"
                           "Content-Length: 10\r\n"
                           "\r\n"
                           "1234567890");

    EXPECT_TRUE(objFraming.AppendPacket(objMsg.GetData(), objMsg.GetLength()));
    EXPECT_TRUE(objFraming.CheckCompleteMessage());

    ByteArray objOutMsg(ByteArray::ConstNull());
    EXPECT_TRUE(objFraming.GetCompleteMessage(objOutMsg));
    EXPECT_EQ(objOutMsg, objMsg);

    objFraming.UpdateState();
    EXPECT_TRUE(objFraming.IsEmpty());
}

TEST_F(SipMessageFramingTest, NegativeContentLength)
{
    SipMessageFraming objFraming;
    const ByteArray objMsg("SIP/2.0 200 OK\r\n"
                           "Via: SIP/2.0/TCP client.anc.com:5060;branch=z9hG4bK74bf9\r\n"
                           "Content-Length: -10000\r\n"
                           "\r\n");

    EXPECT_TRUE(objFraming.AppendPacket(objMsg.GetData(), objMsg.GetLength()));

    // Should not spin forever. CheckCompleteMessage should return true because
    // negative Content-Length is treated as 0, so the message is "complete" (with 0 body).
    EXPECT_TRUE(objFraming.CheckCompleteMessage());

    ByteArray objOutMsg(ByteArray::ConstNull());
    EXPECT_TRUE(objFraming.GetCompleteMessage(objOutMsg));

    // The framed message should be just the header (up to double CRLF)
    EXPECT_EQ(objOutMsg, objMsg);

    objFraming.UpdateState();
    EXPECT_TRUE(objFraming.IsEmpty());  // Buffer should be cleared, no infinite loop.
}

}  // namespace android

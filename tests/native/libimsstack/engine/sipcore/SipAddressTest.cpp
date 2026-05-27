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

#include "SipAddress.h"

namespace android
{

class SipAddressTest : public ::testing::Test
{
protected:
    void SetUp() override {}
    void TearDown() override {}
};

TEST_F(SipAddressTest, CompareTelUris_DifferentParamCount_NoCrash)
{
    // objAddr1 has phone-context at index 1 (size 2)
    SipAddress objAddr1("tel:5555550100;isub=00;phone-context=ims.mnc001.mcc001.3gppnetwork.org");
    // objAddr2 has only 1 parameter (size 1)
    SipAddress objAddr2("tel:5555550100;a=1");

    EXPECT_FALSE(objAddr1.Equals(objAddr2));
    EXPECT_FALSE(objAddr2.Equals(objAddr1));
}

TEST_F(SipAddressTest, CompareTelUris_DifferentParamOrder_Equals)
{
    SipAddress objAddr1("tel:5555550100;isub=00;phone-context=ims.mnc001.mcc001.3gppnetwork.org");
    SipAddress objAddr2("tel:5555550100;phone-context=ims.mnc001.mcc001.3gppnetwork.org;isub=00");

    EXPECT_TRUE(objAddr1.Equals(objAddr2));
    EXPECT_TRUE(objAddr2.Equals(objAddr1));
}

TEST_F(SipAddressTest, CompareTelUris_Equal)
{
    SipAddress objAddr1("tel:5555550100;phone-context=ims.mnc001.mcc001.3gppnetwork.org");
    SipAddress objAddr2("tel:5555550100;phone-context=ims.mnc001.mcc001.3gppnetwork.org");

    EXPECT_TRUE(objAddr1.Equals(objAddr2));
}

TEST_F(SipAddressTest, CompareTelUris_DifferentPhoneContext_NotEqual)
{
    SipAddress objAddr1("tel:5555550100;phone-context=ims.mnc001.mcc001.3gppnetwork.org");
    SipAddress objAddr2("tel:5555550100;phone-context=ims.mnc002.mcc001.3gppnetwork.org");

    EXPECT_FALSE(objAddr1.Equals(objAddr2));
}

TEST_F(SipAddressTest, IsSameIpAndPort)
{
    SipAddress objAddr1("sip:user@192.168.0.1:5060");
    SipAddress objAddr2("sip:other@192.168.0.1:5060");
    SipAddress objAddr3("sip:user@192.168.0.1:5061");
    SipAddress objAddr4("sip:user@192.168.0.2:5060");
    SipAddress objAddr5("sip:user@[2001:db8::1]:5060");
    SipAddress objAddr6("sip:other@[2001:db8::1]:5060");
    SipAddress objAddr7("sip:user@ims.com:5060");

    // Same IP and Port
    EXPECT_TRUE(objAddr1.IsSameIpAndPort(objAddr2));
    EXPECT_TRUE(objAddr5.IsSameIpAndPort(objAddr6));

    // Different Port
    EXPECT_FALSE(objAddr1.IsSameIpAndPort(objAddr3));

    // Different IP
    EXPECT_FALSE(objAddr1.IsSameIpAndPort(objAddr4));

    // IPv4 vs IPv6
    EXPECT_FALSE(objAddr1.IsSameIpAndPort(objAddr5));

    // FQDN
    EXPECT_FALSE(objAddr7.IsSameIpAndPort(objAddr1));
    EXPECT_FALSE(objAddr1.IsSameIpAndPort(objAddr7));
}

TEST_F(SipAddressTest, IsSameIpAndPort_UnspecifiedPort)
{
    SipAddress objAddr1("sip:user@192.168.0.1");
    SipAddress objAddr2("sip:other@192.168.0.1:5060");
    SipAddress objAddr3("sips:user@192.168.0.1");
    SipAddress objAddr4("sips:other@192.168.0.1:5061");

    // Default SIP port is 5060
    EXPECT_TRUE(objAddr1.IsSameIpAndPort(objAddr2));

    // Default SIPS port is 5061
    EXPECT_TRUE(objAddr3.IsSameIpAndPort(objAddr4));

    // SIP (5060) vs SIPS (5061)
    EXPECT_FALSE(objAddr1.IsSameIpAndPort(objAddr3));
}

}  // namespace android

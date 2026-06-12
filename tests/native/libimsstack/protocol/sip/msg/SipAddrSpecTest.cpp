/*
 * Copyright (C) 2022 The Android Open Source Project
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

#include "AStringBuffer.h"
#include "msg/SipAddrSpec.h"
#include "platform/SipString.h"

namespace android
{

class SipAddrSpecTest : public ::testing::Test
{
public:
protected:
    virtual void SetUp() override {}

    virtual void TearDown() override {}
};

TEST_F(SipAddrSpecTest, CopyConstructor)
{
    SipAddrSpec* pSipAddrSpec = new SipAddrSpec();
    ASSERT_TRUE(pSipAddrSpec != nullptr);

    SipAddrSpec* pCopySipAddrSpec = new SipAddrSpec(*pSipAddrSpec);
    ASSERT_TRUE(pCopySipAddrSpec != nullptr);

    pSipAddrSpec->SipDelete();
    pCopySipAddrSpec->SipDelete();
}

TEST_F(SipAddrSpecTest, EncodeAndDecode)
{
    SipAddrSpec* pSipAddrSpec = new SipAddrSpec();
    ASSERT_TRUE(pSipAddrSpec != nullptr);

    const SIP_INT32 BUFFER_SIZE = 4096;
    SIP_CHAR aBuffer[BUFFER_SIZE] = {
            0,
    };

    AStringBuffer objBuffer(256);

    SipBuffer objSipBuffer1(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_FALSE, pSipAddrSpec->Encode(objSipBuffer1));

    EXPECT_EQ(SIP_FALSE, pSipAddrSpec->Encode(objBuffer, SIP_FALSE));

    EXPECT_EQ(SIP_FALSE, pSipAddrSpec->Decode(nullptr, 0));

    EXPECT_EQ(SIP_TRUE, pSipAddrSpec->Decode("http://absoluteuri.addrspec", 27));

    EXPECT_EQ(SipUri::SCHEME_ABS, pSipAddrSpec->GetUriScheme());
    EXPECT_STREQ("http://absoluteuri.addrspec", pSipAddrSpec->GetAbsUri());

    memset(aBuffer, 0, BUFFER_SIZE);
    SipBuffer objSipBuffer2(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_TRUE, pSipAddrSpec->Encode(objSipBuffer2));

    EXPECT_EQ(SIP_TRUE, pSipAddrSpec->Encode(objBuffer, SIP_FALSE));
    EXPECT_STREQ("http://absoluteuri.addrspec", objSipBuffer2.GetCharBuffer());
    EXPECT_STREQ("http://absoluteuri.addrspec", objBuffer.GetCharString());

    pSipAddrSpec->SipDelete();

    pSipAddrSpec = new SipAddrSpec();
    ASSERT_TRUE(pSipAddrSpec != nullptr);

    const SIP_CHAR* pUri = "sip:192.168.2.2:9090;user=phone";
    EXPECT_EQ(SIP_TRUE, pSipAddrSpec->Decode(pUri, SipPf_Strlen(pUri)));

    EXPECT_EQ(SipUri::SCHEME_SIP, pSipAddrSpec->GetUriScheme());

    SipUri* pSipUri = pSipAddrSpec->GetSipUri();
    EXPECT_STREQ("192.168.2.2", pSipUri->GetHost());
    EXPECT_EQ(9090, pSipUri->GetPort());
    memset(aBuffer, 0, BUFFER_SIZE);
    objBuffer = AString::ConstNull();

    SipBuffer objSipBuffer3(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_TRUE, pSipAddrSpec->Encode(objSipBuffer3));

    EXPECT_EQ(SIP_TRUE, pSipAddrSpec->Encode(objBuffer, SIP_TRUE));
    EXPECT_STREQ(pUri, objSipBuffer3.GetCharBuffer());
    EXPECT_STREQ(pUri, objBuffer.GetCharString());

    pSipUri->SipDelete();
    pSipAddrSpec->SipDelete();

    pUri = "si:test.3gpp.com";
    pSipAddrSpec = new SipAddrSpec();
    ASSERT_TRUE(pSipAddrSpec != nullptr);
    EXPECT_EQ(SIP_TRUE, pSipAddrSpec->Decode(pUri, SipPf_Strlen(pUri)));
    EXPECT_EQ(SipUri::SCHEME_ABS, pSipAddrSpec->GetUriScheme());
    EXPECT_STREQ("si:test.3gpp.com", pSipAddrSpec->GetAbsUri());
    memset(aBuffer, 0, BUFFER_SIZE);
    objBuffer = AString::ConstNull();

    SipBuffer objSipBuffer4(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_TRUE, pSipAddrSpec->Encode(objSipBuffer4));

    EXPECT_EQ(SIP_TRUE, pSipAddrSpec->Encode(objBuffer, SIP_FALSE));
    EXPECT_STREQ("si:test.3gpp.com", objSipBuffer4.GetCharBuffer());
    EXPECT_STREQ("si:test.3gpp.com", objBuffer.GetCharString());

    pSipAddrSpec->SipDelete();

    pUri = "sipabc:test.3gpp.com";
    pSipAddrSpec = new SipAddrSpec();
    ASSERT_TRUE(pSipAddrSpec != nullptr);
    EXPECT_EQ(SIP_TRUE, pSipAddrSpec->Decode(pUri, SipPf_Strlen(pUri)));
    EXPECT_EQ(SipUri::SCHEME_ABS, pSipAddrSpec->GetUriScheme());
    EXPECT_STREQ("sipabc:test.3gpp.com", pSipAddrSpec->GetAbsUri());
    memset(aBuffer, 0, BUFFER_SIZE);
    objBuffer = AString::ConstNull();

    SipBuffer objSipBuffer5(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_TRUE, pSipAddrSpec->Encode(objSipBuffer5));

    EXPECT_EQ(SIP_TRUE, pSipAddrSpec->Encode(objBuffer, SIP_FALSE));
    EXPECT_STREQ("sipabc:test.3gpp.com", objSipBuffer5.GetCharBuffer());
    EXPECT_STREQ("sipabc:test.3gpp.com", objBuffer.GetCharString());

    pSipAddrSpec->SipDelete();

    pSipAddrSpec = new SipAddrSpec();
    ASSERT_TRUE(pSipAddrSpec != nullptr);

    EXPECT_EQ(SIP_TRUE, pSipAddrSpec->Decode("sips:192.168.2.8:9091", 21));

    EXPECT_EQ(SipUri::SCHEME_SIPS, pSipAddrSpec->GetUriScheme());

    pSipUri = pSipAddrSpec->GetSipUri();
    EXPECT_STREQ("192.168.2.8", pSipUri->GetHost());
    EXPECT_EQ(9091, pSipUri->GetPort());
    memset(aBuffer, 0, BUFFER_SIZE);
    objBuffer = AString::ConstNull();

    SipBuffer objSipBuffer6(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_TRUE, pSipAddrSpec->Encode(objSipBuffer6));

    EXPECT_EQ(SIP_TRUE, pSipAddrSpec->Encode(objBuffer, SIP_FALSE));
    EXPECT_STREQ("sips:192.168.2.8:9091", objSipBuffer6.GetCharBuffer());
    EXPECT_STREQ("sips:192.168.2.8:9091", objBuffer.GetCharString());

    pSipUri->SipDelete();
    pSipAddrSpec->SipDelete();

    pSipAddrSpec = new SipAddrSpec();
    ASSERT_TRUE(pSipAddrSpec != nullptr);
    pUri = "sip:alice@atlanta.com;maddr=239.255.255.1;ttl=15";
    EXPECT_EQ(SIP_TRUE, pSipAddrSpec->Decode(pUri, SipPf_Strlen(pUri)));
    memset(aBuffer, 0, BUFFER_SIZE);
    objBuffer = AString::ConstNull();

    SipBuffer objSipBuffer7(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_TRUE, pSipAddrSpec->Encode(objSipBuffer7));

    EXPECT_EQ(SIP_TRUE, pSipAddrSpec->Encode(objBuffer, SIP_TRUE));
    EXPECT_STREQ("sip:alice@atlanta.com;maddr=239.255.255.1;ttl=15", objSipBuffer7.GetCharBuffer());
    EXPECT_STREQ("sip:alice@atlanta.com;maddr=239.255.255.1;ttl=15", objBuffer.GetCharString());

    pSipAddrSpec->SipDelete();

    pSipAddrSpec = new SipAddrSpec();
    ASSERT_TRUE(pSipAddrSpec != nullptr);
    pUri = "sip:AAuser:$=+,%3AB@host;method=REGISTER?to=proxy";
    EXPECT_EQ(SIP_TRUE, pSipAddrSpec->Decode(pUri, SipPf_Strlen(pUri)));

    pSipUri = pSipAddrSpec->GetSipUri();
    ASSERT_TRUE(pSipUri != nullptr);

    pSipUri->SetUser("%AAuser");
    pSipUri->SetPassword("$=+,%3AB");
    memset(aBuffer, 0, BUFFER_SIZE);
    objBuffer = AString::ConstNull();

    SipBuffer objSipBuffer8(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_TRUE, pSipAddrSpec->Encode(objSipBuffer8));

    EXPECT_EQ(SIP_TRUE, pSipAddrSpec->Encode(objBuffer, SIP_TRUE));
    EXPECT_STREQ(
            "sip:%AAuser:$=+,%3AB@host;method=REGISTER?to=proxy", objSipBuffer8.GetCharBuffer());
    EXPECT_STREQ("sip:%AAuser:$=+,%3AB@host;method=REGISTER?to=proxy", objBuffer.GetCharString());
    pSipUri->SipDelete();
    pSipAddrSpec->SipDelete();

    pSipAddrSpec = new SipAddrSpec();
    ASSERT_TRUE(pSipAddrSpec != nullptr);

    pUri = "sip:abb\x80\x80\x80\x80\x80\x80\x80\x90\x0A\x80\x80\xFF@127.0.0.1:5061";
    EXPECT_EQ(SIP_TRUE, pSipAddrSpec->Decode(pUri, SipPf_Strlen(pUri)));
    memset(aBuffer, 0, BUFFER_SIZE);
    objBuffer = AString::ConstNull();

    SipBuffer objSipBuffer9(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_TRUE, pSipAddrSpec->Encode(objSipBuffer9));

    EXPECT_EQ(SIP_TRUE, pSipAddrSpec->Encode(objBuffer, SIP_TRUE));

    const SIP_CHAR* expectedEncodedStr =
            "sip:abb%80%80%80%80%80%80%80%90%0A%80%80%FF@127.0.0.1:5061";

    EXPECT_STREQ(expectedEncodedStr, objSipBuffer9.GetCharBuffer());
    EXPECT_STREQ(expectedEncodedStr, objBuffer.GetCharString());

    pSipAddrSpec->SipDelete();
}

}  // namespace android

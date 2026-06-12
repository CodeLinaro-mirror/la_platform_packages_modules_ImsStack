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

#include "msg/SipPPreferredServiceHeader.h"
#include "platform/SipString.h"

namespace android
{

class SipPPreferredServiceHeaderTest : public ::testing::Test
{
public:
protected:
    virtual void SetUp() override {}

    virtual void TearDown() override {}
};

TEST_F(SipPPreferredServiceHeaderTest, CopyConstructor)
{
    SipPPreferredServiceHeader* pHeader = static_cast<SipPPreferredServiceHeader*>(
            SipPPreferredServiceHeader::GetNewObj(SipHeaderBase::P_PREFERRED_SERVICE, nullptr));
    ASSERT_TRUE(pHeader != nullptr);

    SipPPreferredServiceHeader* pCopyHeader = static_cast<SipPPreferredServiceHeader*>(
            SipPPreferredServiceHeader::GetNewObj(SipHeaderBase::P_PREFERRED_SERVICE, pHeader));
    ASSERT_TRUE(pCopyHeader != nullptr);

    pHeader->SipDelete();

    pCopyHeader->SipDelete();
}

TEST_F(SipPPreferredServiceHeaderTest, Decode)
{
    SipPPreferredServiceHeader* pHeader = static_cast<SipPPreferredServiceHeader*>(
            SipPPreferredServiceHeader::GetNewObj(SipHeaderBase::P_PREFERRED_SERVICE, nullptr));
    ASSERT_TRUE(pHeader != nullptr);

    /* Empty header not allowed*/
    EXPECT_EQ(SIP_FALSE, pHeader->Decode(SIP_NULL, 0));
    pHeader->SipDelete();

    pHeader = static_cast<SipPPreferredServiceHeader*>(
            SipPPreferredServiceHeader::GetNewObj(SipHeaderBase::P_PREFERRED_SERVICE, nullptr));

    /* Decode in complete value */
    const SIP_CHAR* pValue = "urn:urn-8:";
    EXPECT_EQ(SIP_TRUE, pHeader->Decode(pValue, SipPf_Strlen(pValue)));
    const SIP_INT32 BUFFER_SIZE = 4096;
    SIP_CHAR aBuffer[BUFFER_SIZE] = {
            0,
    };
    SipBuffer objSipBuffer1(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_TRUE, pHeader->Encode(objSipBuffer1));
    EXPECT_STREQ(pValue, objSipBuffer1.GetCharBuffer());
    pHeader->SipDelete();

    pHeader = static_cast<SipPPreferredServiceHeader*>(
            SipPPreferredServiceHeader::GetNewObj(SipHeaderBase::P_PREFERRED_SERVICE, nullptr));
    pValue = "urn:urn-7:gpp-serv##ice.";
    EXPECT_EQ(SIP_FALSE, pHeader->Decode(pValue, SipPf_Strlen(pValue)));

    pValue = "urn:urn-7:3gpp-servicevalueabovetwentyseven67868.";
    EXPECT_EQ(SIP_FALSE, pHeader->Decode(pValue, SipPf_Strlen(pValue)));

    pHeader = static_cast<SipPPreferredServiceHeader*>(
            SipPPreferredServiceHeader::GetNewObj(SipHeaderBase::P_PREFERRED_SERVICE, nullptr));
    pValue = "   ";
    EXPECT_EQ(SIP_TRUE, pHeader->Decode(pValue, SipPf_Strlen(pValue)));
    memset(aBuffer, 0, BUFFER_SIZE);
    SipBuffer objSipBuffer2(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_TRUE, pHeader->Encode(objSipBuffer2));
    EXPECT_STREQ(pValue, objSipBuffer2.GetCharBuffer());
    pHeader->SipDelete();

    pHeader = static_cast<SipPPreferredServiceHeader*>(
            SipPPreferredServiceHeader::GetNewObj(SipHeaderBase::P_PREFERRED_SERVICE, nullptr));
    pValue = "urn:urn";
    EXPECT_EQ(SIP_TRUE, pHeader->Decode(pValue, SipPf_Strlen(pValue)));
    memset(aBuffer, 0, BUFFER_SIZE);
    SipBuffer objSipBuffer3(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_TRUE, pHeader->Encode(objSipBuffer3));
    EXPECT_STREQ(pValue, objSipBuffer3.GetCharBuffer());
    pHeader->SipDelete();

    pHeader = static_cast<SipPPreferredServiceHeader*>(
            SipPPreferredServiceHeader::GetNewObj(SipHeaderBase::P_PREFERRED_SERVICE, nullptr));
    pValue = "urn:urn-7:gpp-serv-ice.";
    EXPECT_EQ(SIP_TRUE, pHeader->Decode(pValue, SipPf_Strlen(pValue)));
    memset(aBuffer, 0, BUFFER_SIZE);
    SipBuffer objSipBuffer4(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_TRUE, pHeader->Encode(objSipBuffer4));
    EXPECT_STREQ(pValue, objSipBuffer4.GetCharBuffer());
    pHeader->SipDelete();

    pHeader = static_cast<SipPPreferredServiceHeader*>(
            SipPPreferredServiceHeader::GetNewObj(SipHeaderBase::P_PREFERRED_SERVICE, nullptr));
    /* Decode incomplete subservice value */
    pValue = "urn:urn-7:3gpp-service.ims.icsi.mmtel:.";
    EXPECT_EQ(SIP_TRUE, pHeader->Decode(pValue, SipPf_Strlen(pValue)));
    memset(aBuffer, 0, BUFFER_SIZE);
    SipBuffer objSipBuffer5(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_TRUE, pHeader->Encode(objSipBuffer5));
    EXPECT_STREQ(pValue, objSipBuffer5.GetCharBuffer());
    pHeader->SipDelete();

    /* Decode complete value */
    pHeader = static_cast<SipPPreferredServiceHeader*>(
            SipPPreferredServiceHeader::GetNewObj(SipHeaderBase::P_PREFERRED_SERVICE, nullptr));
    pValue = "urn:urn-7:3gpp-service.ims.icsi.mmtel";
    EXPECT_EQ(SIP_TRUE, pHeader->Decode(pValue, SipPf_Strlen(pValue)));
    memset(aBuffer, 0, BUFFER_SIZE);
    SipBuffer objSipBuffer6(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_TRUE, pHeader->Encode(objSipBuffer6));
    EXPECT_STREQ(pValue, objSipBuffer6.GetCharBuffer());
    pHeader->SipDelete();

    /* Decode complete value of SipHeaderBase::P_ASSERTED_SERVICE header */
    pHeader = static_cast<SipPPreferredServiceHeader*>(
            SipPPreferredServiceHeader::GetNewObj(SipHeaderBase::P_ASSERTED_SERVICE, nullptr));
    pValue = "urn:urn-7:3gpp-service.ims.icsi.mmtel";
    EXPECT_EQ(SIP_TRUE, pHeader->Decode(pValue, SipPf_Strlen(pValue)));
    memset(aBuffer, 0, BUFFER_SIZE);
    SipBuffer objSipBuffer7(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_TRUE, pHeader->Encode(objSipBuffer7));
    EXPECT_STREQ(pValue, objSipBuffer7.GetCharBuffer());
    pHeader->SipDelete();
}

}  // namespace android

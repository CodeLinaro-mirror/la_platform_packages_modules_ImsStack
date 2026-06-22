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
#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "AStringBuffer.h"
#include "msg/SipAddrSpec.h"
#include "msg/SipParameters.h"
#include "platform/SipString.h"

namespace android
{

class SipParametersTest : public ::testing::Test
{
public:
protected:
    virtual void SetUp() override {}

    virtual void TearDown() override {}
};

TEST_F(SipParametersTest, Add_Get_Param)
{
    SipParameters* pParameters = new SipParameters();
    ASSERT_TRUE(pParameters != nullptr);

    /* invalid null input, fail */
    EXPECT_EQ(SIP_FALSE, pParameters->AddParam(nullptr, nullptr));

    EXPECT_EQ(SIP_TRUE, pParameters->AddParam("OnlyName", nullptr));

    const SIP_CHAR* const pParamName = "param-name";
    EXPECT_EQ(SIP_TRUE, pParameters->AddParam(pParamName, "param-value1"));
    EXPECT_EQ(SIP_TRUE, pParameters->AddParam(pParamName, "param-value2"));

    EXPECT_EQ(2, pParameters->GetParamCount());

    EXPECT_EQ(SIP_FALSE, pParameters->IsParamPresent(nullptr));

    EXPECT_EQ(SIP_FALSE, pParameters->IsParamPresent("NameNotExists"));
    EXPECT_EQ(-1, pParameters->GetParamIndex("NameNotExists"));

    EXPECT_EQ(SIP_TRUE, pParameters->IsParamPresent(pParamName));
    EXPECT_EQ(1, pParameters->GetParamIndex(pParamName));

    EXPECT_EQ(nullptr, pParameters->GetParamValue(nullptr));

    EXPECT_EQ(nullptr, pParameters->GetParamValue("NameNotExists"));

    /* no value for param, return null */
    EXPECT_EQ(nullptr, pParameters->GetParamValue("OnlyName"));

    SIP_CHAR* pValue = pParameters->GetParamValue(pParamName, 1);
    EXPECT_STREQ("param-value2", pValue);

    delete[] pValue;

    delete pParameters;
}

TEST_F(SipParametersTest, SetParam)
{
    SipParameters* pParameters = new SipParameters();
    ASSERT_TRUE(pParameters != nullptr);

    /* invalid param name - null , fail */
    EXPECT_EQ(SIP_FALSE, pParameters->SetParam(nullptr, nullptr));

    const SIP_CHAR* const pParamName = "param-name";

    /* New param without value will be added to list, success */
    EXPECT_EQ(SIP_TRUE, pParameters->SetParam(pParamName, nullptr));

    /* Existing param to add value to list as list is empty, success */
    EXPECT_EQ(SIP_TRUE, pParameters->SetParam(pParamName, "param-value"));

    /* Existing param to set value to list at invalid position, fail */
    EXPECT_EQ(SIP_FALSE, pParameters->SetParam(pParamName, "param-value1", 3));

    /* Existing param to set value to list at valid position, success */
    EXPECT_EQ(SIP_TRUE, pParameters->SetParam(pParamName, "param-value1", 0));

    EXPECT_EQ(-1, pParameters->GetParamIndex(nullptr));
    EXPECT_EQ(-1, pParameters->GetParamIndex("NameNotExists"));

    SipNameValue* pNameValue = pParameters->GetParam(0);
    ASSERT_TRUE(pNameValue != nullptr);

    EXPECT_EQ(0, pParameters->GetParamIndex(pParamName));
    EXPECT_EQ(1, pNameValue->m_objValueList.GetSize());

    SIP_CHAR* pValue = pParameters->GetParamValue(pParamName, 0);
    EXPECT_STREQ("param-value1", pValue);
    delete[] pValue;

    /* Existing param to add null value to list - removes value at position, success */
    EXPECT_EQ(SIP_TRUE, pParameters->SetParam(pParamName, nullptr, 0));

    EXPECT_EQ(0, pNameValue->m_objValueList.GetSize());

    delete pParameters;
}

TEST_F(SipParametersTest, DecodeAndEncode)
{
    SipParameters* pParameters = new SipParameters();
    ASSERT_TRUE(pParameters != nullptr);

    const SIP_INT32 BUFFER_SIZE = 256;
    SIP_CHAR aBuffer[BUFFER_SIZE] = {
            0,
    };

    AStringBuffer objValue(256);

    /* Empty list - no encoding, success */
    EXPECT_EQ(SIP_TRUE, pParameters->Encode(objValue, ' '));
    SipBuffer objSipBuffer1(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_TRUE, pParameters->Encode(objSipBuffer1, ' '));

    /* Decode with empty data, fail */
    const SIP_CHAR* pData = "";
    EXPECT_EQ(SIP_FALSE, pParameters->Decode(pData, pData, ' '));

    pData = "OnlyName;param-name=param-value,param-value1";
    const SIP_CHAR* pDataEnd = pData + SipPf_Strlen(pData) - 1;

    /* Decode with valid input, success */
    EXPECT_EQ(SIP_TRUE, pParameters->Decode(pData, pDataEnd, ';'));

    EXPECT_EQ(2, pParameters->GetParamCount());

    SipParameters* pCopyParameters = new SipParameters(*pParameters);
    ASSERT_TRUE(pCopyParameters != nullptr);

    delete pParameters;

    EXPECT_EQ(SIP_TRUE, pCopyParameters->Encode(objValue, ';'));
    memset(aBuffer, 0, BUFFER_SIZE);
    SipBuffer objSipBuffer2(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_TRUE, pCopyParameters->Encode(objSipBuffer2, ';'));

    EXPECT_STREQ(";OnlyName;param-name=param-value,param-value1", objValue.GetCharString());
    EXPECT_STREQ(";OnlyName;param-name=param-value,param-value1", objSipBuffer2.GetCharBuffer());

    delete pCopyParameters;

    objValue = AString::ConstNull();
    memset(aBuffer, 0, BUFFER_SIZE);

    /* Normal parameters Decode and Encode with no percent coding, success */
    pParameters = new SipParameters();
    ASSERT_TRUE(pParameters != nullptr);

    pData = "OnlyName;param-name=param%20value,param-value1";
    pDataEnd = pData + SipPf_Strlen(pData) - 1;

    SipUri* pSipUri = new SipUri();
    ASSERT_TRUE(pSipUri != nullptr);

    EXPECT_EQ(SIP_TRUE, pParameters->Decode(pData, pDataEnd, ';', pSipUri));
    EXPECT_EQ(2, pParameters->GetParamCount());

    pCopyParameters = new SipParameters(*pParameters);
    ASSERT_TRUE(pCopyParameters != nullptr);

    delete pParameters;

    EXPECT_EQ(SIP_TRUE, pCopyParameters->Encode(objValue, ';', pSipUri));
    memset(aBuffer, 0, BUFFER_SIZE);
    SipBuffer objSipBuffer3(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_TRUE, pCopyParameters->Encode(objSipBuffer3, ';', pSipUri));

    EXPECT_STREQ(";OnlyName;param-name=param%20value,param-value1", objValue.GetCharString());
    EXPECT_STREQ(";OnlyName;param-name=param%20value,param-value1", objSipBuffer3.GetCharBuffer());

    delete pCopyParameters;

    objValue = AString::ConstNull();
    memset(aBuffer, 0, BUFFER_SIZE);

    /* Header parameters Decode and Encode with no percent coding, success */
    pParameters = new SipParameters();
    ASSERT_TRUE(pParameters != nullptr);

    pSipUri->SetComponentType(IParameterComponent::HEADER);

    pData = "OnlyName;param-name=param%20value";
    pDataEnd = pData + SipPf_Strlen(pData) - 1;

    EXPECT_EQ(SIP_TRUE, pParameters->Decode(pData, pDataEnd, ';', pSipUri));

    EXPECT_EQ(2, pParameters->GetParamCount());

    SipNameValue* pNameVal = pParameters->GetParam(1);
    EXPECT_STREQ("param-name", pNameVal->m_pszName);
    EXPECT_EQ(1, pNameVal->m_objValueList.GetSize());
    EXPECT_STREQ("param value", pNameVal->m_objValueList.GetAt(0));

    pCopyParameters = new SipParameters(*pParameters);
    ASSERT_TRUE(pCopyParameters != nullptr);

    delete pParameters;

    EXPECT_EQ(SIP_TRUE, pCopyParameters->Encode(objValue, ';', pSipUri));
    memset(aBuffer, 0, BUFFER_SIZE);
    SipBuffer objSipBuffer4(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_TRUE, pCopyParameters->Encode(objSipBuffer4, ';', pSipUri));

    EXPECT_STREQ(";OnlyName;param-name=param%20value", objValue.GetCharString());
    EXPECT_STREQ(";OnlyName;param-name=param%20value", objSipBuffer4.GetCharBuffer());

    delete pCopyParameters;

    objValue = AString::ConstNull();
    memset(aBuffer, 0, BUFFER_SIZE);

    /* Uri parameters Decode and Encode with no percent coding, success */
    pParameters = new SipParameters();
    ASSERT_TRUE(pParameters != nullptr);

    pData = "OnlyName;transport=%24!%26";
    pDataEnd = pData + SipPf_Strlen(pData) - 1;

    pSipUri->SetComponentType(IParameterComponent::URI);

    EXPECT_EQ(SIP_TRUE, pParameters->Decode(pData, pDataEnd, ';', pSipUri));

    EXPECT_EQ(2, pParameters->GetParamCount());

    pNameVal = pParameters->GetParam(1);
    EXPECT_STREQ("transport", pNameVal->m_pszName);
    EXPECT_EQ(1, pNameVal->m_objValueList.GetSize());
    EXPECT_STREQ("$!&", pNameVal->m_objValueList.GetAt(0));

    pCopyParameters = new SipParameters(*pParameters);
    ASSERT_TRUE(pCopyParameters != nullptr);

    delete pParameters;

    EXPECT_EQ(SIP_TRUE, pCopyParameters->Encode(objValue, ';', pSipUri));
    memset(aBuffer, 0, BUFFER_SIZE);
    SipBuffer objSipBuffer5(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_TRUE, pCopyParameters->Encode(objSipBuffer5, ';', pSipUri));

    EXPECT_STREQ(";OnlyName;transport=%24!%26", objValue.GetCharString());
    EXPECT_STREQ(";OnlyName;transport=%24!%26", objSipBuffer5.GetCharBuffer());

    delete pCopyParameters;

    /* Unknown parameters (like other-param) should be passed through verbatim, success */
    pParameters = new SipParameters();
    ASSERT_TRUE(pParameters != nullptr);

    pData = "OnlyName;other-param=$$$;headers=&&&";
    pDataEnd = pData + SipPf_Strlen(pData) - 1;

    pSipUri->SetComponentType(IParameterComponent::URI);

    EXPECT_EQ(SIP_TRUE, pParameters->Decode(pData, pDataEnd, ';', pSipUri));

    EXPECT_EQ(3, pParameters->GetParamCount());

    pNameVal = pParameters->GetParam(1);
    EXPECT_STREQ("other-param", pNameVal->m_pszName);
    EXPECT_EQ(1, pNameVal->m_objValueList.GetSize());
    EXPECT_STREQ("$$$", pNameVal->m_objValueList.GetAt(0));

    pNameVal = pParameters->GetParam(2);
    EXPECT_STREQ("headers", pNameVal->m_pszName);
    EXPECT_EQ(1, pNameVal->m_objValueList.GetSize());
    EXPECT_STREQ("&&&", pNameVal->m_objValueList.GetAt(0));

    pCopyParameters = new SipParameters(*pParameters);
    ASSERT_TRUE(pCopyParameters != nullptr);

    delete pParameters;

    objValue = AString::ConstNull();
    EXPECT_EQ(SIP_TRUE, pCopyParameters->Encode(objValue, ';', pSipUri));
    memset(aBuffer, 0, BUFFER_SIZE);
    SipBuffer objSipBuffer7(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_TRUE, pCopyParameters->Encode(objSipBuffer7, ';', pSipUri));

    EXPECT_STREQ(";OnlyName;other-param=$$$;headers=&&&", objValue.GetCharString());
    EXPECT_STREQ(";OnlyName;other-param=$$$;headers=&&&", objSipBuffer7.GetCharBuffer());

    delete pCopyParameters;

    pParameters = new SipParameters();
    ASSERT_TRUE(pParameters != nullptr);

    SIP_CHAR szInput[] = "\x80\x80\x80\x80\x80\x80\x80\x80\x80\x80";

    pParameters->AddParam("user", szInput);
    pParameters->AddParam("ttl", szInput);
    pParameters->AddParam("maddr", szInput);
    pParameters->AddParam("method", szInput);

    pSipUri->SetComponentType(IParameterComponent::URI);

    objValue = AString::ConstNull();
    memset(aBuffer, 0, BUFFER_SIZE);

    EXPECT_EQ(SIP_TRUE, pParameters->Encode(objValue, ';', pSipUri));
    memset(aBuffer, 0, BUFFER_SIZE);
    SipBuffer objSipBuffer6(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_TRUE, pParameters->Encode(objSipBuffer6, ';', pSipUri));

    const SIP_CHAR* expectedEncodedStr = ";user=%80%80%80%80%80%80%80%80%80%80"
                                         ";ttl=%80%80%80%80%80%80%80%80%80%80"
                                         ";maddr=%80%80%80%80%80%80%80%80%80%80"
                                         ";method=%80%80%80%80%80%80%80%80%80%80";

    EXPECT_STREQ(expectedEncodedStr, objValue.GetCharString());
    EXPECT_STREQ(expectedEncodedStr, objSipBuffer6.GetCharBuffer());

    delete pParameters;

    /* Header parameters encode with hnv-unreserved characters, success */
    pParameters = new SipParameters();
    ASSERT_TRUE(pParameters != nullptr);

    SIP_CHAR szHeaderInput[] = "[]/?:+$";
    pParameters->AddParam("headerparam", szHeaderInput);

    pSipUri->SetComponentType(IParameterComponent::HEADER);

    objValue = AString::ConstNull();
    memset(aBuffer, 0, BUFFER_SIZE);

    EXPECT_EQ(SIP_TRUE, pParameters->Encode(objValue, ';', pSipUri));
    SipBuffer objSipBuffer7(aBuffer, BUFFER_SIZE);
    EXPECT_EQ(SIP_TRUE, pParameters->Encode(objSipBuffer7, ';', pSipUri));

    const SIP_CHAR* pszExpectedHeaderEncodedStr = ";headerparam=[]/?:+$";

    EXPECT_STREQ(pszExpectedHeaderEncodedStr, objValue.GetCharString());
    EXPECT_STREQ(pszExpectedHeaderEncodedStr, objSipBuffer7.GetCharBuffer());

    delete pParameters;
    pSipUri->SipDelete();
}

}  // namespace android

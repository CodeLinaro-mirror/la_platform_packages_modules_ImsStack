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

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "ImsTypeDef.h"
#include "PlatformContext.h"
#include "ServiceTrace.h"

#include "MockISystemProperty.h"
#include "TestUtilService.h"

using ::testing::Return;

namespace android
{

class ServiceTraceTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        PlatformContext::GetInstance()->SetService(
                PlatformContext::SERVICE_UTIL, &m_objMockUtilService);
        m_objMockUtilService.SetSystemProperty(&m_objMockSystemProperty);
    }

    void TearDown() override
    {
        PlatformContext::GetInstance()->SetService(PlatformContext::SERVICE_UTIL, IMS_NULL);
    }

protected:
    TestUtilService m_objMockUtilService;
    MockISystemProperty m_objMockSystemProperty;
};

TEST_F(ServiceTraceTest, LogPii_DebugModeOn_ReturnsInput)
{
    EXPECT_CALL(m_objMockSystemProperty, IsDebugMode()).WillOnce(Return(IMS_TRUE));

    const IMS_CHAR* pszInput = "sensitive_data";
    const IMS_CHAR* pszOutput = TraceService::LogPii(pszInput);

    EXPECT_STREQ(pszOutput, pszInput);
}

TEST_F(ServiceTraceTest, LogPii_DebugModeOff_ReturnsObscured)
{
    EXPECT_CALL(m_objMockSystemProperty, IsDebugMode()).WillOnce(Return(IMS_FALSE));

    const IMS_CHAR* pszInput = "sensitive_data";
    const IMS_CHAR* pszOutput = TraceService::LogPii(pszInput);

    EXPECT_STREQ(pszOutput, "***");
}

TEST_F(ServiceTraceTest, LogPii_NullInput_ReturnsNullString)
{
    EXPECT_CALL(m_objMockSystemProperty, IsDebugMode()).Times(0);

    const IMS_CHAR* pszOutput = TraceService::LogPii(IMS_NULL);
    EXPECT_STREQ(pszOutput, "(null)");
}

TEST_F(ServiceTraceTest, LogPii_EmptyInput_ReturnsEmptyString)
{
    EXPECT_CALL(m_objMockSystemProperty, IsDebugMode()).Times(0);

    const IMS_CHAR* pszOutput = TraceService::LogPii("");
    EXPECT_STREQ(pszOutput, "(empty)");
}

TEST_F(ServiceTraceTest, LogPiiA_DebugModeOn_ReturnsInput)
{
    EXPECT_CALL(m_objMockSystemProperty, IsDebugMode()).WillOnce(Return(IMS_TRUE));

    const AString strInput("sensitive_data");
    const IMS_CHAR* pszOutput = TraceService::LogPiiA(strInput);

    EXPECT_STREQ(pszOutput, strInput.GetStr());
}

TEST_F(ServiceTraceTest, LogPiiA_DebugModeOff_ReturnsObscured)
{
    EXPECT_CALL(m_objMockSystemProperty, IsDebugMode()).WillOnce(Return(IMS_FALSE));

    const AString strInput("sensitive_data");
    const IMS_CHAR* pszOutput = TraceService::LogPiiA(strInput);

    EXPECT_STREQ(pszOutput, "***");
}

TEST_F(ServiceTraceTest, LogPiiA_NullInput_ReturnsNullString)
{
    EXPECT_CALL(m_objMockSystemProperty, IsDebugMode()).Times(0);

    const IMS_CHAR* pszOutput = TraceService::LogPiiA(AString::ConstNull());

    EXPECT_STREQ(pszOutput, "(null)");
}

TEST_F(ServiceTraceTest, LogPiiA_EmptyInput_ReturnsEmptyString)
{
    EXPECT_CALL(m_objMockSystemProperty, IsDebugMode()).Times(0);

    const IMS_CHAR* pszOutput = TraceService::LogPiiA(AString::ConstEmpty());

    EXPECT_STREQ(pszOutput, "(empty)");
}

}  // namespace android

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

#include "ImsCoreContext.h"
#include "SipConnectionFactory.h"

#include "MockIImsCoreContext.h"
#include "MockISipServerConnection.h"
#include "TestCoreBase.h"
#include "util/MockICancellableMethodManager.h"
#include "util/MockIDialogMethodManager.h"

using ::testing::_;
using ::testing::Return;

namespace android
{

class SipConnectionFactoryTest : public TestCoreBase
{
protected:
    void SetUp() override { TestCoreBase::SetUp(); }

    void TearDown() override
    {
        ImsCoreContext::GetInstance()->SetImsCoreContext(IMS_NULL);
        TestCoreBase::TearDown();
    }
};

TEST_F(SipConnectionFactoryTest, Constructor_WithServiceOnly_AddsDialogMethod)
{
    MockIImsCoreContext objMockImsCoreContext;
    MockIDialogMethodManager objMockDmm;

    EXPECT_CALL(objMockImsCoreContext, GetDialogMethodManager(_))
            .Times(1)
            .WillOnce(Return(&objMockDmm));
    EXPECT_CALL(objMockDmm, AddMethod(_, _)).Times(1);

    EXPECT_CALL(objMockImsCoreContext, GetCancellableMethodManager(_)).Times(0);

    ImsCoreContext::GetInstance()->SetImsCoreContext(&objMockImsCoreContext);

    SipConnectionFactory objFactory(m_pCoreService);
    EXPECT_EQ(objFactory.GetNewServerConnection(), nullptr);
}

TEST_F(SipConnectionFactoryTest, Constructor_WithServiceAndServerConnection_AddsBothMethods)
{
    MockIImsCoreContext objMockImsCoreContext;
    MockIDialogMethodManager objMockDmm;
    MockICancellableMethodManager objMockCmm;
    MockISipServerConnection objMockSsc;

    EXPECT_CALL(objMockImsCoreContext, GetDialogMethodManager(_))
            .Times(1)
            .WillOnce(Return(&objMockDmm));
    EXPECT_CALL(objMockDmm, AddMethod(_, _)).Times(1);

    EXPECT_CALL(objMockImsCoreContext, GetCancellableMethodManager(_))
            .Times(1)
            .WillOnce(Return(&objMockCmm));
    EXPECT_CALL(objMockCmm, AddMethod(_, _)).Times(1);

    ImsCoreContext::GetInstance()->SetImsCoreContext(&objMockImsCoreContext);

    SipConnectionFactory objFactory(m_pCoreService, &objMockSsc);
    EXPECT_EQ(objFactory.GetNewServerConnection(), &objMockSsc);
}

TEST_F(SipConnectionFactoryTest, Destroy_RemovesDialogAndCancellableMethods)
{
    MockIImsCoreContext objMockImsCoreContext;
    MockIDialogMethodManager objMockDmm;
    MockICancellableMethodManager objMockCmm;
    MockISipServerConnection objMockSsc;

    EXPECT_CALL(objMockImsCoreContext, GetDialogMethodManager(_))
            .Times(2)
            .WillRepeatedly(Return(&objMockDmm));
    EXPECT_CALL(objMockDmm, AddMethod(_, _)).Times(1);

    EXPECT_CALL(objMockImsCoreContext, GetCancellableMethodManager(_))
            .Times(2)
            .WillRepeatedly(Return(&objMockCmm));
    EXPECT_CALL(objMockCmm, AddMethod(_, _)).Times(1);

    EXPECT_CALL(objMockDmm, RemoveMethod(_)).Times(1);
    EXPECT_CALL(objMockCmm, RemoveMethod(_)).Times(1);

    ImsCoreContext::GetInstance()->SetImsCoreContext(&objMockImsCoreContext);

    SipConnectionFactory objFactory(m_pCoreService, &objMockSsc);
    objFactory.Destroy();
}

TEST_F(SipConnectionFactoryTest, Destroy_WithNullManagers_DoesNotCrash)
{
    MockIImsCoreContext objMockImsCoreContext;

    EXPECT_CALL(objMockImsCoreContext, GetDialogMethodManager(_)).WillRepeatedly(Return(nullptr));
    EXPECT_CALL(objMockImsCoreContext, GetCancellableMethodManager(_))
            .WillRepeatedly(Return(nullptr));

    ImsCoreContext::GetInstance()->SetImsCoreContext(&objMockImsCoreContext);

    {
        SipConnectionFactory objFactory(m_pCoreService);
        EXPECT_NO_FATAL_FAILURE(objFactory.Destroy());
    }
}

}  // namespace android

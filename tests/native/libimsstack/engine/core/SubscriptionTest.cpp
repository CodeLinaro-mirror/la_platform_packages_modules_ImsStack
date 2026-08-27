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
#include "Subscription.h"
#include "util/CallerPreferenceManager.h"

#include "MockIImsCoreContext.h"
#include "TestCoreBase.h"
#include "util/MockIDialogMethodManager.h"
#include "util/MockIForkedDialogMethodManager.h"

using ::testing::_;
using ::testing::Return;

namespace android
{

class SubscriptionTest : public TestCoreBase
{
protected:
    void SetUp() override { TestCoreBase::SetUp(); }

    void TearDown() override
    {
        ImsCoreContext::GetInstance()->SetImsCoreContext(IMS_NULL);
        TestCoreBase::TearDown();
    }
};

TEST_F(SubscriptionTest, InitInstance_AddsDialogAndForkedDialogMethods)
{
    MockIImsCoreContext objMockImsCoreContext;
    MockIDialogMethodManager objMockDmm;
    MockIForkedDialogMethodManager objMockFdmm;
    CallerPreferenceManager objCpm;

    EXPECT_CALL(objMockImsCoreContext, GetCallerPreferenceManager())
            .Times(2)
            .WillRepeatedly(Return(&objCpm));
    EXPECT_CALL(objMockImsCoreContext, GetDialogMethodManager(_))
            .Times(2)
            .WillRepeatedly(Return(&objMockDmm));
    EXPECT_CALL(objMockDmm, AddMethod(_, _)).Times(1);

    EXPECT_CALL(objMockImsCoreContext, GetForkedDialogMethodManager(_))
            .Times(2)
            .WillRepeatedly(Return(&objMockFdmm));
    EXPECT_CALL(objMockFdmm, AddMethod(_, _)).Times(1);

    ImsCoreContext::GetInstance()->SetImsCoreContext(&objMockImsCoreContext);

    Subscription objSubscription(m_pCoreService, AString("presence"));
    InitMethod(&objSubscription);
}

TEST_F(SubscriptionTest, Destroy_RemovesDialogAndForkedDialogMethods)
{
    MockIImsCoreContext objMockImsCoreContext;
    MockIDialogMethodManager objMockDmm;
    MockIForkedDialogMethodManager objMockFdmm;
    CallerPreferenceManager objCpm;

    // InitInstance expectations
    EXPECT_CALL(objMockImsCoreContext, GetCallerPreferenceManager())
            .Times(3)
            .WillRepeatedly(Return(&objCpm));
    EXPECT_CALL(objMockImsCoreContext, GetDialogMethodManager(_))
            .Times(3)
            .WillRepeatedly(Return(&objMockDmm));
    EXPECT_CALL(objMockDmm, AddMethod(_, _)).Times(1);
    EXPECT_CALL(objMockDmm, RemoveMethod(_)).Times(2);

    EXPECT_CALL(objMockImsCoreContext, GetForkedDialogMethodManager(_))
            .Times(3)
            .WillRepeatedly(Return(&objMockFdmm));
    EXPECT_CALL(objMockFdmm, AddMethod(_, _)).Times(1);
    EXPECT_CALL(objMockFdmm, RemoveMethod(_)).Times(2);

    ImsCoreContext::GetInstance()->SetImsCoreContext(&objMockImsCoreContext);

    Subscription objSubscription(m_pCoreService, AString("presence"));
    InitMethod(&objSubscription);

    objSubscription.Destroy();
}

TEST_F(SubscriptionTest, InitInstanceAndDestroy_WithNullManagers_DoesNotCrash)
{
    MockIImsCoreContext objMockImsCoreContext;
    CallerPreferenceManager objCpm;

    EXPECT_CALL(objMockImsCoreContext, GetCallerPreferenceManager())
            .Times(3)
            .WillRepeatedly(Return(&objCpm));
    EXPECT_CALL(objMockImsCoreContext, GetDialogMethodManager(_)).WillRepeatedly(Return(nullptr));
    EXPECT_CALL(objMockImsCoreContext, GetForkedDialogMethodManager(_))
            .WillRepeatedly(Return(nullptr));

    ImsCoreContext::GetInstance()->SetImsCoreContext(&objMockImsCoreContext);

    Subscription objSubscription(m_pCoreService, AString("presence"));
    EXPECT_NO_FATAL_FAILURE(InitMethod(&objSubscription));
    EXPECT_NO_FATAL_FAILURE(objSubscription.Destroy());
}

}  // namespace android

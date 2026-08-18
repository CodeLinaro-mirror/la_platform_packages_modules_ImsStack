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

#include "util/RefreshHelper.h"

#include "MockISipClientConnection.h"
#include "TestCoreBase.h"
#include "util/MockIRefreshable.h"

namespace android
{

class TestRefreshHelper : public RefreshHelper
{
public:
    TestRefreshHelper(IN IRefreshable* piRefreshable) :
            RefreshHelper(piRefreshable, IMS_FALSE)
    {
    }
    using RefreshHelper::GetConnection;
    using RefreshHelper::SetConnection;

    IMS_BOOL AddSpecificHeader(IN ISipConnection*) override { return IMS_FALSE; }
    IMS_RESULT UpdateOnMessageReceived(IN const ISipConnection*) override { return IMS_FAILURE; }
    IMS_RESULT UpdateOnMessageSent(IN const ISipConnection*) override { return IMS_FAILURE; }
    void RefreshCompleted(IN ISipClientConnection*, IN IMS_SINT32) override {}
    void RefreshStarted() override {}
    void RefreshTerminated() override {}
};

class RefreshHelperTest : public TestCoreBase
{
protected:
    MockIRefreshable m_objRefreshable;
};

TEST_F(RefreshHelperTest, SetConnection_SelfAssignmentGuard)
{
    MockISipClientConnection objScc;
    {
        TestRefreshHelper objRefreshHelper(&m_objRefreshable);

        objRefreshHelper.SetConnection(&objScc);

        // Should NOT trigger Close()
        objRefreshHelper.SetConnection(&objScc);

        // Call SetConnection(IMS_NULL), which triggers Close()
        EXPECT_CALL(objScc, Close()).Times(1);
    }
}

}  // namespace android

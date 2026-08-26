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

#include "util/CancellableMethodManager.h"

#include "MockISipServerConnection.h"
#include "util/MockICancellableMethod.h"

using ::testing::_;
using ::testing::Return;

namespace android
{

class CancellableMethodManagerTest : public ::testing::Test
{
protected:
    CancellableMethodManager m_objManager;
};

TEST_F(CancellableMethodManagerTest, EmptyManager)
{
    MockISipServerConnection objSsc;
    EXPECT_FALSE(m_objManager.HandleCancelRequest(&objSsc));
}

TEST_F(CancellableMethodManagerTest, AddAndRemoveMethod)
{
    MockICancellableMethod objDialogMethod;
    MockISipServerConnection objSsc;
    const AString strMethodName("Session_1");

    m_objManager.AddMethod(strMethodName, &objDialogMethod);

    EXPECT_CALL(objDialogMethod, Cancellable_Compare(&objSsc)).Times(1).WillOnce(Return(IMS_TRUE));
    EXPECT_CALL(objDialogMethod, Cancellable_NotifyRequest(&objSsc))
            .Times(1)
            .WillOnce(Return(IMS_TRUE));

    EXPECT_TRUE(m_objManager.HandleCancelRequest(&objSsc));

    m_objManager.RemoveMethod(strMethodName);
    EXPECT_FALSE(m_objManager.HandleCancelRequest(&objSsc));
}

TEST_F(CancellableMethodManagerTest, HandleCancelRequest_NoMatch)
{
    MockICancellableMethod objDialogMethod;
    MockISipServerConnection objSsc;
    const AString strMethodName("Session_1");

    EXPECT_CALL(objDialogMethod, Cancellable_Compare(&objSsc)).Times(1).WillOnce(Return(IMS_FALSE));
    EXPECT_CALL(objDialogMethod, Cancellable_NotifyRequest(&objSsc)).Times(0);

    m_objManager.AddMethod(strMethodName, &objDialogMethod);

    EXPECT_FALSE(m_objManager.HandleCancelRequest(&objSsc));
}

TEST_F(CancellableMethodManagerTest, HandleCancelRequest_NotifyFailed)
{
    MockICancellableMethod objDialogMethod;
    MockISipServerConnection objSsc;
    const AString strMethodName("Session_1");

    EXPECT_CALL(objDialogMethod, Cancellable_Compare(&objSsc)).Times(1).WillOnce(Return(IMS_TRUE));
    EXPECT_CALL(objDialogMethod, Cancellable_NotifyRequest(&objSsc))
            .Times(1)
            .WillOnce(Return(IMS_FALSE));

    m_objManager.AddMethod(strMethodName, &objDialogMethod);

    EXPECT_TRUE(m_objManager.HandleCancelRequest(&objSsc));
}

}  // namespace android

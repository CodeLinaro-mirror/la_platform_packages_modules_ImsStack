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

#include "util/DialogMethodManager.h"

#include "MockISipServerConnection.h"
#include "util/MockIDialogMethod.h"

using ::testing::_;
using ::testing::Return;

namespace android
{

class DialogMethodManagerTest : public ::testing::Test
{
protected:
    DialogMethodManager m_objManager;
};

TEST_F(DialogMethodManagerTest, EmptyManager)
{
    EXPECT_TRUE(m_objManager.IsEmpty());

    MockISipServerConnection objSsc;
    EXPECT_FALSE(m_objManager.HandleRequestWithinDialog(&objSsc));
}

TEST_F(DialogMethodManagerTest, AddAndRemoveMethod)
{
    MockIDialogMethod objDialogMethod;
    const AString strMethodName("Session_1");

    m_objManager.AddMethod(strMethodName, &objDialogMethod);
    EXPECT_FALSE(m_objManager.IsEmpty());

    m_objManager.RemoveMethod(strMethodName);
    EXPECT_TRUE(m_objManager.IsEmpty());
}

TEST_F(DialogMethodManagerTest, HandleRequestWithinDialog_Matched)
{
    MockIDialogMethod objDialogMethod;
    MockISipServerConnection objSsc;
    const AString strMethodName("Session_1");

    EXPECT_CALL(objDialogMethod, Dialog_Compare(&objSsc)).Times(1).WillOnce(Return(IMS_TRUE));
    EXPECT_CALL(objDialogMethod, Dialog_NotifyRequest(&objSsc)).Times(1).WillOnce(Return(IMS_TRUE));

    m_objManager.AddMethod(strMethodName, &objDialogMethod);

    EXPECT_TRUE(m_objManager.HandleRequestWithinDialog(&objSsc));
}

TEST_F(DialogMethodManagerTest, HandleRequestWithinDialog_NoMatch)
{
    MockIDialogMethod objDialogMethod;
    MockISipServerConnection objSsc;
    const AString strMethodName("Session_1");

    EXPECT_CALL(objDialogMethod, Dialog_Compare(&objSsc)).Times(1).WillOnce(Return(IMS_FALSE));
    EXPECT_CALL(objDialogMethod, Dialog_NotifyRequest(&objSsc)).Times(0);

    m_objManager.AddMethod(strMethodName, &objDialogMethod);

    EXPECT_FALSE(m_objManager.HandleRequestWithinDialog(&objSsc));
}

TEST_F(DialogMethodManagerTest, HandleRequestWithinDialog_NotifyFailed)
{
    MockIDialogMethod objDialogMethod;
    MockISipServerConnection objSsc;
    const AString strMethodName("Session_1");

    EXPECT_CALL(objDialogMethod, Dialog_Compare(&objSsc)).Times(1).WillOnce(Return(IMS_TRUE));
    EXPECT_CALL(objDialogMethod, Dialog_NotifyRequest(&objSsc))
            .Times(1)
            .WillOnce(Return(IMS_FALSE));

    m_objManager.AddMethod(strMethodName, &objDialogMethod);

    EXPECT_TRUE(m_objManager.HandleRequestWithinDialog(&objSsc));
}

}  // namespace android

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

#include "PlatformContext.h"

#include "CallControlHelper.h"
#include "ImsCoreContext.h"
#include "Reference.h"
#include "Replaces.h"

#include "TestCoreBase.h"

namespace android
{

class ReferenceTest : public TestCoreBase
{
protected:
    void SetUp() override
    {
        TestCoreBase::SetUp();

        m_pCallControlHelper = ImsCoreContext::GetInstance()->GetCallControlHelper();
    }

    void TearDown() override { TestCoreBase::TearDown(); }

protected:
    CallControlHelper* m_pCallControlHelper;
};

TEST_F(ReferenceTest, ConstructorCachesSessionId)
{
    const AString strCallId("call_123");
    const AString strLocalTag("local_123");
    const AString strRemoteTag("remote_123");
    Replaces objReplaces(strCallId, strLocalTag, strRemoteTag);

    // Add session to CallControlHelper
    const AString strSessionId = m_pCallControlHelper->CreateSessionId();
    Replaces* pReplacesForHelper = new Replaces(strCallId, strLocalTag, strRemoteTag);
    m_pCallControlHelper->AddSession(strSessionId, pReplacesForHelper);

    // Construct Reference with matching Replaces
    const AString strReferToUri("sip:1234@test.ims.com");
    const AString strReferMethod("INVITE");
    Reference objReference(m_pCoreService, strReferToUri, strReferMethod, objReplaces);

    // Verify GetReplaces() returns the cached session ID
    EXPECT_TRUE(objReference.GetReplaces().Equals(strSessionId));
}

TEST_F(ReferenceTest, SetReplacesUpdatesCache)
{
    // Construct Reference with dummy Replaces (not in helper)
    Replaces objTempReplaces(AString("call_0"), AString("tag_l"), AString("tag_r"));
    const AString strReferToUri("sip:4567@test.ims.com");
    const AString strReferMethod("INVITE");
    Reference objReference(m_pCoreService, strReferToUri, strReferMethod, objTempReplaces);

    // Should be Null initially because objTempReplaces is not in helper
    EXPECT_TRUE(objReference.GetReplaces().IsNull());

    // Create a new Replaces and add to helper
    const AString strCallId("call_456");
    const AString strLocalTag("local_456");
    const AString strRemoteTag("remote_456");

    const AString strSessionId = m_pCallControlHelper->CreateSessionId();
    Replaces* pReplacesForHelper = new Replaces(strCallId, strLocalTag, strRemoteTag);
    m_pCallControlHelper->AddSession(strSessionId, pReplacesForHelper);

    // Call SetReplaces with the new session ID (must be in STATE_INITIATED, which it is)
    IMS_RESULT nResult = objReference.SetReplaces(strSessionId);
    EXPECT_EQ(nResult, IMS_SUCCESS);

    // Verify GetReplaces() now returns the new session ID
    EXPECT_TRUE(objReference.GetReplaces().Equals(strSessionId));
}

}  // namespace android

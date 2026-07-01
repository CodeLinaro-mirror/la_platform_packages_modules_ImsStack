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

#include "private/ConfigurationManager.h"

#include "CallControlHelper.h"
#include "ImsCoreContext.h"
#include "Reference.h"
#include "Replaces.h"

#include "TestCoreBase.h"

using ::testing::Return;
using ::testing::ReturnRef;

namespace android
{

class TestReference : public Reference
{
public:
    TestReference(IN Service* pService, IN const AString& strReferToUri,
            IN const AString& strReferMethod, IN const Replaces& objReplaces) :
            Reference(pService, strReferToUri, strReferMethod, objReplaces)
    {
    }

    inline IMS_BOOL NotifySipRequestForTest(IN ISipServerConnection* piSsc)
    {
        return NotifySipRequest(piSsc);
    }
};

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

TEST_F(ReferenceTest, NotifySipRequest_SendFails_DoesNotCloseConnection)
{
    SetUpServerConnection();

    // Make sure the Reference is handled by the Engine
    ConfigurationManager::GetInstance()->DestroyConfigs();

    SipMethod objReferMethod(SipMethod::REFER);
    SetMethodForSipConnection(objReferMethod);
    ON_CALL(GetSsc(), GetMethod()).WillByDefault(ReturnRef(objReferMethod));
    ON_CALL(GetSipMsg(), GetMethod()).WillByDefault(ReturnRef(objReferMethod));
    ON_CALL(GetSipMsg(), GetType()).WillByDefault(Return(ISipMessage::TYPE_REQUEST));

    // Construct TestReference
    Replaces objReplaces(AString("call_123"), AString("local_123"), AString("remote_123"));
    const AString strReferToUri("sip:1234@test.ims.com");
    const AString strReferMethod("INVITE");
    TestReference objReference(m_pCoreService, strReferToUri, strReferMethod, objReplaces);
    InitMethod(&objReference);

    ON_CALL(GetSsc(), Send()).WillByDefault(Return(IMS_FAILURE));

    // Expect that Close() is NOT called on the SIP connection during NotifySipRequest
    EXPECT_CALL(GetSsc(), Close()).Times(0);

    // NotifySipRequest, which should fail (return IMS_FALSE)
    IMS_BOOL bResult = objReference.NotifySipRequestForTest(&GetSsc());
    EXPECT_FALSE(bResult);

    // Destroy, which should also NOT close the connection because it was cleared
    objReference.Destroy();

    // Re-initialize ConfigurationManager for subsequent tests
    ConfigurationManager::GetInstance()->Initialize();
}

}  // namespace android

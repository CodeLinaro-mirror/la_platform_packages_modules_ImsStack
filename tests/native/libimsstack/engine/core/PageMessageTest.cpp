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

#include "PageMessage.h"

#include "TestCoreBase.h"

using ::testing::Return;
using ::testing::ReturnRef;

namespace android
{

class PageMessageTest : public TestCoreBase
{
protected:
    void SetUp() override { TestCoreBase::SetUp(); }
    void TearDown() override { TestCoreBase::TearDown(); }
};

class TestPageMessage : public PageMessage
{
public:
    explicit TestPageMessage(IN Service* pService) :
            PageMessage(pService)
    {
    }

    inline IMS_BOOL NotifySipRequestForTest(IN ISipServerConnection* piSsc)
    {
        return NotifySipRequest(piSsc);
    }
};

TEST_F(PageMessageTest, NotifySipRequest_SendFails_DoesNotCloseConnection)
{
    SetUpServerConnection();

    // Make sure the PageMessage is handled by the Engine
    ConfigurationManager::GetInstance()->DestroyConfigs();

    SipMethod objMessageMethod(SipMethod::MESSAGE);
    SetMethodForSipConnection(objMessageMethod);
    ON_CALL(GetSsc(), GetMethod()).WillByDefault(ReturnRef(objMessageMethod));
    ON_CALL(GetSipMsg(), GetMethod()).WillByDefault(ReturnRef(objMessageMethod));
    ON_CALL(GetSipMsg(), GetType()).WillByDefault(Return(ISipMessage::TYPE_REQUEST));

    TestPageMessage objPageMessage(m_pCoreService);
    InitMethod(&objPageMessage);

    ON_CALL(GetSsc(), Send()).WillByDefault(Return(IMS_FAILURE));

    // Expect that Close() is NOT called on the connection during NotifySipRequest
    EXPECT_CALL(GetSsc(), Close()).Times(0);

    // NotifySipRequest, which should fail (return IMS_FALSE)
    IMS_BOOL bResult = objPageMessage.NotifySipRequestForTest(&GetSsc());
    EXPECT_FALSE(bResult);

    // Destroy, which should also NOT close the connection because it was cleared
    objPageMessage.Destroy();

    // Re-initialize ConfigurationManager for subsequent tests
    ConfigurationManager::GetInstance()->Initialize();
}

TEST_F(PageMessageTest, NotifySipRequest_InitResponseFails_DoesNotCloseConnection)
{
    SetUpServerConnection();

    // Make sure the PageMessage is handled by the Engine
    ConfigurationManager::GetInstance()->DestroyConfigs();

    SipMethod objMessageMethod(SipMethod::MESSAGE);
    SetMethodForSipConnection(objMessageMethod);
    ON_CALL(GetSsc(), GetMethod()).WillByDefault(ReturnRef(objMessageMethod));
    ON_CALL(GetSipMsg(), GetMethod()).WillByDefault(ReturnRef(objMessageMethod));
    ON_CALL(GetSipMsg(), GetType()).WillByDefault(Return(ISipMessage::TYPE_REQUEST));

    TestPageMessage objPageMessage(m_pCoreService);
    InitMethod(&objPageMessage);

    // Make InitResponse fail
    ON_CALL(GetSsc(), InitResponse(SipStatusCode::SC_200)).WillByDefault(Return(IMS_FAILURE));

    // Expect that Close() is NOT called on the connection during NotifySipRequest
    EXPECT_CALL(GetSsc(), Close()).Times(0);

    // NotifySipRequest, which should fail (return IMS_FALSE)
    IMS_BOOL bResult = objPageMessage.NotifySipRequestForTest(&GetSsc());
    EXPECT_FALSE(bResult);

    // Destroy, which should also NOT close the connection because it was cleared
    objPageMessage.Destroy();

    // Re-initialize ConfigurationManager for subsequent tests
    ConfigurationManager::GetInstance()->Initialize();
}

}  // namespace android

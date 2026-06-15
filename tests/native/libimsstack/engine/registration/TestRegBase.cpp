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
#include "TestThreadService.h"

#include "private/ConfigurationManager.h"
#include "private/SubscriberConfig.h"
#include "private/TestAppConfig.h"

#include "TestCoreService.h"
#include "TestImsCoreContext.h"
#include "TestRegBase.h"

using ::testing::_;
using ::testing::Invoke;
using ::testing::Return;

namespace android
{

TestRegBase::TestRegBase() :
        m_strAppId(TestAppConfig::TEST_APP_NAME),
        m_strServiceId(TestAppConfig::TEST_SERVICE_NAME_1),
        m_pThreadService(new TestThreadService()),
        m_pImsCoreContext(IMS_NULL),
        m_pCoreService(IMS_NULL)
{
    PlatformContext::GetInstance()->SetService(PlatformContext::SERVICE_THREAD, m_pThreadService);
    m_pCoreService = new TestCoreService(IMS_FALSE);
}

TestRegBase::~TestRegBase()
{
    if (m_pCoreService != IMS_NULL)
    {
        delete m_pCoreService;
    }

    PlatformContext::GetInstance()->SetService(PlatformContext::SERVICE_THREAD, IMS_NULL);

    if (m_pThreadService != IMS_NULL)
    {
        m_pThreadService->Destroy();
    }
}

void TestRegBase::SetUp()
{
    m_pImsCoreContext = new TestImsCoreContext();

    ON_CALL(m_pImsCoreContext->GetMockServiceManager(), GetService(_, _, _))
            .WillByDefault(Return(m_pCoreService));

    ConfigurationManager* pConfigMngr = ConfigurationManager::GetInstance();
    pConfigMngr->Initialize();

    SubscriberConfig* pSubConfig = const_cast<SubscriberConfig*>(
            pConfigMngr->GetSubscriberConfig(SubscriberConfig::GetDefaultId(), IMS_SLOT_0));
    ASSERT_NE(pSubConfig, nullptr);
    pSubConfig->UpdateSubscriberInfo(DOMAIN, IMPI, IMPU);
}

void TestRegBase::TearDown()
{
    ConfigurationManager::GetInstance()->DestroyConfigs();

    if (m_pImsCoreContext != IMS_NULL)
    {
        delete m_pImsCoreContext;
        m_pImsCoreContext = IMS_NULL;
    }
}

void TestRegBase::StartMessageHandler(IN ImsActivity* pActivity)
{
    m_objActivityManager.Attach(pActivity);

    ON_CALL(m_pThreadService->GetMockThread(), PostMessageI(_))
            .WillByDefault(Invoke(
                    [&](IN ImsMessage& objMsg)
                    {
                        return m_objActivityManager.HandleMessage(objMsg);
                    }));
}

void TestRegBase::StopMessageHandler(IN ImsActivity* pActivity)
{
    m_objActivityManager.Detach(pActivity);
}

}  // namespace android

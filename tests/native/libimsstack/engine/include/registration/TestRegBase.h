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

#include "ImsActivityManager.h"

class TestThreadService;

class TestImsCoreContext;
class TestCoreService;

namespace android
{

class TestRegBase : public ::testing::Test
{
public:
    TestRegBase();
    ~TestRegBase() override;

protected:
    void SetUp() override;
    void TearDown() override;

    void StartMessageHandler(IN ImsActivity* pActivity);
    void StopMessageHandler(IN ImsActivity* pActivity);

protected:
    static constexpr const IMS_CHAR* DOMAIN = "test.ims.com";
    static constexpr const IMS_CHAR* IMPI = "1234@test.ims.com";
    static constexpr const IMS_CHAR* IMPU = "sip:1234@test.ims.com";

    AString m_strAppId;
    AString m_strServiceId;
    ImsActivityManager m_objActivityManager;
    TestThreadService* m_pThreadService;
    TestImsCoreContext* m_pImsCoreContext;
    TestCoreService* m_pCoreService;
};

}  // namespace android

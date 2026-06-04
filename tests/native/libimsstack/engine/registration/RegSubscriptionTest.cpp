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

#include "private/ConfigurationManager.h"

#include "RegKey.h"
#include "SipAddress.h"

#define private   public
#define protected public
#include "RegSubscription.h"
#include "RegStateTracker.h"
#undef private
#undef protected

namespace android
{

class RegSubscriptionTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        ConfigurationManager::GetInstance()->Initialize();

        m_pRegStateTracker = new RegStateTracker();

        m_objContact.Create("sip:user@192.168.0.1:5060");
        m_pRegStateTracker->m_objPreferredContactAddress = m_objContact;
    }

    void TearDown() override { m_pRegStateTracker = IMS_NULL; }

protected:
    RcPtr<RegStateTracker> m_pRegStateTracker;
    SipAddress m_objContact;
};

TEST_F(RegSubscriptionTest, ValidateRequestUri)
{
    RegKey objRegKey(IMS_SLOT_0, 1);
    RegSubscription objRegSub(objRegKey, m_pRegStateTracker.Get());

    // Same IP/Port, but different user part
    SipAddress objRequestUri(m_objContact);
    objRequestUri.SetUser("other");

    EXPECT_TRUE(objRegSub.ValidateRequestUri(objRequestUri, IMS_NULL));

    // Different Port
    objRequestUri.SetUser("user");
    objRequestUri.SetPort(5061);

    EXPECT_FALSE(objRegSub.ValidateRequestUri(objRequestUri, IMS_NULL));

    // Different IP
    objRequestUri.SetHost("192.168.0.2");
    objRequestUri.SetPort(5060);

    EXPECT_FALSE(objRegSub.ValidateRequestUri(objRequestUri, IMS_NULL));
}

}  // namespace android

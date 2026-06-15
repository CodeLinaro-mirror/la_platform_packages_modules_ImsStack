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

#include "IpAddress.h"

#include "FakeRegistration.h"
#include "SipAddress.h"
#include "Sip.h"

#include "TestRegBase.h"

namespace android
{

class FakeRegistrationTest : public TestRegBase
{
public:
    inline FakeRegistrationTest() :
            m_piRegEx(IMS_NULL),
            m_pFakeRegistration(IMS_NULL)
    {
    }

protected:
    void SetUp() override
    {
        TestRegBase::SetUp();

        m_pFakeRegistration = new FakeRegistration();
        m_piRegEx = m_pFakeRegistration;
    }

    void TearDown() override
    {
        if (m_pFakeRegistration != IMS_NULL)
        {
            delete m_pFakeRegistration;
            m_pFakeRegistration = IMS_NULL;
        }

        TestRegBase::TearDown();
    }

protected:
    IRegistrationEx* m_piRegEx;
    FakeRegistration* m_pFakeRegistration;
};

TEST_F(FakeRegistrationTest, StorePersistentHeaders_SpecificTransportProtocol)
{
    SipAddress objAor;
    ASSERT_TRUE(objAor.Create(IMPU));
    ASSERT_TRUE(m_pFakeRegistration->Create(1, objAor, IMS_TRUE));

    // Add a dummy contact and register a service on it so it's not considered "empty"
    IpAddress objIp("192.168.0.1");
    IRegContact* piContact = m_piRegEx->CreateContact(objIp, 5060);
    ASSERT_NE(piContact, nullptr);
    ASSERT_TRUE(m_piRegEx->CreateBinding(m_strAppId, m_strServiceId));
    piContact->AddService(m_strAppId, m_strServiceId);

    const RegStateTracker* pTracker = m_piRegEx->GetStateTracker();
    ASSERT_NE(pTracker, nullptr);
    EXPECT_EQ(pTracker->GetTransportExt(), Sip::TRANSPORT_EXT_ANY);

    // Set a target transport protocol to TCP
    IRegParameter* piRegParam = m_piRegEx->GetParameter();
    ASSERT_NE(piRegParam, nullptr);
    piRegParam->SetTransportExt(Sip::TRANSPORT_EXT_TCP);

    // Trigger registration.
    // PostMessage will synchronously processed and it triggers StorePersistentHeaders.
    StartMessageHandler(m_pFakeRegistration);
    EXPECT_EQ(m_piRegEx->Register(), IMS_SUCCESS);
    StopMessageHandler(m_pFakeRegistration);

    // Verify the specific transport protocol.
    EXPECT_EQ(pTracker->GetTransportExt(), Sip::TRANSPORT_EXT_TCP);

    m_piRegEx->DestroyBinding(m_strAppId, m_strServiceId);
}

TEST_F(FakeRegistrationTest, StorePersistentHeaders_DefaultTransportProtocol)
{
    SipAddress objAor;
    ASSERT_TRUE(objAor.Create(IMPU));
    ASSERT_TRUE(m_pFakeRegistration->Create(1, objAor, IMS_TRUE));

    const RegStateTracker* pTracker = m_piRegEx->GetStateTracker();
    ASSERT_NE(pTracker, nullptr);

    // Add a dummy contact and register a service on it so it's not considered "empty"
    IpAddress objIp("192.168.0.1");
    IRegContact* piContact = m_piRegEx->CreateContact(objIp, 5060);
    ASSERT_NE(piContact, nullptr);
    ASSERT_TRUE(m_piRegEx->CreateBinding(m_strAppId, m_strServiceId));
    piContact->AddService(m_strAppId, m_strServiceId);

    // Trigger registration without setting any specific transport protocol.
    StartMessageHandler(m_pFakeRegistration);
    EXPECT_EQ(m_piRegEx->Register(), IMS_SUCCESS);
    StopMessageHandler(m_pFakeRegistration);

    // Verify the default value.
    EXPECT_EQ(pTracker->GetTransportExt(), Sip::TRANSPORT_EXT_ANY);

    m_piRegEx->DestroyBinding(m_strAppId, m_strServiceId);
}

}  // namespace android

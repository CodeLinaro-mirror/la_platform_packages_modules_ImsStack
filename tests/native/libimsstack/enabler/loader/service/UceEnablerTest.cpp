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

#include "ImsMap.h"

#include "UceFactory.h"
#include "service/UceEnabler.h"

#include "TestDeviceConfig.h"

namespace android
{

class TestUceFactory : public UceFactory
{
public:
    inline TestUceFactory() :
            UceFactory()
    {
    }

public:
    inline static UceFactory* GetUceFactory() { return UceFactory::m_gpUceFactory; }
    inline static void SetUceFactory(IN UceFactory* gpUceFactory)
    {
        UceFactory::m_gpUceFactory = gpUceFactory;
    }
    inline static const ImsMap<IMS_SINT32, UceApp*>& GetUceManagers()
    {
        return UceFactory::m_objUceManagers;
    }
    inline static void SetUceManagers(IN const ImsMap<IMS_SINT32, UceApp*>& objUceManagers)
    {
        UceFactory::m_objUceManagers = objUceManagers;
    }
    inline static void DestroyUceFactory()
    {
        if (UceFactory::m_gpUceFactory != IMS_NULL)
        {
            delete UceFactory::m_gpUceFactory;
            UceFactory::m_gpUceFactory = IMS_NULL;
        }
    }
};

class UceEnablerTest : public ::testing::Test
{
public:
    inline UceEnablerTest() :
            m_pUceFactory(IMS_NULL)
    {
    }

protected:
    void SetUp() override
    {
        m_objDeviceConfig.SetUp();

        m_pUceFactory = TestUceFactory::GetUceFactory();
        m_objUceManagers = TestUceFactory::GetUceManagers();

        TestUceFactory::SetUceFactory(IMS_NULL);
        TestUceFactory::SetUceManagers(ImsMap<IMS_SINT32, UceApp*>());
    }
    void TearDown() override
    {
        TestUceFactory::DestroyUceFactory();

        TestUceFactory::SetUceFactory(m_pUceFactory);
        TestUceFactory::SetUceManagers(m_objUceManagers);

        m_objDeviceConfig.TearDown();
    }

protected:
    UceFactory* m_pUceFactory;
    ImsMap<IMS_SINT32, UceApp*> m_objUceManagers;
    TestDeviceConfig m_objDeviceConfig;
};

TEST_F(UceEnablerTest, StartWhenUceEnabled)
{
    m_objDeviceConfig.OverrideUceEnabled(IMS_TRUE);

    UceEnabler objUceEnabler(IMS_SLOT_0);
    objUceEnabler.Start();

    EXPECT_NE(TestUceFactory::GetUceFactory(), IMS_NULL);
    EXPECT_FALSE(TestUceFactory::GetUceManagers().IsEmpty());

    objUceEnabler.Stop();

    EXPECT_NE(TestUceFactory::GetUceFactory(), IMS_NULL);
    EXPECT_TRUE(TestUceFactory::GetUceManagers().IsEmpty());
}

TEST_F(UceEnablerTest, StartWhenUceEnabled_MultiSlot)
{
    m_objDeviceConfig.OverrideUceEnabled(IMS_TRUE);

    UceEnabler objUceEnabler0(IMS_SLOT_0);
    UceEnabler objUceEnabler1(IMS_SLOT_1);

    objUceEnabler0.Start();
    objUceEnabler1.Start();

    EXPECT_NE(TestUceFactory::GetUceFactory(), IMS_NULL);
    EXPECT_EQ(TestUceFactory::GetUceManagers().GetSize(), 2);
    EXPECT_NE(UceFactory::GetUceApp(IMS_SLOT_0), IMS_NULL);
    EXPECT_NE(UceFactory::GetUceApp(IMS_SLOT_1), IMS_NULL);

    objUceEnabler0.Stop();
    EXPECT_EQ(TestUceFactory::GetUceManagers().GetSize(), 1);
    EXPECT_EQ(UceFactory::GetUceApp(IMS_SLOT_0), IMS_NULL);
    EXPECT_NE(UceFactory::GetUceApp(IMS_SLOT_1), IMS_NULL);

    objUceEnabler1.Stop();
    EXPECT_TRUE(TestUceFactory::GetUceManagers().IsEmpty());
}

TEST_F(UceEnablerTest, StartWhenUceDisabled)
{
    m_objDeviceConfig.OverrideUceEnabled(IMS_FALSE);

    UceEnabler objUceEnabler(IMS_SLOT_0);
    objUceEnabler.Start();

    EXPECT_EQ(TestUceFactory::GetUceFactory(), IMS_NULL);

    objUceEnabler.Stop();

    EXPECT_EQ(TestUceFactory::GetUceFactory(), IMS_NULL);
}

TEST_F(UceEnablerTest, StopWhenUceDisabled)
{
    m_objDeviceConfig.OverrideUceEnabled(IMS_FALSE);

    UceEnabler objUceEnabler(IMS_SLOT_0);
    objUceEnabler.Stop();

    EXPECT_EQ(TestUceFactory::GetUceFactory(), IMS_NULL);
}

}  // namespace android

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
#include <mutex>
#include <thread>
#include <vector>

#include "PlatformContext.h"

#include "util/CallerPreferenceManager.h"

#include "TestMutexService.h"

namespace android
{

namespace
{
// A real mutex implementation for testing concurrency
class RealMutex : public IMutex
{
public:
    RealMutex() = default;
    ~RealMutex() override = default;

    void Lock() override { m_objMutex.lock(); }
    void Unlock() override { m_objMutex.unlock(); }

private:
    std::mutex m_objMutex;
};
}  // namespace

class CallerPreferenceManagerTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        m_objMutexService.SetMutex(&m_objRealMutex);
        PlatformContext::GetInstance()->SetService(
                PlatformContext::SERVICE_MUTEX, &m_objMutexService);
    }

    void TearDown() override
    {
        PlatformContext::GetInstance()->SetService(PlatformContext::SERVICE_MUTEX, IMS_NULL);
    }

protected:
    RealMutex m_objRealMutex;
    TestMutexService m_objMutexService;
};

TEST_F(CallerPreferenceManagerTest, BasicOperations)
{
    CallerPreferenceManager objCallerPrefManager;
    const AString strName("testName");
    const AString strDialogId("dialog1");

    objCallerPrefManager.CreatePreferenceWrapper(strName, strDialogId);

    ImsList<AString> objAcceptContacts;
    const AString strAcceptContact1("*;audio");
    objAcceptContacts.Append(strAcceptContact1);
    objAcceptContacts.Append(AString("*;video"));

    objCallerPrefManager.UpdateAcceptContacts(strName, objAcceptContacts);

    const ImsList<AString> objRetrieved = objCallerPrefManager.GetAcceptContacts(strDialogId);
    ASSERT_EQ(objRetrieved.GetSize(), 2);
    EXPECT_EQ(objRetrieved.GetValueAt(0), strAcceptContact1);

    const ImsList<AString> objRetrievedByName =
            objCallerPrefManager.GetAcceptContactsByName(strName);
    EXPECT_EQ(objRetrievedByName.GetSize(), 2);

    const AString strNewDialogId("dialog2");
    objCallerPrefManager.UpdateDialogId(strName, strNewDialogId);

    // Old: 0, New: 2
    EXPECT_EQ(objCallerPrefManager.GetAcceptContacts(strDialogId).GetSize(), 0);
    EXPECT_EQ(objCallerPrefManager.GetAcceptContacts(strNewDialogId).GetSize(), 2);

    objCallerPrefManager.DestroyPreferenceWrapper(strName);
    EXPECT_EQ(objCallerPrefManager.GetAcceptContacts(strNewDialogId).GetSize(), 0);
}

TEST_F(CallerPreferenceManagerTest, Concurrency)
{
    CallerPreferenceManager objCallerPrefManager;
    const IMS_SINT32 nIterations = 1000;
    const AString strName("concurrentTestName");
    const AString strDialogId("concurrent_dialog");

    // Initialize
    objCallerPrefManager.CreatePreferenceWrapper(strName, strDialogId);
    ImsList<AString> objInitialAcceptContacts;
    objInitialAcceptContacts.Append(AString("*;audio"));
    objCallerPrefManager.UpdateAcceptContacts(strName, objInitialAcceptContacts);

    std::thread objWriter(
            [&]()
            {
                for (IMS_SINT32 i = 0; i < nIterations; ++i)
                {
                    AString strAcceptContact;
                    strAcceptContact.Sprintf("*;audio_%d", i);
                    ImsList<AString> objAcceptContacts;
                    objAcceptContacts.Append(strAcceptContact);
                    objCallerPrefManager.UpdateAcceptContacts(strName, objAcceptContacts);
                }
            });

    std::thread objReader(
            [&]()
            {
                for (IMS_SINT32 i = 0; i < nIterations; ++i)
                {
                    ImsList<AString> objAcceptContacts =
                            objCallerPrefManager.GetAcceptContacts(strDialogId);
                    if (objAcceptContacts.GetSize() > 0)
                    {
                        AString strValue = objAcceptContacts.GetValueAt(0);
                        (void)strValue;
                    }
                }
            });

    std::thread objDestroyer(
            [&]()
            {
                for (IMS_SINT32 i = 0; i < nIterations; ++i)
                {
                    objCallerPrefManager.DestroyPreferenceWrapper(strName);
                    objCallerPrefManager.CreatePreferenceWrapper(strName, strDialogId);
                    ImsList<AString> objAcceptContacts;
                    objAcceptContacts.Append(AString("*;video"));
                    objCallerPrefManager.UpdateAcceptContacts(strName, objAcceptContacts);
                }
            });

    objWriter.join();
    objReader.join();
    objDestroyer.join();
}

}  // namespace android

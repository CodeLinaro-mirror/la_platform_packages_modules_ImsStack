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
#include <thread>
#include <vector>

#include "SipDialogState.h"
#include "SipManager.h"
#include "StaticSip.h"

namespace android
{

class TestSipDialogState : public SipDialogState
{
public:
    explicit TestSipDialogState(const AString& strCallId) :
            SipDialogState()
    {
        m_strCallId = strCallId;
    }
};

class SipManagerTest : public ::testing::Test
{
protected:
    void SetUp() override { StaticSip::Initialize(); }

    void TearDown() override { StaticSip::Uninitialize(); }
};

TEST_F(SipManagerTest, ConcurrentDialogStateOperations)
{
    SipManager* pSipManager = SipManager::GetInstance();
    ASSERT_NE(pSipManager, IMS_NULL);

    // Create some dummy dialog states with different Call-IDs
    RcPtr<TestSipDialogState> pDialogState1(new TestSipDialogState("call-id-1"));
    RcPtr<TestSipDialogState> pDialogState2(new TestSipDialogState("call-id-2"));
    RcPtr<TestSipDialogState> pDialogState3(new TestSipDialogState("call-id-3"));

    // We will use these to lookup.
    // To ensure CompareTo returns early (NOT_MATCHED), we look up with a different Call-ID.
    RcPtr<TestSipDialogState> pLookUpDialogState(new TestSipDialogState("call-id-lookup"));

    const IMS_SINT32 nNumOfThreads = 10;
    const IMS_SINT32 nIterations = 1000;
    std::vector<std::thread> objThreads;

    // Thread to repeatedly attach/detach dialog-state-1
    objThreads.push_back(std::thread(
            [pSipManager, pDialogState1]()
            {
                for (IMS_SINT32 i = 0; i < nIterations; ++i)
                {
                    pSipManager->AttachDialogState(pDialogState1.Get());
                    std::this_thread::yield();
                    pSipManager->DetachDialogState(pDialogState1.Get());
                }
            }));

    // Thread to repeatedly attach/detach dialog-state-2
    objThreads.push_back(std::thread(
            [pSipManager, pDialogState2]()
            {
                for (IMS_SINT32 i = 0; i < nIterations; ++i)
                {
                    pSipManager->AttachDialogState(pDialogState2.Get());
                    std::this_thread::yield();
                    pSipManager->DetachDialogState(pDialogState2.Get());
                }
            }));

    // Thread to repeatedly attach/detach dialog-state-3
    objThreads.push_back(std::thread(
            [pSipManager, pDialogState3]()
            {
                for (IMS_SINT32 i = 0; i < nIterations; ++i)
                {
                    pSipManager->AttachDialogState(pDialogState3.Get());
                    std::this_thread::yield();
                    pSipManager->DetachDialogState(pDialogState3.Get());
                }
            }));

    // Multiple threads to repeatedly lookup-dialog-state
    for (IMS_SINT32 i = 0; i < nNumOfThreads - 3; ++i)
    {
        objThreads.push_back(std::thread(
                [pSipManager, pLookUpDialogState]()
                {
                    for (IMS_SINT32 j = 0; j < nIterations; ++j)
                    {
                        // Lookup will iterate the list.
                        // Since lookup-dialog-state has a different Call-ID than dialog-state1/2/3,
                        // CompareTo will always return NOT_MATCHED and won't crash on null
                        // SipMessage.
                        RcPtr<SipDialogState> pDialogState =
                                pSipManager->LookupDialogState(pLookUpDialogState.Get(), IMS_NULL);
                        EXPECT_TRUE(pDialogState.IsNull());
                    }
                }));
    }

    for (auto& objThread : objThreads)
    {
        objThread.join();
    }
}

}  // namespace android

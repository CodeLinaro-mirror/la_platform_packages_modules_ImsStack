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

#include "CallControlHelper.h"
#include "Replaces.h"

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

class CallControlHelperTest : public ::testing::Test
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

TEST_F(CallControlHelperTest, BasicOperations)
{
    CallControlHelper objCallControlHelper;

    EXPECT_EQ(objCallControlHelper.GetSessionCount(), 0);

    const AString strSessionId = objCallControlHelper.CreateSessionId();
    EXPECT_NE(strSessionId.GetLength(), 0);

    const AString strCallId("call_1");
    Replaces* pReplaces = new Replaces(strCallId, AString("local_tag_1"), AString("remote_tag_1"));
    objCallControlHelper.AddSession(strSessionId, pReplaces);

    EXPECT_EQ(objCallControlHelper.GetSessionCount(), 1);

    Replaces* pRetrievedReplaces = objCallControlHelper.GetReplacesFromSessionId(strSessionId);
    EXPECT_NE(pRetrievedReplaces, IMS_NULL);
    EXPECT_EQ(pRetrievedReplaces->GetCallId(), strCallId);

    const AString strRetrievedSessionId = objCallControlHelper.GetSessionIdFromReplaces(pReplaces);
    EXPECT_EQ(strRetrievedSessionId, strSessionId);

    objCallControlHelper.RemoveSession(strSessionId);
    EXPECT_EQ(objCallControlHelper.GetSessionCount(), 0);
    EXPECT_EQ(objCallControlHelper.GetReplacesFromSessionId(strSessionId), IMS_NULL);
}

TEST_F(CallControlHelperTest, Concurrency)
{
    CallControlHelper objCallControlHelper;
    const IMS_SINT32 nIterations = 1000;

    std::thread objWriter(
            [&]()
            {
                for (IMS_SINT32 i = 0; i < nIterations; ++i)
                {
                    AString strSessionId;
                    strSessionId.Sprintf("session_%d", i);
                    Replaces* pReplaces =
                            new Replaces(AString("call_1"), AString("local"), AString("remote"));
                    objCallControlHelper.AddSession(strSessionId, pReplaces);
                }
            });

    std::thread objReader(
            [&]()
            {
                for (IMS_SINT32 i = 0; i < nIterations; ++i)
                {
                    AString strSessionId;
                    strSessionId.Sprintf("session_%d", i);
                    Replaces* pReplaces =
                            objCallControlHelper.GetReplacesFromSessionId(strSessionId);
                    if (pReplaces != nullptr)
                    {
                        AString strCallId = pReplaces->GetCallId();
                        (void)strCallId;
                    }
                    objCallControlHelper.GetSessionCount();
                }
            });

    std::thread objDestroyer(
            [&]()
            {
                for (IMS_SINT32 i = 0; i < nIterations; ++i)
                {
                    AString strSessionId;
                    strSessionId.Sprintf("session_%d", i);
                    objCallControlHelper.RemoveSession(strSessionId);
                }
            });

    objWriter.join();
    objReader.join();
    objDestroyer.join();
}

}  // namespace android

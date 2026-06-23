/*
 * Copyright (C) 2022 The Android Open Source Project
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
#include <gmock/gmock.h>
#include "def/UceDef.h"
#include "subscribe/UceNotifyMessageBody.h"
#include "subscribe/UceXmlDocumentHelperThread.h"
#include "subscribe/UceNonCapabilityUser.h"
#include "MockIThread.h"
#include "MockIXmlTransaction.h"
#include "MockIXmlResponse.h"
#include "TestThreadService.h"
#include "PlatformContext.h"
#include "IXmlResponse.h"
#include "ImsMessageDef.h"
#include "ServiceMessage.h"
#include "ServiceTimer.h"
#include "ServiceTrace.h"

using ::testing::_;
using ::testing::Return;
using ::testing::ReturnNull;

__IMS_TRACE_TAG_UCE__;

class TestUceXmlDocumentHelperThread : public UceXmlDocumentHelperThread
{
public:
    TestUceXmlDocumentHelperThread() :
            UceXmlDocumentHelperThread(AString("UceXmlDocumentHelperThread"), 0)
    {
    }
    virtual ~TestUceXmlDocumentHelperThread() override {}

    void setThread(IThread* piThread) { m_piThread = piThread; }
    IThread* getThread() { return GetThread(); }
    void push(IXmlTransaction* xmlTxn) { m_objTransactionQueue.Push(xmlTxn); }
    ImsList<UceNotifyBodyPartData*>& getBodyParts() { return m_objBodyParts; }
    ImsList<AString>& getRlmiCidList() { return m_objRlmiCidList; }
    void initPidfXmls() { m_pPidfXmls = new UcePidfXmls(); }

    MOCK_METHOD(void, Uninitialize, (), (override));
    void RealUninitialize() { UceXmlDocumentHelperThread::Uninitialize(); }

    IMS_BOOL TestOnStart()
    {
        IMSMSG msg(IMS_MSG_START, 0, 0, 0);
        return OnStart(msg);
    }
    IMS_BOOL TestInitialize() { return Initialize(); }
    IXmlTransactionProvider* getXmlTransactionProvider() { return m_pXMLTransactionProvider; }
};

class UceXmlDocumentHelperThreadTest : public ::testing::Test
{
public:
    inline UceXmlDocumentHelperThreadTest() :
            m_pThreadService(new TestThreadService()),
            objMockIThread(m_pThreadService->GetMockThread())
    {
        pUceXmlDocumentHelperThread = IMS_NULL;
    }
    TestThreadService* m_pThreadService;
    MockIThread& objMockIThread;
    TestUceXmlDocumentHelperThread* pUceXmlDocumentHelperThread;

protected:
    virtual void SetUp() override
    {
        pUceXmlDocumentHelperThread = new TestUceXmlDocumentHelperThread();
        ASSERT_TRUE(pUceXmlDocumentHelperThread != nullptr);
        PlatformContext::GetInstance()->SetService(
                PlatformContext::SERVICE_THREAD, m_pThreadService);
    }

    virtual void TearDown() override
    {
        if (pUceXmlDocumentHelperThread)
        {
            pUceXmlDocumentHelperThread->Terminate();
            delete pUceXmlDocumentHelperThread;
            pUceXmlDocumentHelperThread = IMS_NULL;
        }
        PlatformContext::GetInstance()->SetService(PlatformContext::SERVICE_THREAD, IMS_NULL);

        if (m_pThreadService)
        {
            delete m_pThreadService;
            m_pThreadService = IMS_NULL;
        }
    }
};

TEST_F(UceXmlDocumentHelperThreadTest, XmlTransaction_NotifyParsingCompletedWithNoMatched)
{
    IMS_TRACE_D("XmlTransaction_NotifyParsingCompletedWithNoMatched", 0, 0, 0);
    EXPECT_EQ(IMS_FAILURE,
            pUceXmlDocumentHelperThread->XmlTransaction_NotifyParsingCompleted(IMS_NULL));

    MockIXmlTransaction objMockIXmlTransaction;
    pUceXmlDocumentHelperThread->push(&objMockIXmlTransaction);
    EXPECT_EQ(IMS_FAILURE,
            pUceXmlDocumentHelperThread->XmlTransaction_NotifyParsingCompleted(IMS_NULL));
}

TEST_F(UceXmlDocumentHelperThreadTest, XmlTransaction_NotifyParsingCompleted)
{
    IMS_TRACE_D("XmlTransaction_NotifyParsingCompleted", 0, 0, 0);

    MockIXmlTransaction objMockIXmlTransaction;
    pUceXmlDocumentHelperThread->push(&objMockIXmlTransaction);

    ON_CALL(objMockIXmlTransaction, GetResponse).WillByDefault(ReturnNull());
    EXPECT_EQ(IMS_FAILURE,
            pUceXmlDocumentHelperThread->XmlTransaction_NotifyParsingCompleted(
                    &objMockIXmlTransaction));

    MockIXmlResponse objMockIXmlResponse;
    pUceXmlDocumentHelperThread->push(&objMockIXmlTransaction);
    ON_CALL(objMockIXmlTransaction, GetResponse).WillByDefault(Return(&objMockIXmlResponse));
    ON_CALL(objMockIXmlResponse, GetResponseCode)
            .WillByDefault(Return(IXmlResponse::RESPONSE_CODE_SUCCESS));
    ON_CALL(objMockIXmlResponse, GetDocument).WillByDefault(ReturnNull());
    EXPECT_EQ(IMS_FAILURE,
            pUceXmlDocumentHelperThread->XmlTransaction_NotifyParsingCompleted(
                    &objMockIXmlTransaction));
}

TEST_F(UceXmlDocumentHelperThreadTest, StartWithActive)
{
    IMS_TRACE_D("StartWithActive", 0, 0, 0);
    EXPECT_CALL(objMockIThread, SetRunnable).Times(1);
    EXPECT_CALL(objMockIThread, Activate).Times(1).WillRepeatedly(Return(IMS_FALSE));
    EXPECT_FALSE(pUceXmlDocumentHelperThread->Start("Test"));
}

TEST_F(UceXmlDocumentHelperThreadTest, StartWithActiveFailed)
{
    IMS_TRACE_D("StartWithActiveFailed", 0, 0, 0);
    EXPECT_CALL(objMockIThread, SetRunnable).Times(1);
    EXPECT_CALL(objMockIThread, Activate).Times(1).WillRepeatedly(Return(IMS_TRUE));
    EXPECT_TRUE(pUceXmlDocumentHelperThread->Start("Test"));
}

TEST_F(UceXmlDocumentHelperThreadTest, Terminate)
{
    IMS_TRACE_D("Terminate", 0, 0, 0);
    EXPECT_CALL(objMockIThread, Deactivate).Times(0);
    pUceXmlDocumentHelperThread->Terminate();

    EXPECT_EQ(IMS_NULL, pUceXmlDocumentHelperThread->getThread());
}

TEST_F(UceXmlDocumentHelperThreadTest, TerminateOrdering)
{
    IMS_TRACE_D("TerminateOrdering", 0, 0, 0);

    // Start the thread to make it non-null
    EXPECT_CALL(objMockIThread, SetRunnable).Times(1);
    EXPECT_CALL(objMockIThread, Activate).WillOnce(Return(IMS_TRUE));
    ASSERT_TRUE(pUceXmlDocumentHelperThread->Start("Test"));

    // Verify ordering: Deactivate must be called BEFORE Uninitialize
    testing::InSequence s;
    EXPECT_CALL(objMockIThread, Deactivate).Times(1);
    EXPECT_CALL(*pUceXmlDocumentHelperThread, Uninitialize)
            .Times(1)
            .WillOnce(testing::Invoke(pUceXmlDocumentHelperThread,
                    &TestUceXmlDocumentHelperThread::RealUninitialize));

    pUceXmlDocumentHelperThread->Terminate();
    EXPECT_EQ(IMS_NULL, pUceXmlDocumentHelperThread->getThread());
}

TEST_F(UceXmlDocumentHelperThreadTest, SendMsg)
{
    IMS_TRACE_D("SendMsg", 0, 0, 0);
    EXPECT_CALL(objMockIThread, PostMessageI(_, _, _)).Times(1);
    pUceXmlDocumentHelperThread->SendMsg(0, 0, 0);

    pUceXmlDocumentHelperThread->setThread(&objMockIThread);
    pUceXmlDocumentHelperThread->SendMsg(0, 0, 0);

    // Reset the mock thread after testing.
    pUceXmlDocumentHelperThread->setThread(IMS_NULL);
}

TEST_F(UceXmlDocumentHelperThreadTest, XmlState_NotifyStateChanged)
{
    IMS_TRACE_D("SendMsg", 0, 0, 0);
    pUceXmlDocumentHelperThread->XmlState_NotifyStateChanged();
    EXPECT_EQ(IMS_NULL, pUceXmlDocumentHelperThread->getThread());
}

TEST_F(UceXmlDocumentHelperThreadTest, InitializeTransactionProviderOnStart)
{
    IMS_TRACE_D("InitializeTransactionProviderOnStart", 0, 0, 0);
    EXPECT_EQ(IMS_NULL, pUceXmlDocumentHelperThread->getXmlTransactionProvider());

    pUceXmlDocumentHelperThread->TestOnStart();

    EXPECT_NE(IMS_NULL, pUceXmlDocumentHelperThread->getXmlTransactionProvider());
}

TEST_F(UceXmlDocumentHelperThreadTest, ReceivedRlmiNotifyMessageHandler_MultipleCalls)
{
    IMS_TRACE_D("ReceivedRlmiNotifyMessageHandler_MultipleCalls", 0, 0, 0);

    EXPECT_CALL(objMockIThread, SetRunnable).Times(1);
    EXPECT_CALL(objMockIThread, Activate).WillOnce(Return(IMS_TRUE));
    EXPECT_CALL(*pUceXmlDocumentHelperThread, Uninitialize)
            .WillOnce(testing::Invoke(pUceXmlDocumentHelperThread,
                    &TestUceXmlDocumentHelperThread::RealUninitialize));
    ASSERT_TRUE(pUceXmlDocumentHelperThread->Start("Test"));

    EXPECT_CALL(objMockIThread, PostMessageI(_, _, _))
            .WillRepeatedly(testing::Invoke(
                    [&](IMS_UINT32 nMsg, IMS_UINTP nWparam, IMS_UINTP nLparam)
                    {
                        ImsMessage objMsg(nMsg, nWparam, nLparam);
                        return static_cast<IRunnable*>(pUceXmlDocumentHelperThread)
                                ->Runnable_Run(objMsg);
                    }));

    // First call, injects a new UceNotifyMessageBody
    UceNotifyMessageBody* pBody1 = new UceNotifyMessageBody();
    pUceXmlDocumentHelperThread->SendMsg(
            MSG_THREAD_RECEIVED_NOTIFY_RLMI, 0, reinterpret_cast<IMS_UINTP>(pBody1));

    // Second call, injects a new UceNotifyMessageBody
    // This will hit the branch where m_pUceNotifyMessageBody is already set,
    // so it will enqueue pBody2 into m_objPendingRlmiNotifyQueue.
    UceNotifyMessageBody* pBody2 = new UceNotifyMessageBody();
    pUceXmlDocumentHelperThread->SendMsg(
            MSG_THREAD_RECEIVED_NOTIFY_RLMI, 0, reinterpret_cast<IMS_UINTP>(pBody2));

    // Test passes if ASAN/LSAN does not detect memory leaks, meaning both
    // pBody1 (active transaction) and pBody2 (queued transaction) are freed
    // properly upon thread termination.
}

TEST_F(UceXmlDocumentHelperThreadTest, ReceivedRlmiNotifyMessageHandler_NullNotify)
{
    IMS_TRACE_D("ReceivedRlmiNotifyMessageHandler_NullNotify", 0, 0, 0);

    EXPECT_CALL(objMockIThread, SetRunnable).Times(1);
    EXPECT_CALL(objMockIThread, Activate).WillOnce(Return(IMS_TRUE));
    EXPECT_CALL(*pUceXmlDocumentHelperThread, Uninitialize)
            .WillOnce(testing::Invoke(pUceXmlDocumentHelperThread,
                    &TestUceXmlDocumentHelperThread::RealUninitialize));
    ASSERT_TRUE(pUceXmlDocumentHelperThread->Start("Test"));

    EXPECT_CALL(objMockIThread, PostMessageI(_, _, _))
            .WillRepeatedly(testing::Invoke(
                    [&](IMS_UINT32 nMsg, IMS_UINTP nWparam, IMS_UINTP nLparam)
                    {
                        ImsMessage objMsg(nMsg, nWparam, nLparam);
                        return static_cast<IRunnable*>(pUceXmlDocumentHelperThread)
                                ->Runnable_Run(objMsg);
                    }));

    // Inject a null UceNotifyMessageBody
    pUceXmlDocumentHelperThread->SendMsg(MSG_THREAD_RECEIVED_NOTIFY_RLMI, 0, 0);

    // Test passes if it does not crash when handling a null notify.
}

TEST_F(UceXmlDocumentHelperThreadTest, ParsedRlmiXmlMessageHandler_MatchFound)
{
    IMS_TRACE_D("ParsedRlmiXmlMessageHandler_MatchFound", 0, 0, 0);
    pUceXmlDocumentHelperThread->TestInitialize();  // Initialize message map
    pUceXmlDocumentHelperThread->TestOnStart();     // Initialize provider
    pUceXmlDocumentHelperThread->initPidfXmls();

    EXPECT_CALL(objMockIThread, PostMessageI(_, _, _))
            .WillRepeatedly(testing::Invoke(
                    [&](IMS_UINT32 nMsg, IMS_UINTP nWparam, IMS_UINTP nLparam)
                    {
                        ImsMessage objMsg(nMsg, nWparam, nLparam);
                        return static_cast<IRunnable*>(pUceXmlDocumentHelperThread)
                                ->Runnable_Run(objMsg);
                    }));
    pUceXmlDocumentHelperThread->setThread(&objMockIThread);

    // Setup mock parts
    AString strContentType("application/pidf+xml");
    AString strContentId("<test-cid>");
    ByteArray objContent;
    objContent.Append((const IMS_BYTE*)"test_content", 12);
    UceNotifyBodyPartData* part =
            new UceNotifyBodyPartData(strContentType, strContentId, objContent);

    pUceXmlDocumentHelperThread->getBodyParts().Append(part);
    pUceXmlDocumentHelperThread->getRlmiCidList().Append(AString("test-cid"));

    // Invoke ParsedRlmiXmlMessageHandler
    pUceXmlDocumentHelperThread->SendMsg(MSG_THREAD_PARSERED_XML_RLMI, 0, 0);

    // Check if the lists are empty because they were matched and removed
    EXPECT_EQ(0, pUceXmlDocumentHelperThread->getBodyParts().GetSize());
    EXPECT_EQ(0, pUceXmlDocumentHelperThread->getRlmiCidList().GetSize());

    delete part;
}

TEST_F(UceXmlDocumentHelperThreadTest, ParsedRlmiXmlMessageHandler_NoMatchFound)
{
    IMS_TRACE_D("ParsedRlmiXmlMessageHandler_NoMatchFound", 0, 0, 0);
    pUceXmlDocumentHelperThread->TestInitialize();  // Initialize message map
    pUceXmlDocumentHelperThread->TestOnStart();     // Initialize provider
    pUceXmlDocumentHelperThread->initPidfXmls();

    EXPECT_CALL(objMockIThread, PostMessageI(_, _, _))
            .WillRepeatedly(testing::Invoke(
                    [&](IMS_UINT32 nMsg, IMS_UINTP nWparam, IMS_UINTP nLparam)
                    {
                        ImsMessage objMsg(nMsg, nWparam, nLparam);
                        return static_cast<IRunnable*>(pUceXmlDocumentHelperThread)
                                ->Runnable_Run(objMsg);
                    }));
    pUceXmlDocumentHelperThread->setThread(&objMockIThread);

    // Setup mock parts with non-matching CID
    AString strContentType("application/pidf+xml");
    AString strContentId("<other-cid>");
    ByteArray objContent;
    objContent.Append((const IMS_BYTE*)"test_content", 12);
    UceNotifyBodyPartData* part =
            new UceNotifyBodyPartData(strContentType, strContentId, objContent);

    pUceXmlDocumentHelperThread->getBodyParts().Append(part);
    pUceXmlDocumentHelperThread->getRlmiCidList().Append(AString("test-cid"));

    // Invoke ParsedRlmiXmlMessageHandler
    pUceXmlDocumentHelperThread->SendMsg(MSG_THREAD_PARSERED_XML_RLMI, 0, 0);

    // Check that lists were not removed (match not found)
    EXPECT_EQ(1, pUceXmlDocumentHelperThread->getBodyParts().GetSize());
    EXPECT_EQ(1, pUceXmlDocumentHelperThread->getRlmiCidList().GetSize());

    delete part;
}

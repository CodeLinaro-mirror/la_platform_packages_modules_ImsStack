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

#include "RegContact.h"
#include "SipAddress.h"
#include "SipParameter.h"

#include "MockIRegCapabilityChangeListener.h"
#include "MockISipHeader.h"
#include "TestRegBase.h"

using ::testing::_;
using ::testing::Return;
using ::testing::ReturnRef;

namespace android
{

class RegContactTest : public TestRegBase
{
protected:
    void SetUp() override { TestRegBase::SetUp(); }
    void TearDown() override { TestRegBase::TearDown(); }

    inline void SetUpContactHeader(IN SipAddress* pContact)
    {
        EXPECT_CALL(m_objContactHeader, GetSipAddress()).WillRepeatedly(Return(pContact));
        EXPECT_CALL(m_objContactHeader, GetParameter(AString("pub-gruu")))
                .WillRepeatedly(Return(IMS_NULL));
        EXPECT_CALL(m_objContactHeader, GetParameter(AString("expires")))
                .WillRepeatedly(Return(IMS_NULL));
        EXPECT_CALL(m_objContactHeader, GetParameter(AString("temp-gruu")))
                .WillRepeatedly(Return(IMS_NULL));
        EXPECT_CALL(m_objContactHeader, GetParameters()).WillRepeatedly(ReturnRef(m_objParameters));
    }

protected:
    MockISipHeader m_objContactHeader;
    MockIRegCapabilityChangeListener m_objRccListener;

    ImsList<SipParameter*> m_objParameters;
};

TEST_F(RegContactTest, UpdateParameterWithSameIpAndPort)
{
    IpAddress objIpAddr("192.168.0.1");
    IMS_SINT32 nPort = 5060;
    RegContact objRegContact(
            IMS_SLOT_0, objIpAddr, nPort, IRegContact::USER_INFO_PART_EMPTY, &m_objRccListener);

    const SipAddress& objLocalContact = objRegContact.GetContactAddress();
    SipAddress objNetworkContact("sip:imsi@192.168.0.1:5060");

    // Verify test assumptions
    EXPECT_FALSE(objLocalContact.Equals(objNetworkContact));
    EXPECT_TRUE(objLocalContact.IsSameIpAndPort(objNetworkContact));
    EXPECT_EQ(RegContact::STATE_CREATED, objRegContact.GetState());

    SetUpContactHeader(&objNetworkContact);

    ImsList<ISipHeader*> objContactHeaders;
    objContactHeaders.Append(&m_objContactHeader);
    IMS_SINT32 nExpires = 3600;
    IMS_SINT32 nUpdateResult = objRegContact.UpdateParameter(objContactHeaders, nExpires);

    EXPECT_EQ(RegContact::UPDATE_OK, nUpdateResult);
    EXPECT_EQ(RegContact::STATE_ACTIVE, objRegContact.GetState());
    EXPECT_EQ(nExpires, objRegContact.GetExpires());
}

TEST_F(RegContactTest, UpdateParameterWithDifferentIpAndPort)
{
    IpAddress objIpAddr("192.168.0.1");
    IMS_SINT32 nPort = 5060;
    RegContact objRegContact(
            IMS_SLOT_0, objIpAddr, nPort, IRegContact::USER_INFO_PART_EMPTY, &m_objRccListener);

    const SipAddress& objLocalContact = objRegContact.GetContactAddress();
    SipAddress objNetworkContact("sip:imsi@192.168.0.2:5060");

    // Verify test assumptions
    EXPECT_FALSE(objLocalContact.Equals(objNetworkContact));
    EXPECT_FALSE(objLocalContact.IsSameIpAndPort(objNetworkContact));
    EXPECT_EQ(RegContact::STATE_CREATED, objRegContact.GetState());

    SetUpContactHeader(&objNetworkContact);

    ImsList<ISipHeader*> objContactHeaders;
    objContactHeaders.Append(&m_objContactHeader);
    IMS_SINT32 nUpdateResult = objRegContact.UpdateParameter(objContactHeaders, 3600);

    EXPECT_EQ(RegContact::UPDATE_OK, nUpdateResult);
    EXPECT_EQ(RegContact::STATE_TERMINATED, objRegContact.GetState());
}

}  // namespace android

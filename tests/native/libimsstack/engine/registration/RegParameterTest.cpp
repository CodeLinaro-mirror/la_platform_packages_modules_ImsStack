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

#include "ISipHeader.h"
#include "RegParameter.h"
#include "SipSecurityHeader.h"
#include "SipStatusCode.h"

#include "MockISipMessage.h"
#include "TestRegBase.h"

using ::testing::_;
using ::testing::Return;

namespace android
{

class RegParameterTest : public TestRegBase
{
protected:
    void SetUp() override { TestRegBase::SetUp(); }
    void TearDown() override { TestRegBase::TearDown(); }

    inline SipSecurityHeader CreateSecurityClientHeader(
            IMS_SINT32 nPortC = 40000, IMS_SINT32 nPortS = 50000)
    {
        SipSecurityHeader objHeader;
        objHeader.SetAlgorithm(SipSecurityHeader::ALG_HMAC_SHA_1_96);
        objHeader.SetEncryptionAlgorithm(SipSecurityHeader::EALG_NULL);
        objHeader.SetMode(SipSecurityHeader::MODE_TRANSPORT);
        objHeader.SetProtocol(SipSecurityHeader::PROTOCOL_ESP);
        objHeader.SetPort(nPortC, nPortS);
        objHeader.SetSpi(100, 200);
        return objHeader;
    }
};

TEST_F(RegParameterTest, RestoreSecurityHeaders_WithTrue_ClearsNewSecurityClients)
{
    RegParameter objParam(IMS_SLOT_0);
    IRegParameter* piRegParam = &objParam;

    // Verify initially no security association is required (lists are empty)
    EXPECT_FALSE(objParam.IsSecurityAssociationRequired());

    // Add a new security client header
    SipSecurityHeader objHeader = CreateSecurityClientHeader();
    EXPECT_TRUE(piRegParam->AddSecurityClient(objHeader));

    // Verify that security association is now required
    EXPECT_TRUE(objParam.IsSecurityAssociationRequired());
    EXPECT_EQ(1u, objParam.GetNewSecurityClients().GetSize());

    objParam.RestoreSecurityHeaders(IMS_TRUE);

    // Verify that new security clients list was cleared and SA is no longer required
    EXPECT_FALSE(objParam.IsSecurityAssociationRequired());
    EXPECT_EQ(0u, objParam.GetNewSecurityClients().GetSize());
}

TEST_F(RegParameterTest, RestoreSecurityHeaders_WithFalse_MaintainsNewSecurityClients)
{
    RegParameter objParam(IMS_SLOT_0);
    IRegParameter* piRegParam = &objParam;

    // Verify initially no security association is required (lists are empty)
    EXPECT_FALSE(objParam.IsSecurityAssociationRequired());

    // Add a new security client header
    SipSecurityHeader objHeader = CreateSecurityClientHeader();
    EXPECT_TRUE(piRegParam->AddSecurityClient(objHeader));

    // Verify that security association is now required
    EXPECT_TRUE(objParam.IsSecurityAssociationRequired());
    EXPECT_EQ(1u, objParam.GetNewSecurityClients().GetSize());

    objParam.RestoreSecurityHeaders(IMS_FALSE);

    // Verify that new security clients are maintained and SA is still required
    EXPECT_TRUE(objParam.IsSecurityAssociationRequired());
    EXPECT_EQ(1u, objParam.GetNewSecurityClients().GetSize());
}

TEST_F(RegParameterTest,
        RestoreSecurityHeaders_WithFalse_RestoresOldSecurityHeadersAndMaintainsNewSecurityClients)
{
    RegParameter objParam(IMS_SLOT_0);
    IRegParameter* piRegParam = &objParam;

    // 1. Initial registration: add a client header
    SipSecurityHeader objOldClientHeader = CreateSecurityClientHeader(40001, 50001);
    EXPECT_TRUE(piRegParam->AddSecurityClient(objOldClientHeader));

    // Simulate 401 response for initial registration
    MockISipMessage obj401InitialMsg;
    EXPECT_CALL(obj401InitialMsg, GetStatusCode()).WillRepeatedly(Return(SipStatusCode::SC_401));
    ImsList<AString> objSecurityServers;
    objSecurityServers.Append("ipsec-3gpp;alg=hmac-sha-1-96;ealg=null;"
                              "spi-c=101;spi-s=201;port-c=40002;port-s=50002;prot=esp;mod=trans");
    EXPECT_CALL(obj401InitialMsg, GetHeaders(ISipHeader::SECURITY_SERVER, _))
            .WillRepeatedly(Return(objSecurityServers));

    EXPECT_TRUE(objParam.UpdateSecurityHeaders(&obj401InitialMsg));
    EXPECT_EQ(1u, objParam.GetSecurityClients().GetSize());
    EXPECT_EQ(1u, piRegParam->GetSecurityServers().GetSize());

    MockISipMessage obj200OkMsg;
    EXPECT_CALL(obj200OkMsg, GetStatusCode()).WillRepeatedly(Return(SipStatusCode::SC_200));
    EXPECT_TRUE(objParam.UpdateSecurityHeaders(&obj200OkMsg));

    // 2. Re-registration: proposal of new security client
    SipSecurityHeader objNewClientHeader = CreateSecurityClientHeader(40003, 50003);
    EXPECT_TRUE(piRegParam->AddSecurityClient(objNewClientHeader));

    // Simulate 401 response for re-registration
    MockISipMessage obj401ReregMsg;
    EXPECT_CALL(obj401ReregMsg, GetStatusCode()).WillRepeatedly(Return(SipStatusCode::SC_401));
    ImsList<AString> objNewSecurityServers;
    objNewSecurityServers.Append(
            "ipsec-3gpp;alg=hmac-sha-1-96;ealg=null;"
            "spi-c=103;spi-s=203;port-c=40004;port-s=50004;prot=esp;mod=trans");
    EXPECT_CALL(obj401ReregMsg, GetHeaders(ISipHeader::SECURITY_SERVER, _))
            .WillRepeatedly(Return(objNewSecurityServers));

    EXPECT_TRUE(objParam.UpdateSecurityHeaders(&obj401ReregMsg));

    // Active security clients should now contain the new client (port 40003)
    EXPECT_EQ(40003, objParam.GetProtectedPortUc());

    // 3. AKA Failure during re-registration
    objParam.RestoreSecurityHeaders(IMS_FALSE);

    // Active security clients should be restored to the old registered client (port 40001)
    EXPECT_EQ(40001, objParam.GetProtectedPortUc());
    EXPECT_EQ(1u, objParam.GetSecurityClients().GetSize());

    // New security clients must still be maintained for the subsequent REGISTER attempt
    EXPECT_EQ(1u, objParam.GetNewSecurityClients().GetSize());
    EXPECT_TRUE(objParam.IsSecurityAssociationRequired());
}

TEST_F(RegParameterTest,
        RestoreSecurityHeaders_WithTrue_RestoresOldSecurityHeadersAndClearsNewSecurityClients)
{
    RegParameter objParam(IMS_SLOT_0);
    IRegParameter* piRegParam = &objParam;

    // 1. Initial registration: add a client header
    SipSecurityHeader objOldClientHeader = CreateSecurityClientHeader(40001, 50001);
    EXPECT_TRUE(piRegParam->AddSecurityClient(objOldClientHeader));

    MockISipMessage obj401InitialMsg;
    EXPECT_CALL(obj401InitialMsg, GetStatusCode()).WillRepeatedly(Return(SipStatusCode::SC_401));
    ImsList<AString> objSecurityServers;
    objSecurityServers.Append("ipsec-3gpp;alg=hmac-sha-1-96;ealg=null;"
                              "spi-c=101;spi-s=201;port-c=40002;port-s=50002;prot=esp;mod=trans");
    EXPECT_CALL(obj401InitialMsg, GetHeaders(ISipHeader::SECURITY_SERVER, _))
            .WillRepeatedly(Return(objSecurityServers));

    EXPECT_TRUE(objParam.UpdateSecurityHeaders(&obj401InitialMsg));

    // 2. Re-registration: proposal of new security client
    SipSecurityHeader objNewClientHeader = CreateSecurityClientHeader(40003, 50003);
    EXPECT_TRUE(piRegParam->AddSecurityClient(objNewClientHeader));

    MockISipMessage obj401ReregMsg;
    EXPECT_CALL(obj401ReregMsg, GetStatusCode()).WillRepeatedly(Return(SipStatusCode::SC_401));
    ImsList<AString> objNewSecurityServers;
    objNewSecurityServers.Append(
            "ipsec-3gpp;alg=hmac-sha-1-96;ealg=null;"
            "spi-c=103;spi-s=203;port-c=40004;port-s=50004;prot=esp;mod=trans");
    EXPECT_CALL(obj401ReregMsg, GetHeaders(ISipHeader::SECURITY_SERVER, _))
            .WillRepeatedly(Return(objNewSecurityServers));

    EXPECT_TRUE(objParam.UpdateSecurityHeaders(&obj401ReregMsg));

    // 3. Complete failure/clear
    objParam.RestoreSecurityHeaders(IMS_TRUE);

    // Active security clients should be restored to the old registered client (port 40001)
    EXPECT_EQ(40001, objParam.GetProtectedPortUc());

    // New security clients must be cleared
    EXPECT_EQ(0u, objParam.GetNewSecurityClients().GetSize());
}

}  // namespace android

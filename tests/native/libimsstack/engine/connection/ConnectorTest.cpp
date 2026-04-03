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

#include "Sip.h"

#include "Connector.h"
#include "ProtocolPermission.h"

#include "TestSipProtocol.h"

namespace android
{

class ConnectorTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        ProtocolPermission::RegisterProtocol(Sip::CONNECTION_SCHEME_SIP, &m_objSipProtocol);
    }

    void TearDown() override { ProtocolPermission::UnregisterAllProtocols(); }

protected:
    TestSipProtocol m_objSipProtocol;
};

TEST_F(ConnectorTest, Open)
{
    const AString strUriWithoutScheme("user@ims.com");
    EXPECT_EQ(Connector::Open(strUriWithoutScheme), IMS_NULL);

    const AString strUriWithUnknownScheme("pres:user@ims.com");
    EXPECT_EQ(Connector::Open(strUriWithUnknownScheme), IMS_NULL);

    const AString strUriWithSipScheme("sip:user@ims.com");
    EXPECT_NE(Connector::Open(strUriWithSipScheme), IMS_NULL);

    const AString strUriWithSipSchemeAndDisplayName("ims <sip:user@ims.com>");
    EXPECT_NE(Connector::Open(strUriWithSipSchemeAndDisplayName), IMS_NULL);

    const AString strUriWithUppercaseSipScheme("SIP:user@ims.com");
    EXPECT_NE(Connector::Open(strUriWithUppercaseSipScheme), IMS_NULL);
}

TEST_F(ConnectorTest, Open3)
{
    const AString strTarget("user@ims.com");
    const AString strSchemeUnknown("pres");
    EXPECT_EQ(Connector::Open(strSchemeUnknown, strTarget, AString::ConstNull()), IMS_NULL);

    const AString strSchemeSip(Sip::STR_SIP);
    EXPECT_NE(Connector::Open(strSchemeSip, strTarget, AString::ConstNull()), IMS_NULL);

    const AString strSchemeSipUpper("SIP");
    EXPECT_NE(Connector::Open(strSchemeSipUpper, strTarget, AString::ConstNull()), IMS_NULL);
}

}  // namespace android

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

#include "RegParameter.h"
#include "SipSecurityHeader.h"

#include "TestRegBase.h"

namespace android
{

class RegParameterTest : public TestRegBase
{
protected:
    void SetUp() override { TestRegBase::SetUp(); }
    void TearDown() override { TestRegBase::TearDown(); }
};

TEST_F(RegParameterTest, RestoreSecurityHeaders_ClearsNewSecurityClients)
{
    RegParameter objParam(IMS_SLOT_0);
    IRegParameter* piRegParam = &objParam;

    // Verify initially no security association is required (lists are empty)
    EXPECT_FALSE(objParam.IsSecurityAssociationRequired());

    // Add a new security client header
    SipSecurityHeader objHeader;
    EXPECT_TRUE(piRegParam->AddSecurityClient(objHeader));

    // Verify that security association is now required
    EXPECT_TRUE(objParam.IsSecurityAssociationRequired());

    objParam.RestoreSecurityHeaders();

    // Verify that security association is no longer required
    EXPECT_FALSE(objParam.IsSecurityAssociationRequired());
}

}  // namespace android

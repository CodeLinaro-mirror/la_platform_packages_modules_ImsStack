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

#ifndef MOCK_I_SIP_GENERIC_CHALLENGE_H_
#define MOCK_I_SIP_GENERIC_CHALLENGE_H_

#include <gmock/gmock.h>

#include "ISipGenericChallenge.h"

namespace android
{

class MockISipGenericChallenge : public ISipGenericChallenge
{
public:
    MockISipGenericChallenge() = default;
    ~MockISipGenericChallenge() override = default;

    MOCK_METHOD(ISipGenericChallenge*, Clone, (), (const, override));
    MOCK_METHOD(void, Destroy, (), (override));
    MOCK_METHOD(const AString&, GetAlgorithm, (), (const, override));
    MOCK_METHOD(const AString&, GetNonce, (), (const, override));
    MOCK_METHOD(IMS_UINT32, GetNonceCount, (), (const, override));
    MOCK_METHOD(const AString&, GetQop, (), (const, override));
    MOCK_METHOD(const AString&, GetRealm, (), (const, override));
    MOCK_METHOD(const AString&, GetScheme, (), (const, override));
    MOCK_METHOD(IMS_SINT32, GetType, (), (const, override));
    MOCK_METHOD(void, IncreaseNonceCount, (), (override));
    MOCK_METHOD(void, SetNonce, (const AString& strNonce), (override));
};

}  // namespace android

#endif  // MOCK_I_SIP_GENERIC_CHALLENGE_H_

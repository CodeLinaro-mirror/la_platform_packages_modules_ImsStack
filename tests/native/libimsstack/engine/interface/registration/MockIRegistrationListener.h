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

#ifndef MOCK_I_REGISTRATION_LISTENER_H_
#define MOCK_I_REGISTRATION_LISTENER_H_

#include <gmock/gmock.h>

#include "IRegistrationListener.h"

namespace android
{

class MockIRegistrationListener : public IRegistrationListener
{
public:
    MockIRegistrationListener() = default;
    ~MockIRegistrationListener() override = default;

    MOCK_METHOD(void, Registration_AuthenticationChallenged,
            (IMS_SINT32 nAlgorithm, IMS_BOOL& bResponseToChallenge), (override));
    MOCK_METHOD(void, Registration_NotifyAkaResponse,
            (IMS_SINT32 nResult, const ByteArray& objIk, const ByteArray& objCk,
                    IMS_BOOL& bResultOfSa),
            (override));
    MOCK_METHOD(
            void, Registration_RefreshTimerExpired, (IMS_BOOL & bDoImplicitRefresh), (override));
    MOCK_METHOD(void, Registration_Started, (), (override));
    MOCK_METHOD(void, Registration_StartFailed, (IMS_SINT32 nReason), (override));
    MOCK_METHOD(void, Registration_Updated, (), (override));
    MOCK_METHOD(void, Registration_UpdateFailed, (IMS_SINT32 nReason), (override));
    MOCK_METHOD(void, Registration_Removed, (), (override));
    MOCK_METHOD(void, Registration_Terminated, (IMS_SINT32 nReason), (override));
};

}  // namespace android

#endif  // MOCK_I_REGISTRATION_LISTENER_H_

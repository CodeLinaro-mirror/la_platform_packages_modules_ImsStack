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
#ifndef MOCK_I_FORKED_DIALOG_METHOD_MANAGER_H_
#define MOCK_I_FORKED_DIALOG_METHOD_MANAGER_H_

#include <gmock/gmock.h>

#include "util/IForkedDialogMethodManager.h"

class MockIForkedDialogMethodManager : public IForkedDialogMethodManager
{
public:
    MockIForkedDialogMethodManager() = default;
    ~MockIForkedDialogMethodManager() override = default;

    MOCK_METHOD(void, AddMethod, (IN const AString& strName, IN IForkedDialogMethod* piMethod),
            (override));
    MOCK_METHOD(void, RemoveMethod, (IN const AString& strName), (override));
    MOCK_METHOD(IMS_BOOL, HandleRequestWithinDialog,
            (IN ISipServerConnection * piSsc, IN ISipDialog* piOrigDialog), (override));
};

#endif

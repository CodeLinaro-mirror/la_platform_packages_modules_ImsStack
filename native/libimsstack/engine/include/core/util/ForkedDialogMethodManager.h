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
#ifndef FORKED_DIALOG_METHOD_MANAGER_H_
#define FORKED_DIALOG_METHOD_MANAGER_H_

#include "ImsMap.h"

#include "IForkedDialogMethodManager.h"

class ForkedDialogMethodManager : public IForkedDialogMethodManager
{
public:
    inline ForkedDialogMethodManager() :
            m_objDialogMethods(ImsMap<AString, IForkedDialogMethod*>())
    {
    }
    inline ~ForkedDialogMethodManager() override { m_objDialogMethods.Clear(); }

public:
    ForkedDialogMethodManager(IN const ForkedDialogMethodManager&) = delete;
    ForkedDialogMethodManager& operator=(IN const ForkedDialogMethodManager&) = delete;

public:
    inline void AddMethod(IN const AString& strName, IN IForkedDialogMethod* piMethod) override
    {
        m_objDialogMethods.SetValue(strName, piMethod);
    }
    inline void RemoveMethod(IN const AString& strName) override
    {
        m_objDialogMethods.Remove(strName);
    }
    IMS_BOOL HandleRequestWithinDialog(
            IN ISipServerConnection* piSsc, IN ISipDialog* piOrigDialog) override;

private:
    // Name (identifier), Pointer of IForkedDialogMethod
    ImsMap<AString, IForkedDialogMethod*> m_objDialogMethods;
};

#endif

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
#ifndef DIALOG_METHOD_MANAGER_H_
#define DIALOG_METHOD_MANAGER_H_

#include "ImsMap.h"

#include "IDialogMethodManager.h"

class DialogMethodManager : public IDialogMethodManager
{
public:
    inline DialogMethodManager() :
            m_objDialogMethods(ImsMap<AString, IDialogMethod*>())
    {
    }
    inline ~DialogMethodManager() override { m_objDialogMethods.Clear(); }

public:
    DialogMethodManager(IN const DialogMethodManager&) = delete;
    DialogMethodManager& operator=(IN const DialogMethodManager&) = delete;

public:
    inline void AddMethod(IN const AString& strName, IN IDialogMethod* piMethod) override
    {
        m_objDialogMethods.SetValue(strName, piMethod);
    }
    inline void RemoveMethod(IN const AString& strName) override
    {
        m_objDialogMethods.Remove(strName);
    }
    inline IMS_BOOL IsEmpty() const override { return m_objDialogMethods.IsEmpty(); }
    IMS_BOOL HandleRequestWithinDialog(IN ISipServerConnection* piSsc) override;

private:
    // Name (identifier), Pointer of IDialogMethod
    ImsMap<AString, IDialogMethod*> m_objDialogMethods;
};

#endif

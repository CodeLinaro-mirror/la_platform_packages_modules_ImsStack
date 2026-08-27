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
#ifndef CANCELLABLE_METHOD_MANAGER_H_
#define CANCELLABLE_METHOD_MANAGER_H_

#include "ImsMap.h"

#include "ICancellableMethodManager.h"

class CancellableMethodManager : public ICancellableMethodManager
{
public:
    inline CancellableMethodManager() :
            m_objCancellableMethods(ImsMap<AString, ICancellableMethod*>())
    {
    }
    inline ~CancellableMethodManager() override { m_objCancellableMethods.Clear(); }

public:
    CancellableMethodManager(IN const CancellableMethodManager&) = delete;
    CancellableMethodManager& operator=(IN const CancellableMethodManager&) = delete;

public:
    inline void AddMethod(IN const AString& strName, IN ICancellableMethod* piMethod) override
    {
        m_objCancellableMethods.SetValue(strName, piMethod);
    }
    inline void RemoveMethod(IN const AString& strName) override
    {
        m_objCancellableMethods.Remove(strName);
    }
    IMS_BOOL HandleCancelRequest(IN ISipServerConnection* piSsc) override;

private:
    // Name (identifier), Pointer of ICancellableMethod
    ImsMap<AString, ICancellableMethod*> m_objCancellableMethods;
};

#endif

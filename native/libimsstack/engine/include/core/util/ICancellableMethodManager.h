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
#ifndef INTERFACE_CANCELLABLE_METHOD_MANAGER_H_
#define INTERFACE_CANCELLABLE_METHOD_MANAGER_H_

#include "ImsTypeDef.h"

class AString;

class ICancellableMethod;
class ISipServerConnection;

/**
 * @brief This class provides an interface for managing cancellable methods.
 */
class ICancellableMethodManager
{
protected:
    virtual ~ICancellableMethodManager() = default;

public:
    /**
     * @brief Adds a cancellable method with the specified name.
     *
     * @param strName Name of the cancellable method.
     * @param piMethod Pointer to ICancellableMethod object.
     */
    virtual void AddMethod(IN const AString& strName, IN ICancellableMethod* piMethod) = 0;

    /**
     * @brief Removes the cancellable method with the specified name.
     *
     * @param strName Name of the cancellable method.
     */
    virtual void RemoveMethod(IN const AString& strName) = 0;

    /**
     * @brief Handles an incoming SIP CANCEL request.
     *
     * @param piSsc Pointer to ISipServerConnection object.
     * @return If the request is handled, returns IMS_TRUE. Otherwise, returns IMS_FALSE.
     */
    virtual IMS_BOOL HandleCancelRequest(IN ISipServerConnection* piSsc) = 0;
};

#endif

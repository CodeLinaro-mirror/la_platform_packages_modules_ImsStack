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
#ifndef INTERFACE_DIALOG_METHOD_MANAGER_H_
#define INTERFACE_DIALOG_METHOD_MANAGER_H_

#include "ImsTypeDef.h"

class AString;

class IDialogMethod;
class ISipServerConnection;

/**
 * @brief This class provides an interface for managing dialog-matched methods.
 */
class IDialogMethodManager
{
protected:
    virtual ~IDialogMethodManager() = default;

public:
    /**
     * @brief Adds a dialog method with the specified name.
     *
     * @param strName Name of the dialog method.
     * @param piMethod Pointer to IDialogMethod object.
     */
    virtual void AddMethod(IN const AString& strName, IN IDialogMethod* piMethod) = 0;

    /**
     * @brief Removes the dialog method with the specified name.
     *
     * @param strName Name of the dialog method.
     */
    virtual void RemoveMethod(IN const AString& strName) = 0;

    /**
     * @brief Checks if there are any dialog methods registered.
     *
     * @return IMS_TRUE if there are no dialog methods registered. Otherwise, returns IMS_FALSE.
     */
    virtual IMS_BOOL IsEmpty() const = 0;

    /**
     * @brief Handles an incoming SIP request within a dialog.
     *
     * @param piSsc Pointer to ISipServerConnection object.
     * @return If the request is handled, returns IMS_TRUE. Otherwise, returns IMS_FALSE.
     */
    virtual IMS_BOOL HandleRequestWithinDialog(IN ISipServerConnection* piSsc) = 0;
};

#endif

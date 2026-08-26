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
#include "ServiceTrace.h"

#include "util/ForkedDialogMethodManager.h"
#include "util/IForkedDialogMethod.h"

__IMS_TRACE_TAG_IMS_CORE__;

PUBLIC VIRTUAL IMS_BOOL ForkedDialogMethodManager::HandleRequestWithinDialog(
        IN ISipServerConnection* piSsc, IN ISipDialog* piOrigDialog)
{
    if (m_objDialogMethods.IsEmpty())
    {
        IMS_TRACE_D("There is no method to handle SIP request within a dialog (2nd)", 0, 0, 0);
        return IMS_FALSE;
    }

    IForkedDialogMethod* piMethod = IMS_NULL;

    for (IMS_UINT32 i = 0; i < m_objDialogMethods.GetSize(); ++i)
    {
        piMethod = m_objDialogMethods.GetValueAt(i);

        if (piMethod->ForkedDialog_Compare(piOrigDialog))
        {
            break;
        }

        piMethod = IMS_NULL;
    }

    if (piMethod == IMS_NULL)
    {
        IMS_TRACE_E(0, "No matched dialog method", 0, 0, 0);
        return IMS_FALSE;
    }

    if (!piMethod->ForkedDialog_NotifyRequest(piSsc))
    {
        IMS_TRACE_E(0, "Handling an incoming SIP forked request within a dialog failed", 0, 0, 0);
    }

    return IMS_TRUE;
}

/*
 * Copyright (C) 2024 The Android Open Source Project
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
#include "ServiceMemory.h"
#include "SystemConfig.h"

#include "CallControlHelper.h"
#include "Configuration.h"
#include "ImsCoreContext.h"
#include "ImsCoreProtocol.h"
#include "RegInfoManager.h"
#include "RegistrationManager.h"
#include "ServiceManager.h"
#include "util/CallerPreferenceManager.h"
#include "util/CancellableMethodManager.h"
#include "util/DialogMethodManager.h"
#include "util/ForkedDialogMethodManager.h"
#include "util/SipConnectionNotifierManager.h"

PRIVATE
ImsCoreContext::SlotContext::SlotContext() :
        pCancellableMethodManager(IMS_NULL),
        pDialogMethodManager(IMS_NULL),
        pForkedDialogMethodManager(IMS_NULL)
{
}

PRIVATE
ImsCoreContext::SlotContext::~SlotContext()
{
    if (pForkedDialogMethodManager != IMS_NULL)
    {
        delete pForkedDialogMethodManager;
    }

    if (pDialogMethodManager != IMS_NULL)
    {
        delete pDialogMethodManager;
    }

    if (pCancellableMethodManager != IMS_NULL)
    {
        delete pCancellableMethodManager;
    }
}

PUBLIC GLOBAL ImsCoreContext* ImsCoreContext::s_pContext = IMS_NULL;

PRIVATE ImsCoreContext::ImsCoreContext() :
        m_pConfiguration(new Configuration()),
        m_pServiceManager(IMS_NULL),
        m_pRegistrationManager(IMS_NULL),
        m_pRegInfoManager(IMS_NULL),
        m_pImsCoreProtocol(new ImsCoreProtocol()),
        m_pCallControlHelper(IMS_NULL),
        m_pCallerPreferenceManager(IMS_NULL),
        m_pScnManager(IMS_NULL),
        m_piImsCoreContext(IMS_NULL)
{
    IMS_SINT32 nSimCount = SystemConfig::GetSupportedSimCount();

    for (IMS_SINT32 i = 0; i < nSimCount; ++i)
    {
        m_objSlotContexts.SetValue(i, new SlotContext());
    }
}

PRIVATE VIRTUAL ImsCoreContext::~ImsCoreContext()
{
    for (IMS_UINT32 i = 0; i < m_objSlotContexts.GetSize(); ++i)
    {
        SlotContext* pSlotContext = m_objSlotContexts.GetValueAt(i);

        if (pSlotContext != IMS_NULL)
        {
            delete pSlotContext;
        }
    }

    m_objSlotContexts.Clear();

    if (m_pCallerPreferenceManager != IMS_NULL)
    {
        delete m_pCallerPreferenceManager;
    }

    if (m_pCallControlHelper != IMS_NULL)
    {
        delete m_pCallControlHelper;
    }

    if (m_pScnManager != IMS_NULL)
    {
        delete m_pScnManager;
    }

    delete m_pImsCoreProtocol;

    if (m_pRegInfoManager != IMS_NULL)
    {
        delete m_pRegInfoManager;
    }

    if (m_pRegistrationManager != IMS_NULL)
    {
        delete m_pRegistrationManager;
    }

    if (m_pServiceManager != IMS_NULL)
    {
        delete m_pServiceManager;
    }

    delete m_pConfiguration;
}

PUBLIC VIRTUAL IConfiguration* ImsCoreContext::GetConfiguration() const
{
    if (m_piImsCoreContext != IMS_NULL)
    {
        return m_piImsCoreContext->GetConfiguration();
    }

    return m_pConfiguration;
}

PUBLIC VIRTUAL IServiceManager* ImsCoreContext::GetServiceManager()
{
    if (m_piImsCoreContext != IMS_NULL)
    {
        return m_piImsCoreContext->GetServiceManager();
    }

    if (m_pServiceManager == IMS_NULL)
    {
        m_pServiceManager = new ServiceManager();
    }

    return m_pServiceManager;
}

PUBLIC VIRTUAL IRegistrationManager* ImsCoreContext::GetRegistrationManager()
{
    if (m_piImsCoreContext != IMS_NULL)
    {
        return m_piImsCoreContext->GetRegistrationManager();
    }

    if (m_pRegistrationManager == IMS_NULL)
    {
        m_pRegistrationManager = new RegistrationManager();
    }

    return m_pRegistrationManager;
}

PUBLIC VIRTUAL IRegInfoManager* ImsCoreContext::GetRegInfoManager()
{
    if (m_piImsCoreContext != IMS_NULL)
    {
        return m_piImsCoreContext->GetRegInfoManager();
    }

    if (m_pRegInfoManager == IMS_NULL)
    {
        m_pRegInfoManager = new RegInfoManager();
    }

    return m_pRegInfoManager;
}

PUBLIC VIRTUAL ServiceProtocol* ImsCoreContext::GetImsCoreProtocol() const
{
    if (m_piImsCoreContext != IMS_NULL)
    {
        return m_piImsCoreContext->GetImsCoreProtocol();
    }

    return m_pImsCoreProtocol;
}

PUBLIC VIRTUAL CallControlHelper* ImsCoreContext::GetCallControlHelper()
{
    if (m_piImsCoreContext != IMS_NULL)
    {
        return m_piImsCoreContext->GetCallControlHelper();
    }

    if (m_pCallControlHelper == IMS_NULL)
    {
        m_pCallControlHelper = new CallControlHelper();
    }

    return m_pCallControlHelper;
}

PUBLIC VIRTUAL CallerPreferenceManager* ImsCoreContext::GetCallerPreferenceManager()
{
    if (m_piImsCoreContext != IMS_NULL)
    {
        return m_piImsCoreContext->GetCallerPreferenceManager();
    }

    if (m_pCallerPreferenceManager == IMS_NULL)
    {
        m_pCallerPreferenceManager = new CallerPreferenceManager();
    }

    return m_pCallerPreferenceManager;
}

PUBLIC VIRTUAL ISipConnectionNotifierManager* ImsCoreContext::GetSipConnectionNotifierManager()
{
    if (m_piImsCoreContext != IMS_NULL)
    {
        return m_piImsCoreContext->GetSipConnectionNotifierManager();
    }

    if (m_pScnManager == IMS_NULL)
    {
        m_pScnManager = new SipConnectionNotifierManager();
    }

    return m_pScnManager;
}

PUBLIC VIRTUAL ICancellableMethodManager* ImsCoreContext::GetCancellableMethodManager(
        IN IMS_SINT32 nSlotId)
{
    if (m_piImsCoreContext != IMS_NULL)
    {
        return m_piImsCoreContext->GetCancellableMethodManager(nSlotId);
    }

    IMS_SLONG nIndex = m_objSlotContexts.GetIndexOfKey(nSlotId);

    if (nIndex < 0)
    {
        return IMS_NULL;
    }

    SlotContext* pSlotContext = m_objSlotContexts.GetValueAt(nIndex);

    if (pSlotContext->pCancellableMethodManager == IMS_NULL)
    {
        pSlotContext->pCancellableMethodManager = new CancellableMethodManager();
    }

    return pSlotContext->pCancellableMethodManager;
}

PUBLIC VIRTUAL IDialogMethodManager* ImsCoreContext::GetDialogMethodManager(IN IMS_SINT32 nSlotId)
{
    if (m_piImsCoreContext != IMS_NULL)
    {
        return m_piImsCoreContext->GetDialogMethodManager(nSlotId);
    }

    IMS_SLONG nIndex = m_objSlotContexts.GetIndexOfKey(nSlotId);

    if (nIndex < 0)
    {
        return IMS_NULL;
    }

    SlotContext* pSlotContext = m_objSlotContexts.GetValueAt(nIndex);

    if (pSlotContext->pDialogMethodManager == IMS_NULL)
    {
        pSlotContext->pDialogMethodManager = new DialogMethodManager();
    }

    return pSlotContext->pDialogMethodManager;
}

PUBLIC VIRTUAL IForkedDialogMethodManager* ImsCoreContext::GetForkedDialogMethodManager(
        IN IMS_SINT32 nSlotId)
{
    if (m_piImsCoreContext != IMS_NULL)
    {
        return m_piImsCoreContext->GetForkedDialogMethodManager(nSlotId);
    }

    IMS_SLONG nIndex = m_objSlotContexts.GetIndexOfKey(nSlotId);

    if (nIndex < 0)
    {
        return IMS_NULL;
    }

    SlotContext* pSlotContext = m_objSlotContexts.GetValueAt(nIndex);

    if (pSlotContext->pForkedDialogMethodManager == IMS_NULL)
    {
        pSlotContext->pForkedDialogMethodManager = new ForkedDialogMethodManager();
    }

    return pSlotContext->pForkedDialogMethodManager;
}

PUBLIC GLOBAL ImsCoreContext* ImsCoreContext::GetInstance()
{
    if (s_pContext == IMS_NULL)
    {
        s_pContext = new ImsCoreContext();
    }

    return s_pContext;
}

PUBLIC GLOBAL void ImsCoreContext::DestroyInstance()
{
    if (s_pContext != IMS_NULL)
    {
        delete s_pContext;
        s_pContext = IMS_NULL;
    }
}

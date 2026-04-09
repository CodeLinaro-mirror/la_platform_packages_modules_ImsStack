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
#ifndef SIP_FACTORY_PROXY_H_
#define SIP_FACTORY_PROXY_H_

#include "ImsTypeDef.h"

class ISipTokenGenerator;
class SipFactoryProxyPrivate;
class SipIpSecState;
class SipMessageTracker;
class SipPacketTracker;
class SipRoutingRejectNotifier;
class SipRtConfigHelper;
class SipTransportHelper;

class SipFactoryProxy
{
protected:
    SipFactoryProxy();
    virtual ~SipFactoryProxy();

    SipFactoryProxy(IN const SipFactoryProxy&) = delete;
    SipFactoryProxy& operator=(IN const SipFactoryProxy&) = delete;

public:
    virtual SipIpSecState* GetIpSecState(IN IMS_SINT32 nSlotId);
    virtual SipMessageTracker* GetMessageTracker(IN IMS_SINT32 nSlotId);
    virtual SipPacketTracker* GetPacketTracker(IN IMS_SINT32 nSlotId);
    virtual SipRoutingRejectNotifier* GetRoutingRejectNotifier(IN IMS_SINT32 nSlotId);
    virtual SipRtConfigHelper* GetRtConfigHelper(IN IMS_SINT32 nSlotId);
    virtual SipTransportHelper* GetTransportHelper(IN IMS_SINT32 nSlotId);
    virtual void SetTokenGenerator(IN IMS_SINT32 nSlotId, IN ISipTokenGenerator* piTokenGenerator);

    virtual IMS_BOOL IsIpSecStateEnabled(IN IMS_SINT32 nSlotId) const;
    virtual IMS_BOOL IsMessageTrackerEnabled(IN IMS_SINT32 nSlotId) const;
    virtual IMS_BOOL IsPacketTrackerEnabled(IN IMS_SINT32 nSlotId) const;
    virtual IMS_BOOL IsRoutingRejectNotifierEnabled(IN IMS_SINT32 nSlotId) const;

public:
    static void CreateInstance();
    static void DestroyInstance();
    static SipFactoryProxy* GetInstance();
    static void SetInstance(IN SipFactoryProxy* pFactoryProxy);

private:
    static SipFactoryProxy* s_pFactoryProxy;

    SipFactoryProxyPrivate* m_pPrivate;
};

#endif

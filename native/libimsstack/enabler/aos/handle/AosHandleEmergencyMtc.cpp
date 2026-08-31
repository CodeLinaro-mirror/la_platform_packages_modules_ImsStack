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
#include "ServicePhoneInfo.h"
#include "ServiceTrace.h"

#include "IPhoneInfoSubscriber.h"
#include "interface/IAosAppContext.h"
#include "interface/IAosBlock.h"
#include "interface/IAosNConfiguration.h"
#include "interface/IAosNetTracker.h"
#include "provider/AosProvider.h"

#include "handle/AosHandleEmergencyMtc.h"

__IMS_TRACE_TAG_AOS__;

#define APPPROFILE m_strTag.GetStr()

PUBLIC
AosHandleEmergencyMtc::AosHandleEmergencyMtc(IN IAosAppContext* piAosAppContext,
        IN const AString& strAppId, IN const AString& strServiceId,
        IN const IMS_SINT32 nServiceType) :
        AosHandle(piAosAppContext, strAppId, strServiceId, nServiceType)
{
    IMS_TRACE_MEM("AOS_MEM", "AOS_M : [%s] AosHandleEmergencyMtc = %" PFLS_u "/%" PFLS_x,
            strAppId.GetStr(), sizeof(AosHandleEmergencyMtc), this);
}

PUBLIC VIRTUAL AosHandleEmergencyMtc::~AosHandleEmergencyMtc()
{
    IMS_TRACE_MEM("AOS_MEM", "AOS_F : [%s] AosHandleEmergencyMtc = %" PFLS_u "/%" PFLS_x,
            m_strAppId.GetStr(), sizeof(AosHandleEmergencyMtc), this);
}

PROTECTED VIRTUAL void AosHandleEmergencyMtc::InitializeServiceFeature()
{
    m_objFeatureTagList.Clear();

    m_objFeatureTagList.AddFeature(ImsAosFeature::MMTEL);

    if (IsVideoFeatureSupported())
    {
        m_objFeatureTagList.AddFeature(ImsAosFeature::VIDEO);
    }

    if (GET_N_CONFIG(m_nSlotId)->IsRttSupported())
    {
        m_objFeatureTagList.AddFeature(ImsAosFeature::TEXT);
    }

    A_IMS_TRACE_I(APPPROFILE, "InitializeServiceFeature :: Features(%x)",
            m_objFeatureTagList.GetFeatures(), 0, 0);
}

PROTECTED IMS_BOOL AosHandleEmergencyMtc::IsVideoFeatureSupported() const
{
    if (!m_piAppContext->GetBlock()->IsReasonBlocked(
                BLOCK_SUBSCRIBER_INCOMPLETED, IMS_FALSE, SERVICE_TYPE::SERVICE_WHOLE))
    {
        return GET_N_CONFIG(m_nSlotId)->IsVideoSupportedForEmergencyReg();
    }

    return IMS_TRUE;
}

PUBLIC VIRTUAL void AosHandleEmergencyMtc::UpdateNoSimFeatureTagsWithCountry()
{
    AString strNetworkCountryIso;
    PhoneInfoService* pPhoneInfoService = PhoneInfoService::GetPhoneInfoService();
    if (pPhoneInfoService != IMS_NULL)
    {
        ISubscriberInfo* piSubscriberInfo = pPhoneInfoService->GetSubscriberInfo(m_nSlotId);
        if (piSubscriberInfo != IMS_NULL)
        {
            piSubscriberInfo->GetNetworkCountryIso(strNetworkCountryIso);
        }
    }

    if (strNetworkCountryIso.GetLength() > 0)
    {
        IAosNConfiguration* piNConfig = GET_N_CONFIG(m_nSlotId);
        if (piNConfig != IMS_NULL)
        {
            const ImsVector<AString>& objCountries =
                    piNConfig->GetCountriesSimlessEmergencyRttSupported();
            if (objCountries.Contains(strNetworkCountryIso.MakeLower()))
            {
                A_IMS_TRACE_I(APPPROFILE,
                        "UpdateNoSimFeatureTagsWithCountry :: enable TEXT by country ISO (%s)",
                        strNetworkCountryIso.GetStr(), 0, 0);
                m_objFeatureTagList.AddFeature(ImsAosFeature::TEXT);
                return;
            }
        }
    }
    else
    {
        IAosNetTracker* piNetTracker =
                m_piAppContext != IMS_NULL ? m_piAppContext->GetNetTracker() : IMS_NULL;
        if (piNetTracker != IMS_NULL)
        {
            // GCF/PTCRB Test Network.
            if (piNetTracker->GetMobileNetworkPlmn().StartsWith("001"))
            {
                A_IMS_TRACE_I(APPPROFILE,
                        "UpdateNoSimFeatureTagsWithCountry :: enable TEXT by PLMN (%s)",
                        piNetTracker->GetMobileNetworkPlmn().GetStr(), 0, 0);
                m_objFeatureTagList.AddFeature(ImsAosFeature::TEXT);
                return;
            }
        }
    }
}

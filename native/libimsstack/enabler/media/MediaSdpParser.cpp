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

#include "AStringArray.h"
#include "SdpAttribute.h"
#include "SdpBandwidth.h"
#include "SdpMedia.h"
#include "ServiceTrace.h"
#include "MediaSdpParser.h"
#include "MediaProfileFactory.h"
#include <cctype>

namespace {

bool IsDigitString(const AString& str) {
    if (str.IsEmpty() || str.GetLength() > 9) {
        return false;
    }

    for (IMS_SINT32 i = 0; i < str.GetLength(); ++i) {
        if (!isdigit(static_cast<unsigned char>(str[i]))) {
            return false;
        }
    }

    return true;
}

constexpr int MIN_CAPABILITY_NUM = 1;
constexpr int MAX_CAPABILITY_NUM = 256;
// RFC 3551 Section 3 & GSMA PRD IR.92 dynamic payload type range [96, 127]
constexpr int MIN_DYNAMIC_PAYLOAD_TYPE = 96;
constexpr int MAX_DYNAMIC_PAYLOAD_TYPE = 127;

}  // namespace

__IMS_TRACE_TAG_MEDIA__;

PUBLIC MediaSdpParser::MediaSdpParser(IN const MEDIA_CONTENT_TYPE eType)
{
    m_eType = eType;
}

PUBLIC VIRTUAL MediaSdpParser::~MediaSdpParser() {}

PROTECTED
void MediaSdpParser::Parse(IN const ISessionDescriptor* pSessionDescriptor,
        IN const IMediaDescriptor* pDescriptor, OUT MediaBaseProfile* pProfile)
{
    if (pSessionDescriptor == IMS_NULL || pDescriptor == IMS_NULL || pProfile == IMS_NULL)
    {
        IMS_TRACE_E(0, "Parse() - media type[%d], invalid argument", m_eType, 0, 0);
        return;
    }

    IMS_TRACE_I("Parse(), media type[%d]", m_eType, 0, 0);

    // IP
    pProfile->SetIpAddress(pDescriptor->GetRemoteAddress());

    // data port
    IMS_SINT32 nDataPort = pDescriptor->GetRemotePort();
    pProfile->SetDataPort(nDataPort);

    // control port
    IMS_SINT32 nControlPortFromSdp = pDescriptor->GetAttributeInt(SdpAttribute::RTCP);
    IMS_BOOL bControlPortExistedinSdp = (nControlPortFromSdp != IMediaDescriptor::INVALID_VALUE);
    IMS_SINT32 nControlPort = (bControlPortExistedinSdp) ? nControlPortFromSdp : nDataPort + 1;

    pProfile->SetControlPort(nControlPort);

    IMS_TRACE_I("Parse() - Ip[%s], Data Port[%d], Control Port[%d]",
            pProfile->GetIpAddress().ToCharString(), pProfile->GetDataPort(),
            pProfile->GetControlPort());

    // bandwidth as, rs, rr
    pProfile->SetBandwidthAs(pDescriptor->GetBandwidth(SdpBandwidth::TYPE_AS));
    pProfile->SetBandwidthRs(pDescriptor->GetBandwidth(SdpBandwidth::TYPE_RS));
    pProfile->SetBandwidthRr(pDescriptor->GetBandwidth(SdpBandwidth::TYPE_RR));

    IMS_TRACE_I("Parse() - AS[%d], RS[%d], RR[%d]", pProfile->GetBandwidthAs(),
            pProfile->GetBandwidthRs(), pProfile->GetBandwidthRr());

    // direction
    pProfile->SetDirection((MEDIA_DIRECTION)pDescriptor->GetDirection());

    if (pProfile->GetDirection() == MEDIA_DIRECTION_INVALID)
    {
        IMS_TRACE_D("Parse() -  media type[%d], invalid direction", m_eType, 0, 0);
        // check session level attribute Direction
        pProfile->SetDirection((MEDIA_DIRECTION)pSessionDescriptor->GetDirection());

        if (pProfile->GetDirection() == MEDIA_DIRECTION_INVALID)
        {
            pProfile->SetDirection(MEDIA_DIRECTION_SEND_RECEIVE);
        }
    }

    IMS_TRACE_I("Parse() - direction[%d]", pProfile->GetDirection(), 0, 0);
}

PROTECTED
IMS_BOOL MediaSdpParser::ParseCapaNego(
        IN const IMediaDescriptor* pDescriptor, OUT MediaBaseProfile::CapaNego* pObjCapaNego)
{
    if (pDescriptor == IMS_NULL || pObjCapaNego == IMS_NULL)
    {
        return IMS_FALSE;
    }

    IMS_TRACE_I("ParseCapaNego() - media[%d]", m_eType, 0, 0);

    if (ParseAcfg(pDescriptor, pObjCapaNego) == IMS_TRUE)
    {
        return IMS_TRUE;
    }

    IMS_BOOL bRet = ParseTcap(pDescriptor, pObjCapaNego);
    bRet |= ParseAcap(pDescriptor, pObjCapaNego);
    bRet |= ParsePcfg(pDescriptor, pObjCapaNego);

    return bRet;
}

PROTECTED
IMS_BOOL MediaSdpParser::ParseAcfg(
        IN const IMediaDescriptor* pDescriptor, OUT MediaBaseProfile::CapaNego* pObjCapaNego)
{
    ImsList<AString> lstAcfgAttr = pDescriptor->GetAttributes(SdpAttribute::ACFG);

    if (lstAcfgAttr.GetSize() > 0)
    {
        pObjCapaNego->SetAcfg(lstAcfgAttr.GetAt(0));
        IMS_TRACE_I("ParseAcfg() - Answer Case, media[%d], acfg[%s]", m_eType,
                pObjCapaNego->GetAcfg().GetStr(), 0);
        return IMS_TRUE;
    }

    return IMS_FALSE;
}

PROTECTED
IMS_BOOL MediaSdpParser::ParseTcap(
        IN const IMediaDescriptor* pDescriptor, OUT MediaBaseProfile::CapaNego* pObjCapaNego)
{
    // Get transport capability(TCAP) list -"'number' SP 'Tcap'" pair
    ImsList<AString> lstTcapAttr = pDescriptor->GetAttributes(SdpAttribute::TCAP);
    for (IMS_UINT32 i = 0; i < lstTcapAttr.GetSize(); i++)
    {
        AString strTcapline = lstTcapAttr.GetAt(i);
        if (strTcapline.GetLength() == 0)
        {
            continue;
        }

        ImsList<AString> lstSplitSpace = strTcapline.Split(' ');
        IMS_SINT32 nTcapInitNum = 0;

        // save Tcap String to CapaNego Obj
        for (IMS_UINT32 j = 0; j < lstSplitSpace.GetSize(); j++)
        {
            if (j == 0)
            {
                if (!IsDigitString(lstSplitSpace.GetAt(j)))
                {
                    IMS_TRACE_E(0, "ParseTcap() - Invalid non-numeric tcap token[%s]",
                            lstSplitSpace.GetAt(j).GetStr(), 0, 0);
                    return IMS_FALSE;
                }

                nTcapInitNum = lstSplitSpace.GetAt(j).ToInt32();
                if (nTcapInitNum < MIN_CAPABILITY_NUM || nTcapInitNum > MAX_CAPABILITY_NUM)
                {
                    IMS_TRACE_E(0, "ParseTcap() - tcap initial number out of bounds [%d]",
                            nTcapInitNum, 0, 0);
                    return IMS_FALSE;
                }

                IMS_TRACE_I("ParseTcap() - media[%d], nTcapInitNum[%d]", m_eType, nTcapInitNum, 0);
            }
            else
            {
                AString strTcap = "";
                // mapped - key : 'number' value:'Tcap'
                strTcap.Sprintf("%s", lstSplitSpace.GetAt(j).GetStr());
                pObjCapaNego->GetMapTcap().Add(nTcapInitNum, strTcap);
                IMS_TRACE_I("ParseTcap() - media[%d], add map[%d - %s]", m_eType, nTcapInitNum,
                        strTcap.GetStr());

                if (nTcapInitNum >= MAX_CAPABILITY_NUM)
                {
                    IMS_TRACE_E(0, "ParseTcap() - tcap index exceeded max capability range",
                            0, 0, 0);
                    break;
                }

                nTcapInitNum++;
            }
        }
    }

    if (pObjCapaNego->GetMapTcap().GetSize() == 0)
    {
        IMS_TRACE_I("ParseTcap() - media[%d], no tcap value in SDP", m_eType, 0, 0);
        return IMS_FALSE;
    }

    return IMS_TRUE;
}

PROTECTED
IMS_BOOL MediaSdpParser::ParseAcap(
        IN const IMediaDescriptor* pDescriptor, OUT MediaBaseProfile::CapaNego* pObjCapaNego)
{
    // Get attribute capability(ACAP) list -"'number' SP 'Acap'" pair
    ImsList<AString> lstAcapAttr = pDescriptor->GetAttributes(SdpAttribute::ACAP);
    for (IMS_UINT32 i = 0; i < lstAcapAttr.GetSize(); i++)
    {
        IMS_SINT32 nAcapNum = 0;
        AString strAcap = "";
        AString strAcapline = lstAcapAttr.GetAt(i);
        if (strAcapline.GetLength() == 0)
        {
            continue;
        }

        ImsList<AString> lstSplitSpace = strAcapline.Split(' ');

        // save Acap String to CapaNego Obj
        for (IMS_UINT32 j = 0; j < lstSplitSpace.GetSize(); j++)
        {
            if (j == 0)
            {
                if (!IsDigitString(lstSplitSpace.GetAt(j)))
                {
                    IMS_TRACE_E(0, "ParseAcap() - Invalid non-numeric acap token[%s]",
                            lstSplitSpace.GetAt(j).GetStr(), 0, 0);
                    return IMS_FALSE;
                }

                nAcapNum = lstSplitSpace.GetAt(j).ToInt32();
                if (nAcapNum < MIN_CAPABILITY_NUM || nAcapNum > MAX_CAPABILITY_NUM)
                {
                    IMS_TRACE_E(0, "ParseAcap() - acap initial number out of bounds [%d]",
                            nAcapNum, 0, 0);
                    return IMS_FALSE;
                }
            }
            else
            {
                if (strAcap.GetLength() == 0)
                {
                    strAcap.Append(lstSplitSpace.GetAt(j));
                }
                else
                {
                    strAcap.Append(" " + lstSplitSpace.GetAt(j));
                }
            }
        }

        // save Acap String...
        if (strAcap.GetLength() != 0)
        {
            IMS_TRACE_I("ParseAcap() - media[%d], add map[%d - %s]", m_eType, nAcapNum,
                    strAcap.GetStr());
            pObjCapaNego->GetMapAcap().Add(nAcapNum, strAcap);
        }
    }

    if (pObjCapaNego->GetMapAcap().GetSize() == 0)
    {
        IMS_TRACE_I("ParseAcap() - media[%d], no acap value in SDP", m_eType, 0, 0);
        return IMS_FALSE;
    }

    pObjCapaNego->SetAttCapaInPcfg(IMS_TRUE);

    return IMS_TRUE;
}

PROTECTED
IMS_BOOL MediaSdpParser::ParsePcfg(
        IN const IMediaDescriptor* pDescriptor, OUT MediaBaseProfile::CapaNego* pObjCapaNego)
{
    // Get Potential configuration list (pcfg) -"'prio #' SP"t=Tcap #' SP 'a=Acap #'" pair
    pObjCapaNego->SetListPcfg(pDescriptor->GetAttributes(SdpAttribute::PCFG));

    if (pObjCapaNego->GetListPcfg().GetSize() == 0)
    {
        IMS_TRACE_I("ParsePcfg() - media[%d], no pcfg value in SDP", m_eType, 0, 0);
        return IMS_FALSE;
    }

    IMS_TRACE_I("ParsePcfg() - media[%d]", m_eType, 0, 0);
    return IMS_TRUE;
}

PROTECTED
void MediaSdpParser::ParsePayloadTypeNumber(
        IN const IMediaDescriptor* pDescriptor, OUT MediaBaseProfile* pProfile)
{
    if (pDescriptor == IMS_NULL || pProfile == IMS_NULL)
    {
        IMS_TRACE_E(0, "ParsePayloadTypeNumber(): invalid arguments", 0, 0, 0);
        return;
    }

    const SdpMedia* pSdpMedia = pDescriptor->GetMediaDescriptionEx();
    if (pSdpMedia == IMS_NULL)
    {
        IMS_TRACE_E(0, "ParsePayloadTypeNumber(): SdpMedia is null", 0, 0, 0);
        return;
    }

    const AStringArray& formats = pSdpMedia->GetFormats();
    IMS_TRACE_I("ParsePayloadTypeNumber(): format size[%d]", formats.GetCount(), 0, 0);

    for (IMS_SINT32 i = 0; i < formats.GetCount(); ++i)
    {
        AString strPayload = formats.GetElementAt(i);
        if (!IsDigitString(strPayload))
        {
            IMS_TRACE_E(0, "ParsePayloadTypeNumber(): Malformed non-numeric payload[%s]",
                    strPayload.GetStr(), 0, 0);
            continue;
        }

        IMS_SINT32 nPayloadNum = strPayload.ToInt32();
        if (nPayloadNum < MIN_DYNAMIC_PAYLOAD_TYPE || nPayloadNum > MAX_DYNAMIC_PAYLOAD_TYPE)
        {
            IMS_TRACE_E(0, "ParsePayloadTypeNumber(): Dynamic payload out of bounds [96-127]: [%d]",
                    nPayloadNum, 0, 0);
            continue;
        }

        MediaBaseProfile::BasePayload* pPayload =
                MediaProfileFactory::GetInstance()->CreatePayload(m_eType);
        if (pPayload == IMS_NULL)
        {
            continue;
        }

        pPayload->GetRtpMap().SetPayloadNumber(nPayloadNum);
        IMS_TRACE_I("ParsePayloadTypeNumber(): Parsed payload type number[%d]", nPayloadNum, 0, 0);
        pProfile->AddPayload(std::shared_ptr<MediaBaseProfile::BasePayload>(pPayload));
    }
}

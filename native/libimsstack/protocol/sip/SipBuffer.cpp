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

#include "SipBuffer.h"
#include "platform/SipString.h"

SipBuffer::SipBuffer(IN SIP_BYTE* pBuffer, IN SIP_INT32 nSize)
{
    m_objData.AttachBuffer(pBuffer, nSize);
}

SipBuffer::SipBuffer(IN SIP_CHAR* pBuffer, IN SIP_INT32 nSize)
{
    m_objData.AttachBuffer(reinterpret_cast<SIP_BYTE*>(pBuffer), nSize);
}

SipBuffer& SipBuffer::Append(IN const SIP_CHAR* pData)
{
    return Append(pData, SipPf_Strlen(pData));
}

SipBuffer& SipBuffer::Append(IN const SIP_CHAR* pData, IN SIP_INT32 nLen)
{
    if (pData != SIP_NULL && nLen > 0)
    {
        m_objData.Append(reinterpret_cast<const SIP_BYTE*>(pData), nLen);
    }
    return *this;
}

SipBuffer& SipBuffer::Append(IN const SIP_BYTE* pData, IN SIP_INT32 nLen)
{
    if (pData != SIP_NULL && nLen > 0)
    {
        m_objData.Append(pData, nLen);
    }
    return *this;
}

SipBuffer& SipBuffer::Append(IN SIP_CHAR c)
{
    m_objData.Append(static_cast<SIP_BYTE>(c));
    return *this;
}

SipBuffer& SipBuffer::Append(IN SIP_UINT32 nValue)
{
    AString strVal;
    strVal.SetNumber(nValue);
    m_objData.Append(reinterpret_cast<const SIP_BYTE*>(strVal.GetStr()), strVal.GetLength());
    return *this;
}

SipBuffer& SipBuffer::Append(IN SIP_INT32 nValue)
{
    AString strVal;
    strVal.SetNumber(nValue);
    m_objData.Append(reinterpret_cast<const SIP_BYTE*>(strVal.GetStr()), strVal.GetLength());
    return *this;
}

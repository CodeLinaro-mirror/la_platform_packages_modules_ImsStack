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

#ifndef __SIP_BUFFER_H__
#define __SIP_BUFFER_H__

#include "ByteArray.h"
#include "SipDatatypes.h"

/**
 * @brief A standalone bounds-checking wrapper class for safe SIP message serialization.
 * Tracks active buffer lengths natively to prevent overflow while guaranteeing null-termination.
 */
class SipBuffer
{
public:
    SipBuffer(IN SIP_BYTE* pBuffer, IN SIP_INT32 nSize);
    SipBuffer(IN SIP_CHAR* pBuffer, IN SIP_INT32 nSize);

    ~SipBuffer() = default;

    SipBuffer(const SipBuffer&) = delete;
    SipBuffer& operator=(const SipBuffer&) = delete;

public:
    /**
     * @brief Append a standard null-terminated C-string.
     */
    SipBuffer& Append(IN const SIP_CHAR* pData);

    /**
     * @brief Append a raw character array with an explicit length.
     */
    SipBuffer& Append(IN const SIP_CHAR* pData, IN SIP_INT32 nLen);

    /**
     * @brief Append a raw byte array with an explicit length.
     */
    SipBuffer& Append(IN const SIP_BYTE* pData, IN SIP_INT32 nLen);

    /**
     * @brief Safe single-character append.
     */
    SipBuffer& Append(IN SIP_CHAR c);

    /**
     * @brief Safe unsigned integer serialization.
     */
    SipBuffer& Append(IN SIP_UINT32 nValue);

    /**
     * @brief Safe signed integer serialization.
     */
    SipBuffer& Append(IN SIP_INT32 nValue);

    /**
     * @brief Retrieve the final serialized buffer pointer.
     */
    inline const SIP_BYTE* GetBuffer() const { return m_objData.GetData(); }

    /**
     * @brief Retrieve the final serialized char buffer pointer.
     */
    inline const SIP_CHAR* GetCharBuffer() const
    {
        return reinterpret_cast<const SIP_CHAR*>(m_objData.GetData());
    }

    /**
     * @brief Retrieve the current serialized buffer length.
     */
    inline SIP_INT32 GetLength() const { return m_objData.GetLength(); }

private:
    ByteArray m_objData;
};

#endif  // __SIP_BUFFER_H__

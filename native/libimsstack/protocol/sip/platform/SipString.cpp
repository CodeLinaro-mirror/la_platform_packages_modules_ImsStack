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
#include "ServiceSystemTime.h"
#include "platform/SipMemory.h"
#include "platform/SipString.h"

// NOLINTNEXTLINE(cert-dcl50-cpp)
void SipPf_Snprintf(SIP_CHAR* pszBuffer, SIP_UINT32 nBuffSize, const SIP_CHAR* pszFormat, ...)
{
    va_list arg;
    va_start(arg, pszFormat);
    vsnprintf(pszBuffer, nBuffSize, pszFormat, arg);
    va_end(arg);
}

// NOLINTNEXTLINE(cert-dcl50-cpp)
void SipPf_Sprintf(SIP_CHAR* pszBuffer, const SIP_CHAR* pszFormat, ...)
{
    va_list arg;
    va_start(arg, pszFormat);
    vsprintf(pszBuffer, pszFormat, arg);
    va_end(arg);
    return;
}

void SipPf_Sscanf(const SIP_CHAR* pszBuffer, const SIP_CHAR* pszFormat, SIP_CHAR* pszCharAdd)
{
    sscanf(pszBuffer, pszFormat, pszCharAdd);
    return;
}

SIP_INT32 SipPf_Strlen(const SIP_CHAR* pszStr)
{
    if (pszStr == SIP_NULL)
    {
        return 0;
    }

    SIP_UINT32 nCount = 0;
    while (*pszStr)
    {
        ++pszStr;
        ++nCount;
    }

    return nCount;
}

SIP_CHAR* SipPf_Strcpy(SIP_CHAR* pszDest, const SIP_CHAR* pszSrc)
{
    if ((pszDest == SIP_NULL) || (pszSrc == SIP_NULL))
    {
        return pszDest;
    }

    SIP_UINT32 nSrcLen = SipPf_Strlen(pszSrc);

    pszDest[0] = '\0';

    SipPf_Memcpy(pszDest, pszSrc, nSrcLen);
    pszDest[nSrcLen] = '\0';

    return pszDest;
}

SIP_CHAR* SipPf_Strncpy(SIP_CHAR* pszDest, const SIP_CHAR* pszSrc, SIP_UINT32 nNumChars)
{
    if ((pszDest == SIP_NULL) || (pszSrc == SIP_NULL))
    {
        return pszDest;
    }

    pszDest[0] = '\0';

    SIP_UINT32 nSrcLen = SipPf_Strlen(pszSrc);
    SIP_UINT32 nCopySize = nNumChars;

    if (nSrcLen < nNumChars)
    {
        nCopySize = nSrcLen;
    }

    SipPf_Memcpy(pszDest, pszSrc, nCopySize);
    pszDest[nCopySize] = '\0';

    return pszDest;
}

SIP_INT16 SipPf_Strcmp(const SIP_CHAR* pszStr1, const SIP_CHAR* pszStr2)
{
    if (pszStr1 == SIP_NULL || pszStr2 == SIP_NULL)
    {
        return -1;
    }

    while (*pszStr1 && *pszStr2)
    {
        if (*pszStr1 != *pszStr2)
        {
            return (*pszStr1) - (*pszStr2);
        }

        ++pszStr1;
        ++pszStr2;
    }

    return ((*pszStr1 == 0) && (*pszStr2 == 0)) ? 0 : -1;
}

SIP_INT16 SipPf_Stricmp(const SIP_CHAR* pszStr1, const SIP_CHAR* pszStr2)
{
    if (pszStr1 == SIP_NULL || pszStr2 == SIP_NULL)
    {
        return -1;
    }

    while (*pszStr1 && *pszStr2)
    {
        SIP_CHAR ch1 = SIP_TOLOWER(*pszStr1);
        SIP_CHAR ch2 = SIP_TOLOWER(*pszStr2);
        if (ch1 != ch2)
        {
            return ch1 - ch2;
        }

        ++pszStr1;
        ++pszStr2;
    }

    return ((*pszStr1) == 0 && (*pszStr2 == 0)) ? 0 : -1;
}

SIP_INT16 SipPf_Strncmp(const SIP_CHAR* pszStr1, const SIP_CHAR* pszStr2, SIP_UINT32 nNumChars)
{
    SIP_UINT32 nCount = nNumChars;

    if ((pszStr1 == SIP_NULL) || (pszStr2 == SIP_NULL) || (nCount == SIP_ZERO))
    {
        return -1;
    }

    while ((*pszStr1) && (*pszStr2) && (nCount > SIP_ZERO))
    {
        if (*pszStr1 != *pszStr2)
        {
            return (*pszStr1) - (*pszStr2);
        }

        ++pszStr1;
        ++pszStr2;
        nCount--;
    }

    return nCount ? -(SIP_ONE) : SIP_ZERO;
}

SIP_INT16 SipPf_Strnicmp(const SIP_CHAR* pszStr1, const SIP_CHAR* pszStr2, SIP_UINT32 nNumChars)
{
    SIP_UINT32 nCount = nNumChars;

    if ((pszStr1 == SIP_NULL) || (pszStr2 == SIP_NULL) || (nCount == SIP_ZERO))
    {
        return -(SIP_ONE);
    }

    while ((*pszStr1) && (*pszStr2) && (nCount > SIP_ZERO))
    {
        SIP_CHAR ch1 = SIP_TOLOWER(*pszStr1);
        SIP_CHAR ch2 = SIP_TOLOWER(*pszStr2);
        if (ch1 != ch2)
        {
            return ch1 - ch2;
        }

        ++pszStr1;
        ++pszStr2;
        nCount--;
    }

    return nCount ? -(SIP_ONE) : SIP_ZERO;
}

SIP_CHAR* SipPf_Strstr(const SIP_CHAR* pszDest, const SIP_CHAR* pszSource)
{
    return (SIP_CHAR*)strstr(pszDest, pszSource);
}

SIP_CHAR* SipPf_Strdup(const SIP_CHAR* pszSrc)
{
    if (pszSrc == SIP_NULL)
    {
        return SIP_NULL;
    }

    SIP_UINT32 nSrcLen = SipPf_Strlen(pszSrc);
    SIP_CHAR* pszTarget = new SIP_CHAR[nSrcLen + 1];

    if (pszTarget == SIP_NULL)
    {
        return SIP_NULL;
    }

    *pszTarget = '\0';
    SipPf_Memcpy(pszTarget, pszSrc, nSrcLen + 1);

    return pszTarget;
}

SIP_INT32 SipPf_Atoi(const SIP_CHAR* pszStr)
{
    if (pszStr == SIP_NULL)
    {
        return SIP_ZERO;
    }

    SIP_BOOL bIsNegative = SIP_FALSE;
    SIP_UINT32 nIndex = SIP_ZERO;

    if (pszStr[nIndex] == '-')
    {
        bIsNegative = SIP_TRUE;
        nIndex = SIP_ONE;
    }

    SIP_UINT32 nStrLen = SipPf_Strlen(pszStr);
    SIP_INT32 nValue = SIP_ZERO;

    for (; nIndex < nStrLen; ++nIndex)
    {
        if ((pszStr[nIndex] >= '0') && (pszStr[nIndex] <= '9'))
        {
            SIP_INT32 nDigit = pszStr[nIndex] - '0';
            SIP_INT32 nMulVal;
            SIP_INT32 nAddVal;

            if (__builtin_mul_overflow(nValue, 10, &nMulVal) ||
                    __builtin_add_overflow(nMulVal, nDigit, &nAddVal))
            {
                return bIsNegative ? SIP_INT32_MIN : SIP_INT32_MAX;
            }

            nValue = nAddVal;
        }
        else if (pszStr[nIndex] == '.')
        {
            break;
        }
    }

    if (bIsNegative)
    {
        nValue *= (-1);
    }

    return nValue;
}

SIP_BOOL SipPf_Atoi_Unsigned(const SIP_CHAR* pszStr, SIP_UINT32& nValue)
{
    nValue = SIP_ZERO;

    if (pszStr == SIP_NULL)
    {
        return SIP_FALSE;
    }

    SIP_UINT32 nStrLen = SipPf_Strlen(pszStr);

    for (SIP_UINT32 nIndex = SIP_ZERO; nIndex < nStrLen; ++nIndex)
    {
        if (pszStr[nIndex] >= '0' && pszStr[nIndex] <= '9')
        {
            SIP_UINT32 nDigit = pszStr[nIndex] - '0';
            SIP_UINT32 nMulVal;
            SIP_UINT32 nAddVal;

            if (__builtin_mul_overflow(nValue, 10, &nMulVal) ||
                    __builtin_add_overflow(nMulVal, nDigit, &nAddVal))
            {
                nValue = SIP_UINT32_MAX;
                return SIP_FALSE;
            }

            nValue = nAddVal;
        }
        else if (pszStr[nIndex] == '.')
        {
            break;
        }
    }

    return SIP_TRUE;
}

SIP_CHAR* SipPf_Strrchr(SIP_CHAR* pszSrc, SIP_CHAR cChar)
{
    SIP_CHAR* pszDest = SIP_NULL;

    do
    {
        if (*pszSrc == cChar)
        {
            pszDest = pszSrc;
        }

        if ((*pszSrc) == SIP_NULL)
        {
            break;
        }
        pszSrc++;

    } while (SIP_ONE);

    return (pszDest);
}

SIP_CHAR* SipPf_StripFileName(SIP_CHAR* pszFileName)
{
    SIP_CHAR* pTemp = SIP_NULL;

    // Device file path name will come with forward slash
    pTemp = SipPf_Strrchr(pszFileName, '/');
    pTemp = pTemp + SIP_ONE;

    return pTemp;
}

SIP_VOID SipPf_ByteToHex(SIP_CHAR* pDest, SIP_UINT32 nDestSize, SIP_UCHAR uByte)
{
    if (pDest == SIP_NULL || nDestSize < 3)
    {
        return;
    }

    static const SIP_CHAR HEX_CHARS[] = "0123456789ABCDEF";

    pDest[0] = HEX_CHARS[(uByte >> 4) & 0x0F];
    pDest[1] = HEX_CHARS[uByte & 0x0F];
    pDest[2] = '\0';
}

SIP_UCHAR SipPf_HexCharToValue(SIP_CHAR cChar)
{
    if (cChar >= '0' && cChar <= '9')
    {
        return cChar - '0';
    }

    if (cChar >= 'A' && cChar <= 'F')
    {
        return cChar - 'A' + 10;
    }

    if (cChar >= 'a' && cChar <= 'f')
    {
        return cChar - 'a' + 10;
    }

    return 0;
}

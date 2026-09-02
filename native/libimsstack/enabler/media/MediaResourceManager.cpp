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

#include "MediaResourceManager.h"
#include "MediaNegoUtil.h"

#include <errno.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include "ServiceTrace.h"
#include "ServiceSystemTime.h"
#include "config/MediaConfiguration.h"

__IMS_TRACE_TAG_MEDIA__;

LOCAL IMS_BOOL CheckPortAvailability(IMS_UINT32 nPort, int nAf, const IpAddress& objIpAddress)
{
    int hSocket = socket(nAf, SOCK_DGRAM | SOCK_CLOEXEC, IPPROTO_UDP);
    if (hSocket < 0)
    {
        if (errno == EAFNOSUPPORT)
        {
            return IMS_TRUE;
        }
        IMS_TRACE_E(
                0, "CheckPortAvailability() - socket failed: %d(%s)", errno, strerror(errno), 0);
        return IMS_FALSE;
    }

    int nOptionValue = 1;
    if (setsockopt(hSocket, SOL_SOCKET, SO_REUSEADDR, &nOptionValue, sizeof(nOptionValue)) < 0)
    {
        IMS_TRACE_E(0, "CheckPortAvailability() - setsockopt failed: %d(%s)", errno,
                strerror(errno), 0);
        close(hSocket);
        return IMS_FALSE;
    }

    if (nAf == AF_INET)
    {
        struct sockaddr_in stSockAddr;
        memset(&stSockAddr, 0, sizeof(stSockAddr));
        stSockAddr.sin_family = AF_INET;
        if (!objIpAddress.IsNoneAddress() && !objIpAddress.IsUnknownAddress() &&
                objIpAddress.IsIPv4Address())
        {
            stSockAddr.sin_addr.s_addr = htonl(objIpAddress.ToIpv4Address());
        }
        else
        {
            stSockAddr.sin_addr.s_addr = htonl(INADDR_ANY);
        }
        stSockAddr.sin_port = htons((unsigned short)nPort);
        if (bind(hSocket, (struct sockaddr*)&stSockAddr, sizeof(stSockAddr)) < 0)
        {
            close(hSocket);
            return IMS_FALSE;
        }
    }
    else
    {
        struct sockaddr_in6 stSockAddr;
        memset(&stSockAddr, 0, sizeof(stSockAddr));
        stSockAddr.sin6_family = AF_INET6;
        if (!objIpAddress.IsNoneAddress() && !objIpAddress.IsUnknownAddress() &&
                objIpAddress.IsIPv6Address())
        {
            memcpy(&(stSockAddr.sin6_addr), objIpAddress.ToIPv6Address().GetAddress(), 16);
        }
        else
        {
            stSockAddr.sin6_addr = in6addr_any;
        }
        stSockAddr.sin6_port = htons((unsigned short)nPort);
        if (bind(hSocket, (struct sockaddr*)&stSockAddr, sizeof(stSockAddr)) < 0)
        {
            close(hSocket);
            return IMS_FALSE;
        }
    }

    close(hSocket);
    return IMS_TRUE;
}

PUBLIC MediaResourceManager::MediaResourceManager() :
        m_lstUsedRtpPort(ImsList<IMS_UINT32>()),
        m_mapLastAllocatedPort(ImsMap<IMS_UINT64, IMS_UINT32>())
{
}

PUBLIC MediaResourceManager::~MediaResourceManager() {}

PUBLIC IMS_UINT32 MediaResourceManager::AcquireRtpPort(
        IN MediaConfiguration* pConfig, IN const IpAddress& objIpAddress)
{
    if (pConfig == IMS_NULL)
    {
        IMS_TRACE_D("AcquireRtpPort() - config is null", 0, 0, 0);
        return 0;
    }

    return MediaResourceManager::AcquireRtpPort(pConfig->GetPortRtp(), pConfig->GetPortRtpEnd(),
            objIpAddress, pConfig->GetSessionType());
}

PRIVATE IMS_BOOL MediaResourceManager::IsPortAvailable(
        IN IMS_UINT32 nPort, IN const IpAddress& objIpAddress)
{
    for (IMS_UINT32 i = 0; i < m_lstUsedRtpPort.GetSize(); i++)
    {
        IMS_UINT32 usedRtpPort = m_lstUsedRtpPort.GetAt(i);
        if (usedRtpPort == nPort || (usedRtpPort + 1) == nPort || usedRtpPort == (nPort + 1))
        {
            IMS_TRACE_D("IsPortAvailable() - Port pair [%d, %d] collides with already used list",
                    nPort, nPort + 1, 0);
            return IMS_FALSE;
        }
    }

    if (!CheckPortAvailability(nPort, AF_INET, objIpAddress) ||
            !CheckPortAvailability(nPort, AF_INET6, objIpAddress) ||
            !CheckPortAvailability(nPort + 1, AF_INET, objIpAddress) ||
            !CheckPortAvailability(nPort + 1, AF_INET6, objIpAddress))
    {
        IMS_TRACE_D("IsPortAvailable() - Port[%d] or [%d] is used by another process", nPort,
                nPort + 1, 0);
        return IMS_FALSE;
    }

    return IMS_TRUE;
}

PRIVATE IMS_UINT64 MediaResourceManager::GetSessionRangeKey(
        IN MEDIA_CONTENT_TYPE eType, IN IMS_UINT32 nRangeStart, IN IMS_UINT32 nRangeEnd)
{
    return ((IMS_UINT64)(static_cast<IMS_UINT32>(eType) & 0xFFFF) << 32) |
           ((IMS_UINT64)(nRangeStart & 0xFFFF) << 16) |
           ((IMS_UINT64)(nRangeEnd & 0xFFFF));
}

PUBLIC IMS_UINT32 MediaResourceManager::AcquireRtpPort(
        IN IMS_UINT32 nRangeStart, IN IMS_UINT32 nRangeEnd, IN const IpAddress& objIpAddress,
        IN MEDIA_CONTENT_TYPE eSessionType)
{
    const IMS_UINT32 RTP_PORT_MAX = 0xffff;

    IMS_TRACE_D("AcquireRtpPort() - nRangeStart[%d], nRangeEnd[%d], eSessionType[%d]", nRangeStart,
            nRangeEnd, eSessionType);

    // STEP 0. Exception handling : INVALID case
    if (nRangeStart > RTP_PORT_MAX || nRangeEnd > RTP_PORT_MAX)
    {
        IMS_TRACE_E(0, "AcquireRtpPort() - out of start[%d], end[%d]", nRangeStart, nRangeEnd, 0);
        return 0;
    }

    if (nRangeStart > nRangeEnd)
    {
        IMS_UINT32 nTempPort = nRangeStart;
        nRangeStart = nRangeEnd;
        nRangeEnd = nTempPort;
    }

    if (nRangeStart == nRangeEnd)
    {
        if (IsPortAvailable(nRangeStart, objIpAddress))
        {
            m_lstUsedRtpPort.Append(nRangeStart);
            IMS_TRACE_D("AcquireRtpPort() - nChosenPort[%d]", nRangeStart, 0, 0);
            return nRangeStart;
        }
        return 0;
    }

    // STEP 1. Determine starting port for round-robin circular allocation per session type
    // and range
    MEDIA_CONTENT_TYPE eNormalizedSessionType = MediaNegoUtil::NormalizeSessionType(eSessionType);
    IMS_UINT64 nSessionRangeKey =
            GetSessionRangeKey(eNormalizedSessionType, nRangeStart, nRangeEnd);
    IMS_UINT32 nLastAllocatedPort = 0;
    IMS_SLONG nSessionIndex = m_mapLastAllocatedPort.GetIndexOfKey(nSessionRangeKey);
    if (nSessionIndex >= 0)
    {
        nLastAllocatedPort = m_mapLastAllocatedPort.GetValueAt(nSessionIndex);
    }

    IMS_UINT32 nInitialPort = nRangeStart;
    if (nLastAllocatedPort >= nRangeStart && nLastAllocatedPort <= nRangeEnd)
    {
        nInitialPort = nLastAllocatedPort + 2;
        if (nInitialPort > nRangeEnd)
        {
            nInitialPort = nRangeStart;
        }
    }

    // STEP 2. Adjust selected RTP port to an even number
    if (nInitialPort % 2 == 1)
    {
        nInitialPort++;
    }

    // If starting port adjusted past range end, wrap back to start
    if (nInitialPort > nRangeEnd)
    {
        nInitialPort = nRangeStart;
        if (nInitialPort % 2 == 1)
        {
            nInitialPort++;
        }
        if (nInitialPort > nRangeEnd)
        {
            return 0;
        }
    }

    // STEP 3. Compare this number to activated RTP ports and system sockets
    IMS_UINT32 nChosenPort = nInitialPort;
    do
    {
        if (IsPortAvailable(nChosenPort, objIpAddress))
        {
            m_lstUsedRtpPort.Append(nChosenPort);
            m_mapLastAllocatedPort.SetValue(nSessionRangeKey, nChosenPort);
            IMS_TRACE_D("AcquireRtpPort() - nChosenPort[%d]", nChosenPort, 0, 0);
            return nChosenPort;
        }

        nChosenPort += 2;
        if (nChosenPort > nRangeEnd)
        {
            nChosenPort = nRangeStart;
            if (nChosenPort % 2 == 1)
            {
                nChosenPort++;
            }
        }
    } while (nChosenPort != nInitialPort);

    IMS_TRACE_D("AcquireRtpPort() - nChosenPort[0]", 0, 0, 0);
    return 0;
}

PUBLIC IMS_BOOL MediaResourceManager::ReleaseRtpPort(IN IMS_UINT32 nPort)
{
    IMS_TRACE_D("ReleaseRtpPort() - port[%d], list size[%d]", nPort, m_lstUsedRtpPort.GetSize(), 0);

    for (IMS_UINT32 i = 0; i < m_lstUsedRtpPort.GetSize(); i++)
    {
        IMS_UINT32 nListPort = m_lstUsedRtpPort.GetAt(i);

        if (nListPort == nPort)
        {
            m_lstUsedRtpPort.RemoveAt(i);
            return IMS_TRUE;
        }
    }

    if (nPort != 0)
    {
        IMS_TRACE_D("ReleaseRtpPort() - no matched port[%d]", nPort, 0, 0);
    }

    return IMS_FALSE;
}

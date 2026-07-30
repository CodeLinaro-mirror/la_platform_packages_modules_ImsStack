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
        IMS_TRACE_E(0, "CheckPortAvailability() - socket failed: %d(%s)", errno, strerror(errno),
                0);
        return IMS_FALSE;
    }

    int nOptionValue = 1;
    if (setsockopt(hSocket, SOL_SOCKET, SO_REUSEADDR, &nOptionValue,
                sizeof(nOptionValue)) < 0)
    {
        IMS_TRACE_E(0, "CheckPortAvailability() - setsockopt failed: %d(%s)",
                errno, strerror(errno), 0);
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
        m_lstUsedRtpPort(ImsList<IMS_UINT32>())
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

    return MediaResourceManager::AcquireRtpPort(
            pConfig->GetPortRtp(), pConfig->GetPortRtpEnd(), objIpAddress);
}

PUBLIC IMS_UINT32 MediaResourceManager::AcquireRtpPort(
        IN IMS_UINT32 nRangeStart, IN IMS_UINT32 nRangeEnd, IN const IpAddress& objIpAddress)
{
    const IMS_UINT32 RTP_PORT_MAX = 0xffff;
    IMS_UINT32 nInitialPort = 0;
    IMS_UINT32 nChosenPort = 0;
    IMS_BOOL bFoundSamePort = IMS_FALSE;

    IMS_TRACE_D("AcquireRtpPort() - nRangeStart[%d], nRangeEnd[%d]", nRangeStart, nRangeEnd, 0);

    // STEP 0. Exception handling : INVALID case
    if (nRangeStart > RTP_PORT_MAX || nRangeEnd > RTP_PORT_MAX)
    {
        IMS_TRACE_E(0, "AcquireRtpPort() - out of start[%d], end[%d]", nRangeStart, nRangeEnd, 0);
        return 0;
    }
    else if (nRangeStart > nRangeEnd)
    {  // when Start Port is bigger than End Port, swapping them.
        IMS_UINT32 nTempPort = nRangeStart;
        nRangeStart = nRangeEnd;
        nRangeEnd = nTempPort;
    }
    // Exception handling : Only One Case
    else if (nRangeStart == nRangeEnd)
    {
        m_lstUsedRtpPort.Append(nRangeStart);
        return nRangeStart;
    }

    // STEP 1. Get Number between start and end number according to random rule.
    nInitialPort = nRangeStart + (IMS_SYS_GetRandom0() % (nRangeEnd - nRangeStart));

    // STEP 2. Adjust selected RTP port to a even number
    if (nInitialPort % 2 == 1)
    {
        nInitialPort++;
    }

    // STEP 3. Compare this number to activated RTP ports.
    //      If found a same number, increase number and re-find.
    nChosenPort = nInitialPort;

    do
    {
        bFoundSamePort = IMS_FALSE;
        for (IMS_UINT32 i = 0; i < m_lstUsedRtpPort.GetSize(); i++)
        {
            IMS_UINT32 nPort = m_lstUsedRtpPort.GetAt(i);
            if (nPort == nChosenPort)
            {
                IMS_TRACE_D("AcquireRtpPort() - Found same port[%d / %d]", i, nPort, 0);
                bFoundSamePort = IMS_TRUE;
                break;
            }
        }

        if (!bFoundSamePort)
        {
            // Check system port availability (both IPv4 and IPv6) for both RTP and RTCP
            if (!CheckPortAvailability(nChosenPort, AF_INET, objIpAddress) ||
                    !CheckPortAvailability(nChosenPort, AF_INET6, objIpAddress) ||
                    !CheckPortAvailability(nChosenPort + 1, AF_INET, objIpAddress) ||
                    !CheckPortAvailability(nChosenPort + 1, AF_INET6, objIpAddress))
            {
                IMS_TRACE_D("AcquireRtpPort() - Port[%d] or [%d] is already used by other process",
                        nChosenPort, nChosenPort + 1, 0);
                bFoundSamePort = IMS_TRUE;
            }
        }

        if (bFoundSamePort)
        {
            // Increase RTP Port
            nChosenPort += 2;
            if (nChosenPort > nRangeEnd)
            {
                nChosenPort = nRangeStart;
                if (nChosenPort % 2 == 1)
                {
                    nChosenPort++;
                }
            }

            // No more exist usable port, then use the initial port.
            if (nChosenPort == nInitialPort)
            {
                nChosenPort = 0;
                break;
            }
        }
    } while (bFoundSamePort);

    // STEP 4. Save a selected RTP port to list
    if (nChosenPort != 0)
    {
        m_lstUsedRtpPort.Append(nChosenPort);
    }

    IMS_TRACE_D("AcquireRtpPort() - nChosenPort[%d]", nChosenPort, 0, 0);

    return nChosenPort;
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

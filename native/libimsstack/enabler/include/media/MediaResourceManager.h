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

#ifndef MEDIA_RESOURCE_MANAGER_H_
#define MEDIA_RESOURCE_MANAGER_H_

#include "ImsList.h"
#include "ImsMap.h"
#include "IpAddress.h"
#include "MediaDef.h"

class MediaConfiguration;

class MediaResourceManager
{
public:
    explicit MediaResourceManager();
    virtual ~MediaResourceManager();

    /**
     * @brief Get the port number from the configuration which is not redundant with port
     * number which already using
     *
     * @param pConfig The configuration instance
     * @param objIpAddress The local IP address of the interface to check availability on
     * @return IMS_UINT32 The port number acquired
     */
    virtual IMS_UINT32 AcquireRtpPort(
            IN MediaConfiguration* pConfig, IN const IpAddress& objIpAddress = IpAddress::NONE);

    /**
     * @brief Get the port number from the configuration with the given range set
     *
     * @param nRangeStart The start number of the range
     * @param nRangeEnd The end number of the range
     * @param objIpAddress The local IP address of the interface to check availability on
     * @param eSessionType The media content type of the session
     * @return IMS_UINT32 The port number acquired
     */
    virtual IMS_UINT32 AcquireRtpPort(IN IMS_UINT32 nRangeStart, IN IMS_UINT32 nRangeEnd,
            IN const IpAddress& objIpAddress = IpAddress::NONE,
            IN MEDIA_CONTENT_TYPE eSessionType = MEDIA_TYPE_AUDIO);

    /**
     * @brief Release port number
     *
     * @param nPort The port number to release
     */
    virtual IMS_BOOL ReleaseRtpPort(IN IMS_UINT32 nPort);

protected:
    ImsList<IMS_UINT32> m_lstUsedRtpPort;
    ImsMap<IMS_UINT64, IMS_UINT32> m_mapLastAllocatedPort;

private:
    IMS_BOOL IsPortAvailable(IN IMS_UINT32 nPort, IN const IpAddress& objIpAddress);
    IMS_UINT64 GetSessionRangeKey(
            IN MEDIA_CONTENT_TYPE eType, IN IMS_UINT32 nRangeStart, IN IMS_UINT32 nRangeEnd);
};

#endif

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
#ifndef MOCK_SIP_TRANSPORT_HELPER_H_
#define MOCK_SIP_TRANSPORT_HELPER_H_

#include <gmock/gmock.h>

#include "SipTransportHelper.h"

class MockSipTransportHelper : public SipTransportHelper
{
public:
    MockSipTransportHelper()
    {
        ON_CALL(*this, Destroy(testing::_, testing::_))
                .WillByDefault(
                        [this](SipSocket*& pSocket, const ISipSocketListener* piListener)
                        {
                            SipTransportHelper::Destroy(pSocket, piListener);
                        });
    }
    ~MockSipTransportHelper() override = default;

    void ClearAllSockets() { SipTransportHelper::DestroyAllSockets(); }

    MOCK_METHOD(IMS_BOOL, DispatchMessage, (IN ImsMessage & objMsg), (override));
    MOCK_METHOD(SipSocket*, Create, (IN const SipSocketAddress& objSockAddr), (override));
    MOCK_METHOD(SipSocket*, CreateStreamSocket,
            (IN const SipSocketAddress& objSockAddr, IN const SipSocketAddress& objFarEnd,
                    IN IMS_BOOL bForceCreate),
            (override));
    MOCK_METHOD(void, Destroy, (IN SipSocket * &pSocket, IN const ISipSocketListener* piListener),
            (override));
    MOCK_METHOD(void, ApplyIpSecForServerSockets, (), (override));
    MOCK_METHOD(void, DestroyAllSockets, (IN IMS_SINT32 nMethod, IN const IpAddress& objLocalIp),
            (override));
    MOCK_METHOD(void, DestroyTcpSocket,
            (IN const IpAddress& objSrcIp, IN IMS_UINT32 nSrcPort, IN const IpAddress& objDstIp,
                    IN IMS_UINT32 nDstPort, IN IMS_BOOL bIsConnectionByPeer),
            (override));
    MOCK_METHOD(void, SetIpQos, (IN SipRtConfig::IpQos * pIpQos), (override));
    MOCK_METHOD(void, SetKeepAlivePolicy,
            (IN const IpAddress& objSrcIp, IN IMS_UINT32 nSrcPort, IN const IpAddress& objDstIp,
                    IN IMS_UINT32 nDstPort, IN IMS_SINT32 nPolicy),
            (override));
    MOCK_METHOD(void, SetLocalDnsQueryListener, (IN ISipLocalDnsQueryListener * piListener),
            (override));
};

#endif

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
#ifndef TEST_DEVICE_CONFIG_H_
#define TEST_DEVICE_CONFIG_H_

#include "DeviceConfig.h"

class TestDeviceConfig : public DeviceConfig
{
public:
    TestDeviceConfig() = default;

public:
    inline void SetUp() { m_objConfig = DeviceConfig::GetConfig(); }
    inline void TearDown() { DeviceConfig::SetConfig(m_objConfig); }

    inline void OverrideUceEnabled(IN IMS_BOOL bEnabled)
    {
        __DeviceConfig objConfig = m_objConfig;
        objConfig.nUceEnabled = bEnabled ? 1 : 0;
        DeviceConfig::SetConfig(objConfig);
    }

    inline void OverrideSupportedSimCount(IN IMS_SINT32 nSupportedSimCount)
    {
        __DeviceConfig objConfig = m_objConfig;
        objConfig.nSupportedSimCount = nSupportedSimCount;
        DeviceConfig::SetConfig(objConfig);
    }

private:
    __DeviceConfig m_objConfig;
};

#endif

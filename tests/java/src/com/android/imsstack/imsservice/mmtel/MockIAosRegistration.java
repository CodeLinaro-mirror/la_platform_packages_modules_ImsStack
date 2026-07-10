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

package com.android.imsstack.imsservice.mmtel;

import static org.junit.Assert.assertEquals;

import androidx.annotation.NonNull;

import com.android.imsstack.core.agents.EmergencyStateInterface;
import com.android.imsstack.enabler.aos.IAosInfo;
import com.android.imsstack.enabler.aos.IAosRegistration;
import com.android.imsstack.enabler.aos.IAosRegistrationListener;
import com.android.imsstack.enabler.aos.IAosRegistrationListener.NetworkType;
import com.android.imsstack.enabler.aos.IAosRegistrationListener.RegistrationState;

import java.util.concurrent.CountDownLatch;

class MockIAosRegistration implements IAosRegistration, IAosInfo {
    private IAosRegistrationListener mAosRegListener;
    private CountDownLatch mLatch;
    private CapabilityPairs mCapabilities;
    private int mJniCapabilityRequestsSent = 0;

    public IAosRegistrationListener getListener() {
        return mAosRegListener;
    }

    @Override
    public void addListener(@NonNull IAosRegistrationListener listener) {
        mAosRegListener = listener;
    }

    @Override
    public void removeListener(@NonNull IAosRegistrationListener listener) {
        mAosRegListener = null;
    }

    @Override
    public void updateSipDelegateRegistration() {
        mLatch.countDown();
    }

    @Override
    public void triggerSipDelegateDeregistration() {
        mLatch.countDown();
    }

    @Override
    public void triggerFullNetworkRegistration(int sipCode, String sipReason) {
        mLatch.countDown();
    }

    @Override
    public NetworkType getRegisteredNetworkType() {
        return IAosRegistrationListener.NetworkType.LTE;
    }

    @Override
    public RegistrationState getRegistrationState() {
        return IAosRegistrationListener.RegistrationState.REGISTERED;
    }

    @Override
    public void controlRegistration(RequestType requestType, Pcscf pcscfOrder, Cause cause) {
        assertEquals(IAosRegistration.RequestType.STOP, requestType);
        assertEquals(IAosRegistration.Pcscf.CURRENT, pcscfOrder);
        assertEquals(IAosRegistration.Cause.RADIO_SIM_REMOVED, cause);
    }

    public CapabilityPairs getCapabilities() {
        return mCapabilities;
    }

    public int getJniCapabilityRequestsSent() {
        return mJniCapabilityRequestsSent;
    }

    @Override
    public void changeCapabilities(@NonNull CapabilityPairs pairs) {
        mCapabilities = pairs;
        mJniCapabilityRequestsSent++;
    }

    public void clearCapabilities() {
        mCapabilities = null;
        mJniCapabilityRequestsSent = 0;
    }

    public void setCountDownLatch(CountDownLatch cl) {
        mLatch = cl;
    }

    @Override
    public void notifyTtySetting(boolean isOn) {
    }

    @Override
    public void addListener(com.android.imsstack.enabler.aos.IAosInfoListener listener) {}

    @Override
    public void removeListener(com.android.imsstack.enabler.aos.IAosInfoListener listener) {}

    @Override
    public void notifyDataRoamingSetting(boolean isAllowed) {}

    @Override
    public void notifyMobileDataSetting(boolean isOn) {}

    @Override
    public void notifyRoamingPreferredVoiceNetwork(RoamingPreferredVoiceNetwork state) {}

    @Override
    public void notifyServiceSetting(ServiceSetting state, int serviceBits) {}

    @Override
    public void notifyVideoSetting(boolean isOn) {}

    @Override
    public void notifyVolteSetting(boolean isOn) {}

    @Override
    public void notifyWfcSetting(boolean isOn) {}

    @Override
    public void notifyWifiSetting(boolean isOn) {}

    @Override
    public void notifyAosStart() {}

    @Override
    public void notifyIsimState(int state) {}

    @Override
    public void notifyMobileDataLimit(boolean isLimited) {}

    @Override
    public void notifyNetworkVideoCapability(boolean isOn) {}

    @Override
    public void notifyPhoneNumberState(boolean isRefresh, PhoneNumberState state) {}

    @Override
    public void notifyPowerOff() {}

    @Override
    public void notifyCarrierSignalPcoValueChanged(android.content.Intent intent) {}

    @Override
    public void notifyEmergencyCallbackModeChanged(EmergencyCallbackModeType type,
            EmergencyStateInterface.EmergencyCallbackModeState state, long duration) {}

    @Override
    public void notifyNasSecurityAlgorithmChanged(boolean isNullAlgo) {}

    @Override
    public void notifyAllowedNetworkTypesChanged(long networkTypesBitMask) {}

    @Override
    public void notifyEmergencyModeChanged(int type, boolean entered) {}
}

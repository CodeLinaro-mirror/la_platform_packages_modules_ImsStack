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
package com.android.imsstack.its.tests.ssc;

import static com.android.imsstack.its.base.TestConstants.SLOT0;

import android.os.PersistableBundle;
import android.telephony.CarrierConfigManager;
import android.telephony.TelephonyManager;

import com.android.imsstack.its.imsservice.mmtel.ut.ImsUtWrapper;
import com.android.imsstack.its.servercontrol.ControlConnection;
import com.android.imsstack.its.servercontrol.ServerFailureHandler;
import com.android.imsstack.its.tests.ImsStackTestBase;
import com.android.imsstack.its.tests.call.CallTestBase;
import com.android.imsstack.its.tests.registration.RegistrationHelper;
import com.android.imsstack.its.tests.registration.RegistrationInfo;
import com.android.imsstack.its.util.SingleLatch;
import com.android.imsstack.util.Log;

import java.net.InetAddress;
import java.util.List;

public class SscTestBase extends ImsStackTestBase {
    protected final SingleLatch mEventLatch = new SingleLatch(CallTestBase.class.getSimpleName());

    protected ControlConnection mServerControlConnection;
    protected RegistrationHelper mRegistrationHelper;
    protected PersistableBundle mConfig;

    protected ImsUtWrapper mUtWrapper = null;

    /**
     * Sets up the test environment before each test.
     *
     * @throws Exception if an error occurs during setup.
     */
    public void setUpSscTest() throws Exception {
        mConfig = new PersistableBundle();
        setSscConfig();
        mRegistrationHelper = new RegistrationHelper();
    }

    /**
     * Tears down the test environment after each test.
     *
     * @throws Exception if an error occurs during teardown.
     */
    public void tearDownSscTest() throws Exception {
        broadcastSimApplicationStateChanged(
                SLOT0, getSubId(SLOT0), TelephonyManager.SIM_STATE_ABSENT);
    }

    protected void createControlConnection(ServerFailureHandler serverFailureHandler) {
        mServerControlConnection =
                new ControlConnection(serverFailureHandler, getPcscfAddresses().get(0));
    }

    protected void performRegistration() {
        mRegistrationHelper.performRegistration(this,
                new RegistrationInfo.Builder().withDefaultConfig().addConfig(mConfig).build());

        // Just sleep to have a delay between registration and supplymentary service.
        mEventLatch.sleep(SingleLatch.SHORT_SLEEP_MS);
    }

    protected void setSscConfig() {
        mConfig.putInt(CarrierConfigManager.Ims.KEY_SIP_PREFERRED_TRANSPORT_INT, 1);
        mConfig.putBoolean(CarrierConfigManager.KEY_CARRIER_SUPPORTS_SS_OVER_UT_BOOL, true);
        mConfig.putBoolean(CarrierConfigManager.ImsSs.KEY_UT_REQUIRES_IMS_REGISTRATION_BOOL, false);

        initConnection();
    }

    protected void initConnection() {
        // Use port 5060 to handle both SIP and XCAP logic on a single TISS server.
        mConfig.putInt(CarrierConfigManager.ImsSs.KEY_UT_AS_SERVER_PORT_INT, 5060);
        List<InetAddress> inetAddresses = getPcscfAddresses();
        if (!inetAddresses.isEmpty()) {
            mConfig.putString(CarrierConfigManager.ImsSs.KEY_UT_AS_SERVER_FQDN_STRING,
                    inetAddresses.get(0).getHostAddress());
            logi("fqdn: " + inetAddresses.get(0).getHostAddress());
        }
    }

    private void logi(String s) {
        Log.i(this, s);
    }
}

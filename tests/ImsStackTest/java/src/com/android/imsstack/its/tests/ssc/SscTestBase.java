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

import static android.telephony.ims.stub.ImsRegistrationImplBase.REGISTRATION_TECH_NR;

import static com.android.imsstack.its.base.TestConstants.SLOT0;

import static org.junit.Assert.fail;

import android.annotation.NonNull;
import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;
import android.content.IntentFilter;
import android.os.PersistableBundle;
import android.telephony.CarrierConfigManager;
import android.telephony.SubscriptionManager;
import android.telephony.TelephonyManager;

import com.android.imsstack.imsservice.mmtel.ut.UtFactory;
import com.android.imsstack.its.imsservice.mmtel.ut.ImsUtWrapper;
import com.android.imsstack.its.servercontrol.BasicScenarioTemplates;
import com.android.imsstack.its.servercontrol.ClientMessage;
import com.android.imsstack.its.servercontrol.ControlConnection;
import com.android.imsstack.its.servercontrol.ControlProtocolConstants;
import com.android.imsstack.its.servercontrol.ScenarioGeneratorUtils;
import com.android.imsstack.its.servercontrol.ServerFailureHandler;
import com.android.imsstack.its.servercontrol.ServerMessage;
import com.android.imsstack.its.tests.ImsStackTestBase;
import com.android.imsstack.its.tests.call.CallTestBase;
import com.android.imsstack.its.tests.registration.RegistrationHelper;
import com.android.imsstack.its.tests.registration.RegistrationInfo;
import com.android.imsstack.its.util.SingleLatch;
import com.android.imsstack.its.util.bodyhelper.SscXmlBuilder;
import com.android.imsstack.util.Log;

import java.net.InetAddress;
import java.util.List;
import java.util.concurrent.CompletableFuture;
import java.util.concurrent.TimeUnit;

public class SscTestBase extends ImsStackTestBase {
    protected final SingleLatch mEventLatch = new SingleLatch(CallTestBase.class.getSimpleName());
    @NonNull protected final ServerFailureHandler mServerFailureHandler =
            new ServerFailureHandler();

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

        // Force stop SscServiceImpl to reset its state before the test starts it again.
        // This ensures SscServiceImpl goes through full start() when ConfigAgent is ready.
        if (UtFactory.getInstance().getUtInterface(SLOT0) != null) {
            UtFactory.getInstance().getUtInterface(SLOT0).close();
        }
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

    @Override
    public void setUpBase(int slotId) {
        logi("setUpBase: skipping ims media for SSC test");
        setUpNetwork(slotId);
        setUpImsService(slotId);
    }

    @Override
    public void tearDownBase(int slotId) {
        CompletableFuture<Void> simAbsent = expectSimApplicationState(
                slotId, TelephonyManager.SIM_STATE_ABSENT);
        super.tearDownBase(slotId);
        try {
            simAbsent.get(5000, TimeUnit.MILLISECONDS);
            logi("tearDownBase: Stack stopped and state cleared");
        } catch (Exception e) {
            simAbsent.cancel(true);
            fail("Timed out waiting for SIM_STATE_ABSENT: " + e.toString());
        }
    }

    protected void createControlConnection() {
        mServerControlConnection =
                new ControlConnection(mServerFailureHandler, getPcscfAddresses().get(0));
    }

    protected void performRegistration() {
        mRegistrationHelper.performRegistration(this,
                new RegistrationInfo.Builder().withDefaultConfig().addConfig(mConfig).build());

        // Just sleep to have a delay between registration and supplymentary service.
        mEventLatch.sleep(SingleLatch.SHORT_SLEEP_MS);
    }

    protected void performNrRegistration() {
        mRegistrationHelper.performRegistration(this,
                new RegistrationInfo.Builder()
                        .withDefaultConfig()
                        .addConfig(mConfig)
                        .setServiceState(buildNrServiceState())
                        .setExpectedRegTech(REGISTRATION_TECH_NR)
                        .build());

        // Just sleep to have a delay between registration and supplymentary service.
        mEventLatch.sleep(SingleLatch.SHORT_SLEEP_MS);
    }

    protected void setSscConfig() {
        mConfig.putInt(CarrierConfigManager.Ims.KEY_SIP_PREFERRED_TRANSPORT_INT, 1);
        mConfig.putBoolean(CarrierConfigManager.KEY_CARRIER_SUPPORTS_SS_OVER_UT_BOOL, true);
        mConfig.putBoolean(CarrierConfigManager.ImsSs.KEY_UT_REQUIRES_IMS_REGISTRATION_BOOL, false);
        mConfig.putIntArray(CarrierConfigManager.ImsSs.KEY_UT_SERVER_BASED_SERVICES_INT_ARRAY,
                new int[] {
                    CarrierConfigManager.ImsSs.SUPPLEMENTARY_SERVICE_CW,
                    CarrierConfigManager.ImsSs.SUPPLEMENTARY_SERVICE_CF_ALL,
                    CarrierConfigManager.ImsSs.SUPPLEMENTARY_SERVICE_CF_CFU,
                    CarrierConfigManager.ImsSs.SUPPLEMENTARY_SERVICE_CF_ALL_CONDITONAL_FORWARDING,
                    CarrierConfigManager.ImsSs.SUPPLEMENTARY_SERVICE_CF_CFB,
                    CarrierConfigManager.ImsSs.SUPPLEMENTARY_SERVICE_CF_CFNRY,
                    CarrierConfigManager.ImsSs.SUPPLEMENTARY_SERVICE_CF_CFNRC,
                    CarrierConfigManager.ImsSs.SUPPLEMENTARY_SERVICE_CF_CFNL,
                    CarrierConfigManager.ImsSs.SUPPLEMENTARY_SERVICE_IDENTIFICATION_OIP,
                    CarrierConfigManager.ImsSs.SUPPLEMENTARY_SERVICE_IDENTIFICATION_TIP,
                    CarrierConfigManager.ImsSs.SUPPLEMENTARY_SERVICE_IDENTIFICATION_OIR,
                    CarrierConfigManager.ImsSs.SUPPLEMENTARY_SERVICE_IDENTIFICATION_TIR,
                    CarrierConfigManager.ImsSs.SUPPLEMENTARY_SERVICE_CB_ALL,
                    CarrierConfigManager.ImsSs.SUPPLEMENTARY_SERVICE_CB_OBS,
                    CarrierConfigManager.ImsSs.SUPPLEMENTARY_SERVICE_CB_BAOC,
                    CarrierConfigManager.ImsSs.SUPPLEMENTARY_SERVICE_CB_BOIC,
                    CarrierConfigManager.ImsSs.SUPPLEMENTARY_SERVICE_CB_BOIC_EXHC,
                    CarrierConfigManager.ImsSs.SUPPLEMENTARY_SERVICE_CB_IBS,
                    CarrierConfigManager.ImsSs.SUPPLEMENTARY_SERVICE_CB_BAIC,
                    CarrierConfigManager.ImsSs.SUPPLEMENTARY_SERVICE_CB_BIC_ROAM,
                    CarrierConfigManager.ImsSs.SUPPLEMENTARY_SERVICE_CB_ACR
                });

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

    /**
     * Registers a receiver for SIM application state changes and returns a future
     * that completes when the expected state for the given slot is broadcast.
     *
     * @param slotId the slot ID
     * @param expectedState the expected SIM application state (e.g. TelephonyManager.SIM_STATE_*)
     * @return a {@link CompletableFuture} that completes when the expected state is broadcast
     */
    public CompletableFuture<Void> expectSimApplicationState(int slotId, int expectedState) {
        CompletableFuture<Void> future = new CompletableFuture<>();
        BroadcastReceiver receiver = new BroadcastReceiver() {
            @Override
            public void onReceive(Context c, Intent intent) {
                int state = intent.getIntExtra(TelephonyManager.EXTRA_SIM_STATE, -1);
                int slot = intent.getIntExtra(SubscriptionManager.EXTRA_SLOT_INDEX, -1);
                if (state == expectedState && slot == slotId) {
                    future.complete(null);
                }
            }
        };
        future.whenComplete((v, ex) -> {
            mBroadcastReceiverProxy.unregisterReceiver(receiver);
        });
        IntentFilter filter = new IntentFilter(
                TelephonyManager.ACTION_SIM_APPLICATION_STATE_CHANGED);
        mBroadcastReceiverProxy.registerReceiver(receiver, filter);
        return future;
    }

    /**
     * Adds the initial GET request and response for the entire simservs document.
     *
     * @param generator the scenario generator to append messages to
     * @param builder the XML builder containing the configured simservs state
     */
    public void addInitialQuery(
            ScenarioGeneratorUtils generator, SscXmlBuilder builder) {
        generator.addMessage(new ClientMessage.Builder()
                .setMethodOrCode("GET")
                .build());
        generator.addMessage(new ServerMessage.Builder()
                .setMethodOrCode("200")
                .addBodyContent(ControlProtocolConstants.BODY_TYPE_HTTP,
                        "entire_doc_for_all",
                        builder.build())
                .setXml("entire_doc_for_all")
                .build());
    }

    /**
     * Adds the next query GET request and fragment response.
     *
     * @param generator the scenario generator to append messages to
     * @param xmlName the name identifier for the XML content
     * @param xmlContent the XML fragment string response
     */
    public void addNextQuery(
            ScenarioGeneratorUtils generator, String xmlName, String xmlContent) {
        generator.addMessage(new ClientMessage.Builder()
                .setMethodOrCode("GET")
                .build());
        generator.addMessage(new ServerMessage.Builder()
                .setMethodOrCode("200")
                .addBodyContent(ControlProtocolConstants.BODY_TYPE_HTTP,
                        xmlName,
                        xmlContent)
                .setXml(xmlName)
                .build());
    }

    /**
     * Sets up a query scenario ensuring the initial GET (entire simservs document)
     * and the next GET (service fragment) states are aligned.
     *
     * @param generator the scenario generator to configure
     * @param builder the XML builder containing the configured simservs state
     * @param xmlName the name identifier for the XML content
     * @param strXml the XML fragment string response for the next query
     */
    protected void setupQueryDocument(
            ScenarioGeneratorUtils generator,
            SscXmlBuilder builder,
            String xmlName,
            String strXml) {
        generator.addMessages(BasicScenarioTemplates.getNormalRegistrationSequence(true));
        addInitialQuery(generator, builder);
        addNextQuery(generator, xmlName, strXml);
    }

    /**
     * Sets up a query scenario with default builder configuration.
     *
     * @param generator the scenario generator to configure
     * @param xmlName the name identifier for the XML content
     * @param strXml the XML fragment string response for the next query
     */
    protected void setupQueryDocument(
            ScenarioGeneratorUtils generator, String xmlName, String strXml) {
        setupQueryDocument(generator, new SscXmlBuilder(), xmlName, strXml);
    }
}

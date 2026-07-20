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
package com.android.imsstack.its.tests.internal.ssc;

import static com.android.imsstack.its.base.TestConstants.SLOT0;

import static org.junit.Assert.assertEquals;
import static org.junit.Assert.assertNotNull;

import android.telephony.CarrierConfigManager;
import android.telephony.ims.ImsSsInfo;
import android.testing.AndroidTestingRunner;
import android.testing.TestableLooper;

import com.android.imsstack.its.servercontrol.BasicScenarioTemplates;
import com.android.imsstack.its.servercontrol.ClientMessage;
import com.android.imsstack.its.servercontrol.ControlProtocolConstants;
import com.android.imsstack.its.servercontrol.ScenarioGeneratorUtils;
import com.android.imsstack.its.servercontrol.ServerMessage;
import com.android.imsstack.its.tests.ssc.SscTestBase;
import com.android.imsstack.its.tests.ssc.TestSsc;
import com.android.imsstack.its.util.SingleLatch;
import com.android.imsstack.its.util.bodyhelper.SscXmlTemplate;

import org.junit.After;
import org.junit.Before;
import org.junit.Test;
import org.junit.runner.RunWith;

@RunWith(AndroidTestingRunner.class)
@TestableLooper.RunWithLooper
public class LineIdentificationTest extends SscTestBase {
    private TestSsc mSsc = null;

    @Before
    public void setUp() throws Exception {
        setEnablerStoppable(true);
        setUpBase(SLOT0);

        mUtWrapper = mImsServiceConnector.getUt();
        mSsc = new TestSsc(mUtWrapper);

        createControlConnection(mSsc);
        setUpSscTest();
    }

    @After
    public void tearDown() throws Exception {
        mServerControlConnection.disconnect();
        tearDownBase(SLOT0);
        tearDownSscTest();
    }

    @Test
    public void oip_onLte_query_enabled_succeeds() throws Exception {
        // 2. Set up a query OIP scenario where OIP is enabled.
        ScenarioGeneratorUtils generator = new ScenarioGeneratorUtils();
        setupQueryDocument(generator, SscXmlTemplate.XML_OIP_ENABLED);
        mServerControlConnection.sendControlCommand(generator.build().toString());

        // 1. Complete the normal registration.
        performRegistration();

        mConnectivityManagerProxy.notifyNetworkAvailable(APN_XCAP);
        mEventLatch.sleep(SingleLatch.SHORT_SLEEP_MS);

        // 3. Query OIP.
        mSsc.queryCLIP();
        mSsc.expectResult(SingleLatch.SHORT_TIMEOUT_MS);

        // 4. Verify that OIP is enabled.
        ImsSsInfo ssInfo = mUtWrapper.queryLineIdResult();
        assertNotNull("Query result is null!", ssInfo);
        assertEquals(ImsSsInfo.ENABLED, ssInfo.getStatus());
    }

    @Test
    public void oip_onLte_query_disabled_succeeds() throws Exception {
        // 2. Set up a query OIP scenario where OIP is disabled.
        ScenarioGeneratorUtils generator = new ScenarioGeneratorUtils();
        setupQueryDocument(generator, SscXmlTemplate.XML_OIP_DISABLED);
        mServerControlConnection.sendControlCommand(generator.build().toString());

        // 1. Complete the normal registration.
        performRegistration();

        mConnectivityManagerProxy.notifyNetworkAvailable(APN_XCAP);
        mEventLatch.sleep(SingleLatch.SHORT_SLEEP_MS);

        // 3. Query OIP.
        mSsc.queryCLIP();
        mSsc.expectResult(SingleLatch.SHORT_TIMEOUT_MS);

        // 4. Verify that OIP is disabled.
        ImsSsInfo ssInfo = mUtWrapper.queryLineIdResult();
        assertNotNull("Query result is null!", ssInfo);
        assertEquals(ImsSsInfo.DISABLED, ssInfo.getStatus());
    }

    @Test
    public void oir_onLte_query_enabled_succeeds() throws Exception {
        // 2. Set up a query OIR scenario where OIR is enabled.
        ScenarioGeneratorUtils generator = new ScenarioGeneratorUtils();
        setupQueryDocument(generator, SscXmlTemplate.XML_OIR_ENABLED);
        mServerControlConnection.sendControlCommand(generator.build().toString());

        // 1. Complete the normal registration.
        performRegistration();

        mConnectivityManagerProxy.notifyNetworkAvailable(APN_XCAP);
        mEventLatch.sleep(SingleLatch.SHORT_SLEEP_MS);

        // 3. Query OIR.
        mSsc.queryCLIR();
        mSsc.expectResult(SingleLatch.SHORT_TIMEOUT_MS);

        // 4. Verify that OIR is enabled.
        ImsSsInfo ssInfo = mUtWrapper.queryLineIdResult();
        assertNotNull("Query result is null!", ssInfo);
        assertEquals(ImsSsInfo.ENABLED, ssInfo.getStatus());
        assertEquals(ImsSsInfo.CLIR_STATUS_TEMPORARILY_RESTRICTED,
                ssInfo.getClirInterrogationStatus());
        assertEquals(ImsSsInfo.CLIR_OUTGOING_INVOCATION, ssInfo.getClirOutgoingState());
    }

    @Test
    public void oir_onLte_query_disabled_succeeds() throws Exception {
        // 2. Set up a query OIR scenario where OIR is disabled.
        ScenarioGeneratorUtils generator = new ScenarioGeneratorUtils();
        setupQueryDocument(generator, SscXmlTemplate.XML_OIR_DISABLED);
        mServerControlConnection.sendControlCommand(generator.build().toString());

        // 1. Complete the normal registration.
        performRegistration();

        mConnectivityManagerProxy.notifyNetworkAvailable(APN_XCAP);
        mEventLatch.sleep(SingleLatch.SHORT_SLEEP_MS);

        // 3. Query OIR.
        mSsc.queryCLIR();
        mSsc.expectResult(SingleLatch.SHORT_TIMEOUT_MS);

        // 4. Verify that OIR is disabled.
        ImsSsInfo ssInfo = mUtWrapper.queryLineIdResult();
        assertNotNull("Query result is null!", ssInfo);
        assertEquals(ImsSsInfo.DISABLED, ssInfo.getStatus());
        assertEquals(ImsSsInfo.CLIR_STATUS_NOT_PROVISIONED,
                ssInfo.getClirInterrogationStatus());
        assertEquals(ImsSsInfo.CLIR_OUTGOING_SUPPRESSION, ssInfo.getClirOutgoingState());
    }

    @Test
    public void tip_onLte_query_enabled_succeeds() throws Exception {
        // 2. Set up a query TIP scenario where TIP is enabled.
        ScenarioGeneratorUtils generator = new ScenarioGeneratorUtils();
        setupQueryDocument(generator, SscXmlTemplate.XML_TIP_ENABLED);
        mServerControlConnection.sendControlCommand(generator.build().toString());

        // 1. Complete the normal registration.
        performRegistration();

        mConnectivityManagerProxy.notifyNetworkAvailable(APN_XCAP);
        mEventLatch.sleep(SingleLatch.SHORT_SLEEP_MS);

        // 3. Query TIP.
        mSsc.queryCOLP();
        mSsc.expectResult(SingleLatch.SHORT_TIMEOUT_MS);

        // 4. Verify that TIP is enabled.
        ImsSsInfo ssInfo = mUtWrapper.queryLineIdResult();
        assertNotNull("Query result is null!", ssInfo);
        assertEquals(ImsSsInfo.ENABLED, ssInfo.getStatus());
    }

    @Test
    public void tip_onLte_query_disabled_succeeds() throws Exception {
        // 2. Set up a query TIP scenario where TIP is disabled.
        ScenarioGeneratorUtils generator = new ScenarioGeneratorUtils();
        setupQueryDocument(generator, SscXmlTemplate.XML_TIP_DISABLED);
        mServerControlConnection.sendControlCommand(generator.build().toString());

        // 1. Complete the normal registration.
        performRegistration();

        mConnectivityManagerProxy.notifyNetworkAvailable(APN_XCAP);
        mEventLatch.sleep(SingleLatch.SHORT_SLEEP_MS);

        // 3. Query TIP.
        mSsc.queryCOLP();
        mSsc.expectResult(SingleLatch.SHORT_TIMEOUT_MS);

        // 4. Verify that TIP is disabled.
        ImsSsInfo ssInfo = mUtWrapper.queryLineIdResult();
        assertNotNull("Query result is null!", ssInfo);
        assertEquals(ImsSsInfo.DISABLED, ssInfo.getStatus());
    }

    @Test
    public void tir_onLte_query_enabled_succeeds() throws Exception {
        // 2. Set up a query TIR scenario where TIR is enabled.
        ScenarioGeneratorUtils generator = new ScenarioGeneratorUtils();
        setupQueryDocument(generator, SscXmlTemplate.XML_TIR_ENABLED);
        mServerControlConnection.sendControlCommand(generator.build().toString());

        // 1. Complete the normal registration.
        performRegistration();

        mConnectivityManagerProxy.notifyNetworkAvailable(APN_XCAP);
        mEventLatch.sleep(SingleLatch.SHORT_SLEEP_MS);

        // 3. Query TIR.
        mSsc.queryCOLR();
        mSsc.expectResult(SingleLatch.SHORT_TIMEOUT_MS);

        // 4. Verify that TIR is enabled.
        ImsSsInfo ssInfo = mUtWrapper.queryLineIdResult();
        assertNotNull("Query result is null!", ssInfo);
        assertEquals(ImsSsInfo.ENABLED, ssInfo.getStatus());
        assertEquals(ImsSsInfo.SERVICE_PROVISIONED, ssInfo.getProvisionStatus());
    }

    @Test
    public void tir_onLte_query_disabled_succeeds() throws Exception {
        // 2. Set up a query TIR scenario where TIR is disabled.
        ScenarioGeneratorUtils generator = new ScenarioGeneratorUtils();
        setupQueryDocument(generator, SscXmlTemplate.XML_TIR_DISABLED);
        mServerControlConnection.sendControlCommand(generator.build().toString());

        // 1. Complete the normal registration.
        performRegistration();

        mConnectivityManagerProxy.notifyNetworkAvailable(APN_XCAP);
        mEventLatch.sleep(SingleLatch.SHORT_SLEEP_MS);

        // 3. Query TIR.
        mSsc.queryCOLR();
        mSsc.expectResult(SingleLatch.SHORT_TIMEOUT_MS);

        // 4. Verify that TIR is disabled.
        ImsSsInfo ssInfo = mUtWrapper.queryLineIdResult();
        assertNotNull("Query result is null!", ssInfo);
        assertEquals(ImsSsInfo.DISABLED, ssInfo.getStatus());
        assertEquals(ImsSsInfo.SERVICE_NOT_PROVISIONED, ssInfo.getProvisionStatus());
    }

    private void setupQueryDocument(ScenarioGeneratorUtils generator, String strXml) {
        generator.addMessages(BasicScenarioTemplates.getNormalRegistrationSequence(true));

        generator.addMessage(new ClientMessage.Builder()
                .setMethodOrCode("GET")
                .build());
        generator.addMessage(new ServerMessage.Builder()
                .setMethodOrCode("200")
                .addBodyContent(ControlProtocolConstants.BODY_TYPE_HTTP,
                        "entire_doc_for_all",
                        SscXmlTemplate.XML_ENTIRE_DOC_FOR_ALL)
                .setXml("entire_doc_for_all")
                .build());
        generator.addMessage(new ClientMessage.Builder()
                .setMethodOrCode("GET")
                .build());
        generator.addMessage(new ServerMessage.Builder()
                .setMethodOrCode("200")
                .addBodyContent(ControlProtocolConstants.BODY_TYPE_HTTP,
                        "query_id",
                        strXml)
                .setXml("query_id")
                .build());
    }
}
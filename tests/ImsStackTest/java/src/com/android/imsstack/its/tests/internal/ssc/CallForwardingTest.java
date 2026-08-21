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

import static android.telephony.ims.ImsCallForwardInfo.CDIV_CF_REASON_BUSY;
import static android.telephony.ims.ImsCallForwardInfo.CDIV_CF_REASON_NO_REPLY;
import static android.telephony.ims.ImsCallForwardInfo.CDIV_CF_REASON_NOT_REACHABLE;
import static android.telephony.ims.ImsCallForwardInfo.CDIV_CF_REASON_UNCONDITIONAL;

import static com.android.imsstack.its.base.TestConstants.SLOT0;
import static com.android.imsstack.its.util.bodyhelper.SscXmlTemplate.DISABLED;
import static com.android.imsstack.its.util.bodyhelper.SscXmlTemplate.ENABLED;

import static org.junit.Assert.assertEquals;
import static org.junit.Assert.assertNotNull;
import static org.junit.Assert.assertTrue;

import android.telephony.ims.ImsCallForwardInfo;
import android.testing.AndroidTestingRunner;
import android.testing.TestableLooper;

import com.android.imsstack.its.servercontrol.ScenarioGeneratorUtils;
import com.android.imsstack.its.tests.ssc.SscTestBase;
import com.android.imsstack.its.tests.ssc.TestSsc;
import com.android.imsstack.its.util.SingleLatch;
import com.android.imsstack.its.util.bodyhelper.SscXmlBuilder;

import org.junit.After;
import org.junit.Before;
import org.junit.Test;
import org.junit.runner.RunWith;

@RunWith(AndroidTestingRunner.class)
@TestableLooper.RunWithLooper
public class CallForwardingTest extends SscTestBase {
    private TestSsc mSsc = null;

    @Before
    public void setUp() throws Exception {
        setEnablerStoppable(true);
        setUpBase(SLOT0);

        mUtWrapper = mImsServiceConnector.getUt();
        mSsc = new TestSsc(mUtWrapper, mServerFailureHandler);
        createControlConnection();
        setUpSscTest();
    }

    @After
    public void tearDown() throws Exception {
        mServerControlConnection.disconnect();
        tearDownBase(SLOT0);
        tearDownSscTest();
    }

    @Test
    public void cfu_onLte_query_networkEnabled_succeeds() throws Exception {
        // 2. Set up a query call forwarding scenario where call forwarding is enabled for CFU
        ScenarioGeneratorUtils generator = new ScenarioGeneratorUtils();
        SscXmlBuilder builder = new SscXmlBuilder().setCallForwarding(
                CDIV_CF_REASON_UNCONDITIONAL, ENABLED, "tel:+1234567890");
        setupQueryDocument(generator, builder, "query_cf",
                builder.buildCfXml(CDIV_CF_REASON_UNCONDITIONAL));
        mServerControlConnection.sendControlCommand(generator.build().toString());

        // 1. Complete the normal registration over LTE.
        performRegistration();

        mConnectivityManagerProxy.notifyNetworkAvailable(APN_XCAP);
        mEventLatch.sleep(SingleLatch.SHORT_SLEEP_MS);

        // 3. Query call forwarding
        mSsc.queryCallForward(CDIV_CF_REASON_UNCONDITIONAL, null);
        mSsc.expectResult(SingleLatch.SHORT_TIMEOUT_MS);

        ImsCallForwardInfo[] cfInfos = mUtWrapper.queryCfResult();
        assertNotNull("Query result is null!", cfInfos);
        assertTrue("Query result is empty!", cfInfos.length > 0);

        // 4. Verify that call forwarding is enabled for CFU.
        assertEquals(ImsCallForwardInfo.STATUS_ACTIVE, cfInfos[0].getStatus());
        assertEquals(CDIV_CF_REASON_UNCONDITIONAL, cfInfos[0].getCondition());
        assertEquals("+1234567890", cfInfos[0].getNumber());
    }

    @Test
    public void cfu_onLte_query_networkDisabled_succeeds() throws Exception {
        // 2. Set up a query call forwarding scenario where call forwarding is disabled for CFU
        ScenarioGeneratorUtils generator = new ScenarioGeneratorUtils();
        SscXmlBuilder builder = new SscXmlBuilder().setCallForwarding(
                CDIV_CF_REASON_UNCONDITIONAL, DISABLED, "tel:+1234567890");
        setupQueryDocument(generator, builder, "query_cf",
                builder.buildCfXml(CDIV_CF_REASON_UNCONDITIONAL));
        mServerControlConnection.sendControlCommand(generator.build().toString());

        // 1. Complete the normal registration over LTE.
        performRegistration();

        mConnectivityManagerProxy.notifyNetworkAvailable(APN_XCAP);
        mEventLatch.sleep(SingleLatch.SHORT_SLEEP_MS);

        // 3. Query call forwarding
        mSsc.queryCallForward(CDIV_CF_REASON_UNCONDITIONAL, null);
        mSsc.expectResult(SingleLatch.SHORT_TIMEOUT_MS);

        ImsCallForwardInfo[] cfInfos = mUtWrapper.queryCfResult();
        assertNotNull("Query result is null!", cfInfos);
        assertTrue("Query result is empty!", cfInfos.length > 0);

        // 4. Verify that call forwarding is disabled for CFU.
        assertEquals(ImsCallForwardInfo.STATUS_NOT_ACTIVE, cfInfos[0].getStatus());
        assertEquals(CDIV_CF_REASON_UNCONDITIONAL, cfInfos[0].getCondition());
    }

    @Test
    public void cfb_onNr_query_networkEnabled_succeeds() throws Exception {
        // 2. Set up a query call forwarding scenario where call forwarding is enabled for CFB
        ScenarioGeneratorUtils generator = new ScenarioGeneratorUtils();
        SscXmlBuilder builder = new SscXmlBuilder().setCallForwarding(
                CDIV_CF_REASON_BUSY, ENABLED, "tel:+1234567890");
        setupQueryDocument(generator, builder, "query_cf",
                builder.buildCfXml(CDIV_CF_REASON_BUSY));
        mServerControlConnection.sendControlCommand(generator.build().toString());

        // 1. Complete the normal registration over NR.
        performNrRegistration();

        mConnectivityManagerProxy.notifyNetworkAvailable(APN_XCAP);
        mEventLatch.sleep(SingleLatch.SHORT_SLEEP_MS);

        // 3. Query call forwarding
        mSsc.queryCallForward(CDIV_CF_REASON_BUSY, null);
        mSsc.expectResult(SingleLatch.SHORT_TIMEOUT_MS);

        ImsCallForwardInfo[] cfInfos = mUtWrapper.queryCfResult();
        assertNotNull("Query result is null!", cfInfos);
        assertTrue("Query result is empty!", cfInfos.length > 0);

        // 4. Verify that call forwarding is enabled for CFB.
        assertEquals(ImsCallForwardInfo.STATUS_ACTIVE, cfInfos[0].getStatus());
        assertEquals(CDIV_CF_REASON_BUSY, cfInfos[0].getCondition());
        assertEquals("+1234567890", cfInfos[0].getNumber());
    }

    @Test
    public void cfb_onNr_query_networkDisabled_succeeds() throws Exception {
        // 2. Set up a query call forwarding scenario where call forwarding is disabled for CFB
        ScenarioGeneratorUtils generator = new ScenarioGeneratorUtils();
        SscXmlBuilder builder = new SscXmlBuilder().setCallForwarding(
                CDIV_CF_REASON_BUSY, DISABLED, "tel:+1234567890");
        setupQueryDocument(generator, builder, "query_cf",
                builder.buildCfXml(CDIV_CF_REASON_BUSY));
        mServerControlConnection.sendControlCommand(generator.build().toString());

        // 1. Complete the normal registration over NR.
        performNrRegistration();

        mConnectivityManagerProxy.notifyNetworkAvailable(APN_XCAP);
        mEventLatch.sleep(SingleLatch.SHORT_SLEEP_MS);

        // 3. Query call forwarding
        mSsc.queryCallForward(CDIV_CF_REASON_BUSY, null);
        mSsc.expectResult(SingleLatch.SHORT_TIMEOUT_MS);

        ImsCallForwardInfo[] cfInfos = mUtWrapper.queryCfResult();
        assertNotNull("Query result is null!", cfInfos);
        assertTrue("Query result is empty!", cfInfos.length > 0);

        // 4. Verify that call forwarding is disabled for CFB.
        assertEquals(ImsCallForwardInfo.STATUS_NOT_ACTIVE, cfInfos[0].getStatus());
        assertEquals(CDIV_CF_REASON_BUSY, cfInfos[0].getCondition());
    }

    @Test
    public void cfnr_onLte_query_networkEnabled_succeeds() throws Exception {
        // 2. Set up a query call forwarding scenario where call forwarding is enabled for CFNR
        ScenarioGeneratorUtils generator = new ScenarioGeneratorUtils();
        SscXmlBuilder builder = new SscXmlBuilder().setCallForwarding(
                CDIV_CF_REASON_NO_REPLY, ENABLED, "tel:+1234567890");
        setupQueryDocument(generator, builder, "query_cf",
                builder.buildCfXml(CDIV_CF_REASON_NO_REPLY));
        mServerControlConnection.sendControlCommand(generator.build().toString());

        // 1. Complete the normal registration over LTE.
        performRegistration();

        mConnectivityManagerProxy.notifyNetworkAvailable(APN_XCAP);
        mEventLatch.sleep(SingleLatch.SHORT_SLEEP_MS);

        // 3. Query call forwarding
        mSsc.queryCallForward(CDIV_CF_REASON_NO_REPLY, null);
        mSsc.expectResult(SingleLatch.SHORT_TIMEOUT_MS);

        ImsCallForwardInfo[] cfInfos = mUtWrapper.queryCfResult();
        assertNotNull("Query result is null!", cfInfos);
        assertTrue("Query result is empty!", cfInfos.length > 0);

        // 4. Verify that call forwarding is enabled for CFNR.
        assertEquals(ImsCallForwardInfo.STATUS_ACTIVE, cfInfos[0].getStatus());
        assertEquals(CDIV_CF_REASON_NO_REPLY, cfInfos[0].getCondition());
        assertEquals("+1234567890", cfInfos[0].getNumber());
        assertEquals(25, cfInfos[0].getTimeSeconds());
    }

    @Test
    public void cfnr_onLte_query_networkDisabled_succeeds() throws Exception {
        // 2. Set up a query call forwarding scenario where call forwarding is disabled for CFNR
        ScenarioGeneratorUtils generator = new ScenarioGeneratorUtils();
        SscXmlBuilder builder = new SscXmlBuilder().setCallForwarding(
                CDIV_CF_REASON_NO_REPLY, DISABLED, "tel:+1234567890");
        setupQueryDocument(generator, builder, "query_cf",
                builder.buildCfXml(CDIV_CF_REASON_NO_REPLY));
        mServerControlConnection.sendControlCommand(generator.build().toString());

        // 1. Complete the normal registration over LTE.
        performRegistration();

        mConnectivityManagerProxy.notifyNetworkAvailable(APN_XCAP);
        mEventLatch.sleep(SingleLatch.SHORT_SLEEP_MS);

        // 3. Query call forwarding
        mSsc.queryCallForward(CDIV_CF_REASON_NO_REPLY, null);
        mSsc.expectResult(SingleLatch.SHORT_TIMEOUT_MS);

        ImsCallForwardInfo[] cfInfos = mUtWrapper.queryCfResult();
        assertNotNull("Query result is null!", cfInfos);
        assertTrue("Query result is empty!", cfInfos.length > 0);

        // 4. Verify that call forwarding is disabled for CFNR.
        assertEquals(ImsCallForwardInfo.STATUS_NOT_ACTIVE, cfInfos[0].getStatus());
        assertEquals(CDIV_CF_REASON_NO_REPLY, cfInfos[0].getCondition());
    }

    @Test
    public void cfnrc_onNr_query_networkEnabled_succeeds() throws Exception {
        // 2. Set up a query call forwarding scenario where call forwarding is enabled for CFNRC
        ScenarioGeneratorUtils generator = new ScenarioGeneratorUtils();
        SscXmlBuilder builder = new SscXmlBuilder().setCallForwarding(
                CDIV_CF_REASON_NOT_REACHABLE, ENABLED, "tel:+1234567890");
        setupQueryDocument(generator, builder, "query_cf",
                builder.buildCfXml(CDIV_CF_REASON_NOT_REACHABLE));
        mServerControlConnection.sendControlCommand(generator.build().toString());

        // 1. Complete the normal registration over NR.
        performNrRegistration();

        mConnectivityManagerProxy.notifyNetworkAvailable(APN_XCAP);
        mEventLatch.sleep(SingleLatch.SHORT_SLEEP_MS);

        // 3. Query call forwarding
        mSsc.queryCallForward(CDIV_CF_REASON_NOT_REACHABLE, null);
        mSsc.expectResult(SingleLatch.SHORT_TIMEOUT_MS);

        ImsCallForwardInfo[] cfInfos = mUtWrapper.queryCfResult();
        assertNotNull("Query result is null!", cfInfos);
        assertTrue("Query result is empty!", cfInfos.length > 0);

        // 4. Verify that call forwarding is enabled for CFNRC.
        assertEquals(ImsCallForwardInfo.STATUS_ACTIVE, cfInfos[0].getStatus());
        assertEquals(CDIV_CF_REASON_NOT_REACHABLE, cfInfos[0].getCondition());
        assertEquals("+1234567890", cfInfos[0].getNumber());
    }

    @Test
    public void cfnrc_onNr_query_networkDisabled_succeeds() throws Exception {
        // 2. Set up a query call forwarding scenario where call forwarding is disabled for CFNRC
        ScenarioGeneratorUtils generator = new ScenarioGeneratorUtils();
        SscXmlBuilder builder = new SscXmlBuilder().setCallForwarding(
                CDIV_CF_REASON_NOT_REACHABLE, DISABLED, "tel:+1234567890");
        setupQueryDocument(generator, builder, "query_cf",
                builder.buildCfXml(CDIV_CF_REASON_NOT_REACHABLE));
        mServerControlConnection.sendControlCommand(generator.build().toString());

        // 1. Complete the normal registration over NR.
        performNrRegistration();

        mConnectivityManagerProxy.notifyNetworkAvailable(APN_XCAP);
        mEventLatch.sleep(SingleLatch.SHORT_SLEEP_MS);

        // 3. Query call forwarding
        mSsc.queryCallForward(CDIV_CF_REASON_NOT_REACHABLE, null);
        mSsc.expectResult(SingleLatch.SHORT_TIMEOUT_MS);

        ImsCallForwardInfo[] cfInfos = mUtWrapper.queryCfResult();
        assertNotNull("Query result is null!", cfInfos);
        assertTrue("Query result is empty!", cfInfos.length > 0);

        // 4. Verify that call forwarding is disabled for CFNRC.
        assertEquals(ImsCallForwardInfo.STATUS_NOT_ACTIVE, cfInfos[0].getStatus());
        assertEquals(CDIV_CF_REASON_NOT_REACHABLE, cfInfos[0].getCondition());
    }
}

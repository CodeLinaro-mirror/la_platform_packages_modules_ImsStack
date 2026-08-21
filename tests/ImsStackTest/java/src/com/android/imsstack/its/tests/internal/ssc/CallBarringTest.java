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
import static com.android.imsstack.its.util.bodyhelper.SscXmlTemplate.DISABLED;
import static com.android.imsstack.its.util.bodyhelper.SscXmlTemplate.ENABLED;

import static org.junit.Assert.assertEquals;
import static org.junit.Assert.assertNotNull;
import static org.junit.Assert.assertTrue;

import android.telephony.ims.ImsSsInfo;
import android.telephony.ims.stub.ImsUtImplBase;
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
public class CallBarringTest extends SscTestBase {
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

    // --- ICB (Incoming Call Barring) Tests ---

    @Test
    public void cb_baic_query_enabled_succeeds() throws Exception {
        // 2. Set up a query call barring scenario where BAIC is enabled
        int cbType = ImsUtImplBase.CALL_BARRING_ALL_INCOMING;
        ScenarioGeneratorUtils generator = new ScenarioGeneratorUtils();
        SscXmlBuilder builder = new SscXmlBuilder().setCallBarring(cbType, ENABLED);
        setupQueryDocument(generator, builder, "query_cb", builder.buildCbXml(cbType));
        mServerControlConnection.sendControlCommand(generator.build().toString());

        // 1. Complete the normal registration.
        performRegistration();

        // 3. Query call barring
        mSsc.queryCallBarring(cbType);
        mSsc.expectResult(SingleLatch.SHORT_TIMEOUT_MS);

        ImsSsInfo[] ssInfos = mUtWrapper.queryCbResult();
        assertNotNull("Query result is null!", ssInfos);
        assertTrue("Query result is empty!", ssInfos.length > 0);
        // 4. Verify that BAIC is enabled.
        assertEquals(ImsSsInfo.ENABLED, ssInfos[0].getStatus());
    }

    @Test
    public void cb_baic_query_disabled_succeeds() throws Exception {
        // 2. Set up a query call barring scenario where BAIC is disabled
        int cbType = ImsUtImplBase.CALL_BARRING_ALL_INCOMING;
        ScenarioGeneratorUtils generator = new ScenarioGeneratorUtils();
        SscXmlBuilder builder = new SscXmlBuilder().setCallBarring(cbType, DISABLED);
        setupQueryDocument(generator, builder, "query_cb", builder.buildCbXml(cbType));
        mServerControlConnection.sendControlCommand(generator.build().toString());

        // 1. Complete the normal registration.
        performRegistration();

        // 3. Query call barring
        mSsc.queryCallBarring(cbType);
        mSsc.expectResult(SingleLatch.SHORT_TIMEOUT_MS);

        ImsSsInfo[] ssInfos = mUtWrapper.queryCbResult();
        assertNotNull("Query result is null!", ssInfos);
        assertTrue("Query result is empty!", ssInfos.length > 0);
        // 4. Verify that BAIC is disabled.
        assertEquals(ImsSsInfo.DISABLED, ssInfos[0].getStatus());
    }

    @Test
    public void cb_bic_wr_query_enabled_succeeds() throws Exception {
        // 2. Set up a query call barring scenario where BIC-WR is enabled
        int cbType = ImsUtImplBase.CALL_BLOCKING_INCOMING_WHEN_ROAMING;
        ScenarioGeneratorUtils generator = new ScenarioGeneratorUtils();
        SscXmlBuilder builder = new SscXmlBuilder().setCallBarring(cbType, ENABLED);
        setupQueryDocument(generator, builder, "query_cb", builder.buildCbXml(cbType));
        mServerControlConnection.sendControlCommand(generator.build().toString());

        // 1. Complete the normal registration.
        performRegistration();

        // 3. Query call barring
        mSsc.queryCallBarring(cbType);
        mSsc.expectResult(SingleLatch.SHORT_TIMEOUT_MS);

        ImsSsInfo[] ssInfos = mUtWrapper.queryCbResult();
        assertNotNull("Query result is null!", ssInfos);
        assertTrue("Query result is empty!", ssInfos.length > 0);
        // 4. Verify that BIC-WR is enabled.
        assertEquals(ImsSsInfo.ENABLED, ssInfos[0].getStatus());
    }

    @Test
    public void cb_bic_wr_query_disabled_succeeds() throws Exception {
        // 2. Set up a query call barring scenario where BIC-WR is disabled
        int cbType = ImsUtImplBase.CALL_BLOCKING_INCOMING_WHEN_ROAMING;
        ScenarioGeneratorUtils generator = new ScenarioGeneratorUtils();
        SscXmlBuilder builder = new SscXmlBuilder().setCallBarring(cbType, DISABLED);
        setupQueryDocument(generator, builder, "query_cb", builder.buildCbXml(cbType));
        mServerControlConnection.sendControlCommand(generator.build().toString());

        // 1. Complete the normal registration.
        performRegistration();

        // 3. Query call barring
        mSsc.queryCallBarring(cbType);
        mSsc.expectResult(SingleLatch.SHORT_TIMEOUT_MS);

        ImsSsInfo[] ssInfos = mUtWrapper.queryCbResult();
        assertNotNull("Query result is null!", ssInfos);
        assertTrue("Query result is empty!", ssInfos.length > 0);
        // 4. Verify that BIC-WR is disabled.
        assertEquals(ImsSsInfo.DISABLED, ssInfos[0].getStatus());
    }

    @Test
    public void cb_acr_query_enabled_succeeds() throws Exception {
        // 2. Set up a query call barring scenario where ACR is enabled
        int cbType = ImsUtImplBase.CALL_BARRING_ANONYMOUS_INCOMING;
        ScenarioGeneratorUtils generator = new ScenarioGeneratorUtils();
        SscXmlBuilder builder = new SscXmlBuilder().setCallBarring(cbType, ENABLED);
        setupQueryDocument(generator, builder, "query_cb", builder.buildCbXml(cbType));
        mServerControlConnection.sendControlCommand(generator.build().toString());

        // 1. Complete the normal registration.
        performRegistration();

        // 3. Query call barring
        mSsc.queryCallBarring(cbType);
        mSsc.expectResult(SingleLatch.SHORT_TIMEOUT_MS);

        ImsSsInfo[] ssInfos = mUtWrapper.queryCbResult();
        assertNotNull("Query result is null!", ssInfos);
        assertTrue("Query result is empty!", ssInfos.length > 0);
        // 4. Verify that ACR is enabled.
        assertEquals(ImsSsInfo.ENABLED, ssInfos[0].getStatus());
    }

    @Test
    public void cb_acr_query_disabled_succeeds() throws Exception {
        // 2. Set up a query call barring scenario where ACR is disabled
        int cbType = ImsUtImplBase.CALL_BARRING_ANONYMOUS_INCOMING;
        ScenarioGeneratorUtils generator = new ScenarioGeneratorUtils();
        SscXmlBuilder builder = new SscXmlBuilder().setCallBarring(cbType, DISABLED);
        setupQueryDocument(generator, builder, "query_cb", builder.buildCbXml(cbType));
        mServerControlConnection.sendControlCommand(generator.build().toString());

        // 1. Complete the normal registration.
        performRegistration();

        // 3. Query call barring
        mSsc.queryCallBarring(cbType);
        mSsc.expectResult(SingleLatch.SHORT_TIMEOUT_MS);

        ImsSsInfo[] ssInfos = mUtWrapper.queryCbResult();
        assertNotNull("Query result is null!", ssInfos);
        assertTrue("Query result is empty!", ssInfos.length > 0);
        // 4. Verify that ACR is disabled.
        assertEquals(ImsSsInfo.DISABLED, ssInfos[0].getStatus());
    }

    // --- OCB (Outgoing Call Barring) Tests ---

    @Test
    public void cb_baoc_query_enabled_succeeds() throws Exception {
        // 2. Set up a query call barring scenario where BAOC is enabled
        int cbType = ImsUtImplBase.CALL_BARRING_ALL_OUTGOING;
        ScenarioGeneratorUtils generator = new ScenarioGeneratorUtils();
        SscXmlBuilder builder = new SscXmlBuilder().setCallBarring(cbType, ENABLED);
        setupQueryDocument(generator, builder, "query_cb", builder.buildCbXml(cbType));
        mServerControlConnection.sendControlCommand(generator.build().toString());

        // 1. Complete the normal registration.
        performRegistration();

        // 3. Query call barring
        mSsc.queryCallBarring(cbType);
        mSsc.expectResult(SingleLatch.SHORT_TIMEOUT_MS);

        ImsSsInfo[] ssInfos = mUtWrapper.queryCbResult();
        assertNotNull("Query result is null!", ssInfos);
        assertTrue("Query result is empty!", ssInfos.length > 0);
        // 4. Verify that BAOC is enabled.
        assertEquals(ImsSsInfo.ENABLED, ssInfos[0].getStatus());
    }

    @Test
    public void cb_baoc_query_disabled_succeeds() throws Exception {
        // 2. Set up a query call barring scenario where BAOC is disabled
        int cbType = ImsUtImplBase.CALL_BARRING_ALL_OUTGOING;
        ScenarioGeneratorUtils generator = new ScenarioGeneratorUtils();
        SscXmlBuilder builder = new SscXmlBuilder().setCallBarring(cbType, DISABLED);
        setupQueryDocument(generator, builder, "query_cb", builder.buildCbXml(cbType));
        mServerControlConnection.sendControlCommand(generator.build().toString());

        // 1. Complete the normal registration.
        performRegistration();

        // 3. Query call barring
        mSsc.queryCallBarring(cbType);
        mSsc.expectResult(SingleLatch.SHORT_TIMEOUT_MS);

        ImsSsInfo[] ssInfos = mUtWrapper.queryCbResult();
        assertNotNull("Query result is null!", ssInfos);
        assertTrue("Query result is empty!", ssInfos.length > 0);
        // 4. Verify that BAOC is disabled.
        assertEquals(ImsSsInfo.DISABLED, ssInfos[0].getStatus());
    }

    @Test
    public void cb_boic_query_enabled_succeeds() throws Exception {
        // 2. Set up a query call barring scenario where BOIC is enabled
        int cbType = ImsUtImplBase.CALL_BARRING_OUTGOING_INTL;
        ScenarioGeneratorUtils generator = new ScenarioGeneratorUtils();
        SscXmlBuilder builder = new SscXmlBuilder().setCallBarring(cbType, ENABLED);
        setupQueryDocument(generator, builder, "query_cb", builder.buildCbXml(cbType));
        mServerControlConnection.sendControlCommand(generator.build().toString());

        // 1. Complete the normal registration.
        performRegistration();

        // 3. Query call barring
        mSsc.queryCallBarring(cbType);
        mSsc.expectResult(SingleLatch.SHORT_TIMEOUT_MS);

        ImsSsInfo[] ssInfos = mUtWrapper.queryCbResult();
        assertNotNull("Query result is null!", ssInfos);
        assertTrue("Query result is empty!", ssInfos.length > 0);
        // 4. Verify that BOIC is enabled.
        assertEquals(ImsSsInfo.ENABLED, ssInfos[0].getStatus());
    }

    @Test
    public void cb_boic_query_disabled_succeeds() throws Exception {
        // 2. Set up a query call barring scenario where BOIC is disabled
        int cbType = ImsUtImplBase.CALL_BARRING_OUTGOING_INTL;
        ScenarioGeneratorUtils generator = new ScenarioGeneratorUtils();
        SscXmlBuilder builder = new SscXmlBuilder().setCallBarring(cbType, DISABLED);
        setupQueryDocument(generator, builder, "query_cb", builder.buildCbXml(cbType));
        mServerControlConnection.sendControlCommand(generator.build().toString());

        // 1. Complete the normal registration.
        performRegistration();

        // 3. Query call barring
        mSsc.queryCallBarring(cbType);
        mSsc.expectResult(SingleLatch.SHORT_TIMEOUT_MS);

        ImsSsInfo[] ssInfos = mUtWrapper.queryCbResult();
        assertNotNull("Query result is null!", ssInfos);
        assertTrue("Query result is empty!", ssInfos.length > 0);
        // 4. Verify that BOIC is disabled.
        assertEquals(ImsSsInfo.DISABLED, ssInfos[0].getStatus());
    }

    @Test
    public void cb_boic_exhc_query_enabled_succeeds() throws Exception {
        // 2. Set up a query call barring scenario where BOIC-exHC is enabled
        int cbType = ImsUtImplBase.CALL_BARRING_OUTGOING_INTL_EXCL_HOME;
        ScenarioGeneratorUtils generator = new ScenarioGeneratorUtils();
        SscXmlBuilder builder = new SscXmlBuilder().setCallBarring(cbType, ENABLED);
        setupQueryDocument(generator, builder, "query_cb", builder.buildCbXml(cbType));
        mServerControlConnection.sendControlCommand(generator.build().toString());

        // 1. Complete the normal registration.
        performRegistration();

        // 3. Query call barring
        mSsc.queryCallBarring(cbType);
        mSsc.expectResult(SingleLatch.SHORT_TIMEOUT_MS);

        ImsSsInfo[] ssInfos = mUtWrapper.queryCbResult();
        assertNotNull("Query result is null!", ssInfos);
        assertTrue("Query result is empty!", ssInfos.length > 0);
        // 4. Verify that BOIC-exHC is enabled.
        assertEquals(ImsSsInfo.ENABLED, ssInfos[0].getStatus());
    }

    @Test
    public void cb_boic_exhc_query_disabled_succeeds() throws Exception {
        // 2. Set up a query call barring scenario where BOIC-exHC is disabled
        int cbType = ImsUtImplBase.CALL_BARRING_OUTGOING_INTL_EXCL_HOME;
        ScenarioGeneratorUtils generator = new ScenarioGeneratorUtils();
        SscXmlBuilder builder = new SscXmlBuilder().setCallBarring(cbType, DISABLED);
        setupQueryDocument(generator, builder, "query_cb", builder.buildCbXml(cbType));
        mServerControlConnection.sendControlCommand(generator.build().toString());

        // 1. Complete the normal registration.
        performRegistration();

        // 3. Query call barring
        mSsc.queryCallBarring(cbType);
        mSsc.expectResult(SingleLatch.SHORT_TIMEOUT_MS);

        ImsSsInfo[] ssInfos = mUtWrapper.queryCbResult();
        assertNotNull("Query result is null!", ssInfos);
        assertTrue("Query result is empty!", ssInfos.length > 0);
        // 4. Verify that BOIC-exHC is disabled.
        assertEquals(ImsSsInfo.DISABLED, ssInfos[0].getStatus());
    }
}

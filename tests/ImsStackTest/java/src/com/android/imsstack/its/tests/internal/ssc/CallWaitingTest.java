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
import static org.junit.Assert.assertTrue;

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
public class CallWaitingTest extends SscTestBase {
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
    public void cw_onLte_query_networkEnabled_succeeds() throws Exception {
        // 2. Set up a query call waiting scenario where call waiting is enabled
        ScenarioGeneratorUtils generator = new ScenarioGeneratorUtils();
        setupQueryDocument(generator, SscXmlTemplate.XML_CW_ENABLED);
        mServerControlConnection.sendControlCommand(generator.build().toString());

        // 1. Complete the normal registration.
        performRegistration();

        mConnectivityManagerProxy.notifyNetworkAvailable(APN_XCAP);
        // Just sleep to have a delay between registration and supplymentary service.
        mEventLatch.sleep(SingleLatch.SHORT_SLEEP_MS);

        // 3. Query call waiting
        mSsc.queryCallWaiting();
        mSsc.expectResult(SingleLatch.SHORT_TIMEOUT_MS);

        ImsSsInfo[] ssInfos = mUtWrapper.queryResult();
        assertNotNull("Query result is null!", ssInfos);
        assertTrue("Query result is empty!", ssInfos.length > 0);

        // 4. Verify that call waiting is enabled.
        assertEquals(ImsSsInfo.ENABLED, ssInfos[0].getStatus());
    }

    @Test
    public void cw_onLte_query_networkDisabled_succeeds() throws Exception {
        // 2. Set up a query call waiting scenario where call waiting is disabled
        ScenarioGeneratorUtils generator = new ScenarioGeneratorUtils();
        setupQueryDocument(generator, SscXmlTemplate.XML_CW_DISABLED);
        mServerControlConnection.sendControlCommand(generator.build().toString());

        // 1. Complete the normal registration.
        performRegistration();

        mConnectivityManagerProxy.notifyNetworkAvailable(APN_XCAP);
        // Just sleep to have a delay between registration and supplymentary service.
        mEventLatch.sleep(SingleLatch.SHORT_SLEEP_MS);

        // 3. Query call waiting
        mSsc.queryCallWaiting();
        mSsc.expectResult(SingleLatch.SHORT_TIMEOUT_MS);

        ImsSsInfo[] ssInfos = mUtWrapper.queryResult();
        assertNotNull("Query result is null!", ssInfos);
        assertTrue("Query result is empty!", ssInfos.length > 0);

        // 4. Verify that call waiting is disabled.
        assertEquals(ImsSsInfo.DISABLED, ssInfos[0].getStatus());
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
                        "query_cw",
                        strXml)
                .setXml("query_cw")
                .build());
    }
}

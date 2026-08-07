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
package com.android.imsstack.its.tests.internal.mtc.emergency.basic;

import static com.android.imsstack.its.base.TestConstants.SLOT0;

import static org.junit.Assert.assertEquals;

import android.telephony.ims.ImsCallProfile;
import android.telephony.ims.ImsReasonInfo;
import android.telephony.ims.stub.ImsCallSessionImplBase;
import android.testing.AndroidTestingRunner;
import android.testing.TestableLooper;

import com.android.imsstack.enabler.mtc.CallReasonInfo;
import com.android.imsstack.its.servercontrol.BasicScenarioTemplates;
import com.android.imsstack.its.servercontrol.ClientMessage;
import com.android.imsstack.its.servercontrol.ControlProtocolConstants;
import com.android.imsstack.its.servercontrol.RuleSet;
import com.android.imsstack.its.servercontrol.RuleSet.Rule;
import com.android.imsstack.its.servercontrol.ScenarioGeneratorUtils;
import com.android.imsstack.its.tests.call.CallTestBase;
import com.android.imsstack.its.tests.call.TestCall;

import org.junit.After;
import org.junit.Before;
import org.junit.Test;
import org.junit.runner.RunWith;

import java.util.Objects;

@RunWith(AndroidTestingRunner.class)
@TestableLooper.RunWithLooper
public class EmergencyCallTest extends CallTestBase {
    private TestCall mCall;

    @Before
    public void setUp() throws Exception {
        setEnablerStoppable(false);
        setUpBase(SLOT0);
        setUpCallTest();

        mMmTelFeature = Objects.requireNonNull(mImsServiceConnector.getMmTelFeature());
        mCall = new TestCall(mMmTelFeature, mServerFailureHandler);
        createControlConnection();
        turnOffQosAndPrecondition();
    }

    @After
    public void tearDown() throws Exception {
        mServerControlConnection.disconnect();
        tearDownBase(SLOT0);
        tearDownCallTest();
        mConnectivityManagerProxy.setQosSessionBearerType(0);
    }

    /**
     * Given that the device is normally registered.
     * When an emergency call to "911" is initiated on the device.
     * Then the device should send an emergency REGISTER request and an INVITE request with the
     * Request-URI set to "urn:service:sos".
     */
    @Test
    public void normallyRegistered_placedEmergencyCall_emergencyRegistrationAndGenericUrnInvite()
            throws Exception {
        // 3. Verify that the device sends an emergency REGISTER request and the server
        //    responds with 200 OK.
        // 4. Verify that the device sends an INVITE request with the Request-URI set to
        //    "urn:service:sos" (generic URN).
        // 7. Verify that the device sends a BYE request and the server responds with
        //    200 OK.
        setupEmergencyCallScenario();

        // 1. Complete the normal registration process.
        performRegistration();

        // 2. Initiate an emergency call to "911" on the device.
        mCall.start("911", ImsCallProfile.SERVICE_TYPE_EMERGENCY, ImsCallProfile.CALL_TYPE_VOICE,
                null);

        // 5. Verify that the call is successfully established.
        verifyCallEstablished();

        // 6. Terminate the call.
        verifyCallTerminated();
    }

    /**
     * Given that the configuration for emergency call reject codes and actions is default.
     * When an emergency call to "911" is initiated and the network responds with an error code.
     * Then the call session initiation should fail with reason CODE_LOCAL_CALL_CS_RETRY_REQUIRED
     * and extra code EXTRA_CODE_CALL_RETRY_EMERGENCY.
     */
    @Test
    public void defaultConfig_receivedErrorResponse_initiatingFailedWithCsRetryRequired()
            throws Exception {
        // 3. Verify that the device sends an emergency REGISTER request and the server
        //    responds with 200 OK.
        // 4. Verify that the device sends an INVITE request with the Request-URI set to
        //    "urn:service:sos" (generic URN) and the server responds with 403 Forbidden.
        setupEmergencyCall403ForbiddenScenario();

        // 1. Complete the normal registration process.
        performRegistration();

        // 2. Initiate an emergency call to "911" on the device.
        mCall.start("911", ImsCallProfile.SERVICE_TYPE_EMERGENCY, ImsCallProfile.CALL_TYPE_VOICE,
                null);

        // 5. Verify that the call session initiation fails with reason
        //    CODE_LOCAL_CALL_CS_RETRY_REQUIRED and EXTRA_CODE_CALL_RETRY_EMERGENCY.
        mCall.expect().initiatingFailed(
                reason -> reason.getCode() == ImsReasonInfo.CODE_LOCAL_CALL_CS_RETRY_REQUIRED
                        && reason.getExtraCode() == CallReasonInfo.EXTRA_CODE_CALL_RETRY_EMERGENCY);
    }

    private void setupEmergencyCallScenario() throws Exception {
        ScenarioGeneratorUtils generator =
                setupNormalAndEmergencyRegistrationAndInviteScenario();
        generator.addMessages("<100-INVITE | <180-INVITE | <200-INVITE s-copy d-1000 | >ACK");
        generator.addMessage(new ClientMessage.Builder()
                .setMethodOrCode("BYE")
                .build());
        generator.addMessages("<200-BYE");

        mServerControlConnection.sendControlCommand(generator.build().toString());
    }

    private void setupEmergencyCall403ForbiddenScenario() throws Exception {
        ScenarioGeneratorUtils generator =
                setupNormalAndEmergencyRegistrationAndInviteScenario();
        generator.addMessages("<403-INVITE | >ACK");

        mServerControlConnection.sendControlCommand(generator.build().toString());
    }

    private ScenarioGeneratorUtils setupNormalAndEmergencyRegistrationAndInviteScenario() {
        ScenarioGeneratorUtils generator = new ScenarioGeneratorUtils();
        generator.addMessages(BasicScenarioTemplates.NORMAL_REGISTRATION_W_SUBSCRIPTION);
        generator.addMessage(new ClientMessage.Builder()
                .setMethodOrCode("REGISTER")
                .addRuleSet(new RuleSet.Builder("REGISTER with emergency contact")
                        .addRule(new Rule.RuleBuilder("Contact")
                                .addContainRule("sos")
                                .build())
                        .build())
                .build());
        generator.addMessages("<200-REGISTER");
        generator.addMessage(new ClientMessage.Builder()
                .setMethodOrCode("INVITE")
                .addRuleSet(new RuleSet.Builder("INVITE with emergency URN")
                        .addRule(new Rule.RuleBuilder(
                                        ControlProtocolConstants.RULE_CATEGORY_FIRST_LINE)
                                .addContainRule("urn:service:sos")
                                .build())
                        .build())
                .build());
        return generator;
    }

    private void verifyCallEstablished() {
        mCall.expect().initiated();
        assertEquals(mCall.getState(), ImsCallSessionImplBase.State.ESTABLISHED);
    }

    private void verifyCallTerminated() {
        mCall.terminate(ImsReasonInfo.CODE_USER_TERMINATED);
        mCall.expect().terminated(reason -> reason.getCode() == ImsReasonInfo.CODE_USER_TERMINATED);
    }
}

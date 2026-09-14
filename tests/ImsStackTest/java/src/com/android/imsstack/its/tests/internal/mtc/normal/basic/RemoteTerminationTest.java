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
package com.android.imsstack.its.tests.internal.mtc.normal.basic;

import static com.android.imsstack.its.base.TestConstants.SLOT0;

import static org.junit.Assert.assertEquals;

import android.telephony.ims.ImsReasonInfo;
import android.telephony.ims.stub.ImsCallSessionImplBase;
import android.testing.AndroidTestingRunner;
import android.testing.TestableLooper;

import androidx.annotation.NonNull;
import androidx.annotation.Nullable;

import com.android.imsstack.its.servercontrol.BasicScenarioTemplates;
import com.android.imsstack.its.servercontrol.ClientMessage;
import com.android.imsstack.its.servercontrol.ControlProtocolConstants;
import com.android.imsstack.its.servercontrol.RuleSet;
import com.android.imsstack.its.servercontrol.RuleSet.Rule;
import com.android.imsstack.its.servercontrol.ScenarioGeneratorUtils;
import com.android.imsstack.its.servercontrol.ServerMessage;
import com.android.imsstack.its.tests.call.CallTestBase;
import com.android.imsstack.its.tests.call.TestCall;
import com.android.imsstack.its.util.bodyhelper.VoiceCallSdpTemplate;

import org.junit.After;
import org.junit.Before;
import org.junit.Test;
import org.junit.runner.RunWith;

import java.util.Objects;

/**
 * Tests for call termination initiated by remote party during active call.
 */
@RunWith(AndroidTestingRunner.class)
@TestableLooper.RunWithLooper
public class RemoteTerminationTest extends CallTestBase {
    static final int DEFAULT_TERMINATE_TIME_MS = 2000;
    static final int TIMING_MARGIN_MS = 1000;

    @NonNull private TestCall mCall = null;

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
        if (mServerControlConnection != null) {
            mServerControlConnection.disconnect();
        }
        tearDownBase(SLOT0);
        tearDownCallTest();
        mConnectivityManagerProxy.setQosSessionBearerType(0);
    }

    @Test
    public void postEstablished_receivedByeWithSipReason503_terminatedWithServiceUnavailable()
            throws Exception {
        performCallSequence(
                "SIP;cause=503;text=\"Service Unavailable\"",
                /* removeReasonHeader= */ false,
                ImsReasonInfo.CODE_SIP_SERVICE_UNAVAILABLE,
                503,
                "Service Unavailable");
    }

    @Test
    public void postEstablished_receivedByeWithSipReason480_terminatedWithTemporarilyUnavailable()
            throws Exception {
        performCallSequence(
                "SIP;cause=480;text=\"Temporarily Unavailable\"",
                /* removeReasonHeader= */ false,
                ImsReasonInfo.CODE_SIP_TEMPRARILY_UNAVAILABLE,
                480,
                "Temporarily Unavailable");
    }

    @Test
    public void postEstablished_receivedByeWithQ850Reason16_terminatedWithUserTerminatedByRemote()
            throws Exception {
        performCallSequence(
                "Q.850;cause=16;text=\"Normal call clearing\"",
                /* removeReasonHeader= */ false,
                ImsReasonInfo.CODE_USER_TERMINATED_BY_REMOTE,
                2,
                "Normal call clearing");
    }

    @Test
    public void postEstablished_receivedByeWithoutReason_terminatedWithUserTerminatedByRemote()
            throws Exception {
        performCallSequence(
                /* reasonHeader= */ null,
                /* removeReasonHeader= */ true,
                ImsReasonInfo.CODE_USER_TERMINATED_BY_REMOTE,
                2,
                /* expectedExtraMessageSubstring= */ null);
    }

    @Test
    public void postEstablished_receivedByeWithSipReason200_terminatedWithUserTerminatedByRemote()
            throws Exception {
        performCallSequence(
                "SIP;cause=200;text=\"OK\"",
                /* removeReasonHeader= */ false,
                ImsReasonInfo.CODE_USER_TERMINATED_BY_REMOTE,
                2,
                "OK");
    }

    @Test
    public void postEstablished_receivedByeWithSipReason0_terminatedWithUserTerminatedByRemote()
            throws Exception {
        performCallSequence(
                "SIP;cause=0;text=\"Unmapped\"",
                /* removeReasonHeader= */ false,
                ImsReasonInfo.CODE_USER_TERMINATED_BY_REMOTE,
                2,
                "Unmapped");
    }

    @Test
    public void ringing_receivedCancelWithSipReason0_terminatedWithUserTerminatedByRemote()
            throws Exception {
        logi(this, "ringing_receivedCancelWithSipReason0_terminatedWithUserTerminatedByRemote");

        ScenarioGeneratorUtils generator = new ScenarioGeneratorUtils();
        generator.addMessages(BasicScenarioTemplates.getNormalRegistrationSequence(true));

        generator.addMessage(new ServerMessage.Builder()
                .setMethodOrCode("INVITE-REGISTER")
                .addBodyContent(ControlProtocolConstants.BODY_TYPE_SDP,
                        "audio_evs_without_precondition",
                        VoiceCallSdpTemplate.SDP_AUDIO_EVS)
                .setSdp("audio_evs_without_precondition")
                .addConfig(ControlProtocolConstants.CONFIG_DELAY, String.valueOf(TIMING_MARGIN_MS))
                .build());

        generator.addMessages("<180-INVITE");

        ServerMessage.Builder cancelBuilder = new ServerMessage.Builder()
                .setMethodOrCode("CANCEL-180")
                .addConfig(ControlProtocolConstants.CONFIG_DELAY,
                        String.valueOf(DEFAULT_TERMINATE_TIME_MS));
        cancelBuilder.setHeader("Reason", "SIP;cause=0;text=\"Unmapped\"");

        generator.addMessage(cancelBuilder.build());
        generator.addMessages(">200");
        generator.addMessages(">487");
        generator.addMessages("<ACK");

        mServerControlConnection.sendControlCommand(generator.build().toString());
        performRegistration();

        // 5. Verify that an incoming call is alerted
        mCall.expectWithin(DEFAULT_TERMINATE_TIME_MS + TIMING_MARGIN_MS).incomingCall();

        // Verify termination
        verifyDisconnection(ImsReasonInfo.CODE_USER_TERMINATED_BY_REMOTE, 2, "Unmapped");
    }


    private void performCallSequence(@Nullable String reasonHeader, boolean removeReasonHeader,
            int expectedReasonCode, int expectedExtraCode,
            @Nullable String expectedExtraMessageSubstring) throws Exception {
        ScenarioGeneratorUtils generator = new ScenarioGeneratorUtils();
        generator.addMessages(BasicScenarioTemplates.getNormalRegistrationSequence(true));

        setupScenario(generator, reasonHeader, removeReasonHeader);

        mServerControlConnection.sendControlCommand(generator.build().toString());
        performRegistration();
        verifyOutgoingCallConnection();
        verifyDisconnection(expectedReasonCode, expectedExtraCode, expectedExtraMessageSubstring);
    }

    private void setupScenario(ScenarioGeneratorUtils generator, @Nullable String reasonHeader,
            boolean removeReasonHeader) {
        generator.addMessage(new ClientMessage.Builder()
                .setMethodOrCode("INVITE")
                .addRuleSet(new RuleSet.Builder("SDP offer with audio")
                        .addRule(new Rule.RuleBuilder(ControlProtocolConstants.RULE_CATEGORY_BODY)
                                .addContainRule("m=audio")
                                .build())
                        .build())
                .addRuleSet(new RuleSet.Builder("Not Require 100rel")
                        .addRule(new Rule.RuleBuilder("Require")
                                .addNotContainRule("100rel")
                                .build())
                        .build())
                .addRuleSet(new RuleSet.Builder("Not Require precondition")
                        .addRule(new Rule.RuleBuilder("Require")
                                .addNotContainRule("precondition")
                                .build())
                        .build())
                .addRuleSet(new RuleSet.Builder("No precondition attribute in offer")
                        .addRule(new Rule.RuleBuilder(ControlProtocolConstants.RULE_CATEGORY_BODY)
                                .addNotContainRule("a=curr:qos")
                                .build())
                        .build())
                .build());
        generator.addMessages("<100-INVITE");
        generator.addMessage(new ServerMessage.Builder()
                .setMethodOrCode("200-INVITE")
                .addConfig(ControlProtocolConstants.CONFIG_DELAY, "10")
                .setSdp(ControlProtocolConstants.SDP_COPY)
                .build());
        generator.addMessages(">ACK");

        ServerMessage.Builder byeBuilder = new ServerMessage.Builder()
                .setMethodOrCode("BYE-ACK")
                .addConfig(ControlProtocolConstants.CONFIG_DELAY,
                        String.valueOf(DEFAULT_TERMINATE_TIME_MS));

        if (removeReasonHeader) {
            byeBuilder.removeHeader("Reason");
        } else if (reasonHeader != null) {
            byeBuilder.setHeader("Reason", reasonHeader);
        }

        generator.addMessage(byeBuilder.build());
        generator.addMessages(">200");
    }

    private void verifyOutgoingCallConnection() {
        mCall.startVoiceCall();
        mCall.expect().initiated();
        assertEquals(mCall.getState(), ImsCallSessionImplBase.State.ESTABLISHED);
    }

    private void verifyDisconnection(int expectedReasonCode, int expectedExtraCode,
            @Nullable String expectedExtraMessageSubstring) {
        mCall.expectWithin(DEFAULT_TERMINATE_TIME_MS + TIMING_MARGIN_MS).terminated(reason -> {
            android.util.Log.i("RemoteTermTest", "Received termination: code=" + reason.getCode()
                    + ", extraCode=" + reason.getExtraCode()
                    + ", extraMsg=" + reason.getExtraMessage()
                    + " [expected: code=" + expectedReasonCode
                    + ", extraCode=" + expectedExtraCode
                    + ", msgSub=" + expectedExtraMessageSubstring + "]");
            boolean matches = reason.getCode() == expectedReasonCode
                    && reason.getExtraCode() == expectedExtraCode;
            if (expectedExtraMessageSubstring != null) {
                matches = matches && reason.getExtraMessage() != null
                        && reason.getExtraMessage().contains(expectedExtraMessageSubstring);
            }
            return matches;
        });
        mCall.expectWithin(TIMING_MARGIN_MS).nothing();
    }
}

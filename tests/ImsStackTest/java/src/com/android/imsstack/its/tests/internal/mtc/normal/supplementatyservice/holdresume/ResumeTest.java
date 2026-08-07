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

package com.android.imsstack.its.tests.internal.mtc.normal.supplementatyservice.holdresume;

import static com.android.imsstack.its.base.TestConstants.SLOT0;

import static org.junit.Assert.assertEquals;

import android.telephony.ims.ImsReasonInfo;
import android.telephony.ims.ImsStreamMediaProfile;
import android.telephony.ims.stub.ImsCallSessionImplBase;
import android.testing.AndroidTestingRunner;
import android.testing.TestableLooper;

import com.android.imsstack.its.servercontrol.BasicScenarioTemplates;
import com.android.imsstack.its.servercontrol.ClientMessage;
import com.android.imsstack.its.servercontrol.ControlProtocolConstants;
import com.android.imsstack.its.servercontrol.RuleSet;
import com.android.imsstack.its.servercontrol.RuleSet.Rule;
import com.android.imsstack.its.servercontrol.ScenarioGeneratorUtils;
import com.android.imsstack.its.servercontrol.ServerMessage;
import com.android.imsstack.its.tests.call.CallTestBase;
import com.android.imsstack.its.tests.call.TestCall;

import org.junit.After;
import org.junit.Before;
import org.junit.Test;
import org.junit.runner.RunWith;

import java.util.Objects;

/**
 * Unit tests for IMS call resume supplementary service scenarios.
 */
@RunWith(AndroidTestingRunner.class)
@TestableLooper.RunWithLooper
public class ResumeTest extends CallTestBase {
    private TestCall mCall = null;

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
        if (mServerControlConnection != null) mServerControlConnection.disconnect();
        tearDownBase(SLOT0);
        tearDownCallTest();
    }

    /**
     * Tests local Resume (a=sendrecv) to restore full bi-directional
     * audio after a local Hold (a=sendonly).
     * Verifies that the IMS call session successfully transitions to the RESUMED state
     * with DIRECTION_SEND_RECEIVE.
     */
    @Test
    public void sendonly_localresume_sendrecv() throws Exception {
        ScenarioGeneratorUtils generator = new ScenarioGeneratorUtils();
        generator.addMessages(BasicScenarioTemplates.getNormalRegistrationSequence(true));
        generator.addMessages(">INVITE | <200-INVITE s-copy | >ACK");

        generator.addMessage(new ClientMessage.Builder()
                .setMethodOrCode("INVITE")
                .addRuleSet(new RuleSet.Builder("SDP offer sendonly")
                        .addRule(new Rule.RuleBuilder(ControlProtocolConstants.RULE_CATEGORY_BODY)
                                .addContainRule("m=audio")
                                .addContainRule("a=sendonly")
                                .build())
                        .build())
                .build());
        generator.addMessage(new ServerMessage.Builder()
                .setMethodOrCode("200-INVITE")
                .addConfig(ControlProtocolConstants.CONFIG_DELAY, "100")
                .setSdp(ControlProtocolConstants.SDP_COPY)
                .addConfig(ControlProtocolConstants.CONFIG_AUDIO_DIR,
                        ControlProtocolConstants.CONFIG_VALUE_DIRECTION_AUTO)
                .build());
        generator.addMessages(">ACK");

        generator.addMessage(new ClientMessage.Builder()
                .setMethodOrCode("INVITE")
                .addRuleSet(new RuleSet.Builder("SDP offer sendrecv")
                        .addRule(new Rule.RuleBuilder(ControlProtocolConstants.RULE_CATEGORY_BODY)
                                .addContainRule("m=audio")
                                .addContainRule("a=sendrecv")
                                .build())
                        .build())
                .build());
        generator.addMessage(new ServerMessage.Builder()
                .setMethodOrCode("200-INVITE")
                .addConfig(ControlProtocolConstants.CONFIG_DELAY, "100")
                .setSdp(ControlProtocolConstants.SDP_COPY)
                .addConfig(ControlProtocolConstants.CONFIG_AUDIO_DIR,
                        ControlProtocolConstants.CONFIG_VALUE_DIRECTION_AUTO)
                .build());
        generator.addMessages(">ACK | >BYE | <200-BYE");

        mServerControlConnection.sendControlCommand(generator.build().toString());

        // 1. Complete the normal registration process.
        performRegistration();

        // 2. Initiate an outgoing call and verify it is successfully connected.
        mCall.startVoiceCall();
        mCall.expect().initiated();
        assertEquals(mCall.getState(), ImsCallSessionImplBase.State.ESTABLISHED);

        mCall.hold(new ImsStreamMediaProfile(
                ImsStreamMediaProfile.AUDIO_QUALITY_NONE,
                ImsStreamMediaProfile.DIRECTION_SEND,
                ImsStreamMediaProfile.VIDEO_QUALITY_NONE,
                ImsStreamMediaProfile.DIRECTION_INVALID));
        // 3. Verify local hold is successfully done.
        mCall.expect().held(profile ->
                profile.getMediaProfile().getAudioDirection()
                        == ImsStreamMediaProfile.DIRECTION_SEND);

        mCall.resume(new ImsStreamMediaProfile(
                ImsStreamMediaProfile.AUDIO_QUALITY_NONE,
                ImsStreamMediaProfile.DIRECTION_SEND_RECEIVE,
                ImsStreamMediaProfile.VIDEO_QUALITY_NONE,
                ImsStreamMediaProfile.DIRECTION_INVALID));
        // 4. Verify local resume is successfully done(a=sendrecv).
        mCall.expect().resumed(profile ->
                profile.getMediaProfile().getAudioDirection()
                        == ImsStreamMediaProfile.DIRECTION_SEND_RECEIVE);

        // 5. Terminate the call after 3 seconds.
        mCall.expectWithin(3000).nothing();
        mCall.terminate(ImsReasonInfo.CODE_USER_TERMINATED);
        mCall.expect().terminated(reason ->
                reason.getCode() == ImsReasonInfo.CODE_USER_TERMINATED);
    }

    /**
     * Tests local Resume (a=recvonly) during a double-hold condition (local & remote Hold).
     * Verifies that local Resume re-activates local audio stream (DIRECTION_RECEIVE)
     * while remote stream remains held.
     */
    @Test
    public void inactive_localresume_recvonly() throws Exception {
        ScenarioGeneratorUtils generator = new ScenarioGeneratorUtils();
        generator.addMessages(BasicScenarioTemplates.getNormalRegistrationSequence(true));
        generator.addMessages(">INVITE | <200-INVITE s-copy | >ACK");

        generator.addMessage(new ClientMessage.Builder()
                .setMethodOrCode("INVITE")
                .addRuleSet(new RuleSet.Builder("SDP offer sendonly")
                        .addRule(new Rule.RuleBuilder(ControlProtocolConstants.RULE_CATEGORY_BODY)
                                .addContainRule("m=audio")
                                .addContainRule("a=sendonly")
                                .build())
                        .build())
                .build());
        generator.addMessage(new ServerMessage.Builder()
                .setMethodOrCode("200-INVITE")
                .addConfig(ControlProtocolConstants.CONFIG_DELAY, "100")
                .setSdp(ControlProtocolConstants.SDP_COPY)
                .addConfig(ControlProtocolConstants.CONFIG_AUDIO_DIR,
                        ControlProtocolConstants.CONFIG_VALUE_DIRECTION_AUTO)
                .build());
        generator.addMessages(">ACK");

        generator.addMessage(new ServerMessage.Builder()
                .setMethodOrCode("INVITE")
                .setSdp(ControlProtocolConstants.SDP_COPY)
                .addConfig(ControlProtocolConstants.CONFIG_AUDIO_DIR, "inactive")
                .addConfig(ControlProtocolConstants.CONFIG_INDIALOG, "true")
                .build());
        generator.addMessage(new ClientMessage.Builder()
                .setMethodOrCode("200-INVITE")
                .addRuleSet(new RuleSet.Builder("SDP answer inactive")
                        .addRule(new Rule.RuleBuilder(ControlProtocolConstants.RULE_CATEGORY_BODY)
                                .addContainRule("m=audio")
                                .addContainRule("a=inactive")
                                .build())
                        .build())
                .build());
        generator.addMessages("<ACK");

        generator.addMessage(new ClientMessage.Builder()
                .setMethodOrCode("INVITE")
                .addRuleSet(new RuleSet.Builder("SDP offer recvonly")
                        .addRule(new Rule.RuleBuilder(ControlProtocolConstants.RULE_CATEGORY_BODY)
                                .addContainRule("m=audio")
                                .addContainRule("a=recvonly")
                                .build())
                        .build())
                .build());
        generator.addMessage(new ServerMessage.Builder()
                .setMethodOrCode("200-INVITE")
                .addConfig(ControlProtocolConstants.CONFIG_DELAY, "100")
                .setSdp(ControlProtocolConstants.SDP_COPY)
                .addConfig(ControlProtocolConstants.CONFIG_AUDIO_DIR,
                        ControlProtocolConstants.CONFIG_VALUE_DIRECTION_AUTO)
                .build());
        generator.addMessages(">ACK | >BYE | <200-BYE");

        mServerControlConnection.sendControlCommand(generator.build().toString());

        // 1. Complete the normal registration process.
        performRegistration();

        // 2. Initiate an outgoing call and verify it is successfully connected.
        mCall.startVoiceCall();
        mCall.expect().initiated();
        assertEquals(mCall.getState(), ImsCallSessionImplBase.State.ESTABLISHED);

        mCall.hold(new ImsStreamMediaProfile(
                ImsStreamMediaProfile.AUDIO_QUALITY_NONE,
                ImsStreamMediaProfile.DIRECTION_SEND,
                ImsStreamMediaProfile.VIDEO_QUALITY_NONE,
                ImsStreamMediaProfile.DIRECTION_INVALID));
        // 3. Verify local hold is successfully done.
        mCall.expect().held(profile ->
                profile.getMediaProfile().getAudioDirection()
                        == ImsStreamMediaProfile.DIRECTION_SEND);

        // 4. Verify remote hold is successfully done.
        mCall.expect().holdReceived(profile ->
                profile.getMediaProfile().getAudioDirection()
                        == ImsStreamMediaProfile.DIRECTION_INACTIVE);

        // 5. Verify local resume is successfully done(a=recvonly).
        mCall.resume(new ImsStreamMediaProfile(
                ImsStreamMediaProfile.AUDIO_QUALITY_NONE,
                ImsStreamMediaProfile.DIRECTION_RECEIVE,
                ImsStreamMediaProfile.VIDEO_QUALITY_NONE,
                ImsStreamMediaProfile.DIRECTION_INVALID));
        mCall.expect().resumed(profile ->
                profile.getMediaProfile().getAudioDirection()
                        == ImsStreamMediaProfile.DIRECTION_RECEIVE);

        // 6. Terminate the call after 3 seconds.
        mCall.expectWithin(3000).nothing();
        mCall.terminate(ImsReasonInfo.CODE_USER_TERMINATED);
        mCall.expect().terminated(reason ->
                reason.getCode() == ImsReasonInfo.CODE_USER_TERMINATED);
    }
}

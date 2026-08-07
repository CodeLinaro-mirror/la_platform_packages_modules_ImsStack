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
 * Unit tests for IMS call hold supplementary service scenarios.
 */
@RunWith(AndroidTestingRunner.class)
@TestableLooper.RunWithLooper
public class HoldTest extends CallTestBase {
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
        if (mServerControlConnection != null) {
            mServerControlConnection.disconnect();
        }
        tearDownBase(SLOT0);
        tearDownCallTest();
    }

    /**
     * Tests Local Hold (a=sendonly) initiated by UE on an active voice call.
     * Verifies that the IMS call session transitions to the HELD state with DIRECTION_SEND.
     */
    @Test
    public void sendrecv_localHold_sendonly() throws Exception {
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
                .setSdp(ControlProtocolConstants.SDP_COPY)
                .addConfig(ControlProtocolConstants.CONFIG_AUDIO_DIR,
                        ControlProtocolConstants.CONFIG_VALUE_DIRECTION_AUTO)
                .build());
        generator.addMessages(">ACK");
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

        // 4. Terminate the call after 3 seconds.
        mCall.expectWithin(3000).nothing();
        mCall.terminate(ImsReasonInfo.CODE_USER_TERMINATED);
        mCall.expect().terminated(reason -> reason.getCode() == ImsReasonInfo.CODE_USER_TERMINATED);
    }

    /**
     * Tests Remote Hold (a=sendonly) requested by the remote peer.
     * Verifies that the UE receives hold notification and updates media direction
     * to DIRECTION_RECEIVE.
     */
    @Test
    public void sendrecv_remoteSendonly_recvonly() throws Exception {
        ScenarioGeneratorUtils generator = new ScenarioGeneratorUtils();
        generator.addMessages(BasicScenarioTemplates.getNormalRegistrationSequence(true));
        generator.addMessages(">INVITE | <200-INVITE s-copy");
        generator.addMessage(new ClientMessage.Builder()
                .setMethodOrCode("ACK")
                .setId("dialog_1")
                .build());
        generator.addMessage(new ServerMessage.Builder()
                .setMethodOrCode("INVITE")
                .setTarget("dialog_1")
                .addConfig(ControlProtocolConstants.CONFIG_INDIALOG, "true")
                .setSdp(ControlProtocolConstants.SDP_COPY)
                .addConfig(ControlProtocolConstants.CONFIG_AUDIO_DIR, "sendonly")
                .build());
        generator.addMessage(new ClientMessage.Builder()
                .setMethodOrCode("200")
                .addRuleSet(new RuleSet.Builder("SDP answer recvonly")
                        .addRule(new Rule.RuleBuilder(ControlProtocolConstants.RULE_CATEGORY_BODY)
                                .addContainRule("m=audio")
                                .addContainRule("a=recvonly")
                                .build())
                        .build())
                .build());
        generator.addMessages("<ACK");
        mServerControlConnection.sendControlCommand(generator.build().toString());

        // 1. Complete the normal registration process.
        performRegistration();

        // 2. Initiate an outgoing call and verify it is successfully connected.
        mCall.startVoiceCall();
        mCall.expect().initiated();
        assertEquals(mCall.getState(), ImsCallSessionImplBase.State.ESTABLISHED);
        // 3. Verify remote hold is successfully done.
        mCall.expect().holdReceived(profile ->
                profile.getMediaProfile().getAudioDirection()
                        == ImsStreamMediaProfile.DIRECTION_RECEIVE);

        // 4. Terminate the call after 3 seconds.
        mCall.expectWithin(3000).nothing();
        mCall.terminate(ImsReasonInfo.CODE_USER_TERMINATED);
        mCall.expect().terminated(reason -> reason.getCode() == ImsReasonInfo.CODE_USER_TERMINATED);
    }

    /**
     * Tests Remote Hold with inactive media (a=inactive) requested by the remote peer.
     * Verifies that the UE receives hold notification and updates media direction
     * to DIRECTION_INACTIVE.
     */
    @Test
    public void sendrecv_remoteInactive_inactive() throws Exception {
        ScenarioGeneratorUtils generator = new ScenarioGeneratorUtils();
        generator.addMessages(BasicScenarioTemplates.getNormalRegistrationSequence(true));
        generator.addMessages(">INVITE | <200-INVITE s-copy");
        generator.addMessage(new ClientMessage.Builder()
                .setMethodOrCode("ACK")
                .setId("dialog_1")
                .build());
        generator.addMessage(new ServerMessage.Builder()
                .setMethodOrCode("INVITE")
                .setTarget("dialog_1")
                .addConfig(ControlProtocolConstants.CONFIG_INDIALOG, "true")
                .setSdp(ControlProtocolConstants.SDP_COPY)
                .addConfig(ControlProtocolConstants.CONFIG_AUDIO_DIR, "inactive")
                .build());
        generator.addMessage(new ClientMessage.Builder()
                .setMethodOrCode("200")
                .addRuleSet(new RuleSet.Builder("SDP answer inactive")
                        .addRule(new Rule.RuleBuilder(ControlProtocolConstants.RULE_CATEGORY_BODY)
                                .addContainRule("m=audio")
                                .addContainRule("a=inactive")
                                .build())
                        .build())
                .build());
        generator.addMessages(">ACK");
        mServerControlConnection.sendControlCommand(generator.build().toString());

        // 1. Complete the normal registration process.
        performRegistration();

        // 2. Initiate an outgoing call and verify it is successfully connected.
        mCall.startVoiceCall();
        mCall.expect().initiated();
        assertEquals(mCall.getState(), ImsCallSessionImplBase.State.ESTABLISHED);

        // 3. Verify remote hold with inactive direction successfully done.
        mCall.expectToHaveBeen().not().held();
        mCall.expect().holdReceived(profile ->
                profile.getMediaProfile().getAudioDirection()
                        == ImsStreamMediaProfile.DIRECTION_INACTIVE);
        mCall.expectToHaveBeen().not().held();

        // 4. Terminate the call after 3 seconds.
        mCall.expectWithin(3000).nothing();
        mCall.terminate(ImsReasonInfo.CODE_USER_TERMINATED);
        mCall.expect().terminated(reason -> reason.getCode() == ImsReasonInfo.CODE_USER_TERMINATED);
    }

    /**
     * Tests dual Hold scenario where UE requests Local Hold followed by remote peer
     * requesting Remote Hold (a=inactive).
     * Verifies that the UE receives hold notification and updates media direction to
     * DIRECTION_INACTIVE.
     */
    @Test
    public void recvonly_localHold_inactive() throws Exception {
        ScenarioGeneratorUtils generator = new ScenarioGeneratorUtils();
        generator.addMessages(BasicScenarioTemplates.getNormalRegistrationSequence(true));
        generator.addMessages(">INVITE | <200-INVITE s-copy");
        generator.addMessage(new ClientMessage.Builder()
                .setMethodOrCode("ACK")
                .setId("dialog_1")
                .build());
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
                .setMethodOrCode("200")
                .setSdp(ControlProtocolConstants.SDP_COPY)
                .addConfig(ControlProtocolConstants.CONFIG_AUDIO_DIR,
                        ControlProtocolConstants.CONFIG_VALUE_DIRECTION_AUTO)
                .build());
        generator.addMessages(">ACK");
        generator.addMessage(new ServerMessage.Builder()
                .setMethodOrCode("INVITE")
                .addConfig(ControlProtocolConstants.CONFIG_INDIALOG, "true")
                .setTarget("dialog_1")
                .setSdp(ControlProtocolConstants.SDP_COPY)
                .addConfig(ControlProtocolConstants.CONFIG_AUDIO_DIR, "inactive")
                .build());
        generator.addMessage(new ClientMessage.Builder()
                .setMethodOrCode("200")
                .addRuleSet(new RuleSet.Builder("SDP answer inactive")
                        .addRule(new Rule.RuleBuilder(ControlProtocolConstants.RULE_CATEGORY_BODY)
                                .addContainRule("m=audio")
                                .addContainRule("a=inactive")
                                .build())
                        .build())
                .build());
        generator.addMessages(">ACK");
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

        // 3. Verify local hold and remote hold are successfully done.
        mCall.expect().held(profile ->
                profile.getMediaProfile().getAudioDirection()
                        == ImsStreamMediaProfile.DIRECTION_SEND);
        mCall.expect().holdReceived(profile ->
                profile.getMediaProfile().getAudioDirection()
                        == ImsStreamMediaProfile.DIRECTION_INACTIVE);

        // 4. Terminate the call after 3 seconds.
        mCall.expectWithin(3000).nothing();
        mCall.terminate(ImsReasonInfo.CODE_USER_TERMINATED);
        mCall.expect().terminated(reason -> reason.getCode() == ImsReasonInfo.CODE_USER_TERMINATED);
    }
}

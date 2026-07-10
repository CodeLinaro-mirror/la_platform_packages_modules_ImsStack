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

package com.android.imsstack.its.tests.internal.mtc.normal.multicall;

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
 * Unit tests for multi-call (Add Call) scenarios where an active call is placed on hold
 * before establishing a second outgoing call.
 */
@RunWith(AndroidTestingRunner.class)
@TestableLooper.RunWithLooper
public class AddCallTest extends CallTestBase {
    private TestCall mCall = null;
    private TestCall mCall2 = null;

    @Before
    public void setUp() throws Exception {
        setEnablerStoppable(false);
        setUpBase(SLOT0);
        setUpCallTest();
        mMmTelFeature = Objects.requireNonNull(mImsServiceConnector.getMmTelFeature());
        mCall = new TestCall(mMmTelFeature, mServerFailureHandler);
        mCall2 = new TestCall(mMmTelFeature, mServerFailureHandler);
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
     * Tests multi-call (Add Call) initiated by UE during an active voice call.
     * Verifies that the first active call is placed on local hold (a=sendonly) transitioning
     * to the HELD state with DIRECTION_SEND, and the second outgoing call (Add Call) is
     * successfully established in the ESTABLISHED state.
     */
    @Test
    public void moCall_addCall_hold1stCall2ndCallConnected() throws Exception {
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
        generator.addMessage(new ClientMessage.Builder()
                .setMethodOrCode("INVITE")
                .addRuleSet(new RuleSet.Builder("Initial INVITE validation")
                        .addRule(new Rule.RuleBuilder("CSeq")
                                .addContainRule("1 INVITE")
                                .build())
                        .addRule(new Rule.RuleBuilder("To")
                                .addNotContainRule("tag=")
                                .build())
                        .build())
                .build());
        generator.addMessage(new ServerMessage.Builder()
                .setMethodOrCode("200-INVITE")
                .setSdp(ControlProtocolConstants.SDP_COPY)
                .build());
        generator.addMessages(">ACK");
        generator.addMessages(">BYE | <200-BYE");
        generator.addMessages(">BYE | <200-BYE");
        mServerControlConnection.sendControlCommand(generator.build().toString());

        // 1. Complete the normal registration process.
        performRegistration();

        // 2. Initiate the first outgoing call and verify it is successfully connected.
        mCall.startVoiceCall();
        mCall.expect().initiated();
        assertEquals(ImsCallSessionImplBase.State.ESTABLISHED, mCall.getState());

        // 3. Request local hold on Call 1 and verify it transitions to the HELD state, just like
        // the action of adding a call.
        mCall.hold(new ImsStreamMediaProfile(
                ImsStreamMediaProfile.AUDIO_QUALITY_NONE,
                ImsStreamMediaProfile.DIRECTION_SEND,
                ImsStreamMediaProfile.VIDEO_QUALITY_NONE,
                ImsStreamMediaProfile.DIRECTION_INVALID));
        mCall.expect().held(profile ->
                profile.getMediaProfile().getAudioDirection()
                        == ImsStreamMediaProfile.DIRECTION_SEND);

        // 4. Initiate the second outgoing call (Add Call) and verify it is successfully connected.
        mCall2.startVoiceCall();
        mCall2.expect().initiated();
        assertEquals(ImsCallSessionImplBase.State.ESTABLISHED, mCall2.getState());

        // 5. Terminate the second call and verify it is terminated.
        mCall2.terminate(ImsReasonInfo.CODE_USER_TERMINATED);
        mCall2.expect().terminated(reason ->
                reason.getCode() == ImsReasonInfo.CODE_USER_TERMINATED);

        // 6. Terminate the first call and verify it is terminated.
        mCall.terminate(ImsReasonInfo.CODE_USER_TERMINATED);
        mCall.expect().terminated(reason ->
                reason.getCode() == ImsReasonInfo.CODE_USER_TERMINATED);
    }
}

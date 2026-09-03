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
import static org.junit.Assert.assertNotNull;
import static org.junit.Assert.assertTrue;

import android.telephony.ims.ImsReasonInfo;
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

import org.junit.After;
import org.junit.Before;
import org.junit.Test;
import org.junit.runner.RunWith;

import java.util.Objects;
import java.util.concurrent.atomic.AtomicReference;

/**
 * Integration tests verifying Mobile Originated (MO) call rejection and failure handling.
 *
 * Tests cover various SIP error response codes (486, 480, 403, 603, 487) and Reason headers
 * (Q.850, SIP) across both Pre-180 (initiatingFailed) and Post-180 (progressing -> terminated)
 * call flows observed in field network testing.
 */
@RunWith(AndroidTestingRunner.class)
@TestableLooper.RunWithLooper
public class MoCallRejectedTest extends CallTestBase {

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
        mServerControlConnection.disconnect();
        tearDownBase(SLOT0);
        tearDownCallTest();
        mConnectivityManagerProxy.setQosSessionBearerType(0);
    }

    // =============================================================================================
    // Category 1: SIP 486 Busy Here (User Busy / Rejection)
    // =============================================================================================

    /**
     * Pre-180: Server returns SIP 486 Busy Here with Reason: Q.850;cause=17;text="User busy".
     * Verifies initiatingFailed with CODE_SIP_BUSY, extraCode=17, extraMessage="q.850;User busy".
     */
    @Test
    public void pre180_received486Busy_withQ850Cause17_initiatingFailedWithCodeSipBusy()
            throws Exception {
        performMoCallRejectPre180(
                "486",
                ImsReasonInfo.CODE_SIP_BUSY,
                17,
                "q.850;User busy",
                "Q.850;cause=17;text=\"User busy\"");
    }

    /**
     * Post-180: Server returns 180 Ringing followed by SIP 486 Busy Here with
     * Reason: Q.850;cause=17;text="User busy".
     * Verifies progressing, then terminated with CODE_SIP_BUSY, extraCode=17,
     * extraMessage="q.850;User busy".
     */
    @Test
    public void post180_received486Busy_withQ850Cause17_terminatedWithCodeSipBusy()
            throws Exception {
        performMoCallRejectPost180(
                "486",
                ImsReasonInfo.CODE_SIP_BUSY,
                17,
                "q.850;User busy",
                "Q.850;cause=17;text=\"User busy\"");
    }

    /**
     * Post-180: Server returns 180 Ringing followed by SIP 486 Busy Here with
     * Reason: Q.850;cause=31;text="normal unspecified".
     * Observed in IN cross-carrier testing (Jio -> Jio user rejection).
     */
    @Test
    public void post180_received486Busy_withQ850Cause31_terminatedWithCodeSipBusy()
            throws Exception {
        performMoCallRejectPost180(
                "486",
                ImsReasonInfo.CODE_SIP_BUSY,
                31,
                "q.850;normal unspecified",
                "Q.850;cause=31;text=\"normal unspecified\"");
    }

    /**
     * Pre-180: Server returns SIP 486 Busy Here without Reason header.
     * Verifies extraCode=486 and extraMessage=null.
     */
    @Test
    public void pre180_received486Busy_withoutReasonHeader_initiatingFailedWithCodeSipBusy()
            throws Exception {
        performMoCallRejectPre180(
                "486",
                ImsReasonInfo.CODE_SIP_BUSY,
                486,
                null);
    }

    /**
     * Post-180: Server returns 180 Ringing followed by SIP 486 Busy Here without Reason header.
     * Verifies extraCode=486 and extraMessage=null.
     */
    @Test
    public void post180_received486Busy_withoutReasonHeader_terminatedWithCodeSipBusy()
            throws Exception {
        performMoCallRejectPost180(
                "486",
                ImsReasonInfo.CODE_SIP_BUSY,
                486,
                null);
    }

    // =============================================================================================
    // Category 2: SIP 480 Temporarily Unavailable (No Answer / Callee Unavailable)
    // =============================================================================================

    /**
     * Post-180: Server returns 180 Ringing followed by SIP 480 Temporarily Unavailable with
     * Reason: Q.850;cause=19;text="No answer from user (user alerted)".
     * Observed in IN cross-carrier testing during No-Answer timeout.
     */
    @Test
    public void post180_received480TempUnavailable_withQ850Cause19_terminated()
            throws Exception {
        performMoCallRejectPost180(
                "480",
                ImsReasonInfo.CODE_SIP_TEMPRARILY_UNAVAILABLE,
                19,
                "q.850;No answer from user (user alerted)",
                "Q.850;cause=19;text=\"No answer from user (user alerted)\"");
    }

    /**
     * Pre-180: Server returns SIP 480 Temporarily Unavailable with
     * Reason: Q.850;cause=31;text="normal unspecified".
     * Observed in IN cross-carrier testing (Jio -> Airtel reject).
     */
    @Test
    public void pre180_received480TempUnavailable_withQ850Cause31_initiatingFailed()
            throws Exception {
        performMoCallRejectPre180(
                "480",
                ImsReasonInfo.CODE_SIP_TEMPRARILY_UNAVAILABLE,
                31,
                "q.850;normal unspecified",
                "Q.850;cause=31;text=\"normal unspecified\"");
    }

    /**
     * Post-180: Server returns 180 Ringing followed by SIP 480 Temporarily Unavailable with
     * Reason: Q.850;cause=31;text="Normal, unspecified".
     * Observed in JP cross-carrier testing (Rakuten -> Rakuten No Answer).
     */
    @Test
    public void post180_received480TempUnavailable_withQ850Cause31_terminated()
            throws Exception {
        performMoCallRejectPost180(
                "480",
                ImsReasonInfo.CODE_SIP_TEMPRARILY_UNAVAILABLE,
                31,
                // TODO(b/558195918): Update expected message to "q.850;Normal, unspecified" once
                // the parser issue is fixed.
                "q.850;Normal",
                "Q.850;cause=31;text=\"Normal, unspecified\"");
    }

    /**
     * Post-180: Server returns 180 Ringing followed by SIP 480 Temporarily Unavailable with
     * Reason: Q.850;cause=102.
     * Observed in JP cross-carrier testing (Rakuten -> SoftBank No Answer).
     */
    @Test
    public void post180_received480TempUnavailable_withQ850Cause102_terminated()
            throws Exception {
        performMoCallRejectPost180(
                "480",
                ImsReasonInfo.CODE_SIP_TEMPRARILY_UNAVAILABLE,
                102,
                "q.850;null",
                "Q.850;cause=102");
    }

    /**
     * Post-180: Server returns 180 Ringing followed by SIP 480 Temporarily Unavailable with
     * dual Reason headers:
     * Reason: Q.850;cause=31;text="CC_Q850_031_NORMAL_UNSPECIFIED"
     * Reason: SIP;cause=480;text="CC_Q850_031_NORMAL_UNSPECIFIED"
     * Observed in Vodafone (IN) transit network testing.
     * Verifies that SIP protocol is prioritized and extraCode=480 is set.
     */
    @Test
    public void post180_received480TempUnavailable_withDualReasonHeader_terminated()
            throws Exception {
        performMoCallRejectPost180(
                "480",
                ImsReasonInfo.CODE_SIP_TEMPRARILY_UNAVAILABLE,
                480,
                "CC_Q850_031_NORMAL_UNSPECIFIED",
                "Q.850;cause=31;text=\"CC_Q850_031_NORMAL_UNSPECIFIED\"",
                "SIP;cause=480;text=\"CC_Q850_031_NORMAL_UNSPECIFIED\"");
    }

    /**
     * Post-180: Server returns 180 Ringing followed by SIP 480 Temporarily Unavailable with
     * dual Reason headers where SIP has no text:
     * Reason: Q.850;cause=31;text="CC_Q850_031_NORMAL_UNSPECIFIED"
     * Reason: SIP;cause=480
     * Verifies that when SIP protocol is prioritized by GIMS, extraCode=480 is set and
     * text is extracted from Q.850 header.
     */
    @Test
    public void post180_received480TempUnavailable_withQ850Text_andSipCauseOnly_terminated()
            throws Exception {
        performMoCallRejectPost180(
                "480",
                ImsReasonInfo.CODE_SIP_TEMPRARILY_UNAVAILABLE,
                480,
                "CC_Q850_031_NORMAL_UNSPECIFIED",
                "Q.850;cause=31;text=\"CC_Q850_031_NORMAL_UNSPECIFIED\"",
                "SIP;cause=480");
    }

    /**
     * Pre-180: Server returns SIP 480 Temporarily Unavailable with dual Reason headers where
     * SIP has no text:
     * Reason: Q.850;cause=31;text="CC_Q850_031_NORMAL_UNSPECIFIED"
     * Reason: SIP;cause=480
     * Verifies that when SIP protocol is prioritized by GIMS, extraCode=480 is set and
     * text is extracted from Q.850 header.
     */
    @Test
    public void pre180_received480TempUnavailable_withQ850Text_andSipCauseOnly_initiatingFailed()
            throws Exception {
        performMoCallRejectPre180(
                "480",
                ImsReasonInfo.CODE_SIP_TEMPRARILY_UNAVAILABLE,
                480,
                "CC_Q850_031_NORMAL_UNSPECIFIED",
                "Q.850;cause=31;text=\"CC_Q850_031_NORMAL_UNSPECIFIED\"",
                "SIP;cause=480");
    }

    /**
     * Pre-180: Server returns SIP 480 Temporarily Unavailable without Reason header.
     * Observed in JP testing (Docomo -> Rakuten No Answer).
     */
    @Test
    public void pre180_received480TempUnavailable_withoutReasonHeader_initiatingFailed()
            throws Exception {
        performMoCallRejectPre180(
                "480",
                ImsReasonInfo.CODE_SIP_TEMPRARILY_UNAVAILABLE,
                480,
                null);
    }

    /**
     * Post-180: Server returns 180 Ringing followed by SIP 480 Temporarily Unavailable without
     * Reason header.
     */
    @Test
    public void post180_received480TempUnavailable_withoutReasonHeader_terminated()
            throws Exception {
        performMoCallRejectPost180(
                "480",
                ImsReasonInfo.CODE_SIP_TEMPRARILY_UNAVAILABLE,
                480,
                null);
    }

    // =============================================================================================
    // Category 3: SIP 403 Forbidden (Carrier Call Rejection / Barring)
    // =============================================================================================

    /**
     * Pre-180: Server returns SIP 403 Forbidden with Reason: Q.850;cause=21.
     * Observed in JP testing (KDDI -> Docomo Step 14).
     */
    @Test
    public void pre180_received403Forbidden_withQ850Cause21_initiatingFailed()
            throws Exception {
        performMoCallRejectPre180(
                "403",
                ImsReasonInfo.CODE_SIP_FORBIDDEN,
                21,
                "q.850;null",
                "Q.850;cause=21");
    }

    /**
     * Post-180: Server returns 180 Ringing followed by SIP 403 Forbidden with
     * Reason: Q.850;cause=21;text="Call rejected".
     * Observed in JP cross-carrier testing (Docomo/Rakuten/SoftBank inter-carrier decline).
     */
    @Test
    public void post180_received403Forbidden_withQ850Cause21_terminated()
            throws Exception {
        performMoCallRejectPost180(
                "403",
                ImsReasonInfo.CODE_SIP_FORBIDDEN,
                21,
                "q.850;Call rejected",
                "Q.850;cause=21;text=\"Call rejected\"");
    }

    /**
     * Pre-180: Server returns SIP 403 Forbidden without Reason header.
     * Observed in JP testing (Docomo -> Docomo intra-carrier decline).
     */
    @Test
    public void pre180_received403Forbidden_withoutReasonHeader_initiatingFailed()
            throws Exception {
        performMoCallRejectPre180(
                "403",
                ImsReasonInfo.CODE_SIP_FORBIDDEN,
                403,
                null);
    }

    // =============================================================================================
    // Category 4: SIP 603 Decline (Remote User Rejection)
    // =============================================================================================

    /**
     * Pre-180: Server returns SIP 603 Decline without Reason header.
     * Observed in JP testing (KDDI/SoftBank/Docomo user decline).
     */
    @Test
    public void pre180_received603Decline_withoutReasonHeader_initiatingFailed()
            throws Exception {
        performMoCallRejectPre180(
                "603",
                ImsReasonInfo.CODE_SIP_USER_REJECTED,
                603,
                null);
    }

    /**
     * Post-180: Server returns 180 Ringing followed by SIP 603 Decline with Reason: Q.850;cause=21.
     */
    @Test
    public void post180_received603Decline_withQ850Cause21_terminated()
            throws Exception {
        performMoCallRejectPost180(
                "603",
                ImsReasonInfo.CODE_SIP_USER_REJECTED,
                21,
                "q.850;null",
                "Q.850;cause=21");
    }

    // =============================================================================================
    // Category 5: SIP 487 Request Cancelled / Terminated
    // =============================================================================================

    /**
     * Pre-180: Server returns SIP 487 Request Terminated with Reason: Q.850;cause=31.
     * Observed in IN cross-carrier testing (Airtel -> Airtel/Jio reject).
     */
    @Test
    public void pre180_received487RequestCancelled_withQ850Cause31_initiatingFailed()
            throws Exception {
        performMoCallRejectPre180(
                "487",
                ImsReasonInfo.CODE_SIP_REQUEST_CANCELLED,
                31,
                "q.850;null",
                "Q.850;cause=31");
    }

    /**
     * Post-180: Server returns 180 Ringing followed by SIP 487 Request Terminated with
     * Reason: Q.850;cause=31.
     */
    @Test
    public void post180_received487RequestCancelled_withQ850Cause31_terminated()
            throws Exception {
        performMoCallRejectPost180(
                "487",
                ImsReasonInfo.CODE_SIP_REQUEST_CANCELLED,
                31,
                "q.850;null",
                "Q.850;cause=31");
    }

    // =============================================================================================
    // Helper Execution Methods
    // =============================================================================================

    private void performMoCallRejectPre180(
            @NonNull String sipErrorCode,
            int expectedImsReasonCode,
            int expectedExtraCode,
            @Nullable String expectedExtraMessage,
            String... reasonHeaders) throws Exception {
        ScenarioGeneratorUtils generator = new ScenarioGeneratorUtils();
        generator.addMessages(BasicScenarioTemplates.getNormalRegistrationSequence(true));

        setupPre180RejectScenario(generator, sipErrorCode, reasonHeaders);

        mServerControlConnection.sendControlCommand(generator.build().toString());
        performRegistration();

        mCall.startVoiceCall();
        AtomicReference<ImsReasonInfo> receivedReason = new AtomicReference<>();
        mCall.expect().initiatingFailed(reason -> {
            logi(this, "initiatingFailed received reason: " + reason);
            receivedReason.set(reason);
            return true;
        });

        ImsReasonInfo reason = receivedReason.get();
        assertNotNull("Call initiatingFailed was not received", reason);

        if (expectedImsReasonCode == ImsReasonInfo.CODE_SIP_USER_REJECTED) {
            assertTrue(
                    "Unexpected reason code: " + reason.getCode(),
                    reason.getCode() == ImsReasonInfo.CODE_SIP_USER_REJECTED
                            || reason.getCode() == ImsReasonInfo.CODE_USER_TERMINATED_BY_REMOTE);
        } else {
            assertEquals("Unexpected reason code", expectedImsReasonCode, reason.getCode());
        }

        assertEquals("Unexpected extra code", expectedExtraCode, reason.getExtraCode());

        if (expectedExtraMessage == null) {
            assertTrue(
                    "Expected null or empty extra message but got: " + reason.getExtraMessage(),
                    reason.getExtraMessage() == null || reason.getExtraMessage().isEmpty());
        } else {
            assertEquals(
                    "Unexpected extra message",
                    expectedExtraMessage,
                    reason.getExtraMessage());
        }
    }

    private void performMoCallRejectPost180(
            @NonNull String sipErrorCode,
            int expectedImsReasonCode,
            int expectedExtraCode,
            @Nullable String expectedExtraMessage,
            String... reasonHeaders) throws Exception {
        ScenarioGeneratorUtils generator = new ScenarioGeneratorUtils();
        generator.addMessages(BasicScenarioTemplates.getNormalRegistrationSequence(true));

        setupPost180RejectScenario(generator, sipErrorCode, reasonHeaders);

        mServerControlConnection.sendControlCommand(generator.build().toString());
        performRegistration();

        mCall.startVoiceCall();
        mCall.expect().progressing(profile -> true);
        AtomicReference<ImsReasonInfo> receivedReason = new AtomicReference<>();
        mCall.expect().terminated(reason -> {
            logi(this, "terminated received reason: " + reason);
            receivedReason.set(reason);
            return true;
        });

        ImsReasonInfo reason = receivedReason.get();
        assertNotNull("Call terminated was not received", reason);

        if (expectedImsReasonCode == ImsReasonInfo.CODE_SIP_USER_REJECTED) {
            assertTrue(
                    "Unexpected reason code: " + reason.getCode(),
                    reason.getCode() == ImsReasonInfo.CODE_SIP_USER_REJECTED
                            || reason.getCode() == ImsReasonInfo.CODE_USER_TERMINATED_BY_REMOTE);
        } else {
            assertEquals("Unexpected reason code", expectedImsReasonCode, reason.getCode());
        }

        assertEquals("Unexpected extra code", expectedExtraCode, reason.getExtraCode());

        if (expectedExtraMessage == null) {
            assertTrue(
                    "Expected null or empty extra message but got: " + reason.getExtraMessage(),
                    reason.getExtraMessage() == null || reason.getExtraMessage().isEmpty());
        } else {
            assertEquals(
                    "Unexpected extra message",
                    expectedExtraMessage,
                    reason.getExtraMessage());
        }
    }

    private void setupPre180RejectScenario(
            @NonNull ScenarioGeneratorUtils generator,
            @NonNull String sipErrorCode,
            String... reasonHeaders) {
        generator.addMessage(new ClientMessage.Builder()
                .setMethodOrCode("INVITE")
                .addRuleSet(new RuleSet.Builder("SDP offer with audio")
                        .addRule(new Rule.RuleBuilder(ControlProtocolConstants.RULE_CATEGORY_BODY)
                                .addContainRule("m=audio")
                                .build())
                        .build())
                .build());
        generator.addMessages("<100-INVITE");

        ServerMessage.Builder errorResponseBuilder = new ServerMessage.Builder()
                .setMethodOrCode(sipErrorCode + "-INVITE")
                .addConfig(ControlProtocolConstants.CONFIG_DELAY, "10")
                .removeHeader("Reason");

        if (reasonHeaders != null) {
            for (String reason : reasonHeaders) {
                if (reason != null && !reason.isEmpty()) {
                    errorResponseBuilder.addHeader("Reason", reason);
                }
            }
        }
        generator.addMessage(errorResponseBuilder.build());
        generator.addMessages(">ACK");
    }

    private void setupPost180RejectScenario(
            @NonNull ScenarioGeneratorUtils generator,
            @NonNull String sipErrorCode,
            String... reasonHeaders) {
        generator.addMessage(new ClientMessage.Builder()
                .setMethodOrCode("INVITE")
                .addRuleSet(new RuleSet.Builder("SDP offer with audio")
                        .addRule(new Rule.RuleBuilder(ControlProtocolConstants.RULE_CATEGORY_BODY)
                                .addContainRule("m=audio")
                                .build())
                        .build())
                .build());
        generator.addMessages("<100-INVITE");

        generator.addMessage(new ServerMessage.Builder()
                .setMethodOrCode("180-INVITE")
                .addConfig(ControlProtocolConstants.CONFIG_DELAY, "10")
                .addConfig(ControlProtocolConstants.CONFIG_REQUIRE_100REL, "false")
                .build());

        ServerMessage.Builder errorResponseBuilder = new ServerMessage.Builder()
                .setMethodOrCode(sipErrorCode + "-INVITE")
                .addConfig(ControlProtocolConstants.CONFIG_DELAY, "10")
                .removeHeader("Reason");

        if (reasonHeaders != null) {
            for (String reason : reasonHeaders) {
                if (reason != null && !reason.isEmpty()) {
                    errorResponseBuilder.addHeader("Reason", reason);
                }
            }
        }
        generator.addMessage(errorResponseBuilder.build());
        generator.addMessages(">ACK");
    }
}

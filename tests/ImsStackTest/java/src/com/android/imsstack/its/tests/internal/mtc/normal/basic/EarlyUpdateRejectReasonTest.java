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
import static org.junit.Assert.assertNull;
import static org.junit.Assert.assertTrue;

import android.net.QosSession;
import android.os.RemoteException;
import android.telephony.CarrierConfigManager;
import android.telephony.ims.ImsReasonInfo;
import android.telephony.ims.ImsStreamMediaProfile;
import android.telephony.ims.SrvccCall;
import android.telephony.ims.aidl.ISrvccStartedCallback;
import android.testing.AndroidTestingRunner;
import android.testing.TestableLooper;

import androidx.annotation.NonNull;
import androidx.annotation.Nullable;

import com.android.imsstack.core.config.CarrierConfig;
import com.android.imsstack.its.imsservice.mmtel.call.ImsCallSessionWrapper;
import com.android.imsstack.its.imsservice.mmtel.call.ImsCallSessionWrapper.ImsCallSessionListener;
import com.android.imsstack.its.servercontrol.BasicScenarioTemplates;
import com.android.imsstack.its.servercontrol.ClientMessage;
import com.android.imsstack.its.servercontrol.ControlProtocolConstants;
import com.android.imsstack.its.servercontrol.RuleSet;
import com.android.imsstack.its.servercontrol.RuleSet.Rule;
import com.android.imsstack.its.servercontrol.ScenarioGeneratorUtils;
import com.android.imsstack.its.servercontrol.ServerMessage;
import com.android.imsstack.its.tests.call.CallTestBase;
import com.android.imsstack.its.tests.call.TestCall;
import com.android.imsstack.its.util.SingleLatch;
import com.android.imsstack.its.util.bodyhelper.VoiceCallSdpTemplate;

import org.junit.After;
import org.junit.Before;
import org.junit.Test;
import org.junit.runner.RunWith;

import java.util.List;
import java.util.Objects;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.atomic.AtomicReference;

/**
 * ITS integration tests verifying that early UPDATE rejection responses and timeouts across MO and
 * MT call states map to the corresponding SIP {@link ImsReasonInfo} codes rather than
 * {@link ImsReasonInfo#CODE_REJECT_INTERNAL_ERROR} (1612).
 */
@RunWith(AndroidTestingRunner.class)
@TestableLooper.RunWithLooper
public class EarlyUpdateRejectReasonTest extends CallTestBase {
    private static final int TIMING_MARGIN_MS = 1000;
    private static final int MT_PRACK_SETTLE_DELAY_MS = 1500;
    private static final int PRE_ALERT_TERMINATION_TIMEOUT_MS = 8000;
    private static final String INVITE_TIMEOUT_MS = "5000";
    private static final String MT_INVITE_DELAY_MS = "1200";
    private static final String SERVER_RESPONSE_DELAY_MS = "10";
    private static final String REASON_Q850_16 =
            "Q.850;cause=16;text=\"Normal call clearing\"";

    @NonNull private TestCall mCall = null;

    @Before
    public void setUp() throws Exception {
        setEnablerStoppable(false);
        setUpBase(SLOT0);
        setUpCallTest();

        mMmTelFeature = Objects.requireNonNull(mImsServiceConnector.getMmTelFeature());
        mCall = new TestCall(mMmTelFeature, mServerFailureHandler);
        createControlConnection();
        mConfig.putBoolean(
                CarrierConfigManager.ImsVoice.KEY_VOICE_QOS_PRECONDITION_SUPPORTED_BOOL, true);
        mConfig.putStringArray(
                CarrierConfig.ImsVoice.KEY_EARLY_UPDATE_REJECT_CODE_AND_ACTION_SET_STRING_ARRAY,
                new String[0]);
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
    public void moCall_earlyUpdateRejectedWith480_sendsCancelAndReportsTemporarilyUnavailable()
            throws Exception {
        verifyMoEarlyUpdateRejectMapsToSipReason(
                480, ImsReasonInfo.CODE_SIP_TEMPRARILY_UNAVAILABLE);
    }

    @Test
    public void moCall_earlyUpdateRejectedWith408_sendsCancelAndReportsRequestTimeout()
            throws Exception {
        verifyMoEarlyUpdateRejectMapsToSipReason(
                408, ImsReasonInfo.CODE_SIP_REQUEST_TIMEOUT);
    }

    @Test
    public void moCall_earlyUpdateRejectedWith500_sendsCancelAndReportsServerError()
            throws Exception {
        verifyMoEarlyUpdateRejectMapsToSipReason(
                500, ImsReasonInfo.CODE_SIP_SERVER_ERROR);
    }

    @Test
    public void moCall_earlyUpdateRejectedWith504_sendsCancelAndReportsServerTimeout()
            throws Exception {
        verifyMoEarlyUpdateRejectMapsToSipReason(
                504, ImsReasonInfo.CODE_SIP_SERVER_TIMEOUT);
    }

    @Test
    public void moCall_earlyUpdateRejectedWith488_sendsCancelAndReportsNotAcceptable()
            throws Exception {
        verifyMoEarlyUpdateRejectMapsToSipReason(
                488, ImsReasonInfo.CODE_SIP_NOT_ACCEPTABLE);
    }

    @Test
    public void moCall_earlyUpdateRejectedWith481_sendsCancelAndReportsTransactionDoesNotExist()
            throws Exception {
        // TERMINATE_DIALOG (0) on a single early dialog exercises fallback to terminating the call.
        mConfig.putStringArray(
                CarrierConfig.ImsVoice.KEY_EARLY_UPDATE_REJECT_CODE_AND_ACTION_SET_STRING_ARRAY,
                new String[] {"481:0"});
        verifyMoEarlyUpdateRejectMapsToSipReason(
                481, ImsReasonInfo.CODE_SIP_TRANSACTION_DOES_NOT_EXIST);
    }

    @Test
    public void moCall_earlyUpdateRejectedWithUnmapped599AndReasonHeader_reportsServerError()
            throws Exception {
        verifyMoEarlyUpdateRejectMapsToSipReason(
                599, ImsReasonInfo.CODE_SIP_SERVER_ERROR, 16, REASON_Q850_16);
    }

    @Test
    public void moForkedCall_firstDialogUpdateRejectedWith481_terminatesDialogAndCompletesSecond()
            throws Exception {
        mConfig.putBoolean(
                CarrierConfig.ImsVoice.KEY_MAINTAIN_MULTIPLE_EARLY_SESSIONS_BY_FORKING_BOOL, true);
        mConfig.putBoolean(CarrierConfig.ImsVoice.KEY_ALLOW_SDP_IN_PRACK_BOOL, false);
        mConfig.putStringArray(
                CarrierConfig.ImsVoice.KEY_EARLY_UPDATE_REJECT_CODE_AND_ACTION_SET_STRING_ARRAY,
                new String[] {"481:0"});
        mConnectivityManagerProxy.setQosSessionBearerType(QosSession.TYPE_EPS_BEARER);

        ScenarioGeneratorUtils generator = new ScenarioGeneratorUtils();
        generator.addMessages(BasicScenarioTemplates.getNormalRegistrationSequence(true));

        addMoPreconditionInvite(generator);
        generator.addMessages("<100-INVITE");
        // Dialog 1: 183 Session Progress -> PRACK -> 200-PRACK -> UPDATE
        generator.addMessage(new ServerMessage.Builder()
                .setMethodOrCode("183-INVITE")
                .setSdp(ControlProtocolConstants.SDP_COPY)
                .addConfig(ControlProtocolConstants.CONFIG_DELAY, SERVER_RESPONSE_DELAY_MS)
                .addConfig(ControlProtocolConstants.CONFIG_REQUIRE_PRECONDITION, "true")
                .addConfig(ControlProtocolConstants.CONFIG_REQUIRE_100REL, "true")
                .addHeader("Supported", "100rel")
                .build());
        generator.addMessage(new ClientMessage.Builder()
                .setMethodOrCode("PRACK")
                .setId("dialog1_prack")
                .build());
        generator.addMessage(new ServerMessage.Builder()
                .setMethodOrCode("200-PRACK")
                .setTarget("dialog1_prack")
                .addConfig(ControlProtocolConstants.CONFIG_DELAY, SERVER_RESPONSE_DELAY_MS)
                .build());
        generator.addMessage(new ClientMessage.Builder()
                .setMethodOrCode("UPDATE")
                .setId("dialog1_update")
                .addRuleSet(new RuleSet.Builder("UPDATE with confirmation")
                        .addRule(new Rule.RuleBuilder(ControlProtocolConstants.RULE_CATEGORY_BODY)
                                .addContainRule("a=curr:qos local sendrecv")
                                .build())
                        .build())
                .build());

        // Dialog 2 (forked): 183 Session Progress -> PRACK (creates 2nd early dialog)
        generator.addMessage(new ServerMessage.Builder()
                .setMethodOrCode("183-INVITE")
                .setSdp(ControlProtocolConstants.SDP_COPY)
                .addConfig(ControlProtocolConstants.CONFIG_DELAY, SERVER_RESPONSE_DELAY_MS)
                .addConfig(ControlProtocolConstants.CONFIG_FORKED_RESPONSE, "true")
                .addConfig(ControlProtocolConstants.CONFIG_REQUIRE_PRECONDITION, "true")
                .addConfig(ControlProtocolConstants.CONFIG_REQUIRE_100REL, "true")
                .addHeader("Supported", "100rel")
                .build());
        generator.addMessage(new ClientMessage.Builder()
                .setMethodOrCode("PRACK")
                .setId("dialog2_prack")
                .build());

        // Dialog 1's UPDATE is rejected with 481 while 2 early dialogs exist -> terminates Dialog 1
        // with BYE while keeping Dialog 2 alive.
        generator.addMessage(new ServerMessage.Builder()
                .setMethodOrCode("481")
                .setTarget("dialog1_update")
                .addConfig(ControlProtocolConstants.CONFIG_DELAY, SERVER_RESPONSE_DELAY_MS)
                .build());
        generator.addMessages(">BYE | <200-BYE");

        // Dialog 2 receives 200-PRACK, completes UPDATE, rings, and connects.
        generator.addMessage(new ServerMessage.Builder()
                .setMethodOrCode("200-PRACK")
                .setTarget("dialog2_prack")
                .addConfig(ControlProtocolConstants.CONFIG_DELAY, SERVER_RESPONSE_DELAY_MS)
                .build());
        generator.addMessage(new ClientMessage.Builder()
                .setMethodOrCode("UPDATE")
                .setId("dialog2_update")
                .addRuleSet(new RuleSet.Builder("UPDATE with confirmation")
                        .addRule(new Rule.RuleBuilder(ControlProtocolConstants.RULE_CATEGORY_BODY)
                                .addContainRule("a=curr:qos local sendrecv")
                                .build())
                        .build())
                .build());
        generator.addMessage(new ServerMessage.Builder()
                .setMethodOrCode("200-UPDATE")
                .setTarget("dialog2_update")
                .setSdp(ControlProtocolConstants.SDP_COPY)
                .addConfig(ControlProtocolConstants.CONFIG_DELAY, SERVER_RESPONSE_DELAY_MS)
                .build());
        generator.addMessage(new ServerMessage.Builder()
                .setMethodOrCode("180-INVITE")
                .addConfig(ControlProtocolConstants.CONFIG_DELAY, SERVER_RESPONSE_DELAY_MS)
                .addConfig(ControlProtocolConstants.CONFIG_FORKED_RESPONSE, "true")
                .build());
        generator.addMessage(new ServerMessage.Builder()
                .setMethodOrCode("200-INVITE")
                .addConfig(ControlProtocolConstants.CONFIG_DELAY, SERVER_RESPONSE_DELAY_MS)
                .addConfig(ControlProtocolConstants.CONFIG_FORKED_RESPONSE, "true")
                .build());
        generator.addMessages(">ACK | >BYE | <200-BYE");

        mServerControlConnection.sendControlCommand(generator.build().toString());
        performRegistration();

        mCall.startVoiceCall();
        mCall.expect().initiated();
        mCall.terminate(ImsReasonInfo.CODE_USER_TERMINATED);
        mCall.expect().terminated(
                reason -> reason.getCode() == ImsReasonInfo.CODE_USER_TERMINATED);
        mCall.expectWithin(TIMING_MARGIN_MS).nothing();
    }

    @Test
    public void moCall_earlyUpdateTimesOutWithAction0_sendsCancelAndReportsNetworkRespTimeout()
            throws Exception {
        mConfig.putStringArray(
                CarrierConfig.ImsVoice.KEY_EARLY_UPDATE_REJECT_CODE_AND_ACTION_SET_STRING_ARRAY,
                new String[] {"0:0"});
        mConfig.putInt(CarrierConfigManager.Ims.KEY_SIP_TIMER_T1_MILLIS_INT, 500);
        mConfig.putInt(CarrierConfigManager.Ims.KEY_SIP_TIMER_F_MILLIS_INT, 1500);
        mConnectivityManagerProxy.setQosSessionBearerType(QosSession.TYPE_EPS_BEARER);

        ScenarioGeneratorUtils generator = new ScenarioGeneratorUtils();
        generator.addMessages(BasicScenarioTemplates.getNormalRegistrationSequence(true));

        addMoPreconditionInviteAnd183Prack(generator);
        addExpectedPreconditionUpdate(generator);
        // Do not respond to UPDATE so Timer F (1500ms) expires with null response (SC_INVALID = 0).
        generator.addMessage(new ClientMessage.Builder()
                .setMethodOrCode("CANCEL")
                .addConfig(ControlProtocolConstants.CONFIG_DELAY, INVITE_TIMEOUT_MS)
                .addRuleSet(new RuleSet.Builder("CANCEL for INVITE")
                        .addRule(new Rule.RuleBuilder("CSeq")
                                .addContainRule("CANCEL")
                                .build())
                        .build())
                .build());
        generator.addMessages("<200-CANCEL | <487-INVITE | >ACK");

        mServerControlConnection.sendControlCommand(generator.build().toString());
        performRegistration();

        mCall.startVoiceCall();
        AtomicReference<ImsReasonInfo> actualReason = new AtomicReference<>();
        mCall.expect().initiatingFailed(reason -> {
            logi(this, "Early UPDATE timeout -> initiatingFailed: " + reason);
            actualReason.set(reason);
            return true;
        });
        ImsReasonInfo reason = actualReason.get();
        assertNotNull("initiatingFailed reason should not be null", reason);
        assertEquals(
                "Unexpected reason code",
                ImsReasonInfo.CODE_NETWORK_RESP_TIMEOUT,
                reason.getCode());
        assertEquals("Unexpected extra code", 0, reason.getExtraCode());
        mCall.expectWithin(TIMING_MARGIN_MS).nothing();
    }

    @Test
    public void moSecondCallWhileFirstEstablished_earlyUpdateRejectedWith503_reportsUnavailable()
            throws Exception {
        // BLOCK_CALL_BY_TIMER (3) falls back to terminating the call when an active call exists.
        mConfig.putStringArray(
                CarrierConfig.ImsVoice.KEY_EARLY_UPDATE_REJECT_CODE_AND_ACTION_SET_STRING_ARRAY,
                new String[] {"503:3"});
        mConnectivityManagerProxy.setQosSessionBearerType(QosSession.TYPE_EPS_BEARER);

        ScenarioGeneratorUtils generator = new ScenarioGeneratorUtils();
        generator.addMessages(BasicScenarioTemplates.getNormalRegistrationSequence(true));

        // 1st call: establish and hold
        addMoPreconditionInviteAnd183Prack(generator);
        addExpectedPreconditionUpdate(generator);
        generator.addMessage(new ServerMessage.Builder()
                .setMethodOrCode("200-UPDATE")
                .setSdp(ControlProtocolConstants.SDP_COPY)
                .addConfig(ControlProtocolConstants.CONFIG_DELAY, SERVER_RESPONSE_DELAY_MS)
                .build());
        generator.addMessages("<180-INVITE | <200-INVITE | >ACK");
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
                .addConfig(
                        ControlProtocolConstants.CONFIG_AUDIO_DIR,
                        ControlProtocolConstants.CONFIG_VALUE_DIRECTION_AUTO)
                .build());
        generator.addMessages(">ACK");

        // 2nd call: early UPDATE rejected with 503 while 1st call is ESTABLISHED
        addMoPreconditionInviteAnd183Prack(generator);
        addExpectedPreconditionUpdate(generator);
        generator.addMessage(new ServerMessage.Builder()
                .setMethodOrCode("503")
                .addConfig(ControlProtocolConstants.CONFIG_DELAY, SERVER_RESPONSE_DELAY_MS)
                .build());
        addExpectedCancelAnd487(generator);
        generator.addMessages(">BYE | <200-BYE");

        mServerControlConnection.sendControlCommand(generator.build().toString());
        performRegistration();

        mCall.startVoiceCall();
        mCall.expect().initiated();
        mCall.hold(new ImsStreamMediaProfile(
                ImsStreamMediaProfile.AUDIO_QUALITY_NONE,
                ImsStreamMediaProfile.DIRECTION_SEND,
                ImsStreamMediaProfile.VIDEO_QUALITY_NONE,
                ImsStreamMediaProfile.DIRECTION_INVALID));
        mCall.expect().held();

        TestCall secondCall = new TestCall(mMmTelFeature, mServerFailureHandler);
        secondCall.startVoiceCall();
        AtomicReference<ImsReasonInfo> actualReason = new AtomicReference<>();
        secondCall.expect().initiatingFailed(reason -> {
            logi(this, "2nd call early UPDATE rejected with 503 -> initiatingFailed: " + reason);
            actualReason.set(reason);
            return true;
        });
        ImsReasonInfo reason = actualReason.get();
        assertNotNull("initiatingFailed reason should not be null", reason);
        assertEquals(
                "Unexpected reason code",
                ImsReasonInfo.CODE_SIP_SERVICE_UNAVAILABLE,
                reason.getCode());
        assertEquals("Unexpected extra code", 503, reason.getExtraCode());

        mCall.terminate(ImsReasonInfo.CODE_USER_TERMINATED);
        mCall.expect().terminated(
                r -> r.getCode() == ImsReasonInfo.CODE_USER_TERMINATED);
        mCall.expectWithin(TIMING_MARGIN_MS).nothing();
    }

    @Test
    public void mtPreAlertingCall_earlyUpdateRejectedWith480_reportsTemporarilyUnavailable()
            throws Exception {
        // Keep QoS bearer unset (0) so local precondition is not met and MT stays in IncomingState.
        mConnectivityManagerProxy.setQosSessionBearerType(0);

        ScenarioGeneratorUtils generator = new ScenarioGeneratorUtils();
        generator.addMessages(BasicScenarioTemplates.getNormalRegistrationSequence(true));

        generator.addMessage(new ServerMessage.Builder()
                .setMethodOrCode("INVITE-REGISTER")
                .addBodyContent(
                        ControlProtocolConstants.BODY_TYPE_SDP,
                        "audio_evs_precondition_unsatisfied",
                        VoiceCallSdpTemplate.SDP_AUDIO_EVS_WITH_PRECONDITION)
                .setSdp("audio_evs_precondition_unsatisfied")
                .addConfig(ControlProtocolConstants.CONFIG_AUDIO_QOS_STATUS, "none")
                .addConfig(ControlProtocolConstants.CONFIG_DELAY, MT_INVITE_DELAY_MS)
                .addHeader("Supported", "timer")
                .addHeader("Supported", "100rel")
                .addHeader("Supported", "precondition")
                .build());
        generator.addMessages(">183 | <PRACK-183 | >200");
        generator.addMessage(new ClientMessage.Builder()
                .setMethodOrCode("UPDATE")
                .addConfig(ControlProtocolConstants.CONFIG_DELAY, INVITE_TIMEOUT_MS)
                .build());
        generator.addMessage(new ServerMessage.Builder()
                .setMethodOrCode("480")
                .addConfig(ControlProtocolConstants.CONFIG_DELAY, SERVER_RESPONSE_DELAY_MS)
                .build());

        CountDownLatch terminatedLatch = new CountDownLatch(1);
        AtomicReference<ImsReasonInfo> actualReason = new AtomicReference<>();
        AtomicReference<String> serverFailure = new AtomicReference<>();
        mServerFailureHandler.registerListener(serverFailure::set);
        ExecutorService closeExecutor = Executors.newSingleThreadExecutor();

        try {
            mMmTelFeature.setIncomingCallListener((c, callId, extras) -> {
                ImsCallSessionListener sessionListener = new ImsCallSessionListener() {
                    @Override
                    public void callSessionTerminated(ImsReasonInfo reason) {
                        logi(EarlyUpdateRejectReasonTest.this,
                                "MT pre-alerting early UPDATE 480 -> terminated: " + reason);
                        actualReason.set(reason);
                        terminatedLatch.countDown();
                        closeExecutor.execute(() -> {
                            try {
                                c.close();
                            } catch (RemoteException ignored) {
                            }
                        });
                    }
                };
                new ImsCallSessionWrapper(c, sessionListener);
                return sessionListener;
            });

            mServerControlConnection.sendControlCommand(generator.build().toString());
            performRegistration();

            // Wait for INVITE / 183 / PRACK / 200 to complete in IncomingState, then trigger SRVCC
            // failure recovery to send an early UPDATE while still in IncomingState.
            SingleLatch.delay(MT_PRACK_SETTLE_DELAY_MS);
            triggerSrvccFailure();

            assertTrue(
                    "Timed out waiting for pre-alerting MT call termination",
                    terminatedLatch.await(PRE_ALERT_TERMINATION_TIMEOUT_MS, TimeUnit.MILLISECONDS));
            assertNull("Server failure occurred: " + serverFailure.get(), serverFailure.get());
            ImsReasonInfo reason = actualReason.get();
            assertNotNull("terminated reason should not be null", reason);
            assertEquals(
                    "Unexpected reason code",
                    ImsReasonInfo.CODE_SIP_TEMPRARILY_UNAVAILABLE,
                    reason.getCode());
            assertEquals("Unexpected extra code", 480, reason.getExtraCode());
            SingleLatch.delay(TIMING_MARGIN_MS);
        } finally {
            mMmTelFeature.setIncomingCallListener(null);
            closeExecutor.shutdownNow();
        }
    }

    @Test
    public void mtAlertingCall_earlyUpdateRejectedWith480_reportsTemporarilyUnavailable()
            throws Exception {
        mConnectivityManagerProxy.setQosSessionBearerType(QosSession.TYPE_EPS_BEARER);

        ScenarioGeneratorUtils generator = new ScenarioGeneratorUtils();
        generator.addMessages(BasicScenarioTemplates.getNormalRegistrationSequence(true));

        generator.addMessage(new ServerMessage.Builder()
                .setMethodOrCode("INVITE-REGISTER")
                .addBodyContent(
                        ControlProtocolConstants.BODY_TYPE_SDP,
                        "audio_evs_precondition_satisfied",
                        VoiceCallSdpTemplate.SDP_AUDIO_EVS_WITH_PRECONDITION)
                .setSdp("audio_evs_precondition_satisfied")
                .addConfig(ControlProtocolConstants.CONFIG_AUDIO_QOS_STATUS, "sendrecv")
                .addConfig(ControlProtocolConstants.CONFIG_DELAY, MT_INVITE_DELAY_MS)
                .addHeader("Supported", "timer")
                .addHeader("Supported", "100rel")
                .addHeader("Supported", "precondition")
                .build());
        generator.addMessages(">183 | <PRACK-183 | >200 | >180");
        generator.addMessage(new ClientMessage.Builder()
                .setMethodOrCode("UPDATE")
                .addConfig(ControlProtocolConstants.CONFIG_DELAY, INVITE_TIMEOUT_MS)
                .build());
        generator.addMessage(new ServerMessage.Builder()
                .setMethodOrCode("480")
                .addConfig(ControlProtocolConstants.CONFIG_DELAY, SERVER_RESPONSE_DELAY_MS)
                .build());

        mServerControlConnection.sendControlCommand(generator.build().toString());
        performRegistration();

        mCall.expect().incomingCall();
        triggerSrvccFailure();

        AtomicReference<ImsReasonInfo> actualReason = new AtomicReference<>();
        mCall.expect().terminated(reason -> {
            logi(this, "MT alerting early UPDATE 480 -> terminated: " + reason);
            actualReason.set(reason);
            return true;
        });
        ImsReasonInfo reason = actualReason.get();
        assertNotNull("terminated reason should not be null", reason);
        assertEquals(
                "Unexpected reason code",
                ImsReasonInfo.CODE_SIP_TEMPRARILY_UNAVAILABLE,
                reason.getCode());
        assertEquals("Unexpected extra code", 480, reason.getExtraCode());
        mCall.expectWithin(TIMING_MARGIN_MS).nothing();
    }

    @Test
    public void moAlertingCall_earlyUpdateRejectedWith480_sendsCancelAndReportsUnavailable()
            throws Exception {
        mConnectivityManagerProxy.setQosSessionBearerType(QosSession.TYPE_EPS_BEARER);

        ScenarioGeneratorUtils generator = new ScenarioGeneratorUtils();
        generator.addMessages(BasicScenarioTemplates.getNormalRegistrationSequence(true));

        addMoPreconditionInviteAnd183Prack(generator);
        addExpectedPreconditionUpdate(generator);
        generator.addMessage(new ServerMessage.Builder()
                .setMethodOrCode("200-UPDATE")
                .setSdp(ControlProtocolConstants.SDP_COPY)
                .addConfig(ControlProtocolConstants.CONFIG_DELAY, SERVER_RESPONSE_DELAY_MS)
                .build());
        generator.addMessages("<180-INVITE");
        generator.addMessage(new ClientMessage.Builder()
                .setMethodOrCode("UPDATE")
                .addConfig(ControlProtocolConstants.CONFIG_DELAY, INVITE_TIMEOUT_MS)
                .build());
        generator.addMessage(new ServerMessage.Builder()
                .setMethodOrCode("480")
                .addConfig(ControlProtocolConstants.CONFIG_DELAY, SERVER_RESPONSE_DELAY_MS)
                .build());
        addExpectedCancelAnd487(generator);

        mServerControlConnection.sendControlCommand(generator.build().toString());
        performRegistration();

        mCall.startVoiceCall();
        mCall.expect().progressing(profile -> true);

        triggerSrvccFailure();

        AtomicReference<ImsReasonInfo> actualReason = new AtomicReference<>();
        mCall.expect().terminated(reason -> {
            logi(this, "MO alerting early UPDATE 480 -> terminated: " + reason);
            actualReason.set(reason);
            return true;
        });
        ImsReasonInfo reason = actualReason.get();
        assertNotNull("terminated reason should not be null", reason);
        assertEquals(
                "Unexpected reason code",
                ImsReasonInfo.CODE_SIP_TEMPRARILY_UNAVAILABLE,
                reason.getCode());
        assertEquals("Unexpected extra code", 480, reason.getExtraCode());
        mCall.expectWithin(TIMING_MARGIN_MS).nothing();
    }

    private void triggerSrvccFailure() {
        mMmTelFeature.notifySrvccStarted(new ISrvccStartedCallback.Stub() {
            @Override
            public void onSrvccCallNotified(List<SrvccCall> profiles) {
            }
        });
        mMmTelFeature.notifySrvccFailed();
    }

    private void verifyMoEarlyUpdateRejectMapsToSipReason(
            int sipStatusCode, int expectedReasonCode) throws Exception {
        verifyMoEarlyUpdateRejectMapsToSipReason(
                sipStatusCode, expectedReasonCode, sipStatusCode, null);
    }

    private void verifyMoEarlyUpdateRejectMapsToSipReason(
            int sipStatusCode,
            int expectedReasonCode,
            int expectedExtraCode,
            @Nullable String reasonHeader) throws Exception {
        mConnectivityManagerProxy.setQosSessionBearerType(QosSession.TYPE_EPS_BEARER);

        ScenarioGeneratorUtils generator = new ScenarioGeneratorUtils();
        generator.addMessages(BasicScenarioTemplates.getNormalRegistrationSequence(true));

        addMoPreconditionInviteAnd183Prack(generator);
        addExpectedPreconditionUpdate(generator);
        generator.addMessage(new ServerMessage.Builder()
                .setMethodOrCode(String.valueOf(sipStatusCode))
                .addConfig(ControlProtocolConstants.CONFIG_DELAY, SERVER_RESPONSE_DELAY_MS)
                .ifTrue(reasonHeader != null, builder -> builder.setHeader("Reason", reasonHeader))
                .build());
        addExpectedCancelAnd487(generator);

        mServerControlConnection.sendControlCommand(generator.build().toString());
        performRegistration();

        mCall.startVoiceCall();
        AtomicReference<ImsReasonInfo> actualReason = new AtomicReference<>();
        mCall.expect().initiatingFailed(reason -> {
            logi(this, "Early UPDATE rejected with " + sipStatusCode
                    + " -> initiatingFailed: " + reason);
            actualReason.set(reason);
            return true;
        });
        ImsReasonInfo reason = actualReason.get();
        assertNotNull("initiatingFailed reason should not be null", reason);
        assertEquals("Unexpected reason code", expectedReasonCode, reason.getCode());
        assertEquals("Unexpected extra code", expectedExtraCode, reason.getExtraCode());
        mCall.expectWithin(TIMING_MARGIN_MS).nothing();
    }

    private void addMoPreconditionInvite(@NonNull ScenarioGeneratorUtils generator) {
        generator.addMessage(new ClientMessage.Builder()
                .setMethodOrCode("INVITE")
                .addConfig(ControlProtocolConstants.CONFIG_DELAY, INVITE_TIMEOUT_MS)
                .addRuleSet(new RuleSet.Builder("INVITE with precondition")
                        .addRule(new Rule.RuleBuilder(ControlProtocolConstants.RULE_CATEGORY_BODY)
                                .addContainRule("a=curr:qos local none")
                                .addContainRule("a=curr:qos remote none")
                                .build())
                        .build())
                .addRuleSet(new RuleSet.Builder("Supported precondition")
                        .addRule(new Rule.RuleBuilder("Supported")
                                .addContainRule("precondition")
                                .build())
                        .build())
                .build());
    }

    private void addMoPreconditionInviteAnd183Prack(@NonNull ScenarioGeneratorUtils generator) {
        addMoPreconditionInvite(generator);
        generator.addMessages("<100-INVITE");
        generator.addMessage(new ServerMessage.Builder()
                .setMethodOrCode("183-INVITE")
                .setSdp(ControlProtocolConstants.SDP_COPY)
                .addConfig(ControlProtocolConstants.CONFIG_DELAY, SERVER_RESPONSE_DELAY_MS)
                .addConfig(ControlProtocolConstants.CONFIG_REQUIRE_PRECONDITION, "true")
                .addConfig(ControlProtocolConstants.CONFIG_REQUIRE_100REL, "true")
                .addHeader("Supported", "100rel")
                .build());
        generator.addMessages(">PRACK | <200-PRACK");
    }

    private void addExpectedPreconditionUpdate(@NonNull ScenarioGeneratorUtils generator) {
        generator.addMessage(new ClientMessage.Builder()
                .setMethodOrCode("UPDATE")
                .addRuleSet(new RuleSet.Builder("UPDATE with confirmation")
                        .addRule(new Rule.RuleBuilder(ControlProtocolConstants.RULE_CATEGORY_BODY)
                                .addContainRule("a=curr:qos local sendrecv")
                                .build())
                        .build())
                .build());
    }

    private void addExpectedCancelAnd487(@NonNull ScenarioGeneratorUtils generator) {
        generator.addMessage(new ClientMessage.Builder()
                .setMethodOrCode("CANCEL")
                .addRuleSet(new RuleSet.Builder("CANCEL for INVITE")
                        .addRule(new Rule.RuleBuilder("CSeq")
                                .addContainRule("CANCEL")
                                .build())
                        .build())
                .build());
        generator.addMessages("<200-CANCEL | <487-INVITE | >ACK");
    }
}

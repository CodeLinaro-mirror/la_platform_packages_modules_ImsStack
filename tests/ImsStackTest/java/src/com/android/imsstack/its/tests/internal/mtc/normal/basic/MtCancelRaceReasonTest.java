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
import static org.junit.Assert.fail;

import android.net.QosSession;
import android.os.RemoteException;
import android.telephony.CarrierConfigManager;
import android.telephony.ims.ImsCallProfile;
import android.telephony.ims.ImsReasonInfo;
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
import com.android.imsstack.its.servercontrol.ServerFailureHandler.ServerFailureListener;
import com.android.imsstack.its.servercontrol.ServerMessage;
import com.android.imsstack.its.tests.call.CallTestBase;
import com.android.imsstack.its.util.SingleLatch;
import com.android.imsstack.its.util.bodyhelper.VoiceCallSdpTemplate;

import org.junit.After;
import org.junit.Before;
import org.junit.Test;
import org.junit.runner.RunWith;

import java.util.ArrayList;
import java.util.Collections;
import java.util.List;
import java.util.Objects;
import java.util.concurrent.CopyOnWriteArrayList;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.atomic.AtomicBoolean;
import java.util.concurrent.atomic.AtomicReference;

/**
 * ITS integration tests verifying that when an incoming MT call races with a remote SIP CANCEL
 * (immediately after 100 Trying, during precondition PRACK/UPDATE, or racing with user accept
 * after 180 Ringing), the call never reports {@link ImsReasonInfo#CODE_REJECT_INTERNAL_ERROR}
 * (1612) and always reports the {@link ImsReasonInfo} corresponding to the SIP CANCEL Reason
 * header.
 */
@RunWith(AndroidTestingRunner.class)
@TestableLooper.RunWithLooper
public class MtCancelRaceReasonTest extends CallTestBase {
    private static final int TIMING_MARGIN_MS = 1000;
    private static final int TARGET_ITERATIONS = 30;
    private static final int CALLS_PER_BATCH = 15;
    private static final int MAX_BATCHES = 2;
    private static final int BATCH_INVITE_DELAY_MS = 200;
    private static final int BATCH_PROGRESS_TIMEOUT_MS = 1500;
    private static final int BATCH_RESET_DELAY_MS = 200;
    private static final int SINGLE_INVITE_DELAY_MS = 300;
    private static final int EARLY_UPDATE_DELAY_MS = 10;
    private static final int CANCEL_AFTER_180_DELAY_MS = 5;
    private static final int ACCEPT_RACE_DELAY_MS = 25;
    private static final int QOS_AVAILABLE_DELAY_MS = 320;
    private static final int CALL_EVENT_TIMEOUT_MS = 5000;
    private static final int PRE_ALERT_TERMINATION_TIMEOUT_MS = 8000;
    private static final int POST_TERMINATION_DELAY_MS = 300;

    // In IncomingState, SessionTerminated delegates to TerminationHandler, which maps remote
    // Q.850 terminations to ISession::TERMINATION_REASON_REMOTE_ACTION (2).
    private static final int TERMINATION_REASON_REMOTE_ACTION = 2;

    private static final String REASON_SIP_500 =
            "SIP;cause=500;text=\"Originator canceled;Canceled(t)\"";
    private static final String REASON_Q850_18 =
            "Q.850;cause=18;text=\"No user responding\"";
    private static final String REASON_Q850_16 =
            "Q.850;cause=16;text=\"Normal call clearing\"";
    private static final String REASON_SIP_200 =
            "SIP;cause=200;text=\"Call completed elsewhere\"";

    private final AtomicReference<String> mServerFailureDetail = new AtomicReference<>();
    private final CopyOnWriteArrayList<CountDownLatch> mActiveLatches =
            new CopyOnWriteArrayList<>();
    private final ServerFailureListener mServerFailureListener = this::onServerFailure;

    @Before
    public void setUp() throws Exception {
        initTestEnvironment();
    }

    @After
    public void tearDown() throws Exception {
        cleanupTestEnvironment();
    }

    private void initTestEnvironment() throws Exception {
        mServerFailureDetail.set(null);
        mActiveLatches.clear();

        setEnablerStoppable(false);
        setUpBase(SLOT0);
        setUpCallTest();

        mMmTelFeature = Objects.requireNonNull(mImsServiceConnector.getMmTelFeature());
        createControlConnection();
        mServerFailureHandler.registerListener(mServerFailureListener);
        turnOffQosAndPrecondition();
    }

    private void cleanupTestEnvironment() throws Exception {
        mServerFailureHandler.unregisterListener(mServerFailureListener);
        if (mServerControlConnection != null) {
            mServerControlConnection.disconnect();
        }
        tearDownBase(SLOT0);
        tearDownCallTest();
        mConnectivityManagerProxy.setQosSessionBearerType(0);
    }

    private void onServerFailure(@Nullable String failureDetail) {
        String detail = (failureDetail != null) ? failureDetail : "Unknown TISS server failure";
        mServerFailureDetail.compareAndSet(null, detail);
        for (CountDownLatch latch : mActiveLatches) {
            while (latch.getCount() > 0) {
                latch.countDown();
            }
        }
    }

    private void assertNoServerFailure() {
        String failureDetail = mServerFailureDetail.get();
        if (failureDetail != null) {
            fail("TISS server failure: " + failureDetail);
        }
    }

    private void awaitLatchOrFail(
            @NonNull CountDownLatch latch, long timeoutMs, @NonNull String timeoutMessage)
            throws InterruptedException {
        mActiveLatches.add(latch);
        try {
            assertNoServerFailure();
            boolean completed = latch.await(timeoutMs, TimeUnit.MILLISECONDS);
            assertNoServerFailure();
            assertTrue(timeoutMessage, completed);
        } finally {
            mActiveLatches.remove(latch);
        }
    }

    /**
     * Verifies across 30 consecutive MT call iterations that when 100 Trying is sent immediately
     * (sip_timer_100_trying_millis_int = 0) and SIP CANCEL arrives with 0ms delay, the call never
     * terminates with CODE_REJECT_INTERNAL_ERROR (1612) and always reports the ImsReasonInfo
     * mapped from the CANCEL Reason header.
     */
    @Test
    public void mtCall_cancelImmediatelyAfter100Trying30Iterations_neverReportsInternalError()
            throws Exception {
        final String[] reasonHeaders = new String[] {
            REASON_SIP_500,
            REASON_Q850_18,
            REASON_SIP_200
        };
        final List<ImsReasonInfo> completedResults = new ArrayList<>();
        final List<String> completedExpectedHeaders = new ArrayList<>();
        final ExecutorService closeExecutor = Executors.newSingleThreadExecutor();

        try {
            for (int batch = 0; batch < MAX_BATCHES; batch++) {
                if (batch > 0) {
                    cleanupTestEnvironment();
                    initTestEnvironment();
                }
                configureReasonHeaderAnd100Trying();

                int batchSize = CALLS_PER_BATCH;
                int startIdx = completedResults.size();
                List<String> batchExpectedHeaders = new ArrayList<>(batchSize);

                ScenarioGeneratorUtils generator = new ScenarioGeneratorUtils();
                generator.addMessages(BasicScenarioTemplates.getNormalRegistrationSequence(true));

                for (int i = 0; i < batchSize; i++) {
                    String reasonHeader = reasonHeaders[(startIdx + i) % reasonHeaders.length];
                    batchExpectedHeaders.add(reasonHeader);
                    generator.addMessage(new ServerMessage.Builder()
                            .setMethodOrCode("INVITE-REGISTER")
                            .ifTrue(i == 0, builder -> builder.addBodyContent(
                                    ControlProtocolConstants.BODY_TYPE_SDP,
                                    "audio_evs_without_precondition",
                                    VoiceCallSdpTemplate.SDP_AUDIO_EVS))
                            .setSdp("audio_evs_without_precondition")
                            .addConfig(
                                    ControlProtocolConstants.CONFIG_DELAY,
                                    String.valueOf(BATCH_INVITE_DELAY_MS))
                            .addHeader("Supported", "timer")
                            .addHeader("Supported", "100rel")
                            .build());
                    generator.addMessage(new ClientMessage.Builder()
                            .setMethodOrCode("100")
                            .build());
                    generator.addMessage(new ServerMessage.Builder()
                            .setMethodOrCode("CANCEL-100")
                            .setHeader("Reason", reasonHeader)
                            .build());
                    generator.addMessages(">200 | >487 | <ACK-487");
                }

                List<ImsReasonInfo> batchResults =
                        Collections.synchronizedList(new ArrayList<>(batchSize));
                CountDownLatch batchLatch = new CountDownLatch(batchSize);
                AtomicBoolean batchActive = new AtomicBoolean(true);
                mActiveLatches.add(batchLatch);
                try {
                    registerIncomingTerminationCollector(
                            batchResults,
                            batchExpectedHeaders,
                            startIdx,
                            batchLatch,
                            batchActive,
                            closeExecutor);

                    mServerControlConnection.sendControlCommand(generator.build().toString());
                    performRegistration();

                    int prevSize = 0;
                    while (batchLatch.getCount() > 0) {
                        if (batchLatch.await(BATCH_PROGRESS_TIMEOUT_MS, TimeUnit.MILLISECONDS)) {
                            break;
                        }
                        assertNoServerFailure();
                        int currSize = batchResults.size();
                        if (currSize == prevSize) {
                            fail("Batch " + (batch + 1) + " timed out at "
                                    + (startIdx + currSize) + "/" + TARGET_ITERATIONS);
                        }
                        prevSize = currSize;
                    }
                } finally {
                    batchActive.set(false);
                    mActiveLatches.remove(batchLatch);
                    mMmTelFeature.setIncomingCallListener(null);
                }

                assertNoServerFailure();
                SingleLatch.delay(BATCH_RESET_DELAY_MS);
                assertNoServerFailure();
                assertEquals(
                        "Unexpected completed call count in batch " + (batch + 1),
                        batchSize,
                        batchResults.size());

                synchronized (batchResults) {
                    for (int i = 0; i < batchSize; i++) {
                        completedResults.add(batchResults.get(i));
                        completedExpectedHeaders.add(batchExpectedHeaders.get(i));
                    }
                }
            }
        } finally {
            mMmTelFeature.setIncomingCallListener(null);
            closeExecutor.shutdownNow();
        }

        assertEquals(
                "Expected all 30 iterations to complete across " + MAX_BATCHES + " batches",
                TARGET_ITERATIONS,
                completedResults.size());

        for (int i = 0; i < completedResults.size(); i++) {
            ImsReasonInfo reason = completedResults.get(i);
            String expectedHeader = completedExpectedHeaders.get(i);
            assertNotNull("ImsReasonInfo at iteration " + (i + 1) + " must not be null", reason);
            assertReasonMatchesHeader(i + 1, expectedHeader, reason);
        }

        logi(this, "=== 30-Iteration 100 Trying CANCEL Race Summary === total="
                + completedResults.size());
    }

    /**
     * Verifies that when the user accepts an incoming MT call right as SIP CANCEL (with Q.850
     * cause=16) arrives after 180 Ringing, the call never reports CODE_REJECT_INTERNAL_ERROR
     * (1612) and terminates with CODE_USER_TERMINATED_BY_REMOTE (510).
     */
    @Test
    public void mtCall_acceptRacingWithCancelAfter180Ringing_q850Cause16_reportsRemoteTerminated()
            throws Exception {
        ImsReasonInfo reason = executeAcceptRacingWithCancelAfter180Ringing(REASON_Q850_16);
        assertEquals(
                "Unexpected reason code",
                ImsReasonInfo.CODE_USER_TERMINATED_BY_REMOTE,
                reason.getCode());
        assertEquals("Unexpected extra code", 16, reason.getExtraCode());
        assertNotNull(reason.getExtraMessage());
        assertTrue(reason.getExtraMessage().contains("Normal call clearing"));
    }

    /**
     * Verifies that when the user accepts an incoming MT call right as SIP CANCEL (with SIP
     * cause=200 "Call completed elsewhere") arrives after 180 Ringing, the call never reports
     * CODE_REJECT_INTERNAL_ERROR (1612) and terminates with CODE_ANSWERED_ELSEWHERE (1014).
     */
    @Test
    public void mtCall_acceptRacingWithCancelAfter180Ringing_sipCause200_reportsReasonHeader()
            throws Exception {
        ImsReasonInfo reason = executeAcceptRacingWithCancelAfter180Ringing(REASON_SIP_200);
        assertEquals(
                "Unexpected reason code",
                ImsReasonInfo.CODE_ANSWERED_ELSEWHERE,
                reason.getCode());
        assertEquals("Unexpected extra code", 200, reason.getExtraCode());
        assertNotNull(reason.getExtraMessage());
        assertTrue(reason.getExtraMessage().contains("Call completed elsewhere"));
    }

    /**
     * Verifies end-to-end pre-alert CANCEL handling during 200 OK (PRACK) in MT precondition
     * negotiation before user alerting: when SIP CANCEL arrives immediately after 200 OK to PRACK,
     * the call never reports CODE_REJECT_INTERNAL_ERROR (1612) and terminates with the Reason
     * header's ImsReasonInfo.
     */
    @Test
    public void mtCall_preconditionCancelAfter200Prack_reportsReasonHeaderNotInternalError()
            throws Exception {
        configureReasonHeaderAnd100Trying();
        configurePreconditionOnDedicatedBearer();

        ScenarioGeneratorUtils generator = new ScenarioGeneratorUtils();
        generator.addMessages(BasicScenarioTemplates.getNormalRegistrationSequence(true));
        addPreconditionInvite(generator);
        generator.addMessages(">100");
        generator.addMessage(new ClientMessage.Builder()
                .setMethodOrCode("183")
                .addConfig(ControlProtocolConstants.CONFIG_DELAY, String.valueOf(TIMING_MARGIN_MS))
                .addRuleSet(new RuleSet.Builder("183 with precondition")
                        .addRule(new Rule.RuleBuilder(ControlProtocolConstants.RULE_CATEGORY_BODY)
                                .addContainRule("a=curr:qos local none")
                                .build())
                        .build())
                .addRuleSet(new RuleSet.Builder("Require precondition")
                        .addRule(new Rule.RuleBuilder("Require")
                                .addContainRule("precondition")
                                .build())
                        .build())
                .build());
        generator.addMessages("<PRACK-183 | >200");
        generator.addMessage(new ServerMessage.Builder()
                .setMethodOrCode("CANCEL-200")
                .addConfig(ControlProtocolConstants.CONFIG_DELAY, "0")
                .setHeader("Reason", REASON_Q850_16)
                .build());
        generator.addMessages(">200 | >487 | <ACK-487");

        ImsReasonInfo reason = executeSinglePreAlertCancelScenario(generator, false);
        assertEquals(
                "Unexpected reason code",
                ImsReasonInfo.CODE_USER_TERMINATED_BY_REMOTE,
                reason.getCode());
        assertEquals(
                "Unexpected extra code",
                TERMINATION_REASON_REMOTE_ACTION,
                reason.getExtraCode());
        assertNotNull(reason.getExtraMessage());
        assertTrue(reason.getExtraMessage().contains("Normal call clearing"));
    }

    /**
     * Verifies end-to-end pre-alert CANCEL handling during 200 OK (UPDATE) and QoS reservation in
     * MT precondition negotiation before user alerting: when SIP CANCEL arrives immediately after
     * 200 OK to early UPDATE while QoS reservation is notified around the 200 OK (UPDATE) /
     * CANCEL-200 window, the call never reports CODE_REJECT_INTERNAL_ERROR (1612) and terminates
     * with the Reason header's ImsReasonInfo.
     */
    @Test
    public void mtCall_preconditionCancelAfterEarlyUpdate_reportsReasonHeaderNotInternalError()
            throws Exception {
        configureReasonHeaderAnd100Trying();
        configurePreconditionOnDedicatedBearer();

        ScenarioGeneratorUtils generator = new ScenarioGeneratorUtils();
        generator.addMessages(BasicScenarioTemplates.getNormalRegistrationSequence(true));
        addPreconditionInvite(generator);
        generator.addMessages(">100");
        generator.addMessage(new ClientMessage.Builder()
                .setMethodOrCode("183")
                .addConfig(ControlProtocolConstants.CONFIG_DELAY, String.valueOf(TIMING_MARGIN_MS))
                .addRuleSet(new RuleSet.Builder("183 with precondition")
                        .addRule(new Rule.RuleBuilder(ControlProtocolConstants.RULE_CATEGORY_BODY)
                                .addContainRule("a=curr:qos local none")
                                .addContainRule("a=conf:qos remote sendrecv")
                                .build())
                        .build())
                .build());
        generator.addMessages("<PRACK-183 | >200");
        generator.addMessage(new ServerMessage.Builder()
                .setMethodOrCode("UPDATE-183")
                .setSdp(ControlProtocolConstants.SDP_COPY)
                .addConfig(
                        ControlProtocolConstants.CONFIG_DELAY,
                        String.valueOf(EARLY_UPDATE_DELAY_MS))
                .addConfig(ControlProtocolConstants.CONFIG_REQUIRE_PRECONDITION, "true")
                .addConfig(ControlProtocolConstants.CONFIG_AUDIO_QOS_STATUS, "sendrecv")
                .addHeader("Supported", "precondition")
                .build());
        generator.addMessage(new ClientMessage.Builder()
                .setMethodOrCode("200")
                .addConfig(ControlProtocolConstants.CONFIG_DELAY, String.valueOf(TIMING_MARGIN_MS))
                .addRuleSet(new RuleSet.Builder("200 for UPDATE")
                        .addRule(new Rule.RuleBuilder("CSeq")
                                .addContainRule("UPDATE")
                                .build())
                        .build())
                .build());
        generator.addMessage(new ServerMessage.Builder()
                .setMethodOrCode("CANCEL-200")
                .addConfig(ControlProtocolConstants.CONFIG_DELAY, "0")
                .setHeader("Reason", REASON_SIP_500)
                .build());
        generator.addMessages(">200 | >487 | <ACK-487");

        ImsReasonInfo reason = executeSinglePreAlertCancelScenario(generator, true);
        assertEquals(
                "Unexpected reason code",
                ImsReasonInfo.CODE_SIP_SERVER_ERROR,
                reason.getCode());
        assertEquals("Unexpected extra code", 500, reason.getExtraCode());
        assertNotNull(reason.getExtraMessage());
        assertTrue(reason.getExtraMessage().contains("Originator canceled;Canceled(t)"));
    }

    private void configureReasonHeaderAnd100Trying() {
        mConfig.putInt(CarrierConfig.Ims.KEY_SIP_TIMER_100_TRYING_MILLIS_INT, 0);
        mConfig.putBoolean(CarrierConfigManager.ImsVoice.KEY_PRACK_SUPPORTED_FOR_18X_BOOL, true);
        mConfig.putBoolean(
                CarrierConfig.ImsVoice.KEY_USE_CAUSE_CODE_TO_DETERMINE_CANCEL_REASON_BOOL, true);
        mConfig.putBoolean(
                CarrierConfig.ImsVoice.KEY_ENRICH_CALLREASONINFO_WITH_REASON_HEADER_BOOL, true);
    }

    private void configurePreconditionOnDedicatedBearer() {
        mConfig.putBoolean(
                CarrierConfigManager.ImsVoice.KEY_VOICE_QOS_PRECONDITION_SUPPORTED_BOOL, true);
        mConfig.putBoolean(
                CarrierConfig.ImsVoice.KEY_WAIT_QOS_FOR_INCOMING_INVITE_WITHOUT_PRECONDITION_BOOL,
                true);
        mConfig.putBoolean(
                CarrierConfigManager.ImsVoice.KEY_VOICE_ON_DEFAULT_BEARER_SUPPORTED_BOOL, false);
    }

    private void addPreconditionInvite(@NonNull ScenarioGeneratorUtils generator) {
        generator.addMessage(new ServerMessage.Builder()
                .setMethodOrCode("INVITE-REGISTER")
                .addBodyContent(ControlProtocolConstants.BODY_TYPE_SDP,
                        "audio_evs_with_precondition",
                        VoiceCallSdpTemplate.SDP_AUDIO_EVS_WITH_PRECONDITION)
                .setSdp("audio_evs_with_precondition")
                .addConfig(
                        ControlProtocolConstants.CONFIG_DELAY,
                        String.valueOf(SINGLE_INVITE_DELAY_MS))
                .addConfig(ControlProtocolConstants.CONFIG_REQUIRE_100REL, "true")
                .addConfig(ControlProtocolConstants.CONFIG_REQUIRE_PRECONDITION, "false")
                .addConfig(ControlProtocolConstants.CONFIG_AUDIO_QOS_STATUS, "none")
                .addHeader("Supported", "precondition")
                .build());
    }

    private void registerIncomingTerminationCollector(
            @NonNull List<ImsReasonInfo> batchResults,
            @NonNull List<String> batchExpectedHeaders,
            int startIdx,
            @NonNull CountDownLatch batchLatch,
            @NonNull AtomicBoolean batchActive,
            @NonNull ExecutorService closeExecutor) {
        mMmTelFeature.setIncomingCallListener((c, callId, extras) -> {
            ImsCallSessionListener sessionListener = new ImsCallSessionListener() {
                @Override
                public void callSessionTerminated(ImsReasonInfo reason) {
                    recordOutcome(reason);
                }

                @Override
                public void callSessionInitiatingFailed(ImsReasonInfo reason) {
                    recordOutcome(reason);
                }

                private void recordOutcome(ImsReasonInfo reason) {
                    if (!batchActive.get()) {
                        return;
                    }
                    int batchIdx;
                    String header;
                    synchronized (batchResults) {
                        batchIdx = batchResults.size();
                        if (batchIdx >= batchExpectedHeaders.size()) {
                            return;
                        }
                        header = batchExpectedHeaders.get(batchIdx);
                        batchResults.add(reason);
                    }
                    logi(MtCancelRaceReasonTest.this, String.format(
                            "Iter #%02d (%s) -> code=%d, extraCode=%d, extraMessage=%s",
                            startIdx + batchIdx + 1, header, reason.getCode(),
                            reason.getExtraCode(), reason.getExtraMessage()));
                    batchLatch.countDown();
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
    }

    private void assertReasonMatchesHeader(
            int iteration, @NonNull String reasonHeader, @NonNull ImsReasonInfo reason) {
        if (REASON_SIP_500.equals(reasonHeader)) {
            assertEquals(
                    "Iteration #" + iteration + " unexpected reason code",
                    ImsReasonInfo.CODE_SIP_SERVER_ERROR,
                    reason.getCode());
            assertEquals(
                    "Iteration #" + iteration + " unexpected extra code",
                    500,
                    reason.getExtraCode());
            assertNotNull(reason.getExtraMessage());
            assertTrue(reason.getExtraMessage().contains("Originator canceled;Canceled(t)"));
        } else if (REASON_Q850_18.equals(reasonHeader)) {
            assertEquals(
                    "Iteration #" + iteration + " unexpected reason code",
                    ImsReasonInfo.CODE_USER_TERMINATED_BY_REMOTE,
                    reason.getCode());
            assertEquals(
                    "Iteration #" + iteration + " unexpected extra code",
                    18,
                    reason.getExtraCode());
            assertNotNull(reason.getExtraMessage());
            assertTrue(reason.getExtraMessage().contains("No user responding"));
        } else if (REASON_SIP_200.equals(reasonHeader)) {
            assertEquals(
                    "Iteration #" + iteration + " unexpected reason code",
                    ImsReasonInfo.CODE_ANSWERED_ELSEWHERE,
                    reason.getCode());
            assertEquals(
                    "Iteration #" + iteration + " unexpected extra code",
                    200,
                    reason.getExtraCode());
            assertNotNull(reason.getExtraMessage());
            assertTrue(reason.getExtraMessage().contains("Call completed elsewhere"));
        } else {
            fail("Unexpected reasonHeader: " + reasonHeader);
        }
    }

    @NonNull
    private ImsReasonInfo executeAcceptRacingWithCancelAfter180Ringing(
            @NonNull String reasonHeader) throws Exception {
        configureReasonHeaderAnd100Trying();

        ScenarioGeneratorUtils generator = new ScenarioGeneratorUtils();
        generator.addMessages(BasicScenarioTemplates.getNormalRegistrationSequence(true));

        generator.addMessage(new ServerMessage.Builder()
                .setMethodOrCode("INVITE-REGISTER")
                .addBodyContent(ControlProtocolConstants.BODY_TYPE_SDP,
                        "audio_evs_without_precondition",
                        VoiceCallSdpTemplate.SDP_AUDIO_EVS)
                .setSdp("audio_evs_without_precondition")
                .addConfig(
                        ControlProtocolConstants.CONFIG_DELAY,
                        String.valueOf(SINGLE_INVITE_DELAY_MS))
                .addHeader("Supported", "timer")
                .addHeader("Supported", "100rel")
                .build());
        generator.addMessages(">100 | >183 | <PRACK-183 | >200 | >180");
        generator.addMessage(new ServerMessage.Builder()
                .setMethodOrCode("CANCEL-180")
                .addConfig(
                        ControlProtocolConstants.CONFIG_DELAY,
                        String.valueOf(CANCEL_AFTER_180_DELAY_MS))
                .setHeader("Reason", reasonHeader)
                .build());
        generator.addMessages(">200 | >487 | <ACK-487");

        // Use explicit latches (backed by mServerFailureHandler) rather than TestCall.expect()
        // because TestCall.expect().terminated() clears mEventRecords and would miss a
        // callSessionTerminated callback arriving during SingleLatch.delay(ACCEPT_RACE_DELAY_MS).
        CountDownLatch incomingLatch = new CountDownLatch(1);
        CountDownLatch terminatedLatch = new CountDownLatch(1);
        AtomicReference<ImsCallSessionWrapper> wrapperRef = new AtomicReference<>();
        AtomicReference<ImsReasonInfo> reasonRef = new AtomicReference<>();
        ExecutorService closeExecutor = Executors.newSingleThreadExecutor();

        try {
            mMmTelFeature.setIncomingCallListener((c, callId, extras) -> {
                ImsCallSessionListener sessionListener = new ImsCallSessionListener() {
                    @Override
                    public void callSessionTerminated(ImsReasonInfo reason) {
                        logi(MtCancelRaceReasonTest.this,
                                "Accept race terminated -> code=" + reason.getCode()
                                        + ", extraCode=" + reason.getExtraCode()
                                        + ", extraMessage=" + reason.getExtraMessage());
                        reasonRef.set(reason);
                        terminatedLatch.countDown();
                        closeExecutor.execute(() -> {
                            try {
                                c.close();
                            } catch (RemoteException ignored) {
                            }
                        });
                    }
                };
                wrapperRef.set(new ImsCallSessionWrapper(c, sessionListener));
                incomingLatch.countDown();
                return sessionListener;
            });

            mServerControlConnection.sendControlCommand(generator.build().toString());
            performRegistration();

            awaitLatchOrFail(
                    incomingLatch, CALL_EVENT_TIMEOUT_MS, "Timed out waiting for incoming call");
            // Allow CANCEL-180 to arrive at the native SIP engine so accept() races with the
            // already-terminating/terminated session.
            SingleLatch.delay(ACCEPT_RACE_DELAY_MS);
            ImsCallSessionWrapper wrapper = wrapperRef.get();
            assertNotNull(wrapper);
            wrapper.accept(ImsCallProfile.CALL_TYPE_VOICE, null);

            awaitLatchOrFail(
                    terminatedLatch,
                    CALL_EVENT_TIMEOUT_MS,
                    "Timed out waiting for call termination");
            SingleLatch.delay(POST_TERMINATION_DELAY_MS);
            assertNoServerFailure();
            ImsReasonInfo result = reasonRef.get();
            assertNotNull(result);
            return result;
        } finally {
            mMmTelFeature.setIncomingCallListener(null);
            closeExecutor.shutdownNow();
        }
    }

    @NonNull
    private ImsReasonInfo executeSinglePreAlertCancelScenario(
            @NonNull ScenarioGeneratorUtils generator, boolean notifyQosAvailable)
            throws Exception {
        // Use an explicit latch (backed by mServerFailureHandler) because pre-alerting CANCEL
        // sets mImmediateCallEndReason and triggers callSessionTerminated immediately upon
        // onIncomingCall return, which can race with TestCall.expect().terminated()'s reset.
        CountDownLatch terminatedLatch = new CountDownLatch(1);
        AtomicReference<ImsReasonInfo> reasonRef = new AtomicReference<>();
        ExecutorService closeExecutor = Executors.newSingleThreadExecutor();

        try {
            mMmTelFeature.setIncomingCallListener((c, callId, extras) -> {
                ImsCallSessionListener sessionListener = new ImsCallSessionListener() {
                    @Override
                    public void callSessionTerminated(ImsReasonInfo reason) {
                        logi(MtCancelRaceReasonTest.this,
                                "Pre-alert CANCEL terminated -> code=" + reason.getCode()
                                        + ", extraCode=" + reason.getExtraCode()
                                        + ", extraMessage=" + reason.getExtraMessage());
                        reasonRef.set(reason);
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

            if (notifyQosAvailable) {
                SingleLatch.delay(QOS_AVAILABLE_DELAY_MS);
                mConnectivityManagerProxy.setQosSessionBearerType(QosSession.TYPE_EPS_BEARER);
                mConnectivityManagerProxy.notifyQosSessionAvailable();
            }

            awaitLatchOrFail(
                    terminatedLatch,
                    PRE_ALERT_TERMINATION_TIMEOUT_MS,
                    "Timed out waiting for pre-alert CANCEL termination");
            SingleLatch.delay(POST_TERMINATION_DELAY_MS);
            assertNoServerFailure();
            ImsReasonInfo result = reasonRef.get();
            assertNotNull(result);
            return result;
        } finally {
            mMmTelFeature.setIncomingCallListener(null);
            closeExecutor.shutdownNow();
        }
    }
}

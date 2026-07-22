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

package com.android.imsstack.its.tests.internal.mtc.emergency.nonuedetectable;

import static com.android.imsstack.its.base.TestConstants.SLOT0;

import android.telephony.ims.ImsCallProfile;
import android.telephony.ims.ImsReasonInfo;
import android.testing.AndroidTestingRunner;
import android.testing.TestableLooper;

import androidx.annotation.NonNull;

import com.android.imsstack.core.config.CarrierConfig;
import com.android.imsstack.enabler.mtc.CallReasonInfo;
import com.android.imsstack.its.servercontrol.ControlProtocolConstants;
import com.android.imsstack.its.servercontrol.ScenarioGeneratorUtils;
import com.android.imsstack.its.servercontrol.ServerMessage;
import com.android.imsstack.its.tests.call.CallTestBase;
import com.android.imsstack.its.tests.call.TestCall;
import com.android.imsstack.its.util.bodyhelper.Emergency3gppBodyTemplate;

import org.junit.After;
import org.junit.Before;
import org.junit.Test;
import org.junit.runner.RunWith;

import java.util.Objects;
import java.util.function.Predicate;

@RunWith(AndroidTestingRunner.class)
@TestableLooper.RunWithLooper
public class NonUeDetectableEmergencyCallTest extends CallTestBase {
    private static final String DEFAULT_NORMAL_NUMBER = "123456789";
    private static final String DEFAULT_PCSCF_URI = "sip:pcscf.ims.example.com";
    private static final String DEFAULT_PATH_HEADER = DEFAULT_PCSCF_URI + ";lr";
    private static final String DEFAULT_PAI_HEADER = DEFAULT_PCSCF_URI;
    private static final String MISMATCHED_PAI_HEADER = "sip:mismatched.ims.example.com";

    private TestCall mCall;

    @Before
    public void setUp() throws Exception {
        setEnablerStoppable(false);
        setUpBase(SLOT0);
        setUpCallTest();

        mMmTelFeature = Objects.requireNonNull(mImsServiceConnector.getMmTelFeature());
        mCall = new TestCall(mMmTelFeature);
        createControlConnection(mCall);
        turnOffQosAndPrecondition();
    }

    @After
    public void tearDown() throws Exception {
        writeTestConfig(SLOT0, null);
        mServerControlConnection.disconnect();
        tearDownBase(SLOT0);
        tearDownCallTest();
        mConnectivityManagerProxy.setQosSessionBearerType(0);
    }

    /**
     * Given that a normal voice call is initiated to a non-emergency number.
     * When the network responds with a 380 Alternative Service containing a generic sos URN.
     * Then the call session initiation should fail with reason
     * CODE_SIP_ALTERNATE_EMERGENCY_CALL and extra code EXTRA_CODE_EMERGENCYSERVICE_GENERIC.
     */
    @Test
    public void
        placedNormalCall_genericUrn_initiatingFailedWithAlternateEmergencyGeneric()
            throws Exception {
        // 1. Complete the normal registration process.
        // 2. Initiate a normal voice call.
        // 3. Verify that the network responds with a 380 Alternative Service containing
        //    Contact "urn:service:sos", matching PAI header, and emergency XML body.
        // 4. Verify that the call session initiation fails with reason
        //    CODE_SIP_ALTERNATE_EMERGENCY_CALL and extra code
        //    EXTRA_CODE_EMERGENCYSERVICE_GENERIC.
        runNonUeDetectableEmergencyTest("urn:service:sos", DEFAULT_PAI_HEADER,
                Emergency3gppBodyTemplate.XML_BODY_EMERGENCY,
                reason -> reason.getCode() == ImsReasonInfo.CODE_SIP_ALTERNATE_EMERGENCY_CALL
                        && reason.getExtraCode()
                                == CallReasonInfo.EXTRA_CODE_EMERGENCYSERVICE_GENERIC);
    }

    /**
     * Given that a normal voice call is initiated to a non-emergency number.
     * When the network responds with a 380 Alternative Service containing a police URN.
     * Then the call session initiation should fail with reason
     * CODE_SIP_ALTERNATE_EMERGENCY_CALL and extra code EXTRA_CODE_EMERGENCYSERVICE_POLICE.
     */
    @Test
    public void
        placedNormalCall_policeUrn_initiatingFailedWithAlternateEmergencyPolice()
            throws Exception {
        // 1. Complete the normal registration process.
        // 2. Initiate a normal voice call.
        // 3. Verify that the network responds with a 380 Alternative Service containing
        //    Contact "urn:service:sos.police", matching PAI header, and emergency XML body.
        // 4. Verify that the call session initiation fails with reason
        //    CODE_SIP_ALTERNATE_EMERGENCY_CALL and extra code
        //    EXTRA_CODE_EMERGENCYSERVICE_POLICE.
        runNonUeDetectableEmergencyTest("urn:service:sos.police", DEFAULT_PAI_HEADER,
                Emergency3gppBodyTemplate.XML_BODY_EMERGENCY,
                reason -> reason.getCode() == ImsReasonInfo.CODE_SIP_ALTERNATE_EMERGENCY_CALL
                        && reason.getExtraCode()
                                == CallReasonInfo.EXTRA_CODE_EMERGENCYSERVICE_POLICE);
    }

    /**
     * Given that a normal voice call is initiated to a non-emergency number.
     * When the network responds with a 380 Alternative Service containing a country-specific
     * URN ending with the dialed number.
     * Then the call session initiation should fail with reason
     * CODE_SIP_ALTERNATE_EMERGENCY_CALL, extra code
     * EXTRA_CODE_EMERGENCYSERVICE_COUNTRY_SPECIFIC, and the URN in the extra message.
     */
    @Test
    public void
        placedNormalCall_countrySpecificUrn_initiatingFailedWithCountrySpecificUrn()
            throws Exception {
        // 1. Complete the normal registration process.
        // 2. Initiate a normal voice call.
        // 3. Verify that the network responds with a 380 Alternative Service containing a
        //    country-specific URN ending with dialed number, matching PAI, and emergency XML.
        // 4. Verify that the call session initiation fails with reason
        //    CODE_SIP_ALTERNATE_EMERGENCY_CALL, extra code
        //    EXTRA_CODE_EMERGENCYSERVICE_COUNTRY_SPECIFIC, and the URN in the extra message.
        String urn = "urn:service:sos.country-specific.xy." + DEFAULT_NORMAL_NUMBER;
        runNonUeDetectableEmergencyTest(urn, DEFAULT_PAI_HEADER,
                Emergency3gppBodyTemplate.XML_BODY_EMERGENCY,
                reason -> reason.getCode() == ImsReasonInfo.CODE_SIP_ALTERNATE_EMERGENCY_CALL
                        && reason.getExtraCode()
                                == CallReasonInfo.EXTRA_CODE_EMERGENCYSERVICE_COUNTRY_SPECIFIC
                        && urn.equals(reason.getExtraMessage()));
    }

    /**
     * Given that a normal voice call is initiated to a non-emergency number.
     * When the network responds with a 380 Alternative Service containing an unspecified
     * sos URN ending with the dialed number.
     * Then the call session initiation should fail with reason
     * CODE_SIP_ALTERNATE_EMERGENCY_CALL, extra code
     * EXTRA_CODE_EMERGENCYSERVICE_UNSPECIFIED, and the URN in the extra message.
     */
    @Test
    public void
        placedNormalCall_unspecifiedSosUrn_initiatingFailedWithUnspecifiedUrn()
            throws Exception {
        // 1. Complete the normal registration process.
        // 2. Initiate a normal voice call.
        // 3. Verify that the network responds with a 380 Alternative Service containing an
        //    unspecified sos URN ending with dialed number, matching PAI, and emergency XML.
        // 4. Verify that the call session initiation fails with reason
        //    CODE_SIP_ALTERNATE_EMERGENCY_CALL, extra code
        //    EXTRA_CODE_EMERGENCYSERVICE_UNSPECIFIED, and the URN in the extra message.
        String urn = "urn:service:sos.custom." + DEFAULT_NORMAL_NUMBER;
        runNonUeDetectableEmergencyTest(urn, DEFAULT_PAI_HEADER,
                Emergency3gppBodyTemplate.XML_BODY_EMERGENCY,
                reason -> reason.getCode() == ImsReasonInfo.CODE_SIP_ALTERNATE_EMERGENCY_CALL
                        && reason.getExtraCode()
                                == CallReasonInfo.EXTRA_CODE_EMERGENCYSERVICE_UNSPECIFIED
                        && urn.equals(reason.getExtraMessage()));
    }

    /**
     * Given that the configuration to bypass 380 PAI verification is default (disabled).
     * When a normal voice call receives a 380 Alternative Service with a matching PAI.
     * Then the call session initiation should fail with reason
     * CODE_SIP_ALTERNATE_EMERGENCY_CALL.
     */
    @Test
    public void
        defaultConfig_matchingPai_initiatingFailedWithAlternateEmergency()
            throws Exception {
        // 0. Configure the 380 PAI check bypass configuration to default (false).
        // 1. Complete the normal registration process.
        // 2. Initiate a normal voice call.
        // 3. Verify that the network responds with a 380 Alternative Service containing a
        //    matching PAI header.
        // 4. Verify that the call session initiation fails with reason
        //    CODE_SIP_ALTERNATE_EMERGENCY_CALL.
        runNonUeDetectableEmergencyTest("urn:service:sos.police", DEFAULT_PAI_HEADER,
                Emergency3gppBodyTemplate.XML_BODY_EMERGENCY,
                reason -> reason.getCode() == ImsReasonInfo.CODE_SIP_ALTERNATE_EMERGENCY_CALL);
    }

    /**
     * Given that the configuration to bypass 380 PAI verification is default (disabled).
     * When a normal voice call receives a 380 Alternative Service with a mismatched PAI.
     * Then PAI verification should fail and the call session initiation should fail with a
     * reason other than CODE_SIP_ALTERNATE_EMERGENCY_CALL.
     */
    @Test
    public void
        defaultConfig_mismatchedPai_initiatingFailedWithNonAlternateEmergency()
            throws Exception {
        // 0. Configure the 380 PAI check bypass configuration to default (false).
        // 1. Complete the normal registration process.
        // 2. Initiate a normal voice call.
        // 3. Verify that the network responds with a 380 Alternative Service containing a
        //    mismatched PAI header.
        // 4. Verify that PAI verification fails and the call session initiation fails with a
        //    reason other than CODE_SIP_ALTERNATE_EMERGENCY_CALL.
        runNonUeDetectableEmergencyTest("urn:service:sos.police", MISMATCHED_PAI_HEADER,
                Emergency3gppBodyTemplate.XML_BODY_EMERGENCY,
                reason -> reason.getCode() != ImsReasonInfo.CODE_SIP_ALTERNATE_EMERGENCY_CALL);
    }

    /**
     * Given that the configuration to bypass 380 PAI verification is enabled.
     * When a normal voice call receives a 380 Alternative Service with a mismatched PAI.
     * Then PAI verification should be bypassed and the call session initiation should fail with
     * reason CODE_SIP_ALTERNATE_EMERGENCY_CALL.
     */
    @Test
    public void
        skipPaiCheckConfig_mismatchedPai_initiatingFailedWithAlternateEmergency()
            throws Exception {
        // 0. Enable bypass configuration for 380 PAI header checking.
        // 1. Complete the normal registration process.
        // 2. Initiate a normal voice call.
        // 3. Verify that the network responds with a 380 Alternative Service containing a
        //    mismatched PAI header.
        // 4. Verify that PAI verification is bypassed and the call session initiation fails with
        //    reason CODE_SIP_ALTERNATE_EMERGENCY_CALL.
        mConfig.putBoolean(CarrierConfig.ImsEmergency.
        KEY_EMERGENCY_RETRY_WITHOUT_CHECKING_380_CONTENT_FOR_NON_UE_DETECTABLE_EMERGENCY_CALL_BOOL,
                true);

        runNonUeDetectableEmergencyTest("urn:service:sos.police", MISMATCHED_PAI_HEADER,
                Emergency3gppBodyTemplate.XML_BODY_EMERGENCY,
                reason -> reason.getCode() == ImsReasonInfo.CODE_SIP_ALTERNATE_EMERGENCY_CALL);
    }

    /**
     * Given that a normal voice call is initiated to a non-emergency number.
     * When the network responds with a 380 Alternative Service containing an invalid/non-sos URN.
     * Then the call session initiation should fail with a reason other than
     * CODE_SIP_ALTERNATE_EMERGENCY_CALL.
     */
    @Test
    public void
        placedNormalCall_invalidContact_initiatingFailedWithNonAlternateEmergency()
            throws Exception {
        // 1. Complete the normal registration process.
        // 2. Initiate a normal voice call.
        // 3. Verify that the network responds with a 380 Alternative Service containing an
        //    invalid/non-sos Contact URN.
        // 4. Verify that the call session initiation fails with a reason other than
        //    CODE_SIP_ALTERNATE_EMERGENCY_CALL.
        runNonUeDetectableEmergencyTest("urn:service:counseling", DEFAULT_PAI_HEADER,
                Emergency3gppBodyTemplate.XML_BODY_EMERGENCY,
                reason -> reason.getCode() != ImsReasonInfo.CODE_SIP_ALTERNATE_EMERGENCY_CALL);
    }

    /**
     * Given that a normal voice call is initiated to a non-emergency number.
     * When the network responds with a 380 Alternative Service with a non-emergency XML body.
     * Then the call session initiation should fail with a reason other than
     * CODE_SIP_ALTERNATE_EMERGENCY_CALL.
     */
    @Test
    public void
        placedNormalCall_nonEmergencyXml_initiatingFailedWithNonAlternateEmergency()
            throws Exception {
        // 1. Complete the normal registration process.
        // 2. Initiate a normal voice call.
        // 3. Verify that the network responds with a 380 Alternative Service containing a
        //    non-emergency 3GPP XML body.
        // 4. Verify that the call session initiation fails with a reason other than
        //    CODE_SIP_ALTERNATE_EMERGENCY_CALL.
        runNonUeDetectableEmergencyTest("urn:service:sos.police", DEFAULT_PAI_HEADER,
                Emergency3gppBodyTemplate.XML_BODY_NON_EMERGENCY,
                reason -> reason.getCode() != ImsReasonInfo.CODE_SIP_ALTERNATE_EMERGENCY_CALL);
    }

    /**
     * Runs Non-UE-Detectable Emergency test scenario using default dialed number.
     *
     * @param contactUrn URN value to be set in Contact header of 380 response.
     * @param paiAddress PAI address to be set in P-Asserted-Identity header of 380 response.
     * @param xmlBody 3GPP XML body to be included in 380 response.
     * @param reasonMatcher Predicate to match expected ImsReasonInfo upon initiation failure.
     */
    private void runNonUeDetectableEmergencyTest(@NonNull String contactUrn,
            @NonNull String paiAddress, @NonNull String xmlBody,
            @NonNull Predicate<ImsReasonInfo> reasonMatcher) throws Exception {
        Objects.requireNonNull(contactUrn);
        Objects.requireNonNull(paiAddress);
        Objects.requireNonNull(xmlBody);
        Objects.requireNonNull(reasonMatcher);

        setupNonUeDetectableEmergencyScenario(contactUrn, paiAddress, xmlBody);
        performRegistration();
        mCall.startVoiceCall();
        mCall.expect().initiatingFailed(reasonMatcher);
    }

    /**
     * Sets up mock SIP scenario for registration followed by an INVITE receiving 380 response.
     *
     * @param contactUrn URN value to be set in Contact header of 380 response.
     * @param paiAddress PAI address to be set in P-Asserted-Identity header of 380 response.
     * @param xmlBody 3GPP XML body to be included in 380 response.
     */
    private void setupNonUeDetectableEmergencyScenario(@NonNull String contactUrn,
            @NonNull String paiAddress, @NonNull String xmlBody) throws Exception {
        Objects.requireNonNull(contactUrn);
        Objects.requireNonNull(paiAddress);
        Objects.requireNonNull(xmlBody);

        ScenarioGeneratorUtils generator = new ScenarioGeneratorUtils();
        generator.addMessages(">REGISTER");
        generator.addMessage(new ServerMessage.Builder()
                .setMethodOrCode("200-REGISTER")
                .setHeader("Path", "<" + DEFAULT_PATH_HEADER + ">")
                .build());
        generator.addMessages(">SUBSCRIBE | <200-SUBSCRIBE | >INVITE");

        generator.addMessage(new ServerMessage.Builder()
                .setMethodOrCode("380-INVITE")
                .setHeader("Contact", "<" + contactUrn + ">")
                .setHeader("P-Asserted-Identity", "<" + paiAddress + ">")
                .addBodyContent(ControlProtocolConstants.BODY_TYPE_XML, "alt_emergency.xml",
                        xmlBody)
                .setXml("alt_emergency.xml")
                .build());
        generator.addMessages(">ACK");

        mServerControlConnection.sendControlCommand(generator.build().toString());
    }
}

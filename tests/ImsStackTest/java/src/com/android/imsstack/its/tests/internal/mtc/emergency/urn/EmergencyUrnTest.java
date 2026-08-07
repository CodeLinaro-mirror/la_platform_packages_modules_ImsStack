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
package com.android.imsstack.its.tests.internal.mtc.emergency.urn;

import static com.android.imsstack.its.base.TestConstants.SLOT0;

import static org.junit.Assert.assertEquals;

import android.telephony.emergency.EmergencyNumber;
import android.telephony.ims.ImsCallProfile;
import android.telephony.ims.ImsReasonInfo;
import android.telephony.ims.stub.ImsCallSessionImplBase;
import android.testing.AndroidTestingRunner;
import android.testing.TestableLooper;

import androidx.annotation.NonNull;

import com.android.imsstack.core.config.CarrierConfig;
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

import java.util.Arrays;
import java.util.Objects;
import java.util.function.Consumer;

@RunWith(AndroidTestingRunner.class)
@TestableLooper.RunWithLooper
public class EmergencyUrnTest extends CallTestBase {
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
        writeTestConfig(SLOT0, null); // Clear test config
        mServerControlConnection.disconnect();
        tearDownBase(SLOT0);
        tearDownCallTest();
        mConnectivityManagerProxy.setQosSessionBearerType(0);
    }

    /**
     * Given that a list of emergency URNs is provided from Telephony.
     * When an emergency call is initiated.
     * Then the device should send an INVITE request with the Request-URI set to the first URN
     * in the list ("urn:service:sos.fire").
     */
    @Test
    public void urnList_usesFirstUrn() throws Exception {
        // 1. Complete the normal registration process.
        // 2. Initiate an emergency call with URNs ["urn:service:sos.fire",
        //    "urn:service:sos.police"].
        // 3. Verify that the device sends an emergency REGISTER request and the
        //    server responds with 200 OK.
        // 4. Verify that the device sends an INVITE request with the
        //    Request-URI set to "urn:service:sos.fire".
        // 5. Verify that the call is successfully established.
        // 6. Terminate the call.
        // 7. Verify that the device sends a BYE request and the server responds
        //    with 200 OK.
        String firstUrn = "urn:service:sos.fire";
        runEmergencyCallTest(firstUrn, profile -> profile.setEmergencyUrns(
                Arrays.asList(firstUrn, "urn:service:sos.police"))
        );
    }

    /**
     * Given that the emergency service category is POLICE.
     * When an emergency call is initiated.
     * Then the device should send an INVITE request with the Request-URI mapped to
     * "urn:service:sos.police".
     */
    @Test
    public void categoryPolice_placedEmergencyCall_mappedToPoliceUrn() throws Exception {
        // 1. Complete the normal registration process.
        // 2. Initiate an emergency call with category POLICE.
        // 3. Verify that the device sends an emergency REGISTER request and the
        //    server responds with 200 OK.
        // 4. Verify that the device sends an INVITE request with the
        //    Request-URI set to "urn:service:sos.police".
        // 5. Verify that the call is successfully established.
        // 6. Terminate the call.
        // 7. Verify that the device sends a BYE request and the server responds
        //    with 200 OK.
        runEmergencyCallTest("urn:service:sos.police", profile ->
                profile.setEmergencyServiceCategories(
                        EmergencyNumber.EMERGENCY_SERVICE_CATEGORY_POLICE)
        );
    }

    /**
     * Given that the emergency service category is AMBULANCE.
     * When an emergency call is initiated.
     * Then the device should send an INVITE request with the Request-URI mapped to
     * "urn:service:sos.ambulance".
     */
    @Test
    public void categoryAmbulance_placedEmergencyCall_mappedToAmbulanceUrn() throws Exception {
        // 1. Complete the normal registration process.
        // 2. Initiate an emergency call with category AMBULANCE.
        // 3. Verify that the device sends an emergency REGISTER request and the
        //    server responds with 200 OK.
        // 4. Verify that the device sends an INVITE request with the
        //    Request-URI set to "urn:service:sos.ambulance".
        // 5. Verify that the call is successfully established.
        // 6. Terminate the call.
        // 7. Verify that the device sends a BYE request and the server responds
        //    with 200 OK.
        runEmergencyCallTest("urn:service:sos.ambulance", profile ->
                profile.setEmergencyServiceCategories(
                        EmergencyNumber.EMERGENCY_SERVICE_CATEGORY_AMBULANCE)
        );
    }

    /**
     * Given that the emergency service category is FIRE.
     * When an emergency call is initiated.
     * Then the device should send an INVITE request with the Request-URI mapped to
     * "urn:service:sos.fire".
     */
    @Test
    public void categoryFire_placedEmergencyCall_mappedToFireUrn() throws Exception {
        // 1. Complete the normal registration process.
        // 2. Initiate an emergency call with category FIRE.
        // 3. Verify that the device sends an emergency REGISTER request and the
        //    server responds with 200 OK.
        // 4. Verify that the device sends an INVITE request with the
        //    Request-URI set to "urn:service:sos.fire".
        // 5. Verify that the call is successfully established.
        // 6. Terminate the call.
        // 7. Verify that the device sends a BYE request and the server responds
        //    with 200 OK.
        runEmergencyCallTest("urn:service:sos.fire", profile ->
                profile.setEmergencyServiceCategories(
                        EmergencyNumber.EMERGENCY_SERVICE_CATEGORY_FIRE_BRIGADE)
        );
    }

    /**
     * Given that the emergency service category is MARINE_GUARD.
     * When an emergency call is initiated.
     * Then the device should send an INVITE request with the Request-URI mapped to
     * "urn:service:sos.marine".
     */
    @Test
    public void categoryMarine_placedEmergencyCall_mappedToMarineUrn() throws Exception {
        // 1. Complete the normal registration process.
        // 2. Initiate an emergency call with category MARINE_GUARD.
        // 3. Verify that the device sends an emergency REGISTER request and the
        //    server responds with 200 OK.
        // 4. Verify that the device sends an INVITE request with the
        //    Request-URI set to "urn:service:sos.marine".
        // 5. Verify that the call is successfully established.
        // 6. Terminate the call.
        // 7. Verify that the device sends a BYE request and the server responds
        //    with 200 OK.
        runEmergencyCallTest("urn:service:sos.marine", profile ->
                profile.setEmergencyServiceCategories(
                        EmergencyNumber.EMERGENCY_SERVICE_CATEGORY_MARINE_GUARD)
        );
    }

    /**
     * Given that the emergency service category is MOUNTAIN_RESCUE.
     * When an emergency call is initiated.
     * Then the device should send an INVITE request with the Request-URI mapped to
     * "urn:service:sos.mountain".
     */
    @Test
    public void categoryMountain_placedEmergencyCall_mappedToMountainUrn()
            throws Exception {
        // 1. Complete the normal registration process.
        // 2. Initiate an emergency call with category MOUNTAIN_RESCUE.
        // 3. Verify that the device sends an emergency REGISTER request and the
        //    server responds with 200 OK.
        // 4. Verify that the device sends an INVITE request with the
        //    Request-URI set to "urn:service:sos.mountain".
        // 5. Verify that the call is successfully established.
        // 6. Terminate the call.
        // 7. Verify that the device sends a BYE request and the server responds
        //    with 200 OK.
        runEmergencyCallTest("urn:service:sos.mountain", profile ->
                profile.setEmergencyServiceCategories(
                        EmergencyNumber.EMERGENCY_SERVICE_CATEGORY_MOUNTAIN_RESCUE)
        );
    }

    /**
     * Given that multiple emergency service categories (AMBULANCE | FIRE) are provided.
     * When an emergency call is initiated.
     * Then the device should send an INVITE request with the Request-URI mapped to the lowest
     * category URN ("urn:service:sos.ambulance").
     */
    @Test
    public void multipleCategories_placedEmergencyCall_mappedToLowestCategoryUrn()
            throws Exception {
        // 1. Complete the normal registration process.
        // 2. Initiate an emergency call with multiple categories (AMBULANCE | FIRE).
        // 3. Verify that the device sends an emergency REGISTER request and the
        //    server responds with 200 OK.
        // 4. Verify that the device sends an INVITE request with the
        //    Request-URI set to "urn:service:sos.ambulance".
        // 5. Verify that the call is successfully established.
        // 6. Terminate the call.
        // 7. Verify that the device sends a BYE request and the server responds
        //    with 200 OK.
        runEmergencyCallTest("urn:service:sos.ambulance", profile ->
                profile.setEmergencyServiceCategories(
                        EmergencyNumber.EMERGENCY_SERVICE_CATEGORY_AMBULANCE
                        | EmergencyNumber.EMERGENCY_SERVICE_CATEGORY_FIRE_BRIGADE)
        );
    }

    /**
     * Given that policy NOT_USE_SERVICE_CATEGORY is set and the category is POLICE.
     * When an emergency call is initiated.
     * Then the device should ignore the category and send an INVITE request with the generic URN
     * ("urn:service:sos").
     */
    @Test
    public void categoryPolice_policyNotUseServiceCategory_usesGenericUrn()
            throws Exception {
        // 0. Configure the policy to NOT_USE_SERVICE_CATEGORY.
        mConfig.putIntArray(
                CarrierConfig.ImsEmergency.KEY_POLICY_FOR_EMERGENCY_URN_INT_ARRAY,
                new int[] { CarrierConfig.ImsEmergency.NOT_USE_SERVICE_CATEGORY });

        // 1. Complete the normal registration process.
        // 2. Initiate an emergency call with category POLICE.
        // 3. Verify that the device sends an emergency REGISTER request and the
        //    server responds with 200 OK.
        // 4. Verify that the device sends an INVITE request with the
        //    Request-URI set to "urn:service:sos".
        // 5. Verify that the call is successfully established.
        // 6. Terminate the call.
        // 7. Verify that the device sends a BYE request and the server responds
        //    with 200 OK.
        runEmergencyCallTest("urn:service:sos", profile ->
                profile.setEmergencyServiceCategories(
                        EmergencyNumber.EMERGENCY_SERVICE_CATEGORY_POLICE)
        );
    }

    /**
     * Given that policy USE_POLICE_FOR_UNSPECIFIED is set and the category is UNSPECIFIED.
     * When an emergency call is initiated.
     * Then the device should send an INVITE request with the Request-URI mapped to
     * "urn:service:sos.police".
     */
    @Test
    public void categoryUnspecified_policyUsePoliceForUnspecified_usesPoliceUrn()
            throws Exception {
        // 0. Configure the policy to USE_POLICE_FOR_UNSPECIFIED.
        mConfig.putIntArray(
                CarrierConfig.ImsEmergency.KEY_POLICY_FOR_EMERGENCY_URN_INT_ARRAY,
                new int[] { CarrierConfig.ImsEmergency.USE_POLICE_FOR_UNSPECIFIED });

        // 1. Complete the normal registration process.
        // 2. Initiate an emergency call with category UNSPECIFIED.
        // 3. Verify that the device sends an emergency REGISTER request and the
        //    server responds with 200 OK.
        // 4. Verify that the device sends an INVITE request with the
        //    Request-URI set to "urn:service:sos.police".
        // 5. Verify that the call is successfully established.
        // 6. Terminate the call.
        // 7. Verify that the device sends a BYE request and the server responds
        //    with 200 OK.
        runEmergencyCallTest("urn:service:sos.police", profile ->
                profile.setEmergencyServiceCategories(
                        EmergencyNumber.EMERGENCY_SERVICE_CATEGORY_UNSPECIFIED)
        );
    }

    /**
     * Given that policy USE_GENERIC_FOR_MULTIPLE_CATEGORIES is set and multiple categories
     * (POLICE | AMBULANCE) are provided.
     * When an emergency call is initiated.
     * Then the device should send an INVITE request with the generic URN ("urn:service:sos").
     */
    @Test
    public void multipleCategories_policyUseGenericForMultipleCategories_usesGenericUrn()
            throws Exception {
        // 0. Configure the policy to USE_GENERIC_FOR_MULTIPLE_CATEGORIES.
        mConfig.putIntArray(
                CarrierConfig.ImsEmergency.KEY_POLICY_FOR_EMERGENCY_URN_INT_ARRAY,
                new int[] { CarrierConfig.ImsEmergency.USE_GENERIC_FOR_MULTIPLE_CATEGORIES });

        // 1. Complete the normal registration process.
        // 2. Initiate an emergency call with multiple categories (POLICE | AMBULANCE).
        // 3. Verify that the device sends an emergency REGISTER request and the
        //    server responds with 200 OK.
        // 4. Verify that the device sends an INVITE request with the
        //    Request-URI set to "urn:service:sos".
        // 5. Verify that the call is successfully established.
        // 6. Terminate the call.
        // 7. Verify that the device sends a BYE request and the server responds
        //    with 200 OK.
        runEmergencyCallTest("urn:service:sos", profile ->
                profile.setEmergencyServiceCategories(
                        EmergencyNumber.EMERGENCY_SERVICE_CATEGORY_POLICE
                        | EmergencyNumber.EMERGENCY_SERVICE_CATEGORY_AMBULANCE)
        );
    }

    /**
     * Given that policy USE_GENERIC_FOR_SPECIAL_CATEGORIES is set and AMBULANCE is specified as a
     * special category.
     * When an emergency call is initiated with category AMBULANCE.
     * Then the device should send an INVITE request with the generic URN ("urn:service:sos").
     */
    @Test
    public void specialCategory_policyUseGenericForSpecialCategories_usesGenericUrn()
            throws Exception {
        // 0. Configure the policy to USE_GENERIC_FOR_SPECIAL_CATEGORIES and specify
        //    AMBULANCE as a special category.
        mConfig.putIntArray(
                CarrierConfig.ImsEmergency.KEY_POLICY_FOR_EMERGENCY_URN_INT_ARRAY,
                new int[] { CarrierConfig.ImsEmergency.USE_GENERIC_FOR_SPECIAL_CATEGORIES });
        mConfig.putIntArray(
                CarrierConfig.ImsEmergency.KEY_CATEGORY_FOR_GENERIC_URN_INT_ARRAY,
                new int[] { EmergencyNumber.EMERGENCY_SERVICE_CATEGORY_AMBULANCE });

        // 1. Complete the normal registration process.
        // 2. Initiate an emergency call with category AMBULANCE.
        // 3. Verify that the device sends an emergency REGISTER request and the
        //    server responds with 200 OK.
        // 4. Verify that the device sends an INVITE request with the
        //    Request-URI set to "urn:service:sos".
        // 5. Verify that the call is successfully established.
        // 6. Terminate the call.
        // 7. Verify that the device sends a BYE request and the server responds
        //    with 200 OK.
        runEmergencyCallTest("urn:service:sos", profile ->
                profile.setEmergencyServiceCategories(
                        EmergencyNumber.EMERGENCY_SERVICE_CATEGORY_AMBULANCE)
        );
    }

    /**
     * Given that emergencyCallTesting is enabled and the category is POLICE.
     * When an emergency call is initiated.
     * Then the device should send an INVITE request with a normal call URI instead of an
     * emergency URN.
     */
    @Test
    public void categoryPolice_placedTestEmergencyCall_usesNormalCallUri()
            throws Exception {
        // 1. Complete the normal registration process.
        // 2. Initiate an emergency call with category POLICE and
        //    emergencyCallTesting set to true.
        // 3. Verify that the device sends an emergency REGISTER request and the
        //    server responds with 200 OK.
        // 4. Verify that the device sends an INVITE request with a normal call
        //    URI instead of an emergency URN.
        // 5. Verify that the call is successfully established.
        // 6. Terminate the call.
        // 7. Verify that the device sends a BYE request and the server responds
        //    with 200 OK.
        runEmergencyCallTest("sip:911", profile -> {
            profile.setEmergencyCallTesting(true);
            profile.setEmergencyServiceCategories(
                    EmergencyNumber.EMERGENCY_SERVICE_CATEGORY_POLICE);
        });
    }

    private void runEmergencyCallTest(@NonNull String expectedUrn,
            @NonNull Consumer<ImsCallProfile> profileConfigurator) throws Exception {
        Objects.requireNonNull(expectedUrn);
        Objects.requireNonNull(profileConfigurator);

        setupEmergencyCallScenario(expectedUrn);

        performRegistration();

        ImsCallProfile profile = mMmTelFeature.createCallProfile(
                ImsCallProfile.SERVICE_TYPE_EMERGENCY, ImsCallProfile.CALL_TYPE_VOICE);
        profileConfigurator.accept(profile);
        mCall.start("911", profile);

        verifyCallEstablished();
        verifyCallTerminated();
    }

    private void setupEmergencyCallScenario(String expectedUrn) throws Exception {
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
                                .addContainRule(expectedUrn)
                                .build())
                        .build())
                .build());
        generator.addMessages("<100-INVITE | <180-INVITE | <200-INVITE s-copy d-1000 | >ACK");

        generator.addMessage(new ClientMessage.Builder()
                .setMethodOrCode("BYE")
                .build());
        generator.addMessages("<200-BYE");

        mServerControlConnection.sendControlCommand(generator.build().toString());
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

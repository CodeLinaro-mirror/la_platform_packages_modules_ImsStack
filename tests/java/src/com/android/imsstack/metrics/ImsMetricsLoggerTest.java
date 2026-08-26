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

package com.android.imsstack.metrics;

import static org.junit.Assert.assertEquals;
import static org.mockito.Mockito.verify;

import android.telephony.PreciseCallState;
import android.telephony.TelephonyManager;
import android.telephony.ims.ImsReasonInfo;
import android.telephony.ims.RegistrationManager;
import android.telephony.ims.diagnostics.ImsCallDiagnosticsInfo;
import android.telephony.ims.diagnostics.ImsRegistrationDiagnosticsInfo;
import android.telephony.ims.diagnostics.ImsSipDiagnosticsInfo;
import android.testing.AndroidTestingRunner;

import androidx.test.filters.SmallTest;

import com.android.imsstack.diagnostics.ImsDiagnosticService;

import org.junit.After;
import org.junit.Before;
import org.junit.Test;
import org.junit.runner.RunWith;
import org.mockito.ArgumentCaptor;
import org.mockito.Mockito;

import java.lang.reflect.Field;

@RunWith(AndroidTestingRunner.class)
@SmallTest
public class ImsMetricsLoggerTest {

    private ImsDiagnosticService mMockService;

    @Before
    public void setUp() throws Exception {
        mMockService = Mockito.mock(ImsDiagnosticService.class);
        setMockImsDiagnosticService(mMockService);
    }

    private void setMockImsDiagnosticService(ImsDiagnosticService mockService) throws Exception {
        Field instanceField = ImsDiagnosticService.class.getDeclaredField("sInstance");
        instanceField.setAccessible(true);
        instanceField.set(null, mockService);
    }

    @After
    public void tearDown() throws Exception {
        setMockImsDiagnosticService(null);
    }

    @Test
    public void testLogCallState() {
        String callId = "testCall123";
        int preciseState = PreciseCallState.PRECISE_CALL_STATE_ACTIVE;
        int slotId = 0;
        boolean isRtt = true;
        boolean isVideo = false;
        int networkType = TelephonyManager.NETWORK_TYPE_LTE;

        ImsMetricsLogger.logCallState(callId, preciseState, slotId, isRtt, isVideo, networkType);

        ArgumentCaptor<ImsCallDiagnosticsInfo> captor =
                ArgumentCaptor.forClass(ImsCallDiagnosticsInfo.class);
        verify(mMockService).notifyCallStateEvent(captor.capture());

        ImsCallDiagnosticsInfo event = captor.getValue();
        assertEquals(callId, event.callId);
        assertEquals(preciseState, event.preciseState);
        assertEquals(slotId, event.slotId);
        assertEquals(isRtt, event.isRtt);
        assertEquals(isVideo, event.isVideo);
        assertEquals(networkType, event.networkType);
    }

    @Test
    public void testLogSipMessage() {
        String sipMessage = """
                INVITE sip:alice@example.com SIP/2.0\r
                \r
                """;
        int slotId = 1;
        int direction = 1; // MO

        ImsMetricsLogger.logSipMessage(sipMessage, slotId, direction);

        ArgumentCaptor<ImsSipDiagnosticsInfo> captor =
                ArgumentCaptor.forClass(ImsSipDiagnosticsInfo.class);
        verify(mMockService).notifySipEvent(captor.capture());

        ImsSipDiagnosticsInfo event = captor.getValue();
        assertEquals(slotId, event.slotId);
        assertEquals(direction, event.direction);
    }

    @Test
    public void testLogRegistrationState() {
        int registrationState = RegistrationManager.REGISTRATION_STATE_REGISTERED;
        int slotId = 0;
        int reasonCode = ImsReasonInfo.CODE_UNSPECIFIED;
        String reasonMessage = "Registration successful";
        int networkType = TelephonyManager.NETWORK_TYPE_LTE;

        ImsMetricsLogger.logRegistrationState(
                registrationState, slotId, reasonCode, reasonMessage, networkType);

        ArgumentCaptor<ImsRegistrationDiagnosticsInfo> captor =
                ArgumentCaptor.forClass(ImsRegistrationDiagnosticsInfo.class);
        verify(mMockService).notifyRegistrationEvent(captor.capture());

        ImsRegistrationDiagnosticsInfo event = captor.getValue();
        assertEquals(registrationState, event.registrationState);
        assertEquals(slotId, event.slotId);
        assertEquals(reasonCode, event.reasonCode);
        assertEquals(reasonMessage, event.reasonMessage);
        assertEquals(networkType, event.networkType);
    }

    @Test
    public void testLogRegistrationState_nullReasonMessage() {
        int registrationState = RegistrationManager.REGISTRATION_STATE_NOT_REGISTERED;
        int slotId = 1;
        int reasonCode = ImsReasonInfo.CODE_USER_TERMINATED;
        int networkType = TelephonyManager.NETWORK_TYPE_UNKNOWN;

        ImsMetricsLogger.logRegistrationState(
                registrationState, slotId, reasonCode, null, networkType);

        ArgumentCaptor<ImsRegistrationDiagnosticsInfo> captor =
                ArgumentCaptor.forClass(ImsRegistrationDiagnosticsInfo.class);
        verify(mMockService).notifyRegistrationEvent(captor.capture());

        ImsRegistrationDiagnosticsInfo event = captor.getValue();
        assertEquals(registrationState, event.registrationState);
        assertEquals(slotId, event.slotId);
        assertEquals(reasonCode, event.reasonCode);
        assertEquals("", event.reasonMessage);
        assertEquals(networkType, event.networkType);
    }
}

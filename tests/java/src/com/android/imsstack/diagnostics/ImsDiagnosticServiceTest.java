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

package com.android.imsstack.diagnostics;

import static org.junit.Assert.assertNotNull;
import static org.mockito.ArgumentMatchers.any;
import static org.mockito.ArgumentMatchers.eq;
import static org.mockito.Mockito.never;
import static org.mockito.Mockito.verify;
import static org.mockito.Mockito.when;

import android.content.Intent;
import android.os.IBinder;
import android.os.RemoteException;
import android.telephony.ims.diagnostics.*;

import android.testing.AndroidTestingRunner;
import androidx.test.core.app.ApplicationProvider;
import androidx.test.filters.SmallTest;
import androidx.test.rule.ServiceTestRule;

import org.junit.Before;
import org.junit.Rule;
import org.junit.Test;
import org.junit.runner.RunWith;
import org.mockito.ArgumentCaptor;
import org.mockito.Mock;
import org.mockito.MockitoAnnotations;

import java.util.ArrayList;
import java.util.concurrent.TimeoutException;

@RunWith(AndroidTestingRunner.class)
@SmallTest
public class ImsDiagnosticServiceTest {

    private IImsDiagnosticService mBinder;

    @Rule
    public final ServiceTestRule mServiceRule = new ServiceTestRule();

    @Mock private IImsDiagnosticCallback mMockCallback1;
    @Mock private IImsDiagnosticCallback mMockCallback2;
    @Mock private IBinder mMockBinder1;
    @Mock private IBinder mMockBinder2;

    @Before
    public void setUp() throws TimeoutException {
        MockitoAnnotations.initMocks(this);

        // Bind to the service using ServiceTestRule
        Intent serviceIntent = new Intent(
                ApplicationProvider.getApplicationContext(),
                ImsDiagnosticService.class);
        serviceIntent.setAction(IImsDiagnosticService.class.getName());

        IBinder binder = mServiceRule.bindService(serviceIntent);
        mBinder = IImsDiagnosticService.Stub.asInterface(binder);

        assertNotNull(mBinder);

        // Mock asBinder() for the mock callbacks
        when(mMockCallback1.asBinder()).thenReturn(mMockBinder1);
        when(mMockCallback2.asBinder()).thenReturn(mMockBinder2);
    }

    @Test
    public void testServiceBinding() {
        assertNotNull(mBinder);
    }

    @Test
    public void testUnregisterCallback() throws RemoteException {
        // Register first
        mBinder.registerCallback(mMockCallback1);
        ImsDiagnosticService service = ImsDiagnosticService.getInstance();
        assertNotNull("Service instance should not be null", service);

        // Unregister
        mBinder.unregisterCallback(mMockCallback1);

        // Trigger an event (e.g., SipEvent)
        ImsSipDiagnosticsInfo sipEvent = new ImsSipDiagnosticsInfo(1, 0,
                System.currentTimeMillis(), true, "INVITE", 7, 200,
                new ArrayList<>(), "", "", "Test");
        service.notifySipEvent(sipEvent);

        // Verify not received
        verify(mMockCallback1, never()).onSipEvent(any());
    }

    @Test
    public void testNotifySipEvent() throws RemoteException {
        mBinder.registerCallback(mMockCallback1);
        ImsDiagnosticService service = ImsDiagnosticService.getInstance();
        assertNotNull("Service instance should not be null", service);

        ImsSipDiagnosticsInfo sipEvent = new ImsSipDiagnosticsInfo(1, 0,
                System.currentTimeMillis(), true, "INVITE", 7, 200,
                new ArrayList<>(), "", "", "INVITE");
        service.notifySipEvent(sipEvent);

        ArgumentCaptor<ImsSipDiagnosticsInfo> captor = ArgumentCaptor.forClass(
                ImsSipDiagnosticsInfo.class);
        verify(mMockCallback1).onSipEvent(captor.capture());
        assertNotNull(captor.getValue());
    }

    @Test
    public void testNotifyCallStateEvent() throws RemoteException {
        mBinder.registerCallback(mMockCallback1);
        ImsDiagnosticService service = ImsDiagnosticService.getInstance();
        assertNotNull("Service instance should not be null", service);

        ImsCallDiagnosticsInfo callStateEvent = new ImsCallDiagnosticsInfo(
                "call1", 1, 0, false, false, 13,
                System.currentTimeMillis());
        service.notifyCallStateEvent(callStateEvent);

        verify(mMockCallback1).onCallStateEvent(eq(callStateEvent));
    }

    @Test
    public void testNotifyRegistrationEvent() throws RemoteException {
        mBinder.registerCallback(mMockCallback1);
        ImsDiagnosticService service = ImsDiagnosticService.getInstance();
        assertNotNull("Service instance should not be null", service);

        ImsRegistrationDiagnosticsInfo regEvent = new ImsRegistrationDiagnosticsInfo(
                2, 0, 0, "OK", 13, System.currentTimeMillis());
        service.notifyRegistrationEvent(regEvent);

        verify(mMockCallback1).onRegistrationEvent(eq(regEvent));
    }

    @Test
    public void testMultipleCallbacksWithNewInterface() throws RemoteException {
        mBinder.registerCallback(mMockCallback1);
        mBinder.registerCallback(mMockCallback2);
        ImsDiagnosticService service = ImsDiagnosticService.getInstance();
        assertNotNull("Service instance should not be null", service);

        ImsSipDiagnosticsInfo sipEvent = new ImsSipDiagnosticsInfo(2, 0,
                System.currentTimeMillis(), true, "BYE", 7, 200,
                new ArrayList<>(), "", "", "BYE");
        service.notifySipEvent(sipEvent);

        verify(mMockCallback1).onSipEvent(eq(sipEvent));
        verify(mMockCallback2).onSipEvent(eq(sipEvent));

        ImsCallDiagnosticsInfo callEvent = new ImsCallDiagnosticsInfo(
                "call2", 0, 0, false, false, 18,
                System.currentTimeMillis());
        service.notifyCallStateEvent(callEvent);

        verify(mMockCallback1).onCallStateEvent(eq(callEvent));
        verify(mMockCallback2).onCallStateEvent(eq(callEvent));
    }
}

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

package android.telephony.ims.diagnostics;

import static org.junit.Assert.assertNotNull;
import static org.junit.Assert.assertNull;
import static org.mockito.Mockito.doThrow;
import static org.mockito.Mockito.mock;
import static org.mockito.Mockito.verify;
import static org.mockito.Mockito.when;

import android.content.Intent;
import android.os.IBinder;
import android.os.RemoteException;
import android.testing.AndroidTestingRunner;

import androidx.test.filters.SmallTest;

import org.junit.Before;
import org.junit.Test;
import org.junit.runner.RunWith;
import org.mockito.Mock;
import org.mockito.MockitoAnnotations;

@RunWith(AndroidTestingRunner.class)
@SmallTest
public class ImsDiagnosticServiceBaseTest {

    private TestDiagnosticService mService;
    @Mock private IImsDiagnosticCallback mMockCallback1;
    @Mock private IImsDiagnosticCallback mMockCallback2;
    @Mock private IBinder mMockBinder1;
    @Mock private IBinder mMockBinder2;

    private static class TestDiagnosticService extends ImsDiagnosticServiceBase {
        void triggerBroadcast(String eventName, CallbackAction action) {
            broadcastToCallbacks(eventName, action);
        }
    }

    @Before
    public void setUp() throws Exception {
        MockitoAnnotations.initMocks(this);
        mService = new TestDiagnosticService();

        when(mMockCallback1.asBinder()).thenReturn(mMockBinder1);
        when(mMockCallback2.asBinder()).thenReturn(mMockBinder2);
    }

    @Test
    public void testOnBind_CorrectAction() {
        Intent intent = new Intent(IImsDiagnosticService.class.getName());
        IBinder binder = mService.onBind(intent);
        assertNotNull(binder);
    }

    @Test
    public void testOnBind_IncorrectAction() {
        Intent intent = new Intent("incorrect.action");
        IBinder binder = mService.onBind(intent);
        assertNull(binder);
    }

    @Test
    public void testRegisterAndBroadcast() throws Exception {
        IImsDiagnosticService.Stub binder = (IImsDiagnosticService.Stub) mService.onBind(
                new Intent(IImsDiagnosticService.class.getName()));

        binder.registerCallback(mMockCallback1);
        binder.registerCallback(mMockCallback2);

        ImsSipDiagnosticsInfo event = mock(ImsSipDiagnosticsInfo.class);
        mService.triggerBroadcast("onSipEvent", callback -> callback.onSipEvent(event));

        verify(mMockCallback1).onSipEvent(event);
        verify(mMockCallback2).onSipEvent(event);
    }

    @Test
    public void testUnregister() throws Exception {
        IImsDiagnosticService.Stub binder = (IImsDiagnosticService.Stub) mService.onBind(
                new Intent(IImsDiagnosticService.class.getName()));

        binder.registerCallback(mMockCallback1);
        binder.unregisterCallback(mMockCallback1);
        org.mockito.Mockito.clearInvocations(mMockCallback1);

        ImsSipDiagnosticsInfo event = mock(ImsSipDiagnosticsInfo.class);
        mService.triggerBroadcast("onSipEvent", callback -> callback.onSipEvent(event));

        // Verify: Should NOT receive event
        org.mockito.Mockito.verifyNoInteractions(mMockCallback1);
    }

    @Test
    public void testBroadcastResilience_RemoteException() throws Exception {
        IImsDiagnosticService.Stub binder = (IImsDiagnosticService.Stub) mService.onBind(
                new Intent(IImsDiagnosticService.class.getName()));

        binder.registerCallback(mMockCallback1);
        binder.registerCallback(mMockCallback2);

        ImsSipDiagnosticsInfo event = mock(ImsSipDiagnosticsInfo.class);

        // Stub callback1 to throw RemoteException
        doThrow(new RemoteException("Test Failure")).when(mMockCallback1).onSipEvent(event);

        mService.triggerBroadcast("onSipEvent", callback -> callback.onSipEvent(event));

        // Verify: callback1 failed, but callback2 should still be called
        verify(mMockCallback1).onSipEvent(event);
        verify(mMockCallback2).onSipEvent(event);
    }

    @Test
    public void testOnUnbind_KillsCallbacks() throws Exception {
        IImsDiagnosticService.Stub binder = (IImsDiagnosticService.Stub) mService.onBind(
                new Intent(IImsDiagnosticService.class.getName()));

        binder.registerCallback(mMockCallback1);

        mService.onUnbind(new Intent(IImsDiagnosticService.class.getName()));
        org.mockito.Mockito.clearInvocations(mMockCallback1);

        ImsSipDiagnosticsInfo event = mock(ImsSipDiagnosticsInfo.class);
        mService.triggerBroadcast("onSipEvent", callback -> callback.onSipEvent(event));

        // Verify: RemoteCallbackList should be killed, so no broadcast happens
        org.mockito.Mockito.verifyNoInteractions(mMockCallback1);
    }
}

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

import static org.junit.Assert.assertEquals;
import static org.mockito.ArgumentMatchers.any;
import static org.mockito.ArgumentMatchers.anyInt;
import static org.mockito.ArgumentMatchers.eq;
import static org.mockito.Mockito.mock;
import static org.mockito.Mockito.verify;
import static org.mockito.Mockito.when;

import android.content.Context;
import android.testing.AndroidTestingRunner;

import androidx.test.filters.SmallTest;

import org.junit.Before;
import org.junit.Test;
import org.junit.runner.RunWith;
import org.mockito.Mock;
import org.mockito.MockitoAnnotations;

import java.util.ArrayList;
import java.util.concurrent.Executor;

@RunWith(AndroidTestingRunner.class)
@SmallTest
public class ImsStackDiagnosticsManagerTest {

    @Mock private Context mContext;
    @Mock private ImsStackDiagnosticsManager.Listener mMockListener;
    @Mock private ImsStackDiagnosticsManager.ServiceConnectionListener mMockConnectionListener;

    private TestExecutor mExecutor;

    @Before
    public void setUp() throws Exception {
        MockitoAnnotations.initMocks(this);
        mExecutor = new TestExecutor();
        when(mContext.getApplicationContext()).thenReturn(mContext);

        // Setup service mocking
        when(mContext.bindService(any(), any(), anyInt())).thenReturn(true);

    }

    @Test
    public void testAddListener() throws Exception {
        ImsStackDiagnosticsManager manager = new ImsStackDiagnosticsManager(
                mContext, mExecutor, mMockConnectionListener);

        manager.addListener(mExecutor, mMockListener);

        java.lang.reflect.Field listenersField = ImsStackDiagnosticsManager.class
                .getDeclaredField("mListeners");
        listenersField.setAccessible(true);
        java.util.Map<?, ?> listeners = (java.util.Map<?, ?>) listenersField.get(manager);
        assertEquals(1, listeners.size());
    }

    @Test
    public void testConnect_FailureNotifiesListener() throws Exception {
        when(mContext.bindService(any(), any(), anyInt())).thenReturn(false);

        ImsStackDiagnosticsManager.ServiceConnectionListener mockConnectionListener =
                mock(ImsStackDiagnosticsManager.ServiceConnectionListener.class);
        ImsStackDiagnosticsManager manager = new ImsStackDiagnosticsManager(
                mContext, mExecutor, mockConnectionListener);

        manager.connect();
        mExecutor.flush();

        verify(mockConnectionListener).onConnectionUnavailable();
    }

    /**
     * Internal test executor to verify threading.
     */
    private static class TestExecutor implements Executor {
        private final ArrayList<Runnable> mRunnables = new ArrayList<>();

        @Override
        public void execute(Runnable command) {
            mRunnables.add(command);
        }

        void flush() {
            ArrayList<Runnable> currentRunnables = new ArrayList<>(mRunnables);
            mRunnables.clear();
            for (Runnable r : currentRunnables) {
                r.run();
            }
        }
    }

    @Test
    public void testCallbackWrapper_broadcastsToAll() throws Exception {
        ImsStackDiagnosticsManager manager = new ImsStackDiagnosticsManager(
                mContext, mExecutor, mMockConnectionListener);

        ImsStackDiagnosticsManager.Listener mockListener1 =
                mock(ImsStackDiagnosticsManager.Listener.class);
        ImsStackDiagnosticsManager.Listener mockListener2 =
                mock(ImsStackDiagnosticsManager.Listener.class);

        manager.addListener(mExecutor, mockListener1);
        manager.addListener(mExecutor, mockListener2);

        // Get the internal CallbackWrapper
        Class<?> wrapperClass = Class.forName(
                "android.telephony.ims.diagnostics.ImsStackDiagnosticsManager$CallbackWrapper");
        java.lang.reflect.Constructor<?> constructor =
                wrapperClass.getDeclaredConstructor(ImsStackDiagnosticsManager.class);
        constructor.setAccessible(true);
        IImsDiagnosticCallback.Stub wrapper =
                (IImsDiagnosticCallback.Stub) constructor.newInstance(manager);

        java.lang.reflect.Field wrapperField = ImsStackDiagnosticsManager.class
                .getDeclaredField("mCallbackWrapper");
        wrapperField.setAccessible(true);
        wrapperField.set(manager, wrapper);

        // Create an event for Slot 0
        ImsSipDiagnosticsInfo event = new ImsSipDiagnosticsInfo(
                1, 0, 1000L, true, "INVITE", 10, 200,
                new ArrayList<>(), "sdp", null, "full");

        wrapper.onSipEvent(event);
        mExecutor.flush();

        // Verify: Both listeners should receive it
        verify(mockListener1).onSipEvent(eq(event));
        verify(mockListener2).onSipEvent(eq(event));
    }
}

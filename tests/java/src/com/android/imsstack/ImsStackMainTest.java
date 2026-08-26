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

package com.android.imsstack;

import static com.android.imsstack.base.TestAppContext.SLOT0;

import static org.junit.Assert.assertEquals;
import static org.junit.Assert.assertFalse;
import static org.junit.Assert.assertTrue;
import static org.mockito.ArgumentMatchers.any;
import static org.mockito.Mockito.mock;
import static org.mockito.Mockito.verify;
import static org.mockito.Mockito.when;

import android.content.Intent;
import android.telephony.TelephonyManager;
import android.testing.AndroidTestingRunner;
import android.testing.TestableLooper;

import androidx.test.filters.SmallTest;

import com.android.imsstack.base.ContentProviderProxy.SettingsProxy;
import com.android.imsstack.base.DeviceConfig;
import com.android.imsstack.base.TestAppContext;
import com.android.imsstack.core.agents.AgentFactory;
import com.android.imsstack.core.agents.IPhoneStateNotifier;
import com.android.imsstack.core.agents.ImsPhoneStateListener;
import com.android.imsstack.core.agents.PhoneStateInterface;

import org.junit.After;
import org.junit.Before;
import org.junit.Test;
import org.junit.runner.RunWith;
import org.mockito.ArgumentCaptor;
import org.mockito.Mock;
import org.mockito.MockitoAnnotations;

@RunWith(AndroidTestingRunner.class)
@TestableLooper.RunWithLooper
public class ImsStackMainTest {
    @Mock private SettingsProxy mSettingsProxy;
    @Mock private ServiceLoader mServiceLoader;

    private TestableLooper mTestableLooper;
    private TestAppContext mTestAppContext;
    private ImsStackMain mImsStackMain;

    @Before
    public void setUp() throws Exception {
        MockitoAnnotations.initMocks(this);

        mTestableLooper = TestableLooper.get(this);
        mTestAppContext = new TestAppContext(new ContextFixture().getTestDouble());
        mTestAppContext.setUpWithLooper(mTestableLooper.getLooper());

        when(mTestAppContext.getContentProviderProxy().getGlobalSettings())
                .thenReturn(mSettingsProxy);

        mImsStackMain = new ImsStackMain(mServiceLoader);
    }

    @After
    public void tearDown() throws Exception {
        mTestAppContext.tearDown();
        mTestAppContext = null;
        mTestableLooper = null;
    }

    @Test
    @SmallTest
    public void handleMultiSimConfigChanged() throws Exception {
        // Initial state
        DeviceConfig.setActiveSimCount(1);
        assertEquals(1, DeviceConfig.getActiveSimCount());

        Intent intent = new Intent(TelephonyManager.ACTION_MULTI_SIM_CONFIG_CHANGED);
        intent.putExtra(TelephonyManager.EXTRA_ACTIVE_SIM_SUPPORTED_COUNT, 2);

        TestAppContext.invokeMethod(mImsStackMain, "handleMultiSimConfigChanged",
                new Class[] {Intent.class}, new Object[] {intent});

        // Verify DeviceConfig is updated
        assertEquals(2, DeviceConfig.getActiveSimCount());

        verify(mServiceLoader).setNativeDeviceConfig();
    }

    @Test
    @SmallTest
    public void isImsCallInProgress_callIdle_returnsFalse() {
        PhoneStateInterface phoneState = mock(PhoneStateInterface.class);
        when(phoneState.getImsCallState()).thenReturn(TelephonyManager.CALL_STATE_IDLE);
        AgentFactory.getInstance().setAgent(PhoneStateInterface.class, phoneState, SLOT0);

        boolean inProgress = (boolean) TestAppContext.invokeMethod(mImsStackMain,
                "isImsCallInProgress", new Class[] {int.class}, new Object[] {SLOT0});

        assertFalse(inProgress);

        AgentFactory.getInstance().setAgent(PhoneStateInterface.class, null, SLOT0);
    }

    @Test
    @SmallTest
    public void isImsCallInProgress_callActive_returnsTrue() {
        PhoneStateInterface phoneState = mock(PhoneStateInterface.class);
        when(phoneState.getImsCallState()).thenReturn(TelephonyManager.CALL_STATE_OFFHOOK);
        AgentFactory.getInstance().setAgent(PhoneStateInterface.class, phoneState, SLOT0);

        boolean inProgress = (boolean) TestAppContext.invokeMethod(mImsStackMain,
                "isImsCallInProgress", new Class[] {int.class}, new Object[] {SLOT0});

        assertTrue(inProgress);

        AgentFactory.getInstance().setAgent(PhoneStateInterface.class, null, SLOT0);
    }

    @Test
    @SmallTest
    public void isImsCallInProgress_callRinging_returnsTrue() {
        PhoneStateInterface phoneState = mock(PhoneStateInterface.class);
        when(phoneState.getImsCallState()).thenReturn(TelephonyManager.CALL_STATE_RINGING);
        AgentFactory.getInstance().setAgent(PhoneStateInterface.class, phoneState, SLOT0);

        boolean inProgress = (boolean) TestAppContext.invokeMethod(mImsStackMain,
                "isImsCallInProgress", new Class[] {int.class}, new Object[] {SLOT0});

        assertTrue(inProgress);

        AgentFactory.getInstance().setAgent(PhoneStateInterface.class, null, SLOT0);
    }

    @Test
    @SmallTest
    public void registerAndUnregisterCallStateListener() {
        PhoneStateInterface phoneState = mock(PhoneStateInterface.class);
        IPhoneStateNotifier notifier = mock(IPhoneStateNotifier.class);
        when(phoneState.createNotifier(any())).thenReturn(notifier);
        AgentFactory.getInstance().setAgent(PhoneStateInterface.class, phoneState, SLOT0);

        ImsStackMain.SlotState slotState = new ImsStackMain.SlotState(SLOT0);

        TestAppContext.invokeMethod(mImsStackMain, "registerCallStateListener",
                new Class[] {ImsStackMain.SlotState.class}, new Object[] {slotState});

        verify(phoneState).addNotifier(notifier);

        TestAppContext.invokeMethod(mImsStackMain, "unregisterCallStateListener",
                new Class[] {ImsStackMain.SlotState.class}, new Object[] {slotState});

        verify(phoneState).removeNotifier(notifier);

        AgentFactory.getInstance().setAgent(PhoneStateInterface.class, null, SLOT0);
    }

    @Test
    @SmallTest
    public void callStateListener_onCallEnded_triggersHandleCallEnded() {
        PhoneStateInterface phoneState = mock(PhoneStateInterface.class);
        IPhoneStateNotifier notifier = mock(IPhoneStateNotifier.class);
        ArgumentCaptor<ImsPhoneStateListener> listenerCaptor =
                ArgumentCaptor.forClass(ImsPhoneStateListener.class);
        when(phoneState.createNotifier(listenerCaptor.capture())).thenReturn(notifier);
        AgentFactory.getInstance().setAgent(PhoneStateInterface.class, phoneState, SLOT0);

        ImsStackMain.SlotState slotState = new ImsStackMain.SlotState(SLOT0);
        slotState.setPendingServiceRestart(true);

        TestAppContext.invokeMethod(mImsStackMain, "registerCallStateListener",
                new Class[] {ImsStackMain.SlotState.class}, new Object[] {slotState});

        // Verify non-idle state does NOT clear pending restart
        ImsPhoneStateListener listener = listenerCaptor.getValue();
        listener.onCallStateChanged(TelephonyManager.CALL_STATE_OFFHOOK);

        assertTrue(slotState.hasPendingServiceRestart());

        // Verify CALL_STATE_IDLE triggers call ended handling and clears pending restart
        listener.onCallStateChanged(TelephonyManager.CALL_STATE_IDLE);

        assertFalse(slotState.hasPendingServiceRestart());
        verify(phoneState).removeNotifier(notifier);
        verify(mServiceLoader).stop(SLOT0);
        verify(mServiceLoader).start(SLOT0);

        AgentFactory.getInstance().setAgent(PhoneStateInterface.class, null, SLOT0);
    }

    @Test
    @SmallTest
    public void handleCallEnded_noPendingRestart_isNoOp() {
        ImsStackMain.SlotState slotState = new ImsStackMain.SlotState(SLOT0);
        slotState.setPendingServiceRestart(false);

        TestAppContext.invokeMethod(mImsStackMain, "handleCallEnded",
                new Class[] {ImsStackMain.SlotState.class}, new Object[] {slotState});

        assertFalse(slotState.hasPendingServiceRestart());
    }

    @Test
    @SmallTest
    public void stop_unregistersCallStateListener() {
        PhoneStateInterface phoneState = mock(PhoneStateInterface.class);
        IPhoneStateNotifier notifier = mock(IPhoneStateNotifier.class);
        when(phoneState.createNotifier(any())).thenReturn(notifier);
        AgentFactory.getInstance().setAgent(PhoneStateInterface.class, phoneState, SLOT0);

        mImsStackMain.start(mTestAppContext.getContext());

        ImsStackMain.SlotState slotState = (ImsStackMain.SlotState) TestAppContext.invokeMethod(
                mImsStackMain, "getSlotState", new Class[] {int.class}, new Object[] {SLOT0});
        slotState.setPendingServiceRestart(true);

        TestAppContext.invokeMethod(mImsStackMain, "registerCallStateListener",
                new Class[] {ImsStackMain.SlotState.class}, new Object[] {slotState});

        verify(phoneState).addNotifier(notifier);

        // Calling stop() should clean up listeners
        mImsStackMain.stop();

        verify(phoneState).removeNotifier(notifier);

        AgentFactory.getInstance().setAgent(PhoneStateInterface.class, null, SLOT0);
    }
}

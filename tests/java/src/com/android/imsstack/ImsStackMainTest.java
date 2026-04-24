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

import static org.junit.Assert.assertEquals;
import static org.mockito.ArgumentMatchers.any;
import static org.mockito.ArgumentMatchers.eq;
import static org.mockito.Mockito.atLeastOnce;
import static org.mockito.Mockito.verify;

import android.content.Intent;
import android.telephony.TelephonyManager;

import androidx.test.filters.SmallTest;

import com.android.imsstack.base.DeviceConfig;
import com.android.imsstack.base.TestAppContext;
import com.android.imsstack.jni.JniIms;
import com.android.imsstack.jni.JniImsProxy;
import com.android.imsstack.jni.NativeCommands;

import org.junit.After;
import org.junit.Before;
import org.junit.Test;
import org.junit.runner.RunWith;
import org.junit.runners.JUnit4;
import org.mockito.Mock;
import org.mockito.MockitoAnnotations;

@RunWith(JUnit4.class)
public class ImsStackMainTest {
    @Mock private JniIms mJniIms;

    private ContextFixture mContextFixture;
    private TestAppContext mTestAppContext;
    private ImsStackMain mImsStackMain;

    @Before
    public void setUp() throws Exception {
        MockitoAnnotations.initMocks(this);

        mContextFixture = new ContextFixture();
        mTestAppContext = new TestAppContext(mContextFixture.getTestDouble());
        mTestAppContext.setUp();
        JniImsProxy.setJniIms(mJniIms);

        mImsStackMain = new ImsStackMain();
    }

    @After
    public void tearDown() throws Exception {
        JniImsProxy.setJniIms(null);
        mTestAppContext.tearDown();
        mTestAppContext = null;
    }

    @Test
    @SmallTest
    public void testHandleMultiSimConfigChanged() throws Exception {
        // Initial state
        DeviceConfig.setActiveSimCount(1);
        assertEquals(1, DeviceConfig.getActiveSimCount());

        Intent intent = new Intent(TelephonyManager.ACTION_MULTI_SIM_CONFIG_CHANGED);
        intent.putExtra(TelephonyManager.EXTRA_ACTIVE_SIM_SUPPORTED_COUNT, 2);

        TestAppContext.invokeMethod(mImsStackMain, "handleMultiSimConfigChanged",
                new Class[] {Intent.class}, new Object[] {intent});

        // Verify DeviceConfig is updated
        assertEquals(2, DeviceConfig.getActiveSimCount());

        // Verify native layer is updated
        verify(mJniIms, atLeastOnce())
                .sendCommand(eq(NativeCommands.CMD_SET_DEVICE_CONFIG), eq(-1), any());
    }
}

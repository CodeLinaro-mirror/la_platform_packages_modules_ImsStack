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

package com.android.imsstack.its.imsmedia;

import android.content.Context;
import android.telephony.imsmedia.IImsMediaCallback;
import android.telephony.imsmedia.ImsMediaManager;
import android.telephony.imsmedia.ImsMediaSession;
import android.telephony.imsmedia.RtpConfig;
import android.telephony.imsmedia.VideoConfig;
import android.util.Log;

import androidx.annotation.NonNull;
import androidx.annotation.Nullable;

import com.android.imsstack.base.ImsMediaManagerProxy;

import java.net.DatagramSocket;
import java.util.concurrent.Executor;

/**
 * A simulated in-process implementation of {@link ImsMediaManagerProxy} for testing.
 */
public class SimulatedImsMediaManager implements ImsMediaManagerProxy {
    private static final String TAG = "SimulatedImsMediaManager";
    private final MockImsMedia mMockImsMedia;
    private ImsMediaManager.OnConnectedCallback mCallback;
    private Executor mExecutor;

    public SimulatedImsMediaManager() {
        Log.d(TAG, "SimulatedImsMediaManager created");
        mMockImsMedia = new MockImsMedia();
    }

    @Override
    public ImsMediaManagerProxy getNewInstance() {
        return new SimulatedImsMediaManager();
    }

    @Override
    public void initialize(@NonNull Context context, @NonNull Executor executor,
            @NonNull ImsMediaManager.OnConnectedCallback callback) {
        mExecutor = executor;
        mCallback = callback;
        Log.d(TAG, "initialize simulated manager");
        executor.execute(() -> callback.onConnected());
    }

    @Override
    public void openSession(@NonNull final DatagramSocket rtpSocket,
            @NonNull final DatagramSocket rtcpSocket,
            final @ImsMediaSession.SessionType int sessionType,
            @Nullable final RtpConfig rtpConfig,
            @NonNull final Executor executor,
            @NonNull final ImsMediaManager.SessionCallback callback) {
        Log.d(TAG, "openSession: type=" + sessionType);
        try {
            callback.setExecutor(executor);
            mMockImsMedia.openSession(null, null, sessionType, rtpConfig, callback.getBinder());
        } catch (Exception e) {
            Log.e(TAG, "Failed to openSession in mock", e);
        }
    }

    @Override
    public void closeSession(@NonNull ImsMediaSession session) {
        Log.d(TAG, "closeSession");
        try {
            mMockImsMedia.closeSession(session.getBinder());
        } catch (Exception e) {
            Log.e(TAG, "Failed to closeSession in mock", e);
        }
    }

    @Override
    public void generateVideoSprop(@NonNull VideoConfig[] videoConfigList,
            @NonNull ImsMediaManager.ImsMediaManagerCallback callback) {
        Log.d(TAG, "generateVideoSprop");
        try {
            IImsMediaCallback aidlCallback = new IImsMediaCallback.Stub() {
                @Override
                public void onVideoSpropResponse(String[] spropList) {
                    callback.onVideoSpropResponse(spropList);
                }
            };
            mMockImsMedia.generateVideoSprop(videoConfigList, aidlCallback.asBinder());
        } catch (Exception e) {
            Log.e(TAG, "Failed to generateVideoSprop in mock", e);
        }
    }

    @Override
    public void release() {
        Log.d(TAG, "release simulated manager");
        if (mCallback != null && mExecutor != null) {
            mExecutor.execute(() -> mCallback.onDisconnected());
        }
        mMockImsMedia.release();
    }

    @Override
    public void setTestMode(int testMode) {
        Log.d(TAG, "setTestMode: " + testMode);
    }

    /**
     * Returns the local MockImsMedia instance for test control.
     */
    public MockImsMedia getMockImsMedia() {
        return mMockImsMedia;
    }
}

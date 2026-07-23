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

package com.android.imsstack.base;

import android.content.Context;
import android.telephony.imsmedia.ImsMediaManager;
import android.telephony.imsmedia.ImsMediaSession;
import android.telephony.imsmedia.RtpConfig;
import android.telephony.imsmedia.VideoConfig;

import androidx.annotation.NonNull;
import androidx.annotation.Nullable;

import java.net.DatagramSocket;
import java.util.concurrent.Executor;

/**
 * Production implementation of {@link ImsMediaManagerProxy} that delegates to
 * {@link ImsMediaManager}.
 */
public class ImsMediaManagerProxyImpl implements ImsMediaManagerProxy {
    private ImsMediaManager mImsMediaManager;

    @Override
    public ImsMediaManagerProxy getNewInstance() {
        return new ImsMediaManagerProxyImpl();
    }

    @Override
    public void initialize(@NonNull Context context, @NonNull Executor executor,
            @NonNull ImsMediaManager.OnConnectedCallback callback) {
        mImsMediaManager = new ImsMediaManager(context, executor, callback);
    }

    @Override
    public void openSession(@NonNull final DatagramSocket rtpSocket,
            @NonNull final DatagramSocket rtcpSocket,
            final @ImsMediaSession.SessionType int sessionType,
            @Nullable final RtpConfig rtpConfig,
            @NonNull final Executor executor,
            @NonNull final ImsMediaManager.SessionCallback callback) {
        if (mImsMediaManager != null) {
            mImsMediaManager.openSession(
                    rtpSocket, rtcpSocket, sessionType, rtpConfig, executor, callback);
        }
    }

    @Override
    public void closeSession(@NonNull ImsMediaSession session) {
        if (mImsMediaManager != null) {
            mImsMediaManager.closeSession(session);
        }
    }

    @Override
    public void generateVideoSprop(@NonNull VideoConfig[] videoConfigList,
            @NonNull ImsMediaManager.ImsMediaManagerCallback callback) {
        if (mImsMediaManager != null) {
            mImsMediaManager.generateVideoSprop(videoConfigList, callback);
        }
    }

    @Override
    public void release() {
        if (mImsMediaManager != null) {
            mImsMediaManager.release();
            mImsMediaManager = null;
        }
    }

    @Override
    public void setTestMode(int testMode) {
        if (mImsMediaManager != null) {
            mImsMediaManager.setTestMode(testMode);
        }
    }
}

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
 * A proxy interface to access the APIs of {@link ImsMediaManager}.
 */
public interface ImsMediaManagerProxy {
    /**
     * Creates and returns a new instance of the proxy.
     */
    ImsMediaManagerProxy getNewInstance();

    /**
     * Initializes the manager connection.
     */
    void initialize(@NonNull Context context, @NonNull Executor executor,
            @NonNull ImsMediaManager.OnConnectedCallback callback);

    /**
     * Opens a RTP session.
     */
    void openSession(@NonNull DatagramSocket rtpSocket,
            @NonNull DatagramSocket rtcpSocket,
            @ImsMediaSession.SessionType int sessionType,
            @Nullable RtpConfig rtpConfig,
            @NonNull Executor executor,
            @NonNull ImsMediaManager.SessionCallback callback);

    /**
     * Closes the RTP session.
     */
    void closeSession(@NonNull ImsMediaSession session);

    /**
     * Generates SPROP for video configurations.
     */
    void generateVideoSprop(@NonNull VideoConfig[] videoConfigList,
            @NonNull ImsMediaManager.ImsMediaManagerCallback callback);

    /**
     * Unbinds the service connection.
     */
    void release();

    /**
     * Sets the test mode for the service.
     */
    void setTestMode(int testMode);
}

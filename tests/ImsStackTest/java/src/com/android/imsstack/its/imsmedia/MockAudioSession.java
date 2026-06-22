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

import android.os.Handler;
import android.os.IBinder;
import android.os.RemoteException;
import android.telephony.imsmedia.AudioConfig;
import android.telephony.imsmedia.IImsAudioSession;
import android.telephony.imsmedia.IImsAudioSessionCallback;
import android.telephony.imsmedia.MediaQualityStatus;
import android.telephony.imsmedia.MediaQualityThreshold;
import android.util.Log;

import java.util.List;

/**
 * Local in-process mock implementation of {@link IImsAudioSession}.
 */
public class MockAudioSession extends MockSession {
    private static final String TAG = "MockAudioSession";
    private final IImsAudioSessionCallback mCallback;

    private final IImsAudioSession.Stub mSessionBinder = new IImsAudioSession.Stub() {
        @Override
        public int getSessionId() {
            return mSessionId;
        }

        @Override
        public void modifySession(AudioConfig config) {
            Log.d(TAG, "modifySession: " + config);
            mHandler.post(() -> {
                try {
                    Log.d(TAG, "Notifying modifySession response: SUCCESS");
                    mCallback.onModifySessionResponse(config, 0); // 0 = SUCCESS
                } catch (RemoteException e) {
                    Log.e(TAG, "Failed to notify modify session response", e);
                }
            });
        }

        @Override
        public void confirmConfig(AudioConfig config) {
            Log.d(TAG, "confirmConfig: " + config);
        }

        @Override
        public void addConfig(AudioConfig config) {
            Log.d(TAG, "addConfig: " + config);
        }

        @Override
        public void deleteConfig(AudioConfig config) {
            Log.d(TAG, "deleteConfig: " + config);
        }

        @Override
        public void sendDtmf(char dtmf, int duration) {
            Log.d(TAG, "sendDtmf: " + dtmf);
        }

        @Override
        public void startDtmf(char dtmf) {
            Log.d(TAG, "startDtmf: " + dtmf);
        }

        @Override
        public void stopDtmf() {
            Log.d(TAG, "stopDtmf");
        }

        @Override
        public void sendHeaderExtension(List<android.telephony.ims.RtpHeaderExtension> extensions) {
            Log.d(TAG, "sendHeaderExtension");
        }

        @Override
        public void setMediaQualityThreshold(MediaQualityThreshold threshold) {
            Log.d(TAG, "setMediaQualityThreshold: " + threshold);
        }

        @Override
        public void adjustDelay(int delay) {
            Log.d(TAG, "adjustDelay: " + delay);
        }

        @Override
        public void requestRtpReceptionStats(int intervalMs) {
            Log.d(TAG, "requestRtpReceptionStats: " + intervalMs);
        }
    };

    public MockAudioSession(int sessionId, IImsAudioSessionCallback callback, Handler handler) {
        super(sessionId, handler);
        mCallback = callback;
    }

    @Override
    public IBinder asBinder() {
        return mSessionBinder.asBinder();
    }

    @Override
    public void notifyOpenSuccess() throws RemoteException {
        if (mCallback != null) {
            mCallback.onOpenSessionSuccess(mSessionBinder);
        }
    }

    @Override
    public void notifyClosed() throws RemoteException {
        if (mCallback != null) {
            mCallback.onSessionClosed();
        }
    }

    // --- Extra Test Support APIs (Directly callable in-process by test runner) ---

    /**
     * Simulates a media quality threshold status update.
     */
    public void triggerQualityStatusUpdate(int packetLoss, int jitter) {
        mHandler.post(() -> {
            try {
                if (mCallback != null) {
                    Log.d(TAG, "Triggering mock quality status update (loss="
                            + packetLoss + ", jitter=" + jitter + ")");
                    MediaQualityStatus status = new MediaQualityStatus.Builder()
                            .setRtpInactivityTimeMillis(0)
                            .setRtcpInactivityTimeMillis(0)
                            .setRtpPacketLossRate(packetLoss)
                            .setRtpJitterMillis(jitter)
                            .build();
                    mCallback.notifyMediaQualityStatus(status);
                }
            } catch (RemoteException e) {
                Log.e(TAG, "Failed to notify quality status", e);
            }
        });
    }

    /**
     * Simulates a media operation failure.
     */
    public void triggerOperationFailure(int errorCode) {
        mHandler.post(() -> {
            try {
                if (mCallback != null) {
                    Log.d(TAG, "Triggering mock operation failure: " + errorCode);
                    mCallback.onOpenSessionFailure(errorCode);
                }
            } catch (RemoteException e) {
                Log.e(TAG, "Failed to notify operation failure", e);
            }
        });
    }
}

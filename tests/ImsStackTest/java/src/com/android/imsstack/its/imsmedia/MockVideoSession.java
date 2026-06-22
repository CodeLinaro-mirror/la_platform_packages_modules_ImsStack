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
import android.telephony.imsmedia.IImsVideoSession;
import android.telephony.imsmedia.IImsVideoSessionCallback;
import android.telephony.imsmedia.MediaQualityThreshold;
import android.telephony.imsmedia.VideoConfig;
import android.util.Log;
import android.view.Surface;

import java.util.List;

/**
 * Local in-process mock implementation of {@link IImsVideoSession}.
 */
public class MockVideoSession extends MockSession {
    private static final String TAG = "MockVideoSession";
    private final IImsVideoSessionCallback mCallback;

    private final IImsVideoSession.Stub mSessionBinder = new IImsVideoSession.Stub() {
        @Override
        public int getSessionId() {
            return mSessionId;
        }

        @Override
        public void modifySession(VideoConfig config) {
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
        public void setPreviewSurface(Surface surface) {
            Log.d(TAG, "setPreviewSurface");
        }

        @Override
        public void setDisplaySurface(Surface surface) {
            Log.d(TAG, "setDisplaySurface");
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
        public void requestVideoDataUsage() {
            Log.d(TAG, "requestVideoDataUsage");
            mHandler.post(() -> {
                try {
                    Log.d(TAG, "Notifying video data usage: 123456");
                    mCallback.notifyVideoDataUsage(123456L);
                } catch (RemoteException e) {
                    Log.e(TAG, "Failed to notify video data usage", e);
                }
            });
        }

        @Override
        public void requestRtpReceptionStats(int intervalMs) {
            Log.d(TAG, "requestRtpReceptionStats");
        }

        @Override
        public void adjustDelay(int delay) {
            Log.d(TAG, "adjustDelay: " + delay);
        }
    };

    public MockVideoSession(int sessionId, IImsVideoSessionCallback callback, Handler handler) {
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
}

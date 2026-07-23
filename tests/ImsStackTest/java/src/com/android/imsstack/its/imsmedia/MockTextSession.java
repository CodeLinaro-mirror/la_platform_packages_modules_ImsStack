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
import android.telephony.imsmedia.IImsTextSession;
import android.telephony.imsmedia.IImsTextSessionCallback;
import android.telephony.imsmedia.MediaQualityThreshold;
import android.telephony.imsmedia.TextConfig;
import android.util.Log;

/**
 * Local in-process mock implementation of {@link IImsTextSession}.
 */
public class MockTextSession extends MockSession {
    private static final String TAG = "MockTextSession";
    private final IImsTextSessionCallback mCallback;

    private final IImsTextSession.Stub mSessionBinder = new IImsTextSession.Stub() {
        @Override
        public int getSessionId() {
            return mSessionId;
        }

        @Override
        public void modifySession(TextConfig config) {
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
        public void sendRtt(String text) {
            Log.d(TAG, "sendRtt: " + text);
        }

        @Override
        public void setMediaQualityThreshold(MediaQualityThreshold threshold) {
            Log.d(TAG, "setMediaQualityThreshold: " + threshold);
        }
    };

    public MockTextSession(int sessionId, IImsTextSessionCallback callback, Handler handler) {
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

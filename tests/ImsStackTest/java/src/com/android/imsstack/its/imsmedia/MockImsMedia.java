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
import android.os.HandlerThread;
import android.os.IBinder;
import android.os.ParcelFileDescriptor;
import android.os.RemoteException;
import android.telephony.imsmedia.IImsAudioSessionCallback;
import android.telephony.imsmedia.IImsMedia;
import android.telephony.imsmedia.IImsMediaCallback;
import android.telephony.imsmedia.IImsTextSessionCallback;
import android.telephony.imsmedia.IImsVideoSessionCallback;
import android.telephony.imsmedia.ImsMediaSession;
import android.telephony.imsmedia.RtpConfig;
import android.telephony.imsmedia.VideoConfig;
import android.util.Log;
import android.util.SparseArray;

/**
 * Local in-process stub implementation of {@link IImsMedia}.
 */
public class MockImsMedia extends IImsMedia.Stub {
    private static final String TAG = "MockImsMedia";
    private final SparseArray<MockSession> mSessions = new SparseArray<>();
    private int mNextSessionId = 1;
    private final HandlerThread mHandlerThread;
    private final Handler mHandler;

    public MockImsMedia() {
        mHandlerThread = new HandlerThread("MockImsMediaThread");
        mHandlerThread.start();
        mHandler = new Handler(mHandlerThread.getLooper());
    }

    @Override
    public void openSession(
            ParcelFileDescriptor rtpFd,
            ParcelFileDescriptor rtcpFd,
            int sessionType,
            RtpConfig rtpConfig,
            IBinder callback) throws RemoteException {

        final int sessionId = mNextSessionId++;
        Log.d(TAG, "openSession: type=" + sessionType + ", id=" + sessionId);

        MockSession session;
        if (sessionType == ImsMediaSession.SESSION_TYPE_AUDIO) {
            session = new MockAudioSession(
                    sessionId, IImsAudioSessionCallback.Stub.asInterface(callback), mHandler);
        } else if (sessionType == ImsMediaSession.SESSION_TYPE_VIDEO) {
            session = new MockVideoSession(
                    sessionId, IImsVideoSessionCallback.Stub.asInterface(callback), mHandler);
        } else if (sessionType == ImsMediaSession.SESSION_TYPE_RTT) {
            session = new MockTextSession(
                    sessionId, IImsTextSessionCallback.Stub.asInterface(callback), mHandler);
        } else {
            Log.e(TAG, "Unknown session type: " + sessionType);
            return;
        }

        synchronized (mSessions) {
            mSessions.put(sessionId, session);
        }

        // Asynchronously notify success to stack after a small delay to simulate native completion
        mHandler.postDelayed(() -> {
            boolean sessionExists;
            synchronized (mSessions) {
                sessionExists = (mSessions.get(sessionId) != null);
            }
            if (!sessionExists) {
                Log.d(TAG, "Session " + sessionId + " was closed before open completion");
                return;
            }
            try {
                Log.d(TAG, "Notifying open success for session " + sessionId);
                session.notifyOpenSuccess();
            } catch (RemoteException e) {
                Log.e(TAG, "Failed to notify open success for session " + sessionId, e);
            }
        }, 50);
    }

    @Override
    public void closeSession(IBinder sessionBinder) throws RemoteException {
        Log.d(TAG, "closeSession");
        synchronized (mSessions) {
            for (int i = 0; i < mSessions.size(); i++) {
                MockSession session = mSessions.valueAt(i);
                if (session.asBinder().equals(sessionBinder)) {
                    session.notifyClosed();
                    mSessions.removeAt(i);
                    break;
                }
            }
        }
    }

    @Override
    public void generateVideoSprop(
            VideoConfig[] videoConfigList, IBinder callback) throws RemoteException {
        Log.d(TAG, "generateVideoSprop");
        String[] mockSprops = new String[videoConfigList.length];
        for (int i = 0; i < videoConfigList.length; i++) {
            mockSprops[i] = "105:Z0LAFtoHgUaagQEBA8UKqA==,aM4NiA==";
        }
        IImsMediaCallback cb = IImsMediaCallback.Stub.asInterface(callback);
        if (cb != null) {
            cb.onVideoSpropResponse(mockSprops);
        }
    }

    @Override
    public void setTestMode(int testMode) throws RemoteException {
        Log.d(TAG, "setTestMode: " + testMode);
    }

    /**
     * Gets a mock session by its ID.
     */
    public MockSession getSession(int sessionId) {
        synchronized (mSessions) {
            return mSessions.get(sessionId);
        }
    }

    /**
     * Cleans up pending messages and mock sessions between test runs.
     */
    public void release() {
        Log.d(TAG, "release: clearing handler messages and sessions");
        mHandler.removeCallbacksAndMessages(null);
        synchronized (mSessions) {
            for (int i = 0; i < mSessions.size(); i++) {
                try {
                    mSessions.valueAt(i).notifyClosed();
                } catch (Exception e) {
                    Log.e(TAG, "Error closing session on release", e);
                }
            }
            mSessions.clear();
        }
    }
}

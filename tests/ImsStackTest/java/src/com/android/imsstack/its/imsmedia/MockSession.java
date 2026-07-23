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

/**
 * Base class representing a simulated IMS media session.
 */
public abstract class MockSession {
    protected final int mSessionId;
    protected final Handler mHandler;

    protected MockSession(int sessionId, Handler handler) {
        mSessionId = sessionId;
        mHandler = handler;
    }

    public int getSessionId() {
        return mSessionId;
    }

    /**
     * Returns the binder object associated with this session.
     */
    public abstract IBinder asBinder();

    /**
     * Notifies the stack that the session open operation succeeded.
     */
    public abstract void notifyOpenSuccess() throws RemoteException;

    /**
     * Notifies the stack that the session has been closed.
     */
    public abstract void notifyClosed() throws RemoteException;
}

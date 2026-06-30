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

package android.telephony.ims.diagnostics;

import android.annotation.Hide;
import android.annotation.RequiresNoPermission;
import android.app.Service;
import android.content.Intent;
import android.os.IBinder;
import android.os.RemoteCallbackList;
import android.os.RemoteException;
import android.util.Log;

import androidx.annotation.NonNull;
import androidx.annotation.Nullable;

/**
 * Abstract base class for IMS diagnostic services.
 * This class handles common AIDL and service binding logic.
 */
@Hide
public abstract class ImsDiagnosticServiceBase extends Service {
    private static final String TAG = "ImsDiagnosticServiceBase";

    private final RemoteCallbackList<IImsDiagnosticCallback> mCallbacks =
            new RemoteCallbackList<>();

    private final IImsDiagnosticService.Stub mBinder = new IImsDiagnosticService.Stub() {
        @RequiresNoPermission
        @Override
        public void registerCallback(IImsDiagnosticCallback callback) throws RemoteException {
            if (callback != null) {
                Log.d(TAG, "registerCallback: " + callback);
                mCallbacks.register(callback);
            }
        }

        @RequiresNoPermission
        @Override
        public void unregisterCallback(IImsDiagnosticCallback callback) throws RemoteException {
            if (callback != null) {
                Log.d(TAG, "unregisterCallback: " + callback);
                mCallbacks.unregister(callback);
            }
        }
    };

    @Override
    @Nullable
    public IBinder onBind(@NonNull Intent intent) {
        if (IImsDiagnosticService.class.getName().equals(intent.getAction())) {
            Log.d(TAG, "onBind: " + intent);
            return mBinder;
        }
        return null;
    }

    @Override
    public boolean onUnbind(@NonNull Intent intent) {
        Log.d(TAG, "onUnbind: " + intent);
        mCallbacks.kill();
        return super.onUnbind(intent);
    }

    /**
     * Functional interface for performing an action on a callback.
     */
    protected interface CallbackAction {
        void accept(IImsDiagnosticCallback callback) throws RemoteException;
    }

    /**
     * Broadcasts an event to all registered callbacks.
     * @param eventName The name of the event for logging purposes.
     * @param action The action to perform on each callback.
     */
    protected final void broadcastToCallbacks(String eventName, CallbackAction action) {
        synchronized (mCallbacks) {
            int n = mCallbacks.beginBroadcast();
            try {
                for (int i = 0; i < n; i++) {
                    try {
                        action.accept(mCallbacks.getBroadcastItem(i));
                    } catch (RemoteException e) {
                        Log.e(TAG, "Error broadcasting " + eventName + ": " + e.getMessage());
                    }
                }
            } finally {
                mCallbacks.finishBroadcast();
            }
        }
    }
}

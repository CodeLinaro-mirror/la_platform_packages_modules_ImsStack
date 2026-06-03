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
import android.content.ComponentName;
import android.content.Context;
import android.content.Intent;
import android.content.ServiceConnection;
import android.os.IBinder;
import android.os.RemoteException;
import android.util.ArrayMap;
import android.util.Log;

import androidx.annotation.NonNull;
import androidx.annotation.Nullable;

import java.util.NoSuchElementException;
import java.util.Objects;
import java.util.concurrent.Executor;
import java.util.function.Consumer;

/**
 * Manager class for IMS diagnostic events.
 * Provides a high-level API for applications to receive SIP messages, call state changes,
 * and registration events from the IMS stack.
 *
 * All Personally Identifiable Information (PII) will be redacted from the diagnostic
 * information provided by this manager.
 *
 * Note: This is a hidden API and is subject to change in the future based on AOSP API policy.
 */
@Hide
public class ImsStackDiagnosticsManager {
    private static final String TAG = "ImsStackDiagnosticsManager";
    private static final String SERVICE_PACKAGE = "com.android.imsstack";
    private static final String SERVICE_CLASS =
            SERVICE_PACKAGE + ".diagnostics.ImsDiagnosticService";

    private final Context mContext;
    private final ServiceConnectionListener mConnectionListener;
    private final Executor mConnectionExecutor;

    private volatile IImsDiagnosticService mService;
    private volatile boolean mIsBound = false;
    private final DeathRecipient mDeathRecipient = new DeathRecipient();

    private final Object mCallbackLock = new Object();
    private final ArrayMap<Listener, Executor> mListeners = new ArrayMap<>();
    private volatile CallbackWrapper mCallbackWrapper;

    private final ServiceConnection mConnection = new ServiceConnection() {
        @Override
        public void onServiceConnected(ComponentName name, IBinder service) {
            Log.d(TAG, "onServiceConnected");
            try {
                service.linkToDeath(mDeathRecipient, 0);
                mService = IImsDiagnosticService.Stub.asInterface(service);
            } catch (RemoteException e) {
                Log.e(TAG, "Error linking to death", e);
            }
            notifyConnectionAvailable();
            registerRemoteCallback();
        }

        @Override
        public void onServiceDisconnected(ComponentName name) {
            Log.d(TAG, "onServiceDisconnected");
            mService = null;
            synchronized (mCallbackLock) {
                mCallbackWrapper = null;
            }
            notifyConnectionUnavailable();
        }
    };

    /**
     * Listener for receiving IMS diagnostic events.
     */
    public interface Listener {
        /** Called when a SIP message is sent or received. */
        void onSipEvent(@NonNull ImsSipDiagnosticsInfo event);

        /** Called when a call state changes. */
        void onCallStateEvent(@NonNull ImsCallDiagnosticsInfo event);

        /** Called when registration state changes. */
        void onRegistrationEvent(@NonNull ImsRegistrationDiagnosticsInfo event);
    }

    /**
     * Interface to receive callbacks when the diagnostic service connection state changes.
     */
    public interface ServiceConnectionListener {
        /** Called when the IMS diagnostic service is connected and ready. */
        void onConnectionAvailable();
        /** Called when the IMS diagnostic service is disconnected. */
        void onConnectionUnavailable();
    }

    /**
     * Creates a new instance of ImsStackDiagnosticsManager.
     *
     * @param context  The context to use for binding the service.
     * @param executor The executor on which the connection listener callbacks will be invoked.
     * @param listener The listener to receive connection state updates.
     */
    public ImsStackDiagnosticsManager(@NonNull Context context, @NonNull Executor executor,
            @NonNull ServiceConnectionListener listener) {
        mContext = Objects.requireNonNull(context, "context must not be null")
                .getApplicationContext();
        mConnectionExecutor = Objects.requireNonNull(executor, "executor must not be null");
        mConnectionListener = Objects.requireNonNull(listener, "listener must not be null");
    }

    /**
     * Connects to the IMS diagnostic service.
     */
    public void connect() {
        IImsDiagnosticService service = getService();
        if (service != null) {
            notifyConnectionAvailable();
            registerRemoteCallback();
            return;
        }

        Log.i(TAG, "Attempting to bind to diagnostic service...");
        Intent intent = new Intent(IImsDiagnosticService.class.getName());
        intent.setClassName(SERVICE_PACKAGE, SERVICE_CLASS);
        try {
            if (mContext.bindService(intent, mConnection, Context.BIND_AUTO_CREATE)) {
                mIsBound = true;
            } else {
                Log.e(TAG, "Failed to bind to diagnostic service");
                notifyConnectionUnavailable();
            }
        } catch (SecurityException e) {
            Log.e(TAG, "SecurityException while binding to diagnostic service", e);
            notifyConnectionUnavailable();
        }
    }

    /**
     * Disconnects from the IMS diagnostic service and removes all listeners.
     */
    public void disconnect() {
        synchronized (mCallbackLock) {
            mListeners.clear();
            mCallbackWrapper = null;
        }

        if (mIsBound) {
            try {
                mContext.unbindService(mConnection);
            } catch (IllegalArgumentException e) {
                Log.w(TAG, "Error unbinding service", e);
            }
            mIsBound = false;
        }
        IImsDiagnosticService service = mService;
        if (service != null) {
            try {
                service.asBinder().unlinkToDeath(mDeathRecipient, 0);
            } catch (NoSuchElementException e) {
                // Ignore
            }
            mService = null;
        }
    }

    /**
     * Adds a listener to receive diagnostic events.
     *
     * @param executor The executor on which the listener callbacks will be invoked.
     * @param listener The listener to register.
     */
    public void addListener(@NonNull Executor executor, @NonNull Listener listener) {
        Objects.requireNonNull(executor, "Executor must not be null");
        Objects.requireNonNull(listener, "Listener must not be null");

        Log.i(TAG, "addListener");
        boolean shouldRegisterRemote;
        synchronized (mCallbackLock) {
            if (mListeners.containsKey(listener)) {
                return;
            }
            shouldRegisterRemote = mListeners.isEmpty();
            mListeners.put(listener, executor);
        }

        if (shouldRegisterRemote && isConnected()) {
            registerRemoteCallback();
        }
    }

    /**
     * Removes a previously added listener.
     *
     * @param listener The listener to remove.
     */
    public void removeListener(@NonNull Listener listener) {
        Objects.requireNonNull(listener, "Listener must not be null");

        synchronized (mCallbackLock) {
            if (mListeners.remove(listener) != null && mListeners.isEmpty() && isConnected()) {
                unregisterRemoteCallback();
            }
        }
    }

    private boolean isConnected() {
        IImsDiagnosticService service = mService;
        return service != null && service.asBinder().isBinderAlive();
    }

    private void notifyConnectionAvailable() {
        mConnectionExecutor.execute(mConnectionListener::onConnectionAvailable);
    }

    private void notifyConnectionUnavailable() {
        mConnectionExecutor.execute(mConnectionListener::onConnectionUnavailable);
    }

    private void registerRemoteCallback() {
        IImsDiagnosticService service = getService();
        if (service == null) {
            return;
        }

        synchronized (mCallbackLock) {
            // Only register if we have listeners and aren't already registered
            if (mListeners.isEmpty() || mCallbackWrapper != null) {
                return;
            }

            mCallbackWrapper = new CallbackWrapper();
            try {
                service.registerCallback(mCallbackWrapper);
                Log.i(TAG, "Successfully registered remote callback");
            } catch (RemoteException e) {
                Log.e(TAG, "Error registering remote callback", e);
                mCallbackWrapper = null;
            }
        }
    }

    private void unregisterRemoteCallback() {
        synchronized (mCallbackLock) {
            if (mCallbackWrapper == null) {
                return;
            }

            try {
                IImsDiagnosticService service = getService();
                if (service == null) {
                    return;
                }
                service.unregisterCallback(mCallbackWrapper);
            } catch (RemoteException e) {
                Log.e(TAG, "Error unregistering remote callback", e);
            } finally {
                mCallbackWrapper = null;
            }
        }
    }

    private @Nullable IImsDiagnosticService getService() {
        IImsDiagnosticService service = mService;
        if (service != null && service.asBinder().isBinderAlive()) {
            return service;
        }
        return null;
    }

    private class DeathRecipient implements IBinder.DeathRecipient {
        @Override
        public void binderDied() {
            Log.w(TAG, "ImsDiagnosticService died");
            mService = null;
            synchronized (mCallbackLock) {
                mCallbackWrapper = null;
            }
            notifyConnectionUnavailable();
        }
    }

    private class CallbackWrapper extends IImsDiagnosticCallback.Stub {
        @Override
        @RequiresNoPermission
        public void onSipEvent(ImsSipDiagnosticsInfo event) {
            dispatchToListeners(listener -> listener.onSipEvent(event));
        }

        @Override
        @RequiresNoPermission
        public void onCallStateEvent(ImsCallDiagnosticsInfo event) {
            dispatchToListeners(listener -> listener.onCallStateEvent(event));
        }

        @Override
        @RequiresNoPermission
        public void onRegistrationEvent(ImsRegistrationDiagnosticsInfo event) {
            dispatchToListeners(listener -> listener.onRegistrationEvent(event));
        }

        private void dispatchToListeners(Consumer<Listener> action) {
            ArrayMap<Listener, Executor> listeners;
            synchronized (mCallbackLock) {
                listeners = new ArrayMap<>(mListeners);
            }
            for (int i = 0; i < listeners.size(); i++) {
                Listener listener = listeners.keyAt(i);
                Executor executor = listeners.valueAt(i);
                if (executor != null) {
                    executor.execute(() -> action.accept(listener));
                }
            }
        }
    }
}

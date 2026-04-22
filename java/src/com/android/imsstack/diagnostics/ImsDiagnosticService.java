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

package com.android.imsstack.diagnostics;

import android.telephony.ims.diagnostics.ImsCallDiagnosticsInfo;
import android.telephony.ims.diagnostics.ImsDiagnosticServiceBase;
import android.telephony.ims.diagnostics.ImsRegistrationDiagnosticsInfo;
import android.telephony.ims.diagnostics.ImsSipDiagnosticsInfo;

import androidx.annotation.NonNull;

import com.android.imsstack.util.Log;

import java.util.Objects;

/**
 * Implementation of the ImsDiagnosticService.
 */
public class ImsDiagnosticService extends ImsDiagnosticServiceBase {
    private static ImsDiagnosticService sInstance;

    /**
     * Gets the singleton instance of ImsDiagnosticService.
     *
     * @return The ImsDiagnosticService instance.
     */
    public static ImsDiagnosticService getInstance() {
        return sInstance;
    }

    /**
     * Called by the system when the service is first created.
     */
    @Override
    public void onCreate() {
        super.onCreate();
        sInstance = this;
        Log.d(this, "Service created.");
    }

    /**
     * Called by the system to notify a Service that it is no longer used and is being removed.
     */
    @Override
    public void onDestroy() {
        super.onDestroy();
        sInstance = null;
        Log.d(this, "Service destroyed.");
    }

    /**
     * Notifies all registered callbacks of a SIP event.
     *
     * @param event The SIP event to notify.
     */
    public void notifySipEvent(@NonNull ImsSipDiagnosticsInfo event) {
        Objects.requireNonNull(event, "event must not be null");
        broadcastToCallbacks("SipEvent", callback -> callback.onSipEvent(event));
    }

    /**
     * Notifies all registered callbacks of a call state event.
     *
     * @param event The call state event to notify.
     */
    public void notifyCallStateEvent(@NonNull ImsCallDiagnosticsInfo event) {
        Objects.requireNonNull(event, "event must not be null");
        broadcastToCallbacks("CallStateEvent", callback -> callback.onCallStateEvent(event));
    }

    /**
     * Notifies all registered callbacks of a registration event.
     *
     * @param event The registration event to notify.
     */
    public void notifyRegistrationEvent(@NonNull ImsRegistrationDiagnosticsInfo event) {
        Objects.requireNonNull(event, "event must not be null");
        broadcastToCallbacks("RegistrationEvent", callback -> callback.onRegistrationEvent(event));
    }
}

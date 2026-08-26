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

package com.android.imsstack.metrics;

import android.telephony.ims.diagnostics.ImsCallDiagnosticsInfo;
import android.telephony.ims.diagnostics.ImsRegistrationDiagnosticsInfo;
import android.telephony.ims.diagnostics.ImsSipDiagnosticsInfo;

import com.android.imsstack.diagnostics.ImsDiagnosticService;
import com.android.imsstack.diagnostics.util.SipMessageProcessor;
import com.android.imsstack.util.Log;

/**
 * Utility class for logging IMS metrics.
 */
public final class ImsMetricsLogger {

    private ImsMetricsLogger() {
        // Private constructor to prevent instantiation
    }

    /**
     * Logs the call state.
     *
     * @param callId The call ID.
     * @param preciseState The precise call state.
     * @param slotId The SIM slot ID.
     * @param isRtt Whether the call is RTT.
     * @param isVideo Whether the call is video.
     * @param networkType The network type.
     */
    public static void logCallState(String callId, int preciseState, int slotId, boolean isRtt,
            boolean isVideo, int networkType) {
        ImsDiagnosticService service = ImsDiagnosticService.getInstance();
        if (service == null) {
            Log.d(ImsMetricsLogger.class, "ImsDiagnosticService not available to log call state.");
            return;
        }

        ImsCallDiagnosticsInfo event = new ImsCallDiagnosticsInfo(
                callId, preciseState, slotId, isRtt, isVideo, networkType,
                System.currentTimeMillis());

        Log.d(ImsMetricsLogger.class, "Logging call state for callId: " + callId + ", state: "
                + preciseState + ", slotId: " + slotId);
        service.notifyCallStateEvent(event);
    }

    /**
     * Logs the SIP message.
     *
     * @param sipMessage The raw SIP message string.
     * @param slotId The SIM slot ID.
     * @param direction The direction of the message (e.g., MO/MT).
     */
    public static void logSipMessage(String sipMessage, int slotId, int direction) {
        if (sipMessage == null) {
            Log.d(ImsMetricsLogger.class, "SIP message is null, skipping log.");
            return;
        }

        ImsDiagnosticService service = ImsDiagnosticService.getInstance();
        if (service == null) {
            Log.d(ImsMetricsLogger.class, "ImsDiagnosticService not available to log SIP message.");
            return;
        }

        ImsSipDiagnosticsInfo event = SipMessageProcessor.processSipMessage(
                sipMessage, direction, slotId, System.currentTimeMillis());

        Log.d(ImsMetricsLogger.class, "Logging SIP message for slotId: " + slotId
                + ", direction: " + direction);
        service.notifySipEvent(event);
    }

    /**
     * Logs the registration state.
     *
     * @param registrationState The IMS registration state.
     * @param slotId The SIM slot ID.
     * @param reasonCode The reason code.
     * @param reasonMessage The reason message.
     * @param networkType The network type.
     */
    public static void logRegistrationState(int registrationState, int slotId, int reasonCode,
            String reasonMessage, int networkType) {
        ImsDiagnosticService service = ImsDiagnosticService.getInstance();
        if (service == null) {
            Log.d(ImsMetricsLogger.class,
                    "ImsDiagnosticService not available to log registration state.");
            return;
        }

        ImsRegistrationDiagnosticsInfo event = new ImsRegistrationDiagnosticsInfo(
                registrationState, slotId, reasonCode,
                reasonMessage != null ? reasonMessage : "",
                networkType, System.currentTimeMillis());

        Log.d(ImsMetricsLogger.class, "Logging registration state: " + registrationState
                + ", slotId: " + slotId + ", reasonCode: " + reasonCode
                + ", reasonMessage: " + reasonMessage + ", networkType: " + networkType);
        service.notifyRegistrationEvent(event);
    }
}

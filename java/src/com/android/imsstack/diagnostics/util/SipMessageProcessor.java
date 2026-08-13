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

package com.android.imsstack.diagnostics.util;

import android.telephony.ims.diagnostics.ImsSipDiagnosticsInfo;
import android.telephony.ims.diagnostics.ImsSipHeader;
import android.text.TextUtils;

import com.android.imsstack.util.Log;

import java.io.BufferedReader;
import java.io.StringReader;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.HashSet;
import java.util.List;
import java.util.Locale;
import java.util.Set;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

/**
 * Processor for decomposing raw SIP messages into structured, masked diagnostic info objects.
 */
public class SipMessageProcessor {
    private static final Set<String> URI_HEADERS = new HashSet<>(Arrays.asList(
            // Identity & Basic
            "from", "f", "to", "t", "contact", "m",
            "p-asserted-identity", "remote-party-id", "p-preferred-identity",
            "p-called-party-id", "p-associated-uri", "p-served-user",

            // Routing
            "service-route", "path", "route", "record-route",

            // Redirection & History
            "history-info", "referred-by", "b", "refer-to", "r", "reply-to",

            // Metadata & Policy
            "geolocation", "permission-missing", "p-profile-key",
            "p-refused-uri-list", "policy-contact", "policy-id",

            // Charging and Identity Extensions
            "p-user-database", "p-charge-info",

            // Redirect (Phase 2 additions)
            "diversion", "accept-contact", "reject-contact",

            // Feature Caps & Session Info
            "feature-caps", "x-p-asserted-identity"
    ));

    private static final Set<String> FULL_MASK_HEADERS = new HashSet<>(Arrays.asList(
            "user-agent", "warning", "server", "organization", "subject",
            "error-info", "alert-info", "call-info", "p-visited-network-id",
            "identity-info"
    ));

    private static final Set<String> ID_MASK_HEADERS = new HashSet<>(Arrays.asList(
            "call-id", "i", "in-reply-to", "replaces", "target-dialog", "join"
    ));

    private static final Set<String> LOCATION_HEADERS = new HashSet<>(Arrays.asList(
            "p-access-network-info", "p-last-access-network-info",
            "cellular-network-info", "p-cellular-network-info"
    ));

    private static final Pattern GENERIC_IMSI_IMEI_HEADER_PATTERN =
            Pattern.compile("(?i)^p-.*[.-](imsi(-id)?|imei)$");
    private static final Pattern GENERIC_DEVICE_INFO_PATTERN =
            Pattern.compile("(?i)^p-.*device-info$");
    private static final Pattern GENERIC_URI_EXTENSION_PATTERN =
            Pattern.compile("(?i)^p-.*(session-info|calling-party-id)$");

    private static final Pattern SIPS_URI_PATTERN = Pattern.compile("(?i)(<sips?:)([^@>]+)(>)");
    private static final Pattern IMEI_PATTERN = Pattern.compile("(?i)(imei=)([^;\\s]+)");
    private static final Pattern IMSI_PATTERN = Pattern.compile("(?i)(imsi=)([^;\\s]+)");
    private static final Pattern REASON_TEXT_PATTERN =
            Pattern.compile("(?i)(text\\s*=\\s*)(\"[^\"]*\"|[^;\\s]+)");

    /**
     * Decomposes a raw SIP message and applies targeted PII masking.
     *
     * @param rawSipMessage The unmasked raw SIP message string.
     * @param direction Message direction (MO/MT).
     * @param slotId SIM slot ID.
     * @param timestamp Capture timestamp.
     * @return A structured ImsSipDiagnosticsInfo containing masked data.
     */
    public static ImsSipDiagnosticsInfo processSipMessage(String rawSipMessage, int direction,
            int slotId, long timestamp) {

        if (TextUtils.isEmpty(rawSipMessage)) {
            return new ImsSipDiagnosticsInfo(direction, slotId, timestamp, false, "",
                    0, 0, new ArrayList<>(), "", "", "");
        }

        // 1. Separate message into parts (preserving raw content for parsing)
        List<String> rawHeaderLines = new ArrayList<>();
        StringBuilder rawBodyBuilder = new StringBuilder();
        String rawStartLine = extractLines(rawSipMessage, rawHeaderLines, rawBodyBuilder);

        if (rawStartLine == null) {
            String fullMasked = SipPiiMasker.mask(rawSipMessage);
            return new ImsSipDiagnosticsInfo(direction, slotId, timestamp, false, "",
                    0, 0, new ArrayList<>(), "", "", fullMasked);
        }

        // 2. Parse and mask Start Line
        StartLine parsedStartLine = parseAndMaskStartLine(rawStartLine);

        // 3. Parse and mask Headers
        List<ImsSipHeader> maskedHeaders = new ArrayList<>();
        String contentType = parseAndMaskHeaders(rawHeaderLines, maskedHeaders);

        // 4. Parse and mask Body
        String[] maskedBodies = processAndMaskBody(rawBodyBuilder.toString(), contentType);

        // 5. Generate full masked fallback
        String fullMaskedMessage = SipPiiMasker.mask(rawSipMessage);

        int uriLength = parsedStartLine.redactedUriOrReason.length();

        return new ImsSipDiagnosticsInfo(direction, slotId, timestamp, parsedStartLine.isRequest,
                parsedStartLine.method, uriLength, parsedStartLine.statusCode, maskedHeaders,
                maskedBodies[0], maskedBodies[1],
                fullMaskedMessage);
    }

    private static String extractLines(String message, List<String> headerLines,
            StringBuilder bodyBuilder) {
        String startLine = null;
        try (BufferedReader reader = new BufferedReader(new StringReader(message))) {
            startLine = reader.readLine();
            String line;
            // Headers end at first empty line
            while ((line = reader.readLine()) != null && !line.isEmpty()) {
                headerLines.add(line);
            }
            // Everything else is body
            while ((line = reader.readLine()) != null) {
                bodyBuilder.append(line).append("\r\n");
            }
        } catch (Exception e) {
            Log.e(SipMessageProcessor.class, "Error extracting SIP lines", e);
        }
        return startLine;
    }

    private static class StartLine {
        boolean isRequest = false;
        String method = "";
        String redactedUriOrReason = "";
        int statusCode = 0;
    }

    private static StartLine parseAndMaskStartLine(String startLineStr) {
        StartLine result = new StartLine();
        Pattern requestPattern = Pattern.compile("^([A-Z_]+)\\s+(.+)\\s+SIP/2.0$");
        Matcher requestMatcher = requestPattern.matcher(startLineStr);
        Pattern statusPattern = Pattern.compile("^SIP/2.0\\s+([0-9]{3})\\s+(.+)$");
        Matcher statusMatcher = statusPattern.matcher(startLineStr);

        if (requestMatcher.matches()) {
            result.isRequest = true;
            result.method = requestMatcher.group(1);
            result.redactedUriOrReason = SipPiiMasker.maskUri(requestMatcher.group(2));
        } else if (statusMatcher.matches()) {
            result.isRequest = false;
            try {
                result.statusCode = Integer.parseInt(statusMatcher.group(1));
            } catch (NumberFormatException e) {
                Log.w(SipMessageProcessor.class, "Invalid status code: " + statusMatcher.group(1));
            }
            result.method = statusMatcher.group(2); // Keep reason phrase (e.g., "OK")
            result.redactedUriOrReason = result.method;
        }
        return result;
    }

    private static String parseAndMaskHeaders(List<String> rawLines,
            List<ImsSipHeader> maskedHeaders) {
        String contentType = null;
        for (String line : rawLines) {
            String[] parts = line.split(":", 2);
            if (parts.length == 2) {
                String name = parts[0].trim();
                String rawValue = parts[1].trim();
                String maskedValue = applyTargetedMasking(name, rawValue);

                maskedHeaders.add(new ImsSipHeader(name, maskedValue));

                if ("Content-Type".equalsIgnoreCase(name) || "c".equalsIgnoreCase(name)) {
                    contentType = rawValue;
                }
            }
        }
        return contentType;
    }

    private static String applyTargetedMasking(String headerName, String value) {
        if ("P-User-Database".equalsIgnoreCase(headerName)) {
            String temp = SipPiiMasker.maskDisplayNameAndUri(value);
            return SIPS_URI_PATTERN.matcher(temp).replaceAll("$1[masked]$3");
        }
        String lowerName = headerName.toLowerCase(Locale.US);
        if (GENERIC_IMSI_IMEI_HEADER_PATTERN.matcher(headerName).matches()) {
            return "[masked]";
        }
        if (GENERIC_DEVICE_INFO_PATTERN.matcher(headerName).matches()) {
            String masked = IMEI_PATTERN.matcher(value).replaceAll("$1[masked]");
            return IMSI_PATTERN.matcher(masked).replaceAll("$1[masked]");
        }
        if ("x-correlation-dialog-id".equals(lowerName)) {
            return SipPiiMasker.maskEncodedUri(value);
        }
        if (isUriHeader(headerName)) {
            return SipPiiMasker.maskDisplayNameAndUri(value);
        }
        if (ID_MASK_HEADERS.contains(lowerName)) {
            return "[masked_id]";
        }
        if ("reason".equals(lowerName)) {
            return maskReasonHeader(value);
        }
        if (FULL_MASK_HEADERS.contains(lowerName)) {
            return "[masked]";
        }
        if (LOCATION_HEADERS.contains(lowerName)) {
            // General PII mask to catch node-ids
            return SipPiiMasker.mask(value);
        }
        // Fallback: Best-effort masking for other headers
        // Avoid full mask as it runs SDP parsers which cause false positives on headers.
        return SipPiiMasker.maskHeaderValue(value);
    }

    private static String maskReasonHeader(String value) {
        if (TextUtils.isEmpty(value)) {
            return value;
        }
        // Replace text parameter with "[masked]" (quoted or unquoted)
        return REASON_TEXT_PATTERN.matcher(value).replaceAll("$1\"[masked]\"");
    }

    private static boolean isUriHeader(String name) {
        String lower = name.toLowerCase(Locale.US);
        return URI_HEADERS.contains(lower)
                || GENERIC_URI_EXTENSION_PATTERN.matcher(name).matches();
    }

    private static String[] processAndMaskBody(String body, String contentType) {
        String sdpBody = "";
        String nonSdpBody = "";

        if (TextUtils.isEmpty(body)) {
            return new String[]{sdpBody, nonSdpBody};
        }

        if (!TextUtils.isEmpty(contentType)
                && (contentType.toLowerCase(Locale.US).contains("application/sdp")
                 || contentType.toLowerCase(Locale.US).contains("multipart/"))) {
            StringBuilder maskedSdp = new StringBuilder();
            String[] lines = body.split("\r\n");
            for (String line : lines) {
                maskedSdp.append(SipPiiMasker.maskSdpLine(line)).append("\r\n");
            }
            sdpBody = maskedSdp.toString();
        } else {
            nonSdpBody = SipPiiMasker.mask(body);
        }

        return new String[]{sdpBody, nonSdpBody};
    }
}

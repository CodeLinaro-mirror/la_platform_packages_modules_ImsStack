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

import androidx.annotation.NonNull;

import java.util.Objects;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

/**
 * Utility class for masking PII (Personally Identifiable Information) in SIP messages.
 */
public class SipPiiMasker {

    private static final String MASKED = "[masked]";
    private static final String MASKED_IP = "[masked_ip]";

    // Precompiled anomaly matching regexes
    private static final Pattern USER_AGENT_ANOMALY_PATTERN =
            Pattern.compile("(?i)(USER-AGENT HEADER\\r?\\n)(.+)");
    private static final Pattern RN_PARAM_PATTERN =
            Pattern.compile("(?i);rn=\\+?[a-zA-Z0-9]+");

    // Mask user info in SIP URIs (e.g., sip:<REDACTED_PII>@domain.com)
    private static final Pattern SIP_URI_USER_INFO =
            Pattern.compile("(?<=(?i)sips?:)[^@\\s;>,]+(?=(?:[^@\\s>,]*@))");
    private static final Pattern TEL_URI_USER_INFO = Pattern.compile("(?<=(?i)tel:)[^\\s;>,]+");
    private static final Pattern ENCODED_URI_PATTERN =
            Pattern.compile("(?i)(sips?:)([^%@]+)(%40|@)([^%?;\\s\\\">]+)");

    // Mask IP addresses (IPv4 and IPv6)
    private static final Pattern IPV4_ADDRESS =
            Pattern.compile("(?<![0-9.])((?:[0-9]{1,3}\\.){3}[0-9]{1,3})(?![0-9.])");
    // Matches IPv6 in brackets or standalone
    private static final Pattern IPV6_ADDRESS = Pattern.compile(
            "(?:\\[([0-9a-fA-F:]+)\\]|(?<![0-9a-fA-F:])(?:[0-9a-fA-F]{1,4}:|:){2,}"
                    + "[0-9a-fA-F]{0,4}(?![0-9a-fA-F:]))");

    // Mask MAC addresses (simplified to bypass Android matcher bugs)
    private static final Pattern MAC_ADDRESS = Pattern.compile(
            "(?i)(?<![0-9a-fA-F\\-:])"
                    + "((?:[0-9a-f]{2}:){5}[0-9a-f]{2}|(?:[0-9a-f]{2}-){5}[0-9a-f]{2})"
                    + "(?![0-9a-fA-F\\-:])");

    // Mask user part and display name in specific headers (contextual)
    // Group 1: Header name and colon
    // Group 2: Full value part to mask
    private static final Pattern USER_PART_HEADERS = Pattern.compile(
            "((?i)\\b(?:From|f|To|t|Contact|m|P-Asserted-Identity|Remote-Party-ID"
                    + "|P-Preferred-Identity|P-Called-Party-ID|P-Associated-URI"
                    + "|History-Info|Referred-By|b|Refer-To|r|Reply-To|Geolocation"
                    + "|P-Served-User|Service-Route|Path|Route|Record-Route"
                    + "|Permission-Missing|P-Profile-Key|P-Refused-Uri-List"
                    + "|Policy-Contact|Policy-ID"
                    + "|Diversion|Alert-Info|Error-Info|Call-Info|Accept-Contact"
                    + "|Reject-Contact|P-[a-zA-Z0-9.-]*Calling-Party-ID"
                    + "|P-[a-zA-Z0-9.-]*Session-Info"
                    + "|X-P-Asserted-Identity|Feature-Caps)\\b[ \\t]*:[ \\t]*)"
                    + "(.+)");

    // Mask Authorization username
    private static final Pattern AUTH_USERNAME_PATTERN =
            Pattern.compile("(?i)(username=\")([^\"]+)(\")");

    // Mask Call-ID and In-Reply-To
    private static final Pattern CALL_ID_PATTERN =
            Pattern.compile("(?i)(\\b(?:Call-ID|i|In-Reply-To)\\b[ \\t]*:[ \\t]*)(.+)");

    // Mask headers that should be fully redacted
    private static final Pattern FULL_MASK_HEADERS =
            Pattern.compile("(?i)(\\b(?:User-Agent|Server|Organization|Subject|Warning)\\b"
                    + "[ \\t]*:[ \\t]*)(.+)");



    // Mask IMEI and other IDs
    private static final Pattern GENERIC_ID_PATTERN =
            Pattern.compile("(?i)(\\b(?:imei|device-id|uuid)\\b[ \\t]*:[ \\t]*)([0-9a-f\\-:]+)");

    // Global fallback for standalone IMSIs or Phone Numbers (10-15 digits with optional + prefix)
    private static final Pattern GENERIC_PHONE_NUMBER_PATTERN =
            Pattern.compile("(?<![a-zA-Z0-9])\\+?\\d{10,15}(?![a-zA-Z0-9])");

    // Mask location and node IDs in headers (e.g. P-Access-Network-Info)
    private static final Pattern LOCATION_INFO_PATTERN = Pattern.compile(
            "(?i)(utran-cell-id-3gpp|cgi-3gpp|dsl-location|eth-location|ci-3gpp2"
                    + "|extension-info|operator-specific-GI|local-be-id|node-id"
                    + "|twan-identifier|bbf-location-info)=([^;\\s]*)");

    private static final Pattern MULTIVALUE_URI_PATTERN =
            Pattern.compile("([^<]*?)<((?i)(?:sips?|tel):[^>]+)>");
    private static final Pattern PREFIX_SPLITTER_PATTERN =
            Pattern.compile(",(?=(?:[^\"]*\"[^\"]*\")*[^\"]*$)");

    // SDP masking patterns - using multiline to anchor to start of line
    private static final Pattern SDP_CONNECTION_IP =
            Pattern.compile("(?m)^((?i)c=IN IP[46] )([^\\r\\n]+)");
    private static final Pattern SDP_ORIGIN_LINE = Pattern.compile(
            "(?m)^((?i)o=)([^\\s]+)(\\s+\\d+\\s+\\d+\\s+IN IP[46] )([^\\r\\n\\s]+)");
    private static final Pattern SDP_EMAIL = Pattern.compile("(?m)^((?i)e=)([^\\r\\n]+)");
    private static final Pattern SDP_PHONE = Pattern.compile("(?m)^((?i)p=)([^\\r\\n]+)");

    /**
     * Masks PII in a full SIP message using a global best-effort approach.
     * Use this if you have a raw string and cannot parse it first.
     */
    public static @NonNull String mask(@NonNull String sipMessage) {
        Objects.requireNonNull(sipMessage, "sipMessage must not be null");

        String maskedMessage = sipMessage;

        // Mask anomaly: User-Agent headers printed across two lines
        maskedMessage = USER_AGENT_ANOMALY_PATTERN.matcher(maskedMessage).replaceAll(
                "$1[masked_user_agent]");

        // 1. Mask headers that should be fully redacted (User-Agent, Server, etc.)
        maskedMessage = maskGroup(maskedMessage, FULL_MASK_HEADERS, 2, MASKED);

        // 2. Mask User parts and Display names in URIs within common headers
        maskedMessage = maskUriInHeaders(maskedMessage);

        // 3. Mask SDP-specific PII
        maskedMessage = maskSdpContent(maskedMessage);

        // 4. Apply all remaining generic context-independent fallbacks (IPs, MACs, bare numbers)
        return maskGenericFallbacks(maskedMessage);
    }

    /**
     * Masks PII in a generic SIP header value, excluding SDP-specific masking to avoid false
     * positives.
     */
    public static @NonNull String maskHeaderValue(@NonNull String value) {
        Objects.requireNonNull(value, "value must not be null");

        // generic context-independent fallbacks are sufficient for isolated values
        return maskGenericFallbacks(value);
    }

    /**
     * Applies generic, context-independent masking rules that don't rely on specific SIP
     * header structures or SDP bodies. Used as a global safety net.
     */
    private static @NonNull String maskGenericFallbacks(@NonNull String text) {
        String masked = text;

        // 1. Mask Call-ID domain
        masked = maskGroup(masked, CALL_ID_PATTERN, 2, "[masked_id]");

        // 2. Mask Authorization username
        masked = maskGroup(masked, AUTH_USERNAME_PATTERN, 2, MASKED);

        // 3. Mask IDs (IMEI, etc.)
        masked = maskGroup(masked, GENERIC_ID_PATTERN, 2, MASKED);

        // 4. Mask location and node IDs
        masked = maskGroup(masked, LOCATION_INFO_PATTERN, 2, MASKED);

        // 5. Mask standalone URIs (safety net)
        masked = SIP_URI_USER_INFO.matcher(masked).replaceAll(MASKED);
        masked = TEL_URI_USER_INFO.matcher(masked).replaceAll(MASKED);

        // 6. Mask MAC addresses (boundary-safe replacement)
        masked = MAC_ADDRESS.matcher(masked).replaceAll(MASKED);

        // 7. Mask standalone IMSIs or phone numbers (Global safety net)
        masked = GENERIC_PHONE_NUMBER_PATTERN.matcher(masked).replaceAll(MASKED);

        // 8. Mask remaining IP addresses (safety net)
        return maskIpAddresses(masked);
    }

    /**
     * Specifically masks the user part of a SIP/SIPS or TEL URI string.
     */
    public static @NonNull String maskUri(@NonNull String uri) {
        Objects.requireNonNull(uri, "uri must not be null");
        String result = SIP_URI_USER_INFO.matcher(uri).replaceAll(MASKED);
        result = TEL_URI_USER_INFO.matcher(result).replaceAll(MASKED);
        // Catch IMEIs hidden in URI header parameters (like Contact's +sip.instance)
        result = maskGroup(result, GENERIC_ID_PATTERN, 2, MASKED);
        result = maskIpAddresses(result);
        return RN_PARAM_PATTERN.matcher(result).replaceAll(";rn=[masked]");
    }

    /**
     * Masks IP addresses found within a given text snippet.
     */
    public static @NonNull String maskIpAddresses(@NonNull String text) {
        Objects.requireNonNull(text, "text must not be null");
        String result = IPV4_ADDRESS.matcher(text).replaceAll(MASKED_IP);
        result = IPV6_ADDRESS.matcher(result).replaceAll(MASKED_IP);
        return result;
    }

    /**
     * Masks encoded URIs for headers like X-Correlation-Dialog-Id.
     */
    public static @NonNull String maskEncodedUri(@NonNull String input) {
        Objects.requireNonNull(input, "input must not be null");
        return ENCODED_URI_PATTERN.matcher(input).replaceAll("$1[masked]$3$4");
    }

    /**
     * Masks a single line if it is a sensitive SDP line (o=, c=, e=, p=).
     */
    public static @NonNull String maskSdpLine(@NonNull String line) {
        Objects.requireNonNull(line, "line must not be null");
        String result = line;
        result = maskGroup(result, SDP_CONNECTION_IP, 2, MASKED_IP);
        result = maskGroup(result, SDP_EMAIL, 2, "[masked_email]");
        result = maskGroup(result, SDP_PHONE, 2, "[masked_phone]");

        Matcher oMatcher = SDP_ORIGIN_LINE.matcher(result);
        if (oMatcher.find()) {
            result = oMatcher.replaceAll("$1[masked_sdp_user]$3" + MASKED_IP);
        }

        return maskIpAddresses(result);
    }

    /**
     * Masks the display name (if present) and the URI of a combined header value.
     */
    public static @NonNull String maskDisplayNameAndUri(@NonNull String headerValue) {
        Objects.requireNonNull(headerValue, "headerValue must not be null");
        if (!headerValue.contains("<")) {
            return maskUri(headerValue);
        }

        String[] items = PREFIX_SPLITTER_PATTERN.split(headerValue);
        StringBuilder sb = new StringBuilder();

        for (int i = 0; i < items.length; i++) {
            String item = items[i];
            int firstBracket = item.indexOf('<');
            if (firstBracket != -1) {
                String prefix = item.substring(0, firstBracket);
                String remainder = item.substring(firstBracket);

                if (!prefix.trim().isEmpty()) {
                    prefix = prefix.replace(prefix.trim(), "\"" + MASKED + "\"");
                }
                sb.append(prefix);

                Matcher m = MULTIVALUE_URI_PATTERN.matcher(remainder);
                int lastEnd = 0;
                while (m.find()) {
                    sb.append(m.group(1));
                    sb.append("<").append(maskUri(m.group(2))).append(">");
                    lastEnd = m.end();
                }
                sb.append(maskUri(remainder.substring(lastEnd)));
            } else {
                sb.append(maskUri(item));
            }

            if (i < items.length - 1) {
                sb.append(",");
            }
        }

        return sb.toString();
    }

    private static @NonNull String maskUriInHeaders(@NonNull String input) {
        StringBuffer sb = new StringBuffer();
        Matcher matcher = USER_PART_HEADERS.matcher(input);
        while (matcher.find()) {
            String replacementValue = maskDisplayNameAndUri(matcher.group(2));
            String replacement = matcher.group(1) + replacementValue;
            matcher.appendReplacement(sb, Matcher.quoteReplacement(replacement));
        }
        matcher.appendTail(sb);
        return sb.toString();
    }

    private static @NonNull String maskSdpContent(@NonNull String input) {
        int bodyIndex = input.indexOf("\r\n\r\n");
        String separator = "\r\n\r\n";

        if (bodyIndex == -1) {
            bodyIndex = input.indexOf("\n\n");
            separator = "\n\n";
        }

        String headers;
        String result;
        if (bodyIndex != -1) {
            headers = input.substring(0, bodyIndex + separator.length());
            result = input.substring(bodyIndex + separator.length());
        } else if (input.startsWith("v=0\r") || input.startsWith("v=0\n")) {
            headers = "";
            result = input;
        } else {
            headers = input;
            result = "";
        }

        result = maskGroup(result, SDP_CONNECTION_IP, 2, MASKED_IP);
        result = maskGroup(result, SDP_EMAIL, 2, "[masked_email]");
        result = maskGroup(result, SDP_PHONE, 2, "[masked_phone]");

        Matcher oMatcher = SDP_ORIGIN_LINE.matcher(result);
        if (oMatcher.find()) {
            result = oMatcher.replaceAll("$1[masked_sdp_user]$3" + MASKED_IP);
        }



        result = maskIpAddresses(result);
        return headers + result;
    }

    private static @NonNull String maskGroup(@NonNull String input, @NonNull Pattern pattern,
            int groupToMask, @NonNull String replacementValue) {
        Matcher matcher = pattern.matcher(input);
        StringBuffer sb = new StringBuffer();
        while (matcher.find()) {
            String match = matcher.group(0);
            int start = matcher.start(groupToMask) - matcher.start(0);
            int end = matcher.end(groupToMask) - matcher.start(0);
            String replacement = match.substring(0, start) + replacementValue
                    + match.substring(end);
            matcher.appendReplacement(sb, Matcher.quoteReplacement(replacement));
        }
        matcher.appendTail(sb);
        return sb.toString();
    }
}

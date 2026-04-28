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
    private static final String MASKED_ID = "[masked_id]";

    // Mask user info in SIP URIs (e.g., sip:<REDACTED_PII>@domain.com)
    private static final Pattern SIP_URI_USER_INFO =
            Pattern.compile("(?<=(?i)sips?:)[^@\\s;>,]+(?=@)");
    private static final Pattern TEL_URI_USER_INFO = Pattern.compile("(?<=(?i)tel:)[^\\s;>,]+");

    // Mask IP addresses (IPv4 and IPv6)
    private static final Pattern IPV4_ADDRESS =
            Pattern.compile("(?<![0-9.])((?:[0-9]{1,3}\\.){3}[0-9]{1,3})(?![0-9.])");
    // Matches IPv6 in brackets or standalone
    private static final Pattern IPV6_ADDRESS = Pattern.compile(
            "(?i)(?:\\[([0-9a-f:]+)\\]|(?<![0-9a-f:])(?:[0-9a-f]{1,4}:|:){2,}"
                    + "[0-9a-f]{1,4}(?![0-9a-f:]))");

    // Mask MAC addresses
    private static final Pattern MAC_ADDRESS =
            Pattern.compile("(?i)(?<![0-9a-f:])((?:[0-9a-f]{2}[-:]){5}[0-9a-f]{2})(?![0-9a-f:])");

    // Mask user part and display name in specific headers (contextual)
    // Group 1: Header name and colon
    // Group 2: Full value part to mask
    private static final Pattern USER_PART_HEADERS = Pattern.compile(
            "((?i)(?:From|f|To|t|Contact|m|P-Asserted-Identity|Remote-Party-ID"
                    + "|P-Preferred-Identity|P-Called-Party-ID|P-Associated-URI"
                    + "|History-Info|Referred-By|b|Refer-To|r|Reply-To|Geolocation"
                    + "|P-Served-User|Service-Route|Path|Route|Record-Route"
                    + "|Permission-Missing|P-Profile-Key|P-Refused-Uri-List"
                    + "|Policy-Contact|Policy-ID): )"
                    + "((?:(?:\"?[^\"<>]*\"?)? ?)?(?:<)?(?:sips?:|tel:)[^@\\s;>,]+(?:>)?"
                    + "(?:(?=@)|(?=[\\s;>,]|$)))");

    // Mask Authorization username
    private static final Pattern AUTH_USERNAME_PATTERN =
            Pattern.compile("(?i)(username=\")([^\"]+)(\")");

    // Mask Call-ID
    private static final Pattern CALL_ID_PATTERN = Pattern.compile("(?i)((?:Call-ID|i): )(.+)");

    // Mask headers that should be fully redacted
    private static final Pattern FULL_MASK_HEADERS =
            Pattern.compile("(?i)((?:User-Agent|Server|Organization|Subject): )(.+)");

    // Mask IMEI and other IDs
    private static final Pattern GENERIC_ID_PATTERN =
            Pattern.compile("(?i)(imei|device-id|uuid):([0-9a-f\\-]+)");

    // Mask location and node IDs in headers (e.g. P-Access-Network-Info)
    private static final Pattern LOCATION_INFO_PATTERN = Pattern.compile(
            "(?i)(utran-cell-id-3gpp|cgi-3gpp|dsl-location|eth-location|ci-3gpp2"
                    + "|extension-info|operator-specific-GI|local-be-id|node-id"
                    + "|i-wlan-node-id)=([^;\\s]*)");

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

        // 1. Mask Call-ID
        maskedMessage = maskGroup(maskedMessage, CALL_ID_PATTERN, 2, MASKED_ID);

        // 2. Mask headers that should be fully redacted (User-Agent, Server, etc.)
        maskedMessage = maskGroup(maskedMessage, FULL_MASK_HEADERS, 2, MASKED);

        // 3. Mask Authorization username
        maskedMessage = maskGroup(maskedMessage, AUTH_USERNAME_PATTERN, 2, MASKED);

        // 4. Mask IDs (IMEI, etc.)
        maskedMessage = maskGroup(maskedMessage, GENERIC_ID_PATTERN, 2, MASKED);

        // 5. Mask location and node IDs
        maskedMessage = maskGroup(maskedMessage, LOCATION_INFO_PATTERN, 2, MASKED);

        // 6. Mask User parts and Display names in URIs within common headers
        maskedMessage = maskUriInHeaders(maskedMessage);

        // 7. Mask SDP-specific PII
        maskedMessage = maskSdpContent(maskedMessage);

        // 8. Mask standalone URIs (safety net)
        maskedMessage = SIP_URI_USER_INFO.matcher(maskedMessage).replaceAll(MASKED);
        maskedMessage = TEL_URI_USER_INFO.matcher(maskedMessage).replaceAll(MASKED);

        // 9. Mask MAC addresses
        maskedMessage = MAC_ADDRESS.matcher(maskedMessage).replaceAll(MASKED);

        // 10. Mask remaining IP addresses (safety net)
        return maskIpAddresses(maskedMessage);
    }

    /**
     * Specifically masks the user part of a SIP/SIPS or TEL URI string.
     */
    public static @NonNull String maskUri(@NonNull String uri) {
        Objects.requireNonNull(uri, "uri must not be null");
        String result = SIP_URI_USER_INFO.matcher(uri).replaceAll(MASKED);
        result = TEL_URI_USER_INFO.matcher(result).replaceAll(MASKED);
        return maskIpAddresses(result);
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
        return result;
    }

    private static @NonNull String maskUriInHeaders(@NonNull String input) {
        StringBuffer sb = new StringBuffer();
        Matcher matcher = USER_PART_HEADERS.matcher(input);
        while (matcher.find()) {
            String fullValue = matcher.group(2);
            String replacementValue;

            int bracketIndex = fullValue.indexOf('<');
            if (bracketIndex != -1) {
                // Has display name and/or brackets
                String displayNamePart = fullValue.substring(0, bracketIndex).trim();
                String uriPart = fullValue.substring(bracketIndex);

                StringBuilder sbReplacement = new StringBuilder();
                if (!displayNamePart.isEmpty()) {
                    sbReplacement.append("\"").append(MASKED).append("\" ");
                }
                String maskedUri = maskUri(uriPart);
                sbReplacement.append(maskedUri);
                replacementValue = sbReplacement.toString();
            } else {
                // No brackets, just the URI
                replacementValue = maskUri(fullValue);
            }

            String replacement = matcher.group(1) + replacementValue;
            matcher.appendReplacement(sb, Matcher.quoteReplacement(replacement));
        }
        matcher.appendTail(sb);
        return sb.toString();
    }

    private static @NonNull String maskSdpContent(@NonNull String input) {
        String result = input;
        result = maskGroup(result, SDP_CONNECTION_IP, 2, MASKED_IP);
        result = maskGroup(result, SDP_EMAIL, 2, "[masked_email]");
        result = maskGroup(result, SDP_PHONE, 2, "[masked_phone]");

        Matcher oMatcher = SDP_ORIGIN_LINE.matcher(result);
        if (oMatcher.find()) {
            result = oMatcher.replaceAll("$1[masked_sdp_user]$3" + MASKED_IP);
        }
        return result;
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

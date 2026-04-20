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

    // Mask IP addresses (IPv4 and basic IPv6 in brackets)
    private static final Pattern IPV4_ADDRESS =
            Pattern.compile("(?<![0-9.])((?:[0-9]{1,3}\\.){3}[0-9]{1,3})(?![0-9.])");
    private static final Pattern IPV6_ADDRESS =
            Pattern.compile("\\[([0-9a-fA-F:]+:+[0-9a-fA-F:]+)\\]");

    // Mask user part in specific headers (contextual)
    private static final Pattern USER_PART_HEADERS = Pattern.compile(
            "((?i)(?:From|f|To|t|Contact|m|P-Asserted-Identity|Remote-Party-ID"
                    + "|P-Preferred-Identity|P-Called-Party-ID|P-Associated-URI"
                    + "|History-Info|Referred-By|b|Refer-To|r|Reply-To|Geolocation"
                    + "|P-Served-User|Service-Route|Path|Route|Record-Route"
                    + "|Permission-Missing|P-Profile-Key|P-Refused-Uri-List"
                    + "|Policy-Contact|Policy-ID): .*?)"
                    + "(sips?:|tel:)([^@\\s;>,]+)");

    // Mask Call-ID
    private static final Pattern CALL_ID_PATTERN = Pattern.compile("((?i)(?:Call-ID|i): )(.+)");
    // Mask i-wlan-node-id
    private static final Pattern I_WLAN_NODE_ID =
            Pattern.compile("((?i)i-wlan-node-id=)([^;\\s]*)");

    // SDP masking patterns
    private static final Pattern SDP_CONNECTION_IP = Pattern.compile("((?i)c=IN IP[46] )([^\\s]+)");
    private static final Pattern SDP_ORIGIN_LINE = Pattern.compile(
            "((?i)o=)([^\\s]+)(\\s+\\d+\\s+\\d+\\s+IN IP[46] )([^\\s]+)");
    private static final Pattern SDP_EMAIL = Pattern.compile("((?i)e=)([^\\s]+)");
    private static final Pattern SDP_PHONE = Pattern.compile("((?i)p=)([^\\s]+)");

    /**
     * Masks PII in a full SIP message using a global best-effort approach.
     * Use this if you have a raw string and cannot parse it first.
     */
    public static @NonNull String mask(@NonNull String sipMessage) {
        Objects.requireNonNull(sipMessage, "sipMessage must not be null");

        String maskedMessage = sipMessage;

        // 1. Mask Call-ID
        maskedMessage = maskGroup(maskedMessage, CALL_ID_PATTERN, 2, MASKED_ID);

        // 2. Mask i-wlan-node-id
        maskedMessage = maskGroup(maskedMessage, I_WLAN_NODE_ID, 2, MASKED);

        // 3. Mask User parts in URIs within common headers
        maskedMessage = maskUriInHeaders(maskedMessage);

        // 4. Mask SDP-specific PII
        maskedMessage = maskSdpContent(maskedMessage);

        // 4. Mask standalone URIs (safety net)
        maskedMessage = SIP_URI_USER_INFO.matcher(maskedMessage).replaceAll(MASKED);
        maskedMessage = TEL_URI_USER_INFO.matcher(maskedMessage).replaceAll(MASKED);

        // 5. Mask remaining IP addresses (safety net)
        return maskIpAddresses(maskedMessage);
    }

    /**
     * Specifically masks the user part of a SIP/SIPS or TEL URI string.
     */
    public static @NonNull String maskUri(@NonNull String uri) {
        Objects.requireNonNull(uri, "uri must not be null");
        String result = SIP_URI_USER_INFO.matcher(uri).replaceAll(MASKED);
        result = TEL_URI_USER_INFO.matcher(result).replaceAll(MASKED);
        return result;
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
            String replacement = matcher.group(1) + matcher.group(2) + MASKED;
            matcher.appendReplacement(sb, Matcher.quoteReplacement(replacement.toString()));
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
            StringBuilder replacement = new StringBuilder();
            for (int i = 1; i <= matcher.groupCount(); i++) {
                if (i == groupToMask) {
                    replacement.append(replacementValue);
                } else {
                    replacement.append(matcher.group(i));
                }
            }
            matcher.appendReplacement(sb, Matcher.quoteReplacement(replacement.toString()));
        }
        matcher.appendTail(sb);
        return sb.toString();
    }
}

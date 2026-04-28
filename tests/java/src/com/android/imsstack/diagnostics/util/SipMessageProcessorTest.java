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

import static org.junit.Assert.assertEquals;
import static org.junit.Assert.assertFalse;
import static org.junit.Assert.assertNotNull;
import static org.junit.Assert.assertTrue;

import android.testing.AndroidTestingRunner;
import android.telephony.ims.diagnostics.ImsSipDiagnosticsInfo;
import android.telephony.ims.diagnostics.ImsSipHeader;

import androidx.test.filters.SmallTest;

import org.junit.Test;
import org.junit.runner.RunWith;

import java.util.List;

@RunWith(AndroidTestingRunner.class)
@SmallTest
public class SipMessageProcessorTest {

    @Test
    public void processSipMessage_inviteRequest() {
        String rawSip = "INVITE sip:bob@example.com SIP/2.0\r\n" +
                        "Via: SIP/2.0/UDP 10.0.0.1:5060;branch=z9hG4bK\r\n" +
                        "To: <sip:bob@example.com>\r\n" +
                        "From: <sip:alice@example.com>;tag=123\r\n" +
                        "Call-ID: abc123def@1.2.3.4\r\n" +
                        "User-Agent: MySIP/1.0\r\n" +
                        "CSeq: 1 INVITE\r\n" +
                        "Content-Length: 0\r\n\r\n";
        ImsSipDiagnosticsInfo result = SipMessageProcessor.processSipMessage(rawSip, 1, 0, 12345L);

        assertNotNull(result);
        assertTrue(result.isRequest);
        assertEquals("INVITE", result.method);
        assertEquals("sip:[masked]@example.com".length(), result.uriLength);
        assertEquals(1, result.direction);
        assertEquals(0, result.slotId);
        assertEquals(12345L, result.timestamp);

        assertNotNull(result.headers);
        // Verify targeted masking in headers
        for (ImsSipHeader header : result.headers) {
            if (header.name.equals("To")) {
                assertEquals("<sip:[masked]@example.com>", header.redactedValue);
            } else if (header.name.equals("From")) {
                assertEquals("<sip:[masked]@example.com>;tag=123", header.redactedValue);
            } else if (header.name.equals("Call-ID")) {
                assertEquals("[masked_id]", header.redactedValue);
            } else if (header.name.equals("Via")) {
                assertTrue(header.redactedValue.contains("[masked_ip]"));
            } else if (header.name.equals("User-Agent")) {
                assertEquals("[masked]", header.redactedValue);
            }
        }

        assertNotNull(result.fullMaskedMessage);
        assertTrue(result.fullMaskedMessage.contains("sip:[masked]@example.com"));
        assertTrue(result.fullMaskedMessage.contains("[masked_id]"));
        assertTrue(result.fullMaskedMessage.contains("[masked_ip]"));
    }

    @Test
    public void processSipMessage_200OkResponse() {
        String rawSip = "SIP/2.0 200 OK\r\n" +
                        "Via: SIP/2.0/UDP client.example.com;branch=z9hG4bK\r\n" +
                        "To: <sip:bob@example.com>;tag=456\r\n" +
                        "From: <sip:alice@example.com>;tag=123\r\n" +
                        "Call-ID: abc123def@1.2.3.4\r\n" +
                        "CSeq: 1 INVITE\r\n" +
                        "Content-Length: 0\r\n\r\n";
        ImsSipDiagnosticsInfo result = SipMessageProcessor.processSipMessage(rawSip, 1, 0, 12345L);

        assertNotNull(result);
        assertFalse(result.isRequest);
        assertEquals(200, result.statusCode);
        assertEquals("OK", result.method);
        // For responses, uriLength contains the length of the reason phrase
        assertEquals("OK".length(), result.uriLength);
        assertEquals(1, result.direction);
    }

    @Test
    public void processSipMessage_withSdpBody() {
         String rawSip = "INVITE sip:bob@example.com SIP/2.0\r\n" +
                        "Content-Type: application/sdp\r\n" +
                        "Content-Length: 30\r\n\r\n" +
                        "v=0\r\n" +
                        "o=alice 1 2 IN IP4 10.0.0.1\r\n" +
                        "c=IN IP4 10.0.0.1\r\n";
        ImsSipDiagnosticsInfo result = SipMessageProcessor.processSipMessage(rawSip, 1, 0, 12345L);
        assertNotNull(result);
        assertNotNull(result.redactedSdpBody);

        // Verify line-by-line SDP masking
        assertTrue(result.redactedSdpBody.contains("o=[masked_sdp_user]"));
        assertTrue(result.redactedSdpBody.contains("c=IN IP4 [masked_ip]"));
        assertTrue(result.redactedSdpBody.contains("v=0")); // Non-PII line remains untouched

        assertTrue(result.redactedNonSdpBody.isEmpty());
    }

    @Test
    public void processSipMessage_withNonSdpBody() {
         String rawSip = "MESSAGE sip:bob@example.com SIP/2.0\r\n" +
                        "Content-Type: text/plain\r\n" +
                        "Content-Length: 18\r\n\r\n" +
                        "My IP is 10.0.0.1";
        ImsSipDiagnosticsInfo result = SipMessageProcessor.processSipMessage(rawSip, 1, 0, 12345L);
        assertNotNull(result);
        assertTrue(result.redactedSdpBody.isEmpty());
        assertNotNull(result.redactedNonSdpBody);
        assertTrue(result.redactedNonSdpBody.contains("[masked_ip]"));
    }
}

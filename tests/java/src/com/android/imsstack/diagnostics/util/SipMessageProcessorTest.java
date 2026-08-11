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
        String rawSip = """
        INVITE sip:bob@example.com SIP/2.0
        Via: SIP/2.0/UDP 10.0.0.1:5060;branch=z9hG4bK
        To: <sip:bob@example.com>
        From: <sip:alice@example.com>;tag=123
        Call-ID: abc123def@1.2.3.4
        User-Agent: MySIP/1.0
        CSeq: 1 INVITE
        Content-Length: 0

        """;
        ImsSipDiagnosticsInfo result = SipMessageProcessor.processSipMessage(rawSip, 1, 0, 12345L);

        assertNotNull(result);
        assertTrue(result.isRequest);
        assertEquals("INVITE", result.method);
        assertEquals(1, result.direction);
        assertEquals(0, result.slotId);
        assertEquals(12345L, result.timestamp);

        assertNotNull(result.headers);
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
    }

    @Test
    public void processSipMessage_requestLineMasking() {
        // Test IP in Request-Line
        String ipRawSip = """
        INVITE sip:bob@10.0.0.1 SIP/2.0
        Call-ID: abc123def@1.2.3.4
        Content-Length: 0

        """;
        ImsSipDiagnosticsInfo result = SipMessageProcessor.processSipMessage(
                ipRawSip, 1, 0, 12345L);
        assertNotNull(result.fullMaskedMessage);
        assertTrue(result.fullMaskedMessage.contains("sip:[masked]@[masked_ip]"));

        // Test TEL URI Request-Line
        String telRawSip = """
        INVITE tel:+1234567890 SIP/2.0
        Call-ID: abc123def@1.2.3.4
        Content-Length: 0

        """;
        ImsSipDiagnosticsInfo telResult = SipMessageProcessor.processSipMessage(
                telRawSip, 1, 0, 1L);
        assertNotNull(telResult.fullMaskedMessage);
        assertTrue(telResult.fullMaskedMessage.contains("tel:[masked]"));
    }

    @Test
    public void processSipMessage_200OkResponse() {
        String rawSip = """
        SIP/2.0 200 OK
        Via: SIP/2.0/UDP client.example.com;branch=z9hG4bK
        To: <sip:bob@example.com>;tag=456
        From: <sip:alice@example.com>;tag=123
        Call-ID: abc123def@1.2.3.4
        CSeq: 1 INVITE
        Content-Length: 0

        """;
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
        String rawSip = """
        INVITE sip:bob@example.com SIP/2.0
        Content-Type: application/sdp
        Content-Length: 30

        v=0
        o=alice 1 2 IN IP4 10.0.0.1
        c=IN IP4 10.0.0.1

        """;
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
        String rawSip = """
        MESSAGE sip:bob@example.com SIP/2.0
        Content-Type: text/plain
        Content-Length: 18

        My IP is 10.0.0.1

        """;
        ImsSipDiagnosticsInfo result = SipMessageProcessor.processSipMessage(rawSip, 1, 0, 12345L);
        assertNotNull(result);
        assertTrue(result.redactedSdpBody.isEmpty());
        assertNotNull(result.redactedNonSdpBody);
        assertTrue(result.redactedNonSdpBody.contains("[masked_ip]"));
    }

    @Test
    public void processSipMessage_ipv6ViaHeaderTelemetryLeak() {
        String rawSip = """
        INVITE sip:bob@example.com SIP/2.0
        Via: SIP/2.0/TCP [2001:db8::1]:39020;\
        received=2600:382:3a5c:bcbe:d4ad:d962:b1ca:213b;branch=z9hG4bK
        To: <sip:bob@example.com>
        From: <sip:alice@example.com>;tag=123
        Call-ID: abc123def@1.2.3.4
        CSeq: 1 INVITE
        Content-Length: 0

        """;
        ImsSipDiagnosticsInfo result = SipMessageProcessor.processSipMessage(rawSip, 1, 0, 12345L);

        assertNotNull(result);
        for (ImsSipHeader header : result.headers) {
            if (header.name.equals("Via")) {
                assertTrue("Via header should mask the received IPv6 address",
                        header.redactedValue.contains("received=[masked_ip]"));
                assertTrue("Via header should mask the primary IPv6 address",
                        header.redactedValue.contains("[masked_ip]"));
            }
        }
        assertTrue("Full fallback message should mask the received IPv6 address",
                result.fullMaskedMessage.contains("received=[masked_ip]"));
    }

    @Test
    public void processSipMessage_multipartMixedBody() {
        String rawSip = """
        MESSAGE sip:bob@example.com SIP/2.0
        Content-Type: multipart/mixed; boundary=boundary123
        Content-Length: 100

        --boundary123
        Content-Type: application/sdp

        o=alice 1 2 IN IP4 10.0.0.1
        c=IN IP4 10.0.0.1
        e=test@example.com
        p=+15551234567
        --boundary123
        Content-Type: application/xml

        <xml>Some IP inside payload: 10.0.0.1</xml>
        --boundary123--

        """;
        ImsSipDiagnosticsInfo result = SipMessageProcessor.processSipMessage(rawSip, 1, 0, 12345L);
        assertNotNull(result);
        assertNotNull(result.redactedSdpBody);

        assertTrue(result.redactedSdpBody.contains("o=[masked_sdp_user]"));
        assertTrue(result.redactedSdpBody.contains("c=IN IP4 [masked_ip]"));
        assertTrue(result.redactedSdpBody.contains("e=[masked_email]"));
        assertTrue(result.redactedSdpBody.contains("p=[masked_phone]"));
        assertTrue(result.redactedSdpBody.contains(
                "<xml>Some IP inside payload: [masked_ip]</xml>"));
    }

    @Test
    public void processSipMessage_displayNameLeak() {
        String rawSip = """
        INVITE sip:bob@example.com SIP/2.0
        From: "Jane Doe" <sip:jane@example.com>;tag=123
        Diversion: "Forwarder" <tel:+15551234567>
        In-Reply-To: secret-call-id-999
        Via: SIP/2.0/UDP client.example.com;branch=z9hG4bK
        Content-Length: 0

        """;
        ImsSipDiagnosticsInfo result = SipMessageProcessor.processSipMessage(rawSip, 1, 0, 12345L);

        for (ImsSipHeader header : result.headers) {
            if (header.name.equals("From")) {
                assertEquals("\"[masked]\" <sip:[masked]@example.com>;tag=123",
                        header.redactedValue);
            } else if (header.name.equals("Diversion")) {
                assertEquals("\"[masked]\" <tel:[masked]>", header.redactedValue);
            } else if (header.name.equals("In-Reply-To")) {
                assertEquals("[masked_id]", header.redactedValue);
            }
        }
    }

    @Test
    public void processSipMessage_imeiInContactHeader() {
        String rawSip = """
        INVITE sip:bob@example.com SIP/2.0
        Contact: <sip:bob@[2607:fc20:3d:cf:b9:ef:1d:4d]:39006>;\
        +sip.instance="<urn:gsma:imei:35167454-023330-0;svn=05>"
        To: <sip:bob@example.com>
        From: <sip:alice@example.com>;tag=123
        Call-ID: abc123def@1.2.3.4
        CSeq: 1 INVITE
        Content-Length: 0

        """;
        ImsSipDiagnosticsInfo result = SipMessageProcessor.processSipMessage(rawSip, 1, 0, 12345L);

        assertNotNull(result);
        for (ImsSipHeader header : result.headers) {
            if (header.name.equals("Contact")) {
                assertTrue("Contact header should mask the primary IPv6 address",
                        header.redactedValue.contains("[masked_ip]:39006"));
                assertTrue("Contact header should mask the IMEI in +sip.instance",
                        header.redactedValue.contains("imei:[masked]"));
                assertFalse("Contact header should not contain raw IMEI",
                        header.redactedValue.contains("35167454"));
            }
        }
    }

    @Test
    public void processSipMessage_safeFallbackForReasonHeader() {
        String rawSip = """
        BYE sip:bob@example.com SIP/2.0
        Reason: RELEASE_CAUSE;cause=2;text="RTP/RTCP time-out"
        Content-Length: 0

        """;
        ImsSipDiagnosticsInfo result = SipMessageProcessor.processSipMessage(rawSip, 1, 0, 12L);
        assertNotNull(result);
        for (ImsSipHeader header : result.headers) {
            if (header.name.equals("Reason")) {
                assertEquals("Reason header should preserve cause but mask text",
                        "RELEASE_CAUSE;cause=2;text=\"[masked]\"", header.redactedValue);
            }
        }
    }

    @Test
    public void processSipMessage_routingHeaders() {
        String rawSip = """
        INVITE sip:bob@example.com SIP/2.0
        Route: <sip:10.128.120.80:50600;transport=tcp;lr>
        Record-Route: <sip:alice@192.168.1.1:5061;lr>
        Path: <sip:10.0.0.99;lr>
        Service-Route: <sip:[2001:db8::2]:5060;lr>
        Content-Length: 0

        """;
        ImsSipDiagnosticsInfo result = SipMessageProcessor.processSipMessage(rawSip, 1, 0, 12L);
        assertNotNull(result);
        for (ImsSipHeader header : result.headers) {
            if (header.name.equals("Route")) {
                assertTrue("Route header should mask the IP address accurately",
                        header.redactedValue.contains("<sip:[masked_ip]:50600"));
                assertFalse("Route header should NOT mask the IP as a username",
                        header.redactedValue.contains("<sip:[masked];"));
            } else if (header.name.equals("Record-Route")) {
                assertTrue("Record-Route should mask the username",
                        header.redactedValue.contains("sip:[masked]@"));
                assertTrue("Record-Route should mask the IP address",
                        header.redactedValue.contains("@[masked_ip]:5061"));
            } else if (header.name.equals("Path")) {
                assertTrue("Path header should mask the IPv4 address",
                        header.redactedValue.contains("<sip:[masked_ip];"));
            } else if (header.name.equals("Service-Route")) {
                assertTrue("Service-Route should mask the IPv6 address",
                        header.redactedValue.contains("<sip:[masked_ip]:5060"));
            }
        }
    }

    @Test
    public void processSipMessage_compoundContactHeader() {
        String rawSip = """
        INVITE sip:bob@example.com SIP/2.0
        Contact: "Bob Smith" <sip:bob@[2607:fc20:3d:cf:b9:ef:1d:4d]:39006>;\
        +sip.instance="<urn:gsma:imei:35167454-023330-0;svn=05>"
        Content-Length: 0

        """;
        ImsSipDiagnosticsInfo result = SipMessageProcessor.processSipMessage(rawSip, 1, 0, 12L);
        assertNotNull(result);
        for (ImsSipHeader header : result.headers) {
            if (header.name.equals("Contact")) {
                // Assert Display Name masked
                assertTrue("Contact header should mask display name",
                        header.redactedValue.contains("\"[masked]\""));
                // Assert user part masked
                assertTrue("Contact header should mask user part",
                        header.redactedValue.contains("sip:[masked]@"));
                // Assert IP masked
                assertTrue("Contact header should mask IPv6",
                        header.redactedValue.contains("@[masked_ip]:39006"));
                // Assert IMEI masked
                assertTrue("Contact header should mask IMEI",
                        header.redactedValue.contains("imei:[masked]"));
                // Assert no leak of original IMEI digits
                assertFalse("Contact header should not leak original IMEI",
                        header.redactedValue.contains("35167454"));
            }
        }
    }

    @Test
    public void processSipMessage_imsExtensionsAndDialogIDs() {
        String rawSip = """
        INVITE sip:bob@example.com SIP/2.0
        P-Charge-Info: <sip:alice@12.34.56.78>
        Target-Dialog: 1234567890-test
        Identity-Info: <https://certs.example.com/cert.pem>
        P-User-Database: <sip:database.example.com>
        Replaces: abcdef@customer.example.com;to-tag=7743
        Join: 12345xyz@example.net;to-tag=111
        Content-Length: 0

        """;

        ImsSipDiagnosticsInfo result = SipMessageProcessor.processSipMessage(rawSip, 1, 0, 12L);
        assertNotNull(result);
        for (ImsSipHeader header : result.headers) {
            if (header.name.equals("P-Charge-Info")) {
                // Should use URI masking
                assertEquals("<sip:[masked]@[masked_ip]>", header.redactedValue);
            } else if (header.name.equals("P-User-Database")) {
                assertEquals("<sip:[masked]>", header.redactedValue);
            } else if (header.name.equals("Target-Dialog")) {
                assertEquals("[masked_id]", header.redactedValue);
            } else if (header.name.equals("Identity-Info")) {
                assertEquals("[masked]", header.redactedValue);
            } else if (header.name.equals("Replaces")) {
                assertEquals("[masked_id]", header.redactedValue);
            } else if (header.name.equals("Join")) {
                assertEquals("[masked_id]", header.redactedValue);
            }
        }
    }

    @Test
    public void processSipMessage_telemetryFullMasking() {
        String rawSip = """
        OPTIONS sip:bob@example.com SIP/2.0\r
        Server: ExampleServer 1.0\r
        Organization: Google LLC (10.0.0.1)\r
        Subject: Emergency Call from +1234567890\r
        Error-Info: <sip:not-in-service@example.com>;cause=404\r
        Alert-Info: <http://example.com/ringtone.wav>\r
        Call-Info: <http://example.com/bob.jpg>;purpose=icon\r
        P-Visited-Network-ID: "open-ims.test"\r
        User-Agent: MyCoolPhone\r
        Warning: 301 warn.example.com "Incompatible network"\r
        Content-Length: 0\r
        \r
        """;

        ImsSipDiagnosticsInfo result = SipMessageProcessor.processSipMessage(rawSip, 1, 0, 12L);
        assertNotNull(result);
        for (ImsSipHeader header : result.headers) {
            String val = header.redactedValue;
            if (header.name.equals("Server") || header.name.equals("Organization")
                || header.name.equals("Subject") || header.name.equals("Error-Info")
                || header.name.equals("Alert-Info") || header.name.equals("Call-Info")
                || header.name.equals("P-Visited-Network-ID") || header.name.equals("User-Agent")
                || header.name.equals("Warning")) {
                assertEquals("Header " + header.name
                        + " should be strictly categorized as fully [masked].", "[masked]", val);
            }
        }
    }

    @Test
    public void processSipMessage_unbracketedIpv6Via() {
        String rawSip = """
        INVITE sip:bob@example.com SIP/2.0
        Via: SIP/2.0/UDP 2001:db8::1;branch=z9hG4bK
        Content-Length: 0

        """;
        ImsSipDiagnosticsInfo result = SipMessageProcessor.processSipMessage(rawSip, 1, 0, 12L);
        assertNotNull(result);
        for (ImsSipHeader header : result.headers) {
            if (header.name.equals("Via")) {
                assertTrue("Via should mask unbracketed IPv6 as ip",
                        header.redactedValue.contains("[masked_ip]"));
            }
        }
        assertTrue("Fallback message should mask unbracketed IPv6 as ip",
                result.fullMaskedMessage.contains("[masked_ip]"));
    }

    @Test
    public void processSipMessage_carrierSpecificHeaders() {
        String rawSip = """
        INVITE sip:bob@example.com SIP/2.0
        P-com.XXX.Imsi-ID: 123456789012345
        P-Xxx-Extension-IMSI: 123456789012345
        P-Xxx-Device-Info: imei=351234567890123;imsi=123456789012345;mac=abcdef
        Content-Length: 0

        """;
        ImsSipDiagnosticsInfo result = SipMessageProcessor.processSipMessage(rawSip, 1, 0, 12L);
        for (ImsSipHeader header : result.headers) {
            if (header.name.equals("P-com.XXX.Imsi-ID")
                    || header.name.equals("P-Xxx-Extension-IMSI")) {
                assertEquals("[masked]", header.redactedValue);
            } else if (header.name.equals("P-Xxx-Device-Info")) {
                assertEquals("imei=[masked];imsi=[masked];mac=abcdef", header.redactedValue);
            }
        }
    }

    @Test
    public void processSipMessage_featureCapsAndSessionInfo() {
        String rawSip = """
        INVITE sip:bob@example.com SIP/2.0
        Feature-Caps: <sip:alice@example.com>
        P-com.Session-Info: <sip:bob@example.com>
        Content-Length: 0

        """;
        ImsSipDiagnosticsInfo result = SipMessageProcessor.processSipMessage(rawSip, 1, 0, 12L);
        for (ImsSipHeader header : result.headers) {
            if (header.name.equals("Feature-Caps") || header.name.equals("P-com.Session-Info")) {
                assertTrue(header.redactedValue.contains("sip:[masked]"));
            }
        }
    }

    @Test
    public void processSipMessage_historyInfoRoutingNumber() {
        String rawSip = """
        INVITE sip:bob@example.com SIP/2.0
        History-Info: <sip:1234567890@example.com;user=phone;rn=+12223334444>;index=1
        Content-Length: 0

        """;
        ImsSipDiagnosticsInfo result = SipMessageProcessor.processSipMessage(rawSip, 1, 0, 12L);
        for (ImsSipHeader header : result.headers) {
            if (header.name.equals("History-Info")) {
                assertEquals("<sip:[masked]@example.com;user=phone;rn=[masked]>;index=1",
                        header.redactedValue);
            }
        }
    }

    @Test
    public void processSipMessage_xCorrelationDialogIdEncodedUri() {
        String rawSip = """
        INVITE sip:bob@example.com SIP/2.0
        X-Correlation-Dialog-Id: sip:secretuser%40example.com
        Content-Length: 0

        """;
        ImsSipDiagnosticsInfo result = SipMessageProcessor.processSipMessage(rawSip, 1, 0, 12L);
        for (ImsSipHeader header : result.headers) {
            if (header.name.equals("X-Correlation-Dialog-Id")) {
                assertEquals("sip:[masked]%40example.com", header.redactedValue);
            }
        }
    }
}

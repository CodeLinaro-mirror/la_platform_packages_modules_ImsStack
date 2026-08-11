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
import static org.junit.Assert.assertThrows;

import android.testing.AndroidTestingRunner;
import androidx.test.filters.SmallTest;

import org.junit.Test;
import org.junit.runner.RunWith;

@RunWith(AndroidTestingRunner.class)
@SmallTest
public class SipPiiMaskerTest {

    @Test
    public void mask_nullInput_throwsException() {
        assertThrows(NullPointerException.class, () -> SipPiiMasker.mask(null));
    }
    @Test
    public void mask_emptyInput_returnsEmpty() {
        assertEquals("", SipPiiMasker.mask(""));
    }

    @Test
    public void mask_sipUriUserInfo() {
        String message = "From: <sip:user123@example.com>;tag=abc";
        String expected = "From: <sip:[masked]@example.com>;tag=abc";
        assertEquals(expected, SipPiiMasker.mask(message));
    }

    @Test
    public void mask_displayName() {
        String message = "From: \"John Doe\" <sip:user123@example.com>";
        String expected = "From: \"[masked]\" <sip:[masked]@example.com>";
        assertEquals(expected, SipPiiMasker.mask(message));
    }

    @Test
    public void mask_displayNameNoQuotes() {
        String message = "To: Alice <sip:alice@example.com>";
        String expected = "To: \"[masked]\" <sip:[masked]@example.com>";
        assertEquals(expected, SipPiiMasker.mask(message));
    }

    @Test
    public void mask_authorizationUsername() {
        String message = "Authorization: Digest username=\"bob\", realm=\"biloxi.com\"";
        String expected = "Authorization: Digest username=\"[masked]\", realm=\"biloxi.com\"";
        assertEquals(expected, SipPiiMasker.mask(message));
    }

    @Test
    public void mask_userAgentServerOrganization() {
        assertEquals("User-Agent: [masked]", SipPiiMasker.mask("User-Agent: MySIP/1.0"));
        assertEquals("Server: [masked]", SipPiiMasker.mask("Server: ExampleServer/1.0"));
        assertEquals("Organization: [masked]", SipPiiMasker.mask("Organization: Google"));
    }

    @Test
    public void mask_subject() {
        String message = "Subject: Help with account 12345";
        String expected = "Subject: [masked]";
        assertEquals(expected, SipPiiMasker.mask(message));
    }

    @Test
    public void mask_macAddress() {
        String message = "X-Device-ID: 00:11:22:AA:BB:CC";
        String expected = "X-Device-ID: [masked]";
        assertEquals(expected, SipPiiMasker.mask(message));
    }

    @Test
    public void mask_imei() {
        String message = "Contact: <sip:u@h>;+sip.instance=\"<urn:gsma:imei:123456789012345>\"";
        String expected = "Contact: <sip:[masked]@h>;+sip.instance=\"<urn:gsma:imei:[masked]>\"";
        assertEquals(expected, SipPiiMasker.mask(message));
    }

    @Test
    public void mask_sipsUriUserInfo() {
        String message = "Contact: <sips:testuser@node.com>";
        String expected = "Contact: <sips:[masked]@node.com>";
        assertEquals(expected, SipPiiMasker.mask(message));
    }

    @Test
    public void mask_telUriUserInfo() {
        String message = "To: <tel:+123456789>";
        String expected = "To: <tel:[masked]>";
        assertEquals(expected, SipPiiMasker.mask(message));
    }

    @Test
    public void mask_ipv4Address() {
        String message = "Via: SIP/2.0/UDP 192.168.1.1:5060;branch=z9hG4bK";
        String expected = "Via: SIP/2.0/UDP [masked_ip]:5060;branch=z9hG4bK";
        assertEquals(expected, SipPiiMasker.mask(message));
    }

    @Test
    public void mask_ipv6Address() {
        String message = "Via: SIP/2.0/TCP [2001:db8:1234:5678::1]:5060;branch=abc";
        String expected = "Via: SIP/2.0/TCP [masked_ip]:5060;branch=abc";
        assertEquals(expected, SipPiiMasker.mask(message));
    }

    @Test
    public void mask_ipv6Standalone() {
        String message = "Origin: 2001:db8::1";
        String expected = "Origin: [masked_ip]";
        assertEquals(expected, SipPiiMasker.mask(message));
    }

    @Test
    public void mask_ipv6AddressWithMacLikeSequence() {
        String message = "Origin: 2607:fc:3d:cf:b9:ef:1d:4d";
        String expected = "Origin: [masked_ip]";
        assertEquals(expected, SipPiiMasker.mask(message));
    }

    @Test
    public void mask_callId() {
        String message = "Call-ID: random123abc@1.2.3.4";
        String expected = "Call-ID: [masked_id]";
        assertEquals(expected, SipPiiMasker.mask(message));
    }

    @Test
    public void mask_locationInfo() {
        String message = "P-Access-Network-Info: 3GPP-E-UTRAN-FDD;utran-cell-id-3gpp=12345";
        String expected = "P-Access-Network-Info: 3GPP-E-UTRAN-FDD;utran-cell-id-3gpp=[masked]";
        assertEquals(expected, SipPiiMasker.mask(message));
    }

    @Test
    public void mask_iWlanNodeId() {
        String message = "P-Access-Network-Info: IEEE-802.11;"
                + "i-wlan-node-id=000d677b001f;country=US";
        String expected = "P-Access-Network-Info: IEEE-802.11;"
                + "i-wlan-node-id=[masked];country=US";
        assertEquals(expected, SipPiiMasker.mask(message));
    }

    @Test
    public void mask_sdpContent() {
        String message = "v=0\r\no=user1 12345 67890 IN IP4 1.2.3.4\r\nc=IN IP4 1.2.3.4";
        String expected = "v=0\r\no=[masked_sdp_user] 12345 67890 IN IP4 [masked_ip]\r\n"
                + "c=IN IP4 [masked_ip]";
        assertEquals(expected, SipPiiMasker.mask(message));
    }

    @Test
    public void testMaskUri() {
        assertEquals("sip:[masked]@example.com", SipPiiMasker.maskUri("sip:alice@example.com"));
        assertEquals("sips:[masked]@node.org", SipPiiMasker.maskUri("sips:bob@node.org"));
        assertEquals("tel:[masked]", SipPiiMasker.maskUri("tel:+15551234567"));
        // Now also masks IPs
        assertEquals("sip:[masked]@[masked_ip]", SipPiiMasker.maskUri("sip:alice@10.0.0.1"));
        assertEquals("not a uri", SipPiiMasker.maskUri("not a uri"));
        assertThrows(NullPointerException.class, () -> SipPiiMasker.maskUri(null));
    }

    @Test
    public void testMaskIpAddresses() {
        assertEquals("[masked_ip]", SipPiiMasker.maskIpAddresses("192.168.0.1"));
        assertEquals("[masked_ip]", SipPiiMasker.maskIpAddresses("[2001:db8::1]"));
        // Note: Global IP masking may redact version strings that look like IPs
        assertEquals("Version [masked_ip]", SipPiiMasker.maskIpAddresses("Version 1.2.3.4"));
        assertThrows(NullPointerException.class, () -> SipPiiMasker.maskIpAddresses(null));
    }

    @Test
    public void testMaskSdpLine() {
        assertEquals("c=IN IP4 [masked_ip]", SipPiiMasker.maskSdpLine("c=IN IP4 10.0.0.1"));
        assertEquals("o=[masked_sdp_user] 1 2 IN IP4 [masked_ip]",
                SipPiiMasker.maskSdpLine("o=alice 1 2 IN IP4 10.0.0.1"));
        assertEquals("e=[masked_email]", SipPiiMasker.maskSdpLine("e=test@test.com"));
        assertEquals("p=[masked_phone]", SipPiiMasker.maskSdpLine("p=+12345"));
        assertEquals("m=audio 4000 RTP/AVP 0", SipPiiMasker.maskSdpLine("m=audio 4000 RTP/AVP 0"));
        assertThrows(NullPointerException.class, () -> SipPiiMasker.maskSdpLine(null));
    }

    @Test
    public void testMaskDisplayNameAndUri_multiValue() {
        String headerValue = "\"Alice\" <sip:alice@example.com>, \"Bob\" <sip:bob@example.com>";
        String expected = "\"[masked]\" <sip:[masked]@example.com>, "
                + "\"[masked]\" <sip:[masked]@example.com>";
        assertEquals(expected, SipPiiMasker.maskDisplayNameAndUri(headerValue));
    }

    @Test
    public void testMaskDisplayNameAndUri_multiValueNoQuotes() {
        String headerValue = "Alice <sip:alice@example.com>, Bob <sip:bob@example.com>";
        String expected = "\"[masked]\" <sip:[masked]@example.com>, "
                + "\"[masked]\" <sip:[masked]@example.com>";
        assertEquals(expected, SipPiiMasker.maskDisplayNameAndUri(headerValue));
    }

    @Test
    public void testMaskDisplayNameAndUri_multiValueMixed() {
        String headerValue = "<sip:alice@example.com>, Bob <sip:bob@example.com>, "
                + "\"Charlie\" <sip:charlie@example.com>";
        String expected = "<sip:[masked]@example.com>, "
                + "\"[masked]\" <sip:[masked]@example.com>, "
                + "\"[masked]\" <sip:[masked]@example.com>";
        assertEquals(expected, SipPiiMasker.maskDisplayNameAndUri(headerValue));
    }
}

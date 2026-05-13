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

package com.android.imsstack.enabler.ssc;

import static org.junit.Assert.assertEquals;
import static org.junit.Assert.assertFalse;
import static org.junit.Assert.assertNotNull;
import static org.junit.Assert.assertNotSame;
import static org.junit.Assert.assertNull;
import static org.junit.Assert.assertSame;
import static org.junit.Assert.assertTrue;
import static org.junit.Assert.fail;
import static org.mockito.ArgumentMatchers.any;
import static org.mockito.ArgumentMatchers.eq;
import static org.mockito.Mockito.doReturn;
import static org.mockito.Mockito.never;
import static org.mockito.Mockito.times;
import static org.mockito.Mockito.verify;
import static org.mockito.Mockito.when;

import android.net.Network;

import androidx.test.filters.SmallTest;

import com.android.imsstack.core.agents.dcm.DcFactory;
import com.android.imsstack.core.agents.dcmif.EApnType;
import com.android.imsstack.core.agents.dcmif.EIpVersion;
import com.android.imsstack.core.agents.dcmif.IDcApn;

import org.junit.After;
import org.junit.Before;
import org.junit.Test;
import org.junit.runner.RunWith;
import org.junit.runners.JUnit4;
import org.mockito.Mock;
import org.mockito.MockitoAnnotations;

import java.net.InetAddress;
import java.net.UnknownHostException;

@RunWith(JUnit4.class)
public class SscDnsQueryHelperTest {

    private static final int SLOT_0 = 0;
    private static final int SLOT_1 = 1;
    private static final String TEST_FQDN = "example.com";
    private static final String TEST_FQDN_2 = "test.com";

    @Mock
    private IDcApn mDcApnSlot0;
    @Mock
    private IDcApn mDcApnSlot1;
    @Mock
    private Network mMockNetwork;

    private InetAddress mIpv4Addr;
    private InetAddress mIpv4Addr2;
    private InetAddress mIpv6Addr;

    @Before
    public void setUp() throws Exception {
        MockitoAnnotations.initMocks(this);

        // Setup real-looking InetAddress instances
        mIpv4Addr = InetAddress.getByAddress(TEST_FQDN, new byte[]{1, 2, 3, 4});
        mIpv4Addr2 = InetAddress.getByAddress(TEST_FQDN_2, new byte[]{5, 6, 7, 8});
        mIpv6Addr = InetAddress.getByAddress(TEST_FQDN, new byte[]{
                0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1
        });

        // Register mocks in DcFactory
        DcFactory.setDcAgent(IDcApn.class, mDcApnSlot0, SLOT_0);
        DcFactory.setDcAgent(IDcApn.class, mDcApnSlot1, SLOT_1);
    }

    @After
    public void tearDown() throws Exception {
        DcFactory.clear(SLOT_0);
        DcFactory.clear(SLOT_1);
        SscDnsQueryHelper.getInstance(SLOT_0).clear();
        SscDnsQueryHelper.getInstance(SLOT_1).clear();
    }

    @Test
    @SmallTest
    public void testGetInstance_returnsSingletonPerSlot() {
        SscDnsQueryHelper instance0_1 = SscDnsQueryHelper.getInstance(SLOT_0);
        SscDnsQueryHelper instance0_2 = SscDnsQueryHelper.getInstance(SLOT_0);
        SscDnsQueryHelper instance1 = SscDnsQueryHelper.getInstance(SLOT_1);

        assertNotNull(instance0_1);
        assertSame(instance0_1, instance0_2);
        assertNotSame(instance0_1, instance1);
    }

    @Test
    @SmallTest
    public void testQuery_nullOrEmptyFqdn_returnsNull() throws Exception {
        SscDnsQueryHelper helper = SscDnsQueryHelper.getInstance(SLOT_0);

        assertNull(helper.query(mMockNetwork, null));
        assertNull(helper.query(mMockNetwork, ""));

        verify(mMockNetwork, never()).getAllByName(any());
    }

    @Test
    @SmallTest
    public void testQuery_nullPreferredType_returnsNull() throws Exception {
        SscDnsQueryHelper helper = SscDnsQueryHelper.getInstance(SLOT_0);

        assertNull(helper.query(mMockNetwork, TEST_FQDN, null));

        verify(mMockNetwork, never()).getAllByName(any());
    }

    @Test
    @SmallTest
    public void testQuery_ipv4Preferred_returnsIpv4First() throws Exception {
        // hasLocalIpv6Address -> false (getLocalAddress returns null)
        when(mDcApnSlot0.getLocalAddress(eq(EApnType.XCAP.getType()), eq(EIpVersion.IPV6.getInt())))
                .thenReturn(null);

        // DNS returns [IPv6, IPv4]
        InetAddress[] dnsResults = new InetAddress[]{mIpv6Addr, mIpv4Addr};
        when(mMockNetwork.getAllByName(TEST_FQDN)).thenReturn(dnsResults);

        SscDnsQueryHelper helper = SscDnsQueryHelper.getInstance(SLOT_0);

        // Preferred is IPv4.
        assertEquals(mIpv4Addr.getHostAddress(), helper.query(mMockNetwork, TEST_FQDN));

        // Without moving, it should return the same IP
        assertEquals(mIpv4Addr.getHostAddress(), helper.query(mMockNetwork, TEST_FQDN));

        // Move to next
        assertTrue(helper.moveToNextAddress());
        // Then IPv6.
        assertEquals(mIpv6Addr.getHostAddress(), helper.query(mMockNetwork, TEST_FQDN));

        // Move to next (should return false, no more addresses)
        assertFalse(helper.moveToNextAddress());
        // Then null.
        assertNull(helper.query(mMockNetwork, TEST_FQDN));
    }

    @Test
    @SmallTest
    public void testQuery_ipv6Preferred_returnsIpv6First() throws Exception {
        // hasLocalIpv6Address -> true (getLocalAddress returns non-null)
        when(mDcApnSlot0.getLocalAddress(eq(EApnType.XCAP.getType()), eq(EIpVersion.IPV6.getInt())))
                .thenReturn("2001:db8::1");

        // DNS returns [IPv4, IPv6]
        InetAddress[] dnsResults = new InetAddress[]{mIpv4Addr, mIpv6Addr};
        when(mMockNetwork.getAllByName(TEST_FQDN)).thenReturn(dnsResults);

        SscDnsQueryHelper helper = SscDnsQueryHelper.getInstance(SLOT_0);

        // Preferred is IPv6.
        assertEquals(mIpv6Addr.getHostAddress(), helper.query(mMockNetwork, TEST_FQDN));

        // Without moving, it should return the same IP
        assertEquals(mIpv6Addr.getHostAddress(), helper.query(mMockNetwork, TEST_FQDN));

        // Move to next
        assertTrue(helper.moveToNextAddress());
        // Then IPv4.
        assertEquals(mIpv4Addr.getHostAddress(), helper.query(mMockNetwork, TEST_FQDN));

        // Move to next (should return false, no more addresses)
        assertFalse(helper.moveToNextAddress());
        // Then null.
        assertNull(helper.query(mMockNetwork, TEST_FQDN));
    }

    @Test
    @SmallTest
    public void testQuery_cachingAndRoundRobin() throws Exception {
        when(mDcApnSlot0.getLocalAddress(eq(EApnType.XCAP.getType()), eq(EIpVersion.IPV6.getInt())))
                .thenReturn(null);

        InetAddress[] dnsResults = new InetAddress[]{mIpv4Addr, mIpv6Addr};
        when(mMockNetwork.getAllByName(TEST_FQDN)).thenReturn(dnsResults);

        SscDnsQueryHelper helper = SscDnsQueryHelper.getInstance(SLOT_0);

        // First call resolves and returns IPv4
        assertEquals(mIpv4Addr.getHostAddress(), helper.query(mMockNetwork, TEST_FQDN));

        // Move to next
        assertTrue(helper.moveToNextAddress());
        // Second call uses cache, returns IPv6
        assertEquals(mIpv6Addr.getHostAddress(), helper.query(mMockNetwork, TEST_FQDN));

        // Move to next (should return false, no more addresses)
        assertFalse(helper.moveToNextAddress());
        // Third call returns null (no more addresses)
        assertNull(helper.query(mMockNetwork, TEST_FQDN));

        // Verify DNS query was only performed once
        verify(mMockNetwork, times(1)).getAllByName(TEST_FQDN);
    }

    @Test
    @SmallTest
    public void testQuery_differentFqdn_triggersNewQuery() throws Exception {
        when(mDcApnSlot0.getLocalAddress(eq(EApnType.XCAP.getType()), eq(EIpVersion.IPV6.getInt())))
                .thenReturn(null);

        InetAddress[] dnsResults1 = new InetAddress[]{mIpv4Addr};
        InetAddress[] dnsResults2 = new InetAddress[]{mIpv4Addr2};

        when(mMockNetwork.getAllByName(TEST_FQDN)).thenReturn(dnsResults1);
        when(mMockNetwork.getAllByName(TEST_FQDN_2)).thenReturn(dnsResults2);

        SscDnsQueryHelper helper = SscDnsQueryHelper.getInstance(SLOT_0);

        // Query FQDN 1
        assertEquals(mIpv4Addr.getHostAddress(), helper.query(mMockNetwork, TEST_FQDN));

        // Query FQDN 2
        assertEquals(mIpv4Addr2.getHostAddress(), helper.query(mMockNetwork, TEST_FQDN_2));

        // Verify both resolved
        verify(mMockNetwork, times(1)).getAllByName(TEST_FQDN);
        verify(mMockNetwork, times(1)).getAllByName(TEST_FQDN_2);
    }

    @Test
    @SmallTest
    public void testQuery_unknownHostException_throwsAndClears() throws Exception {
        when(mMockNetwork.getAllByName(TEST_FQDN))
                .thenThrow(new UnknownHostException("Host not found"));

        SscDnsQueryHelper helper = SscDnsQueryHelper.getInstance(SLOT_0);

        try {
            helper.query(mMockNetwork, TEST_FQDN);
            fail("Expected UnknownHostException");
        } catch (UnknownHostException e) {
            // Expected
        }

        // Verify that after UnknownHostException, subsequent query tries to resolve again
        InetAddress[] dnsResults = new InetAddress[]{mIpv4Addr};
        // Use doReturn to avoid triggering the previously stubbed exception
        doReturn(dnsResults).when(mMockNetwork).getAllByName(TEST_FQDN);

        assertEquals(mIpv4Addr.getHostAddress(), helper.query(mMockNetwork, TEST_FQDN));
        verify(mMockNetwork, times(2)).getAllByName(TEST_FQDN);
    }

    @Test
    @SmallTest
    public void testClear_resetsState() throws Exception {
        when(mDcApnSlot0.getLocalAddress(eq(EApnType.XCAP.getType()), eq(EIpVersion.IPV6.getInt())))
                .thenReturn(null);

        InetAddress[] dnsResults = new InetAddress[]{mIpv4Addr};
        when(mMockNetwork.getAllByName(TEST_FQDN)).thenReturn(dnsResults);

        SscDnsQueryHelper helper = SscDnsQueryHelper.getInstance(SLOT_0);

        assertEquals(mIpv4Addr.getHostAddress(), helper.query(mMockNetwork, TEST_FQDN));

        // Clear cache
        helper.clear();

        // Query again
        assertEquals(mIpv4Addr.getHostAddress(), helper.query(mMockNetwork, TEST_FQDN));

        // Verify resolved twice
        verify(mMockNetwork, times(2)).getAllByName(TEST_FQDN);
    }

    @Test
    @SmallTest
    public void testMoveToNextAddress_noDnsResults_returnsFalse() {
        SscDnsQueryHelper helper = SscDnsQueryHelper.getInstance(SLOT_0);
        assertFalse(helper.moveToNextAddress());
    }
}

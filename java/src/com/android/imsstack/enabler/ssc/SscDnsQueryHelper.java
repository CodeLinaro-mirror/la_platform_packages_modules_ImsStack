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

import android.net.Network;
import android.text.TextUtils;
import android.util.SparseArray;

import com.android.imsstack.core.agents.dcm.DcFactory;
import com.android.imsstack.core.agents.dcmif.EApnType;
import com.android.imsstack.core.agents.dcmif.EIpVersion;
import com.android.imsstack.core.agents.dcmif.IDcApn;
import com.android.imsstack.util.ImsLog;

import java.net.Inet4Address;
import java.net.Inet6Address;
import java.net.InetAddress;
import java.net.UnknownHostException;
import java.util.ArrayList;
import java.util.List;

/**
 * Utility class for performing synchronous DNS queries.
 */
public class SscDnsQueryHelper {

    private static final SparseArray<SscDnsQueryHelper> sInstances = new SparseArray<>();

    private final int mSlotId;

    private InetAddress[] mDnsResults;
    private int mResultIndex = 0;
    private volatile String mCurrentFqdn;

    private SscDnsQueryHelper(int slotId) {
        mSlotId = slotId;
    }

    /**
     * Gets the singleton instance for a given slot ID.
     *
     * @param slotId The slot ID to get the instance for.
     * @return The SscDnsQueryHelper instance for the slot ID.
     */
    public static SscDnsQueryHelper getInstance(int slotId) {
        synchronized (SscDnsQueryHelper.class) {
            SscDnsQueryHelper instance = sInstances.get(slotId);
            if (instance == null) {
                instance = new SscDnsQueryHelper(slotId);
                sInstances.put(slotId, instance);
            }
            return instance;
        }
    }

    /**
     * Synchronously resolves a given FQDN to an IP address string.
     * Subsequent calls with the same FQDN will return the next available IP address.
     * It prefers IPv6 if the device has a local IPv6 address for the XCAP APN, otherwise IPv4.
     * This method is blocking and thread-safe.
     *
     * @param network The Network over which to perform the DNS resolution.
     * @param fqdn The Fully Qualified Domain Name to resolve.
     * @return An IP address string, or null if resolution fails or no more addresses are available.
     * @throws UnknownHostException If the DNS resolution fails.
     */
    public String query(Network network, String fqdn) throws UnknownHostException {
        Class<? extends InetAddress> preferredType = hasLocalIpv6Address()
                ? Inet6Address.class : Inet4Address.class;
        return query(network, fqdn, preferredType);
    }

    /**
     * Synchronously resolves a given FQDN to an IP address string, prioritizing the specified IP
     * version type. Subsequent calls with the same FQDN will return the next available IP address,
     * starting with addresses of the preferred type.
     * This method is blocking and thread-safe.
     *
     * @param network The Network over which to perform the DNS resolution.
     * @param fqdn The Fully Qualified Domain Name to resolve.
     * @param preferredType The preferred IP version type to return first.
     *            (e.g., Inet4Address.class or Inet6Address.class).
     * @return An IP address string, prioritizing the requested type, or null if no more addresses
     *          are available.
     * @throws UnknownHostException If the DNS resolution fails.
     */
    public synchronized String query(Network network, String fqdn,
            Class<? extends InetAddress> preferredType) throws UnknownHostException {
        if (network == null) {
            ImsLog.e(mSlotId, "Network is null");
            return null;
        }

        if (TextUtils.isEmpty(fqdn)) {
            ImsLog.e(mSlotId, "FQDN is null or empty");
            return null;
        }

        if (preferredType == null) {
            ImsLog.e(mSlotId, "Preferred IP type is null");
            return null;
        }

        if (fqdn.equals(mCurrentFqdn)) {
            if (mDnsResults != null && mResultIndex < mDnsResults.length) {
                return mDnsResults[mResultIndex].getHostAddress();
            }

            ImsLog.e(mSlotId, "No more IP addresses available");
            return null;
        }

        // Performs a synchronous DNS query to resolve the FQDN to IP addresses.
        // This will block the calling thread, which is safe as we are running
        // in a background transaction.
        InetAddress[] results;
        try {
            results = network.getAllByName(fqdn);
        } catch (UnknownHostException e) {
            clear();
            throw e;
        }

        // Sort the results based on preferred type.
        List<InetAddress> preferredResults = new ArrayList<>();
        List<InetAddress> otherResults = new ArrayList<>();

        for (InetAddress address : results) {
            if (preferredType.isInstance(address)) {
                preferredResults.add(address);
            } else {
                otherResults.add(address);
            }
        }

        preferredResults.addAll(otherResults);
        mDnsResults = preferredResults.toArray(new InetAddress[0]);

        mCurrentFqdn = fqdn;
        mResultIndex = 0;

        if (mResultIndex < mDnsResults.length) {
            return mDnsResults[mResultIndex].getHostAddress();
        }

        ImsLog.e(mSlotId, "No IP addresses available");
        return null;
    }

    /**
     * Moves to the next resolved IP address for the current FQDN.
     *
     * @return true if we successfully moved to the next address, false if no more addresses are
     *              available.
     */
    public synchronized boolean moveToNextAddress() {
        if (mDnsResults == null) {
            ImsLog.e(mSlotId, "No DNS results available to move");
            return false;
        }

        mResultIndex++;
        if (mResultIndex < mDnsResults.length) {
            return true;
        }

        ImsLog.e(mSlotId, "No more IP addresses available to move");
        return false;
    }

    /**
     * Clears the stored DNS query results.
     */
    public synchronized void clear() {
        mDnsResults = null;
        mResultIndex = 0;
        mCurrentFqdn = null;
    }

    private boolean hasLocalIpv6Address() {
        IDcApn mDcApn = DcFactory.getDcAgent(IDcApn.class, mSlotId);
        if (mDcApn == null) {
            return false;
        }

        return mDcApn.getLocalAddress(EApnType.XCAP.getType(), EIpVersion.IPV6.getInt()) != null;
    }
}

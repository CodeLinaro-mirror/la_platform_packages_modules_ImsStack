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

package com.android.imsstack.diagnostics;

import static org.junit.Assert.assertEquals;

import android.os.Parcel;
import android.telephony.ims.diagnostics.ImsCallDiagnosticsInfo;
import android.telephony.ims.diagnostics.ImsRegistrationDiagnosticsInfo;
import android.telephony.ims.diagnostics.ImsSipDiagnosticsInfo;
import android.telephony.ims.diagnostics.ImsSipHeader;
import android.testing.AndroidTestingRunner;

import androidx.test.filters.SmallTest;

import org.junit.Test;
import org.junit.runner.RunWith;

import java.util.ArrayList;
import java.util.List;

@RunWith(AndroidTestingRunner.class)
@SmallTest
public class DiagnosticEventParcelableTest {

    @Test
    public void testImsCallDiagnosticsInfo() {
        ImsCallDiagnosticsInfo original = new ImsCallDiagnosticsInfo(
                "call123", 1, 0, true, false, 13, 1000L);

        Parcel parcel = Parcel.obtain();
        try {
            original.writeToParcel(parcel, 0);
            parcel.setDataPosition(0);

            ImsCallDiagnosticsInfo result =
                    ImsCallDiagnosticsInfo.CREATOR.createFromParcel(parcel);

            assertEquals(original.callId, result.callId);
            assertEquals(original.preciseState, result.preciseState);
            assertEquals(original.slotId, result.slotId);
            assertEquals(original.isRtt, result.isRtt);
            assertEquals(original.isVideo, result.isVideo);
            assertEquals(original.networkType, result.networkType);
            assertEquals(original.timestamp, result.timestamp);
            assertEquals(0, result.describeContents());

            ImsCallDiagnosticsInfo[] array = ImsCallDiagnosticsInfo.CREATOR.newArray(2);
            assertEquals(2, array.length);
        } finally {
            parcel.recycle();
        }
    }

    @Test
    public void testImsRegistrationDiagnosticsInfo() {
        ImsRegistrationDiagnosticsInfo original = new ImsRegistrationDiagnosticsInfo(
                2, 0, 10, "Registered", 13, 3000L);

        Parcel parcel = Parcel.obtain();
        try {
            original.writeToParcel(parcel, 0);
            parcel.setDataPosition(0);

            ImsRegistrationDiagnosticsInfo result =
                    ImsRegistrationDiagnosticsInfo.CREATOR.createFromParcel(parcel);

            assertEquals(original.registrationState, result.registrationState);
            assertEquals(original.slotId, result.slotId);
            assertEquals(original.reasonCode, result.reasonCode);
            assertEquals(original.reasonMessage, result.reasonMessage);
            assertEquals(original.networkType, result.networkType);
            assertEquals(original.timestamp, result.timestamp);

            ImsRegistrationDiagnosticsInfo[] array =
                    ImsRegistrationDiagnosticsInfo.CREATOR.newArray(2);
            assertEquals(2, array.length);
        } finally {
            parcel.recycle();
        }
    }

    @Test
    public void testImsSipDiagnosticsInfo() {
        List<ImsSipHeader> headers = new ArrayList<>();
        headers.add(new ImsSipHeader("From", "sip:[masked]@example.com"));

        ImsSipDiagnosticsInfo original = new ImsSipDiagnosticsInfo(
                1, 0, 4000L, true, "INVITE", 20, 200,
                headers, "v=0\r\n", null, "full-masked-string");

        Parcel parcel = Parcel.obtain();
        try {
            original.writeToParcel(parcel, 0);
            parcel.setDataPosition(0);

            ImsSipDiagnosticsInfo result =
                    ImsSipDiagnosticsInfo.CREATOR.createFromParcel(parcel);

            assertEquals(original.direction, result.direction);
            assertEquals(original.slotId, result.slotId);
            assertEquals(original.timestamp, result.timestamp);
            assertEquals(original.isRequest, result.isRequest);
            assertEquals(original.method, result.method);
            assertEquals(original.uriLength, result.uriLength);
            assertEquals(original.statusCode, result.statusCode);
            assertEquals(original.headers.size(), result.headers.size());
            assertEquals(original.headers.get(0).name, result.headers.get(0).name);
            assertEquals(original.headers.get(0).redactedValue,
                    result.headers.get(0).redactedValue);
            assertEquals(original.redactedSdpBody, result.redactedSdpBody);
            assertEquals(original.redactedNonSdpBody, result.redactedNonSdpBody);
            assertEquals(original.fullMaskedMessage, result.fullMaskedMessage);

            ImsSipDiagnosticsInfo[] array = ImsSipDiagnosticsInfo.CREATOR.newArray(2);
            assertEquals(2, array.length);
        } finally {
            parcel.recycle();
        }
    }
}

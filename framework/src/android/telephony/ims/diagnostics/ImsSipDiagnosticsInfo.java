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

package android.telephony.ims.diagnostics;

import android.annotation.Hide;
import android.os.Parcel;
import android.os.Parcelable;

import androidx.annotation.NonNull;
import androidx.annotation.StringDef;

import java.lang.annotation.Retention;
import java.lang.annotation.RetentionPolicy;
import java.util.List;

@Hide
public final class ImsSipDiagnosticsInfo implements Parcelable {

    @Hide
    @StringDef({
            METHOD_INVITE,
            METHOD_ACK,
            METHOD_BYE,
            METHOD_CANCEL,
            METHOD_OPTIONS,
            METHOD_REGISTER,
            METHOD_PRACK,
            METHOD_SUBSCRIBE,
            METHOD_NOTIFY,
            METHOD_UPDATE,
            METHOD_MESSAGE,
            METHOD_REFER,
            METHOD_PUBLISH,
            METHOD_INFO
    })
    @Retention(RetentionPolicy.SOURCE)
    public @interface SipMethod {}

    public static final String METHOD_INVITE = "INVITE";
    public static final String METHOD_ACK = "ACK";
    public static final String METHOD_BYE = "BYE";
    public static final String METHOD_CANCEL = "CANCEL";
    public static final String METHOD_OPTIONS = "OPTIONS";
    public static final String METHOD_REGISTER = "REGISTER";
    public static final String METHOD_PRACK = "PRACK";
    public static final String METHOD_SUBSCRIBE = "SUBSCRIBE";
    public static final String METHOD_NOTIFY = "NOTIFY";
    public static final String METHOD_UPDATE = "UPDATE";
    public static final String METHOD_MESSAGE = "MESSAGE";
    public static final String METHOD_REFER = "REFER";
    public static final String METHOD_PUBLISH = "PUBLISH";
    public static final String METHOD_INFO = "INFO";

    public final int direction; // 0: Incoming (Downlink), 1: Outgoing (Uplink)
    public final int slotId;
    public final long timestamp;
    public final boolean isRequest;
    /**
     * SIP method (e.g., INVITE, REGISTER). For responses, this is the CSeq method.
     * Can be one of the METHOD_* constants or any other valid SIP method string.
     */
    public final @NonNull String method;
    public final int uriLength;
    public final int statusCode; // SIP status code (e.g., 200, 486).
    public final List<ImsSipHeader> headers;
    public final String redactedSdpBody; // Masked SDP
    public final String redactedNonSdpBody; // Masked body if not SDP
    public final String fullMaskedMessage; // Optional: The entire masked message

    // Constructor for all fields
    public ImsSipDiagnosticsInfo(int direction, int slotId, long timestamp, boolean isRequest,
                              @NonNull String method, int uriLength, int statusCode,
                              @NonNull List<ImsSipHeader> headers,
                              @NonNull String redactedSdpBody, @NonNull String redactedNonSdpBody,
                              @NonNull String fullMaskedMessage) {
        this.direction = direction;
        this.slotId = slotId;
        this.timestamp = timestamp;
        this.isRequest = isRequest;
        this.method = method;
        this.uriLength = uriLength;
        this.statusCode = statusCode;
        this.headers = headers;
        this.redactedSdpBody = redactedSdpBody;
        this.redactedNonSdpBody = redactedNonSdpBody;
        this.fullMaskedMessage = fullMaskedMessage;
    }

    private ImsSipDiagnosticsInfo(Parcel in) {
        direction = in.readInt();
        slotId = in.readInt();
        timestamp = in.readLong();
        isRequest = in.readBoolean();
        method = in.readString();
        uriLength = in.readInt();
        statusCode = in.readInt();
        headers = in.createTypedArrayList(ImsSipHeader.CREATOR);
        redactedSdpBody = in.readString();
        redactedNonSdpBody = in.readString();
        fullMaskedMessage = in.readString();
    }

    @Override
    public void writeToParcel(@NonNull Parcel dest, int flags) {
        dest.writeInt(direction);
        dest.writeInt(slotId);
        dest.writeLong(timestamp);
        dest.writeBoolean(isRequest);
        dest.writeString(method);
        dest.writeInt(uriLength);
        dest.writeInt(statusCode);
        dest.writeTypedList(headers);
        dest.writeString(redactedSdpBody);
        dest.writeString(redactedNonSdpBody);
        dest.writeString(fullMaskedMessage);
    }

    @Override
    public int describeContents() {
        return 0;
    }

    public static final @NonNull Creator<ImsSipDiagnosticsInfo> CREATOR =
            new Creator<ImsSipDiagnosticsInfo>() {
        @Override
        public ImsSipDiagnosticsInfo createFromParcel(Parcel in) {
            return new ImsSipDiagnosticsInfo(in);
        }

        @Override
        public ImsSipDiagnosticsInfo[] newArray(int size) {
            return new ImsSipDiagnosticsInfo[size];
        }
    };
}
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
import android.telephony.Annotation.NetworkType;
import android.telephony.ims.ImsReasonInfo;
import android.telephony.ims.RegistrationManager;

import androidx.annotation.NonNull;

@Hide
public final class ImsRegistrationDiagnosticsInfo implements Parcelable {
    public final @RegistrationManager.ImsRegistrationState int registrationState;
    public final int slotId;
    public final @ImsReasonInfo.ImsCode int reasonCode;
    public final String reasonMessage;
    public final @NetworkType int networkType;
    public final long timestamp;

    public ImsRegistrationDiagnosticsInfo(
            @RegistrationManager.ImsRegistrationState int registrationState, int slotId,
            @ImsReasonInfo.ImsCode int reasonCode, @NonNull String reasonMessage,
            @NetworkType int networkType, long timestamp) {
        this.registrationState = registrationState;
        this.slotId = slotId;
        this.reasonCode = reasonCode;
        this.reasonMessage = reasonMessage;
        this.networkType = networkType;
        this.timestamp = timestamp;
    }

    private ImsRegistrationDiagnosticsInfo(Parcel in) {
        registrationState = in.readInt();
        slotId = in.readInt();
        reasonCode = in.readInt();
        reasonMessage = in.readString();
        networkType = in.readInt();
        timestamp = in.readLong();
    }

    @Override
    public void writeToParcel(@NonNull Parcel dest, int flags) {
        dest.writeInt(registrationState);
        dest.writeInt(slotId);
        dest.writeInt(reasonCode);
        dest.writeString(reasonMessage);
        dest.writeInt(networkType);
        dest.writeLong(timestamp);
    }

    @Override
    public int describeContents() {
        return 0;
    }

    public static final @NonNull Creator<ImsRegistrationDiagnosticsInfo> CREATOR =
            new Creator<ImsRegistrationDiagnosticsInfo>() {
        @Override
        public ImsRegistrationDiagnosticsInfo createFromParcel(Parcel in) {
            return new ImsRegistrationDiagnosticsInfo(in);
        }

        @Override
        public ImsRegistrationDiagnosticsInfo[] newArray(int size) {
            return new ImsRegistrationDiagnosticsInfo[size];
        }
    };
}
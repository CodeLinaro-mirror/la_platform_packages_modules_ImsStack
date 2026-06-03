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
import android.telephony.Annotation.PreciseCallStates;

import androidx.annotation.NonNull;

@Hide
public final class ImsCallDiagnosticsInfo implements Parcelable {
    public final String callId;
    public final @PreciseCallStates int preciseState;
    public final int slotId;
    public final boolean isRtt;
    public final boolean isVideo;
    public final @NetworkType int networkType;
    public final long timestamp;

    public ImsCallDiagnosticsInfo(@NonNull String callId, @PreciseCallStates int preciseState,
            int slotId, boolean isRtt, boolean isVideo, @NetworkType int networkType,
            long timestamp) {
        this.callId = callId;
        this.preciseState = preciseState;
        this.slotId = slotId;
        this.isRtt = isRtt;
        this.isVideo = isVideo;
        this.networkType = networkType;
        this.timestamp = timestamp;
    }

    private ImsCallDiagnosticsInfo(Parcel in) {
        callId = in.readString();
        preciseState = in.readInt();
        slotId = in.readInt();
        isRtt = in.readBoolean();
        isVideo = in.readBoolean();
        networkType = in.readInt();
        timestamp = in.readLong();
    }

    @Override
    public void writeToParcel(@NonNull Parcel dest, int flags) {
        dest.writeString(callId);
        dest.writeInt(preciseState);
        dest.writeInt(slotId);
        dest.writeBoolean(isRtt);
        dest.writeBoolean(isVideo);
        dest.writeInt(networkType);
        dest.writeLong(timestamp);
    }

    @Override
    public int describeContents() {
        return 0;
    }

    public static final @NonNull Creator<ImsCallDiagnosticsInfo> CREATOR =
            new Creator<ImsCallDiagnosticsInfo>() {
        @Override
        public ImsCallDiagnosticsInfo createFromParcel(Parcel in) {
            return new ImsCallDiagnosticsInfo(in);
        }

        @Override
        public ImsCallDiagnosticsInfo[] newArray(int size) {
            return new ImsCallDiagnosticsInfo[size];
        }
    };
}
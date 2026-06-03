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

@Hide
public final class ImsSipHeader implements Parcelable {
    public final String name;
    public final String redactedValue;

    public ImsSipHeader(@NonNull String name, @NonNull String redactedValue) {
        this.name = name;
        this.redactedValue = redactedValue;
    }

    private ImsSipHeader(Parcel in) {
        name = in.readString();
        redactedValue = in.readString();
    }

    @Override
    public void writeToParcel(@NonNull Parcel dest, int flags) {
        dest.writeString(name);
        dest.writeString(redactedValue);
    }

    @Override
    public int describeContents() {
        return 0;
    }

    public static final @NonNull Creator<ImsSipHeader> CREATOR =
            new Creator<ImsSipHeader>() {
        @Override
        public ImsSipHeader createFromParcel(Parcel in) {
            return new ImsSipHeader(in);
        }

        @Override
        public ImsSipHeader[] newArray(int size) {
            return new ImsSipHeader[size];
        }
    };
}

/*
 * Copyright (C) 2024 The Android Open Source Project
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
package com.android.imsstack.its.servercontrol;

import androidx.annotation.NonNull;
import androidx.annotation.Nullable;

import java.util.Objects;
import java.util.concurrent.CopyOnWriteArrayList;

/**
 * Class to dispatch server failures to registered listeners.
 *
 * <p>Receives failure messages via socket connection (`handleFailure`) and broadcasts
 * them (`onServerFailure`) to all registered {@link ServerFailureListener} instances.</p>
 */
public class ServerFailureHandler {
    public interface ServerFailureListener {
        /**
         * Called when a server failure occurs.
         *
         * @param failureDetail Details about the failure.
         */
        void onServerFailure(@Nullable String failureDetail);
    }

    private final CopyOnWriteArrayList<ServerFailureListener> mListeners =
            new CopyOnWriteArrayList<>();

    /**
     * Registers a listener to receive server failure notifications.
     *
     * @param listener The {@link ServerFailureListener} to register.
     */
    public void registerListener(@NonNull ServerFailureListener listener) {
        Objects.requireNonNull(listener, "listener must not be null");
        mListeners.addIfAbsent(listener);
    }

    /**
     * Unregisters a previously registered listener.
     *
     * @param listener The {@link ServerFailureListener} to unregister.
     */
    public void unregisterListener(@NonNull ServerFailureListener listener) {
        Objects.requireNonNull(listener, "listener must not be null");
        mListeners.remove(listener);
    }

    /**
     * Handles a server failure by broadcasting to all registered listeners.
     *
     * @param failureDetail Details about the failure.
     */
    public final void handleFailure(@Nullable String failureDetail) {
        for (ServerFailureListener listener : mListeners) {
            listener.onServerFailure(failureDetail);
        }
    }
}

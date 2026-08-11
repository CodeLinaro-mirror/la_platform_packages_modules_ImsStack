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
package com.android.imsstack.its.tests.ssc;

import android.os.PersistableBundle;

import androidx.annotation.NonNull;
import androidx.annotation.Nullable;

import com.android.imsstack.its.imsservice.mmtel.ut.ImsUtWrapper;
import com.android.imsstack.its.servercontrol.ServerFailureHandler;
import com.android.imsstack.its.util.SingleLatch;

import org.junit.Assert;

public class TestSsc implements ServerFailureHandler.ServerFailureListener {

    protected @Nullable PersistableBundle mConfig;
    private final @NonNull ImsUtWrapper mImsUtWrapper;
    private final SingleLatch mLatch = new SingleLatch(TestSsc.class.getSimpleName());
    private volatile @Nullable String mFailureDetail = null;


    // Suppress this-escape warning: registering 'this' listener in the constructor is safe
    // as TestSsc has no subclass initialization dependencies.
    @SuppressWarnings("this-escape")
    public TestSsc(@NonNull ImsUtWrapper imsUt, @Nullable ServerFailureHandler failureHandler) {
        mImsUtWrapper = imsUt;
        mImsUtWrapper.setListener(() -> mLatch.countDown());
        if (failureHandler != null) {
            failureHandler.registerListener(this);
        }
    }

    /**
     * Waits for the query result or server failure.
     * Fails the test if a server failure occurs.
     *
     * @param timeoutMs The time duration to wait for the result, in milliseconds.
     */
    public void expectResult(int timeoutMs) {
        if (mFailureDetail != null) {
            Assert.fail("SSC Query failed: " + mFailureDetail);
        }

        mLatch.await(timeoutMs);
        if (mFailureDetail != null) {
            Assert.fail("SSC Query failed: " + mFailureDetail);
        }
    }

    /**
     * Triggers {@link ImsUtWrapper#queryCallWaiting}
     *
     * @return The token for the request.
     */
    public int queryCallWaiting() {
        mLatch.init();
        return mImsUtWrapper.queryCallWaiting();
    }

    /**
     * Triggers {@link ImsUtWrapper#queryCallBarring}
     *
     * @param cbType The call barring type.
     * @return The token for the request.
     */
    public int queryCallBarring(int cbType) {
        mLatch.init();
        return mImsUtWrapper.queryCallBarring(cbType);
    }

    /**
     * Triggers {@link ImsUtWrapper#queryCallForward}
     *
     * @param condition The call forward condition.
     * @param number The number to be queried.
     * @return The token for the request.
     */
    public int queryCallForward(int condition, String number)  {
        mLatch.init();
        return mImsUtWrapper.queryCallForward(condition, number);
    }

    /**
     * Triggers {@link ImsUtWrapper#queryCLIR}
     *
     * @return The token for the request.
     */
    public int queryCLIR() {
        mLatch.init();
        return mImsUtWrapper.queryCLIR();
    }

    /**
     * Triggers {@link ImsUtWrapper#queryCLIP}
     *
     * @return The token for the request.
     */
    public int queryCLIP() {
        mLatch.init();
        return mImsUtWrapper.queryCLIP();
    }

    /**
     * Triggers {@link ImsUtWrapper#queryCOLR}
     *
     * @return The token for the request.
     */
    public int queryCOLR() {
        mLatch.init();
        return mImsUtWrapper.queryCOLR();
    }

    /**
     * Triggers {@link ImsUtWrapper#queryCOLP}
     *
     * @return The token for the request.
     */
    public int queryCOLP() {
        mLatch.init();
        return mImsUtWrapper.queryCOLP();
    }

    @Override
    public void onServerFailure(@Nullable String failureDetail) {
        mFailureDetail = failureDetail;
        mLatch.countDown();
    }
}

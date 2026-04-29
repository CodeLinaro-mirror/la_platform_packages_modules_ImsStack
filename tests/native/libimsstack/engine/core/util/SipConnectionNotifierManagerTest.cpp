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

#include <gtest/gtest.h>

// To test private/internal class and its static methods without modifying the source,
// we include the .cpp file. We wrap it to avoid issues if we were to link this
// test into a binary that already has these symbols, though in a standalone
// test unit it is perfectly fine.
#define private   public
#define protected public
#include "../../../../../../native/libimsstack/engine/core/util/SipConnectionNotifierManager.cpp"
#undef protected
#undef private

namespace android
{

class SipConnectionNotifierManagerTest : public ::testing::Test
{
protected:
    // Helper to call the private static method
    static IMS_BOOL AreAllElementsEqual(const IMS_SINT32 nArray[], IMS_UINT32 nSize)
    {
        return SipConnectionNotifierManagerPrivate::AreAllElementsEqual(nArray, nSize);
    }
};

TEST_F(SipConnectionNotifierManagerTest, AreAllElementsEqual)
{
    // Empty array
    IMS_SINT32 nArray1[] = {0};
    EXPECT_TRUE(AreAllElementsEqual(nArray1, 0));

    // Single array
    IMS_SINT32 nArray2[] = {10};
    EXPECT_TRUE(AreAllElementsEqual(nArray2, 1));

    // All equal
    IMS_SINT32 nArray3[] = {10, 10, 10, 10};
    EXPECT_TRUE(AreAllElementsEqual(nArray3, 4));

    // All not equal
    IMS_SINT32 nArray4[] = {10, 10, 5, 10};
    EXPECT_FALSE(AreAllElementsEqual(nArray4, 4));

    // First different
    IMS_SINT32 nArray5[] = {5, 10, 10, 10};
    EXPECT_FALSE(AreAllElementsEqual(nArray5, 4));

    // Last different
    IMS_SINT32 nArray6[] = {10, 10, 10, 5};
    EXPECT_FALSE(AreAllElementsEqual(nArray6, 4));
}

}  // namespace android

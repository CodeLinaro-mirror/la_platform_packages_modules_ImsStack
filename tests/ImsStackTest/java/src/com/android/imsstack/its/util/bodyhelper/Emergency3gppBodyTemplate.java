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

package com.android.imsstack.its.util.bodyhelper;

/**
 * A class containing 3GPP XML templates for emergency and alternative services.
 */
public class Emergency3gppBodyTemplate {
    public static final String XML_BODY_EMERGENCY = """
            <?xml version="1.0" encoding="UTF-8"?>
            <ims-3gpp version="1">
              <alternative-service>
                <type>emergency</type>
                <action>emergency-registration</action>
              </alternative-service>
            </ims-3gpp>
            """;

    public static final String XML_BODY_NON_EMERGENCY = """
            <?xml version="1.0" encoding="UTF-8"?>
            <ims-3gpp version="1">
              <alternative-service>
                <type>restoration</type>
                <action>initial-registration</action>
              </alternative-service>
            </ims-3gpp>
            """;

    private Emergency3gppBodyTemplate() {}
}

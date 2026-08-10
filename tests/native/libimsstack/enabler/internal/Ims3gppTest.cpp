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

#include "AString.h"
#include "Ims3gpp.h"

class Ims3gppTest : public ::testing::Test
{
public:
    static AString BuildNestedXml(IN IMS_SINT32 nDepth)
    {
        AString strXml("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n");

        for (IMS_SINT32 i = 0; i < nDepth; ++i)
        {
            strXml.Append("<level>");
        }

        strXml.Append("<ims-3gpp version=\"1\">\n"
                      "  <alternative-service>\n"
                      "    <type>restoration</type>\n"
                      "    <action>initial-registration</action>\n"
                      "  </alternative-service>\n"
                      "</ims-3gpp>\n");

        for (IMS_SINT32 i = 0; i < nDepth; ++i)
        {
            strXml.Append("</level>");
        }

        return strXml;
    }
};

TEST_F(Ims3gppTest, ParseStandardAlternativeService)
{
    const AString strXml("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
                         "<ims-3gpp version=\"1\">\n"
                         "  <alternative-service>\n"
                         "    <type>restoration</type>\n"
                         "    <reason>User information not available at server.</reason>\n"
                         "    <action>initial-registration</action>\n"
                         "  </alternative-service>\n"
                         "</ims-3gpp>");

    Ims3gpp objIms3gpp;
    EXPECT_TRUE(objIms3gpp.Parse(strXml));
    EXPECT_EQ(objIms3gpp.GetType(), Ims3gpp::TYPE_ALTERNATIVE_SERVICE);
    EXPECT_EQ(objIms3gpp.GetAlternativeService().GetType(),
            Ims3gpp::AlternativeService::TYPE_RESTORATION);
    EXPECT_EQ(objIms3gpp.GetAlternativeService().GetAction(),
            Ims3gpp::AlternativeService::ACTION_INITIAL_REGISTRATION);
    EXPECT_STREQ(objIms3gpp.GetAlternativeService().GetReason().GetStr(),
            "User information not available at server.");
}

TEST_F(Ims3gppTest, ParseStandardEmergencyService)
{
    const AString strXml("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
                         "<ims-3gpp version=\"1\">\n"
                         "  <alternative-service>\n"
                         "    <type>emergency</type>\n"
                         "    <reason>Emergency call only</reason>\n"
                         "    <action>emergency-registration</action>\n"
                         "  </alternative-service>\n"
                         "</ims-3gpp>");

    Ims3gpp objIms3gpp;
    EXPECT_TRUE(objIms3gpp.Parse(strXml));
    EXPECT_EQ(objIms3gpp.GetType(), Ims3gpp::TYPE_ALTERNATIVE_SERVICE);
    EXPECT_EQ(objIms3gpp.GetAlternativeService().GetType(),
            Ims3gpp::AlternativeService::TYPE_EMERGENCY);
    EXPECT_EQ(objIms3gpp.GetAlternativeService().GetAction(),
            Ims3gpp::AlternativeService::ACTION_EMERGENCY_REGISTRATION);
    EXPECT_STREQ(objIms3gpp.GetAlternativeService().GetReason().GetStr(), "Emergency call only");
}

TEST_F(Ims3gppTest, ParseStandardServiceInfo)
{
    const AString strXml("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
                         "<ims-3gpp version=\"1\">\n"
                         "  <service-info>test service info</service-info>\n"
                         "</ims-3gpp>");

    Ims3gpp objIms3gpp;
    EXPECT_TRUE(objIms3gpp.Parse(strXml));
    EXPECT_EQ(objIms3gpp.GetType(), Ims3gpp::TYPE_SERVICE_INFO);
    EXPECT_STREQ(objIms3gpp.GetServiceInfo().GetServiceInfo().GetStr(), "test service info");
}

TEST_F(Ims3gppTest, ParseMalformedXmlWithSchemaWrapper)
{
    const AString strXml(
            "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
            "<xs:schema xmlns:xs=\"http://www.w3.org/2001/XMLSchema\" "
            "elementFormDefault=\"qualified\" attributeFormDefault=\"unqualified\" version=\"1\">\n"
            "  <ims-3gpp version=\"1\">\n"
            "    <alternative-service>\n"
            "      <type>restoration</type>\n"
            "      <reason>User information not available at server.</reason>\n"
            "      <action>initial-registration</action>\n"
            "    </alternative-service>\n"
            "  </ims-3gpp>\n"
            "</xs:schema>");

    Ims3gpp objIms3gpp;
    EXPECT_TRUE(objIms3gpp.Parse(strXml));
    EXPECT_EQ(objIms3gpp.GetType(), Ims3gpp::TYPE_ALTERNATIVE_SERVICE);
    EXPECT_EQ(objIms3gpp.GetAlternativeService().GetType(),
            Ims3gpp::AlternativeService::TYPE_RESTORATION);
    EXPECT_EQ(objIms3gpp.GetAlternativeService().GetAction(),
            Ims3gpp::AlternativeService::ACTION_INITIAL_REGISTRATION);
    EXPECT_STREQ(objIms3gpp.GetAlternativeService().GetReason().GetStr(),
            "User information not available at server.");
}

TEST_F(Ims3gppTest, ParseInvalidXmlWithoutIms3gpp)
{
    const AString strXml("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
                         "<other-root>\n"
                         "  <some-element>value</some-element>\n"
                         "</other-root>");

    Ims3gpp objIms3gpp;
    EXPECT_FALSE(objIms3gpp.Parse(strXml));
}

TEST_F(Ims3gppTest, ParseMalformedXmlSyntax)
{
    const AString strXml("this is not valid xml");

    Ims3gpp objIms3gpp;
    EXPECT_FALSE(objIms3gpp.Parse(strXml));
}

TEST_F(Ims3gppTest, ParseNestedWithinMaxDepth)
{
    // Depth 15 is within MAX_SEARCH_DEPTH (16)
    const AString strXml(BuildNestedXml(Ims3gpp::MAX_SEARCH_DEPTH - 1));

    Ims3gpp objIms3gpp;
    EXPECT_TRUE(objIms3gpp.Parse(strXml));
    EXPECT_EQ(objIms3gpp.GetType(), Ims3gpp::TYPE_ALTERNATIVE_SERVICE);
    EXPECT_EQ(objIms3gpp.GetAlternativeService().GetType(),
            Ims3gpp::AlternativeService::TYPE_RESTORATION);
    EXPECT_EQ(objIms3gpp.GetAlternativeService().GetAction(),
            Ims3gpp::AlternativeService::ACTION_INITIAL_REGISTRATION);
}

TEST_F(Ims3gppTest, ParseExceedingMaxSearchDepthFails)
{
    // Depth 16 exceeds MAX_SEARCH_DEPTH (16)
    const AString strXml(BuildNestedXml(Ims3gpp::MAX_SEARCH_DEPTH));

    Ims3gpp objIms3gpp;
    EXPECT_FALSE(objIms3gpp.Parse(strXml));
}

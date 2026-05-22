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
#include "DocumentBuilder.h"
#include "DomDocumentBuilderFactory.h"
#include "IDocument.h"
#include "IElement.h"
#include "RegInfoContact.h"

namespace android
{

class RegInfoContactTest : public ::testing::Test
{
public:
    inline RegInfoContactTest() :
            m_pDocumentBuilder(IMS_NULL),
            m_piDocument(IMS_NULL)
    {
    }

protected:
    virtual void SetUp() override {}
    virtual void TearDown() override
    {
        if (m_piDocument != IMS_NULL)
        {
            m_piDocument->DestroyDocument();
            m_piDocument = IMS_NULL;
        }
        if (m_pDocumentBuilder != IMS_NULL)
        {
            DomDocumentBuilderFactory::GetInstance()->DestroyDocumentBuilder(m_pDocumentBuilder);
            m_pDocumentBuilder = IMS_NULL;
        }
    }

protected:
    DocumentBuilder* m_pDocumentBuilder;
    IDocument* m_piDocument;
};

TEST_F(RegInfoContactTest, UpdateWithNormalContact)
{
    const IMS_CHAR XML_DATA[] = {"<?xml version=\"1.0\" encoding=\"utf-8\"?>"
                                 "<contact id=\"20533260\" state=\"active\" event=\"registered\">"
                                 "  <uri>sip:+11234567890@test.3gpp.com</uri>"
                                 "  <display-name>Test User</display-name>"
                                 "</contact>"};

    DomDocumentBuilderFactory* pBuilderFactory = DomDocumentBuilderFactory::GetInstance();
    m_pDocumentBuilder = pBuilderFactory->NewDocumentBuilder();
    ASSERT_NE(m_pDocumentBuilder, nullptr);

    m_piDocument = m_pDocumentBuilder->Parse(XML_DATA);
    ASSERT_NE(m_piDocument, nullptr);

    const IElement* piElement = m_piDocument->GetDocumentElement();
    ASSERT_NE(piElement, nullptr);

    RegInfoContact objContact;
    IMS_BOOL bUpdateResult = objContact.Update(const_cast<IElement*>(piElement));
    EXPECT_TRUE(bUpdateResult);
    EXPECT_EQ(objContact.GetDisplayName(), AString("Test User"));
}

TEST_F(RegInfoContactTest, UpdateWithEmptyDisplayName)
{
    const IMS_CHAR XML_DATA[] = {"<?xml version=\"1.0\" encoding=\"utf-8\"?>"
                                 "<contact id=\"20533260\" state=\"active\" event=\"registered\">"
                                 "  <uri>sip:+11234567890@test.3gpp.com</uri>"
                                 "  <display-name/>"
                                 "</contact>"};

    DomDocumentBuilderFactory* pBuilderFactory = DomDocumentBuilderFactory::GetInstance();
    m_pDocumentBuilder = pBuilderFactory->NewDocumentBuilder();
    ASSERT_NE(m_pDocumentBuilder, nullptr);

    m_piDocument = m_pDocumentBuilder->Parse(XML_DATA);
    ASSERT_NE(m_piDocument, nullptr);

    const IElement* piElement = m_piDocument->GetDocumentElement();
    ASSERT_NE(piElement, nullptr);

    RegInfoContact objContact;
    // This call should not crash (CWE-476 Null Pointer Dereference fixed)
    IMS_BOOL bUpdateResult = objContact.Update(const_cast<IElement*>(piElement));
    EXPECT_TRUE(bUpdateResult);
    EXPECT_EQ(objContact.GetDisplayName().GetLength(), 0);
}

}  // namespace android

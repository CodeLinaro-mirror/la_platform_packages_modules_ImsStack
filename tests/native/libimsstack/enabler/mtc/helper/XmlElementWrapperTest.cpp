/*
 * Copyright (C) 2023 The Android Open Source Project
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

#include "AString.h"
#include "DocumentBuilder.h"
#include "DomDocumentBuilderFactory.h"
#include "IDocument.h"
#include "ImsTypeDef.h"
#include "helper/XmlElementWrapper.h"
#include <gtest/gtest.h>

TEST(XmlElementWrapperTest, NullXmlElementWrapperReturnsEmptyValues)
{
    XmlElementWrapper objWrapper(IMS_NULL);

    ASSERT_EQ(objWrapper.IsValid(), IMS_FALSE);
    ASSERT_EQ(objWrapper.GetTagName().GetLength(), 0);
    ASSERT_EQ(objWrapper.GetValue().GetLength(), 0);

    ASSERT_EQ(objWrapper.GetFirstChild("any").IsValid(), IMS_FALSE);
    ASSERT_EQ(objWrapper.GetFirstChild().IsValid(), IMS_FALSE);

    ASSERT_EQ(objWrapper.GetNextSibling().IsValid(), IMS_FALSE);
}

TEST(XmlElementWrapperTest, SkipsTextNodesWhenTraversingChildrenAndSiblings)
{
    const IMS_CHAR* pszXml = "<?xml version=\"1.0\"?>\n"
                             "<root>\n"
                             "  text_node_1\n"
                             "  <elem1>val1</elem1>\n"
                             "  text_node_2\n"
                             "  <elem2>val2</elem2>\n"
                             "</root>";
    DocumentBuilder* pDocumentBuilder =
            DomDocumentBuilderFactory::GetInstance()->NewDocumentBuilder();
    IDocument* pDocument = pDocumentBuilder->Parse(pszXml);
    DomDocumentBuilderFactory::DestroyDocumentBuilder(pDocumentBuilder);

    ASSERT_NE(pDocument, IMS_NULL);

    XmlElementWrapper rootWrapper(pDocument->GetDocumentElement());
    ASSERT_TRUE(rootWrapper.IsValid());

    XmlElementWrapper firstChild = rootWrapper.GetFirstChild();
    ASSERT_TRUE(firstChild.IsValid());
    ASSERT_STREQ(firstChild.GetTagName().GetStr(), "elem1");

    XmlElementWrapper secondChild = firstChild.GetNextSibling();
    ASSERT_TRUE(secondChild.IsValid());
    ASSERT_STREQ(secondChild.GetTagName().GetStr(), "elem2");

    XmlElementWrapper thirdChild = secondChild.GetNextSibling();
    ASSERT_FALSE(thirdChild.IsValid());

    XmlElementWrapper elemByName = rootWrapper.GetFirstChild("elem2");
    ASSERT_TRUE(elemByName.IsValid());
    ASSERT_STREQ(elemByName.GetTagName().GetStr(), "elem2");

    pDocument->DestroyDocument();
}

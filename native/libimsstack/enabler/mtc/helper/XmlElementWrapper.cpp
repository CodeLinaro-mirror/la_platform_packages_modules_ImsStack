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
#include "IDocument.h"
#include "IElement.h"
#include "INode.h"
#include "INodeList.h"
#include "helper/XmlElementWrapper.h"

PUBLIC
XmlElementWrapper::XmlElementWrapper(IN IElement* pElement) :
        m_pElement(pElement)
{
}

PUBLIC
XmlElementWrapper::~XmlElementWrapper() {}

PUBLIC
const AString& XmlElementWrapper::GetTagName() const
{
    if (!IsValid())
    {
        return AString::ConstNull();
    }

    return m_pElement->GetTagName();
}

PUBLIC
const AString& XmlElementWrapper::GetValue() const
{
    if (!IsValid())
    {
        return AString::ConstNull();
    }

    const INode* pValueNode = m_pElement->GetFirstChild();
    if (pValueNode == IMS_NULL)
    {
        return AString::ConstNull();
    }

    return pValueNode->GetNodeValue();
}

PUBLIC
XmlElementWrapper XmlElementWrapper::GetFirstChild(IN const AString& strTagName) const
{
    if (!IsValid())
    {
        return *this;
    }

    for (INode* pChild = FindFirstElementFrom(m_pElement->GetFirstChild()); pChild != IMS_NULL;
            pChild = FindFirstElementFrom(pChild->GetNextSibling()))
    {
        if (strTagName.Equals(pChild->GetLocalName()))
        {
            return XmlElementWrapper(DYNAMIC_CAST(IElement*, pChild));
        }
    }

    return XmlElementWrapper(IMS_NULL);
}

PUBLIC
XmlElementWrapper XmlElementWrapper::GetFirstChild() const
{
    if (!IsValid())
    {
        return *this;
    }

    INode* pChild = FindFirstElementFrom(m_pElement->GetFirstChild());
    return XmlElementWrapper(DYNAMIC_CAST(IElement*, pChild));
}

PUBLIC
XmlElementWrapper XmlElementWrapper::GetNextSibling() const
{
    if (!IsValid())
    {
        return *this;
    }

    INode* pSibling = FindFirstElementFrom(m_pElement->GetNextSibling());
    return XmlElementWrapper(DYNAMIC_CAST(IElement*, pSibling));
}

PRIVATE
INode* XmlElementWrapper::FindFirstElementFrom(IN INode* pNode)
{
    while (pNode != IMS_NULL && pNode->GetNodeType() != INode::ELEMENT_NODE)
    {
        pNode = pNode->GetNextSibling();
    }
    return pNode;
}

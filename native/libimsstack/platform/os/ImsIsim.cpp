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

#include "ByteArray.h"
#include "ImsIsim.h"

IMS_BOOL ImsIsim::IsValidAuthResponse(IN const ByteArray& objResponse)
{
    const IMS_SINT32 nResLen = objResponse.GetLength();
    if (nResLen < 2)
    {
        return IMS_FALSE;
    }

    IMS_SINT32 nPos = 0;
    IMS_BYTE nTag = objResponse[nPos];

    if (nTag == 0xDB)
    {
        nPos += 1;  // skip tag

        for (IMS_SINT32 i = 0; i < 3; ++i)
        {
            if (nPos + 1 > nResLen)
            {
                return IMS_FALSE;
            }
            IMS_SINT32 nLen = objResponse[nPos];
            nPos += 1;

            if (nPos + nLen > nResLen)
            {
                return IMS_FALSE;
            }
            nPos += nLen;
        }
        return IMS_TRUE;
    }
    else if (nTag == 0xDC)
    {
        nPos += 1;  // skip tag

        IMS_SINT32 nLen = objResponse[nPos];
        nPos += 1;

        return nPos + nLen <= nResLen;
    }

    return IMS_FALSE;
}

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

#ifndef INTERFACE_PARTICIPANT_LIST_LISTENER_H_
#define INTERFACE_PARTICIPANT_LIST_LISTENER_H_

#include "ImsTypeDef.h"

struct ConfUser;

/**
 * @brief Listener for events from the {@link ConferenceParticipantList}.
 *
 * This interface allows for receiving notifications when a participant is removed
 * from the conference participant list.
 */
class IParticipantListListener
{
public:
    virtual ~IParticipantListListener() = default;

    /**
     * @brief Notifies that a participant has been removed from the list.
     *
     * This callback is invoked when a participant is removed from the participant list,
     * allowing listeners (such as {@link ConferenceController}) to clean up pending
     * operations in the {@link ConferenceOperationQueue} associated with this user.
     *
     * @param pUser The pointer to the ConfUser object that was removed.
     */
    virtual void OnUserRemoved(IN ConfUser* pUser) = 0;
};

#endif // INTERFACE_PARTICIPANT_LIST_LISTENER_H_

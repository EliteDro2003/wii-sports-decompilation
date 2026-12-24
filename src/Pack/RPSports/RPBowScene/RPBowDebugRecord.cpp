#include <Pack/RPSports/RPBowScene/RPBowDebugRecord.h>

/**
 * @brief Sets the same defaults as RPSportsUtlModelRigidParam
 */
RPBowBallHistoryEntry::RPBowBallHistoryEntry() {
    rigidValues[3] = 0.00000011920929f;
    rigidValues[4] = 0.00000011920929f;
    rigidValues[5] = 0.0f;
    rigidValues[6] = 0.0f;
}

/**
 * @brief Destructor
 */
RPBowBallHistoryEntry::~RPBowBallHistoryEntry() {}

RPBowBallEvent::RPBowBallEvent() {}

/**
 * @brief Allocates the arrays: room for 8 contacts per entry and for 100
 * events
 *
 * @param count Number of entries. With 0, nothing is recorded
 */
void RPBowDebugRecord::allocate(u32 count) {
    maxCount = count;
    maxContacts = count * 8;

    if (count != 0) {
        maxEvents = 100;

        pEntries = new RPBowBallHistoryEntry[count];
        pContacts = new ThrowPosState_A[maxContacts];
        pEvents = new RPBowBallEvent[maxEvents];
    } else {
        maxEvents = 0;
        pEntries = NULL;
        pContacts = NULL;
        pEvents = NULL;
    }
}

/**
 * @brief Starts a new recording from the beginning of the arrays
 */
void RPBowDebugRecord::reset() {
    currentIndex = 0;
    pActiveEntry = NULL;
    contactIndex = 0;
    eventIndex = 0;
}

/**
 * @brief Starts a new entry with the current state of the ball
 * @details Does nothing when the entries are full. The last entry then stays
 * the active one.
 */
void RPBowDebugRecord::recordState(BallPhysicsState* pSrc) {
    RPBowBallHistoryEntry *pDst;
    BallPhysicsState **new_var;
    u32 idx;

    if (pEntries == NULL) {
        return;
    }

    idx = currentIndex;
    if (((s32)idx) >= ((s32)maxCount)) {
        return;
    }
    currentIndex = idx + 1;

    pDst = &pEntries[idx];
    pActiveEntry = pDst;

    pDst->unk_0 = pSrc->unk_60;

    // MATCH: each value is copied on its own
    pDst->rigidValues[0]   = pSrc->rigidValues[0];
    pDst->rigidValues[1]   = pSrc->rigidValues[1];
    pDst->rigidValues[2]   = pSrc->rigidValues[2];
    pDst->rigidValues[3]   = pSrc->rigidValues[3];
    pDst->rigidValues[4]   = pSrc->rigidValues[4];
    pDst->rigidValues[5]   = pSrc->rigidValues[5];
    pDst->rigidValues[6]   = pSrc->rigidValues[6];
    pDst->rigidValues[7]   = pSrc->rigidValues[7];
    pDst->rigidValues[8]   = pSrc->rigidValues[8];
    pDst->rigidValues[9]   = pSrc->rigidValues[9];
    pDst->rigidValues[10]  = pSrc->rigidValues[10];
    pDst->rigidValues[11]  = pSrc->rigidValues[11];
    pDst->rigidValues[12]  = pSrc->rigidValues[12];
    pDst->rigidValues[13]  = pSrc->rigidValues[13];
    pDst->rigidValues[14]  = pSrc->rigidValues[14];
    pDst->rigidValues[15]  = pSrc->rigidValues[15];
    pDst->rigidValues[16]  = pSrc->rigidValues[16];
    pDst->rigidValues[17]  = pSrc->rigidValues[17];
    pDst->rigidValues[18]  = pSrc->rigidValues[18];
    pDst->rigidValues[19]  = pSrc->rigidValues[19];
    pDst->rigidValues[20]  = pSrc->rigidValues[20];
    pDst->rigidValues[21]  = pSrc->rigidValues[21];
    pDst->rigidValues[22]  = pSrc->rigidValues[22];
    pDst->rigidValues[23]  = pSrc->rigidValues[23];
    pDst->rigidValues[24]  = pSrc->rigidValues[24];
    pDst->rigidValues[25]  = pSrc->rigidValues[25];
    pDst->rigidValues[26]  = pSrc->rigidValues[26];
    pDst->rigidValues[27]  = pSrc->rigidValues[27];
    pDst->rigidValues[28]  = pSrc->rigidValues[28];
    pDst->rigidValues[29]  = pSrc->rigidValues[29];
    pDst->rigidValues[30]  = pSrc->rigidValues[30];
    pDst->rigidValues[31]  = pSrc->rigidValues[31];
    pDst->rigidValues[32]  = pSrc->rigidValues[32];
    pDst->rigidValues[33]  = pSrc->rigidValues[33];
    pDst->rigidValues[34]  = pSrc->rigidValues[34];
    pDst->rigidValues[35]  = pSrc->rigidValues[35];
    pDst->rigidValues[36]  = pSrc->rigidValues[36];
    pDst->rigidValues[37]  = pSrc->rigidValues[37];

    pDst->modelValues[0]  = pSrc->modelValues[0];
    pDst->modelValues[1]  = pSrc->modelValues[1];
    pDst->modelValues[2]  = pSrc->modelValues[2];
    pDst->modelValues[3]  = pSrc->modelValues[3];
    pDst->modelValues[4]  = pSrc->modelValues[4];
    pDst->modelValues[5]  = pSrc->modelValues[5];
    pDst->modelValues[6]  = pSrc->modelValues[6];
    pDst->modelValues[7]  = pSrc->modelValues[7];
    pDst->modelValues[8]  = pSrc->modelValues[8];
    pDst->modelValues[9]  = pSrc->modelValues[9];
    pDst->modelValues[10] = pSrc->modelValues[10];
    pDst->modelValues[11] = pSrc->modelValues[11];
    pDst->modelValues[12] = pSrc->modelValues[12];
    pDst->modelValues[13] = pSrc->modelValues[13];

    // MATCH: the last values are read through a pointer to pSrc
    pDst->modelValues[14] = (*(new_var = &pSrc))->modelValues[14];
    pDst->modelValues[15] = (*new_var)->modelValues[15];
    pDst->modelValues[16] = (*new_var)->modelValues[16];
    pDst->modelValues[17] = (*new_var)->modelValues[17];
    pDst->modelValues[18] = (*new_var)->modelValues[18];

    pActiveEntry->contactCount = 0;
    pActiveEntry->hasPinContact = 0;
}

/**
 * @brief Stores what a pin did to the ball in the active entry
 * @details A later pin in the same step replaces the values.
 *
 * @param pPosChange Change of the position
 * @param pVelocityChange Change of the velocity
 * @param pSpinChange Change of the spin
 */
void RPBowDebugRecord::setPinContact(nw4r::math::VEC3* pPosChange,
                                     nw4r::math::VEC3* pVelocityChange,
                                     nw4r::math::VEC3* pSpinChange) {
    float f0, f1, f2;
    if (!pActiveEntry) {
        return;
    }

    // MATCH: the temporaries and the repeated reads of pActiveEntry
    RPBowBallHistoryEntry* pTempEntry = pActiveEntry;

    f0 = pPosChange->x;
    f1 = pPosChange->y;
    pTempEntry->posChange.x = f0;
    f0 = pPosChange->z;
    pTempEntry->posChange.y = f1;
    f2 = pVelocityChange->x;
    pTempEntry->posChange.z = f0;
    f1 = pVelocityChange->y;

    pTempEntry = pActiveEntry;

    f0 = pVelocityChange->z;
    pTempEntry->velocityChange.x = f2;
    f2 = pSpinChange->x;
    pTempEntry->velocityChange.y = f1;
    f1 = pSpinChange->y;
    pTempEntry->velocityChange.z = f0;
    f0 = pSpinChange->z;

    pTempEntry = pActiveEntry;

    pTempEntry->spinChange.x = f2;
    pTempEntry->spinChange.y = f1;
    pTempEntry->spinChange.z = f0;

    pActiveEntry->hasPinContact = 1;
}

/**
 * @brief Adds the contacts of the ball to the active entry
 * @details Contacts that do not fit in the array are dropped, but the entry
 * still counts them.
 */
void RPBowDebugRecord::addContacts(ThrowPosState_A* pSrcArr, int count) {
    if (!pActiveEntry) return;

    pActiveEntry->firstContact = contactIndex;
    pActiveEntry->contactCount = count;

    for (int i = 0; i < count; i++) {
        if ((int)contactIndex < (int)maxContacts) {
            pContacts[contactIndex] = *pSrcArr;
            contactIndex++;
        }
        pSrcArr++;
    }
}

/**
 * @brief Adds an event, unless the array is full
 *
 * @param type ERPBowBallEvent
 * @param pVec1 Depends on the type
 * @param pVec2 Depends on the type
 */
void RPBowDebugRecord::addEvent(u8 type, nw4r::math::VEC3* pVec1,
                                nw4r::math::VEC3* pVec2) {
    float new_var;
    if (pEvents && (int)eventIndex < (int)maxEvents) {

        RPBowBallEvent* pTarget = &pEvents[eventIndex++];

        f32 v1x = pVec1->x;
        pTarget->type = type;

        // MATCH: goes through new_var
        new_var = pVec1->y;
        f32 v1y = new_var;
        pTarget->vec1.x = v1x;

        f32 v1z = pVec1->z;
        pTarget->vec1.y = v1y;

        f32 v2x = pVec2->x;
        pTarget->vec1.z = v1z;

        f32 v2y = pVec2->y;
        pTarget->vec2.x = v2x;

        f32 v2z = pVec2->z;
        pTarget->vec2.y = v2y;

        pTarget->vec2.z = v2z;

        pTarget->entryIndex = currentIndex;
    }
}

/**
 * @brief Reads the 2 button of the first controller and does nothing with it
 * @details Only when the recorder has entries. Probably a debug command whose
 * body is not in the released game.
 *
 * @param pRecord Really the RPBowDebugRecord. Element 3 is pEntries
 */
void PollDebugRecordButton(u32* pRecord) {
    if (pRecord[3] != 0) {
        if (EGG::CoreControllerMgr::instance()
                ->getNthController(0)
                ->downTrigger(EGG::cCORE_BUTTON_2)) {
            return;
        }
    }
}

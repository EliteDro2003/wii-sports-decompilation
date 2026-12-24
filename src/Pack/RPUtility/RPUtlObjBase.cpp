#include <Pack/RPUtility.h>
#include <Pack/RPUtility/RPUtlObject.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

RPUtlObject* RPUtlObject::spRoot = NULL;
void* RPUtlObject::spOwner = NULL;
RPUtlObjectConfig RPUtlObject::sConfig;

RPUtlObject::RPUtlObject()
    : mpPrev(NULL), mpNext(NULL), mPriority(-1), mState(STATE_NONE) {}

RPUtlObject::~RPUtlObject() {}

/**
 * @brief Does nothing by default, creates the parts of an object
 */
void RPUtlObject::OnConfigure() {}

/**
 * @brief Does nothing by default, loads models and layouts
 */
void RPUtlObject::OnLoadResource() {}

/**
 * @brief Does nothing by default, starts over
 */
void RPUtlObject::OnReset() {}

/**
 * @brief Does nothing by default, updates the object
 */
BOOL RPUtlObject::OnCalculate() {
    return FALSE;
}

/**
 * @brief Does nothing by default, draws the object in the current view
 */
BOOL RPUtlObject::OnUserDraw() {
    return FALSE;
}

/**
 * @brief Does nothing by default, draws debug shapes
 */
BOOL RPUtlObject::OnDebugDraw() {
    return FALSE;
}

/**
 * @brief Does nothing by default, ends the object
 */
void RPUtlObject::OnExit() {}

/**
 * @brief Adds this object to the list
 *
 * @param priority Higher values are updated and drawn first. With the same
 * value, the object that came first does.
 * @param pAfter Object to insert after, or NULL to sort by priority
 * @return False if the object is already in the list, also during its removal
 */
bool RPUtlObject::Insert(s32 priority, RPUtlObject* pAfter) {
    if (mState == STATE_NONE) {
        mState = STATE_ACTIVE;
        mPriority = priority;

        if (pAfter != NULL) {
            InsertAfter(pAfter);
        } else {
            RPUtlObject* pIt = spRoot;
            RPUtlObject* pNext;
            while ((pNext = pIt->mpNext) != NULL) {
                if (mPriority > pNext->mPriority) {
                    break;
                }

                pIt = pNext;
            }

            InsertAfter(pIt);
        }

        return true;
    }

    return false;
}

/**
 * @brief Sets the debug name of the object, does nothing in the final game
 */
void RPUtlObject::SetName(const char* /* pName */) {
    // Stubbed for release
}

/**
 * @brief Takes this object out of the list in the next update
 *
 * @return Whether the object was active
 */
bool RPUtlObject::Remove() {
    if (mState == STATE_ACTIVE) {
        mState = STATE_REMOVING;
        return true;
    }

    return false;
}

/**
 * @brief Whether this object is in the list
 */
bool RPUtlObject::IsRegistered() const {
    return mState != STATE_NONE;
}

/**
 * @brief Sets the scene and the root of the list
 */
void RPUtlObject::Init(void* pOwner, RPUtlObject* pRoot) {
    spRoot = pRoot;
    spOwner = pOwner;
}

void RPUtlObject::SetConfig(const RPUtlObjectConfig& rConfig) {
    sConfig = rConfig;
}

/**
 * @brief Takes all objects out of the list at once
 */
void RPUtlObject::RemoveAll() {
    RPUtlObject* pIt = spRoot->mpNext;

    while (pIt != NULL) {
        RPUtlObject* pNext = pIt->mpNext;
        pIt->Unlink();
        pIt = pNext;
    }
}

/**
 * @brief Updates the active objects and drops those that are being removed
 *
 * @return Always true
 */
bool RPUtlObject::UpdateAll() {
    RPUtlObject* pIt = spRoot->mpNext;

    while (pIt != NULL) {
        RPUtlObject* pNext = pIt->mpNext;

        switch (pIt->mState) {
        case STATE_NONE:
            break;
        case STATE_ACTIVE:
            pIt->OnCalculate();
            break;
        case STATE_REMOVING:
            pIt->Unlink();
            break;
        }

        pIt = pNext;
    }

    return true;
}

/**
 * @brief Draws the active objects in the current view
 */
void RPUtlObject::UserDrawAll() {
    RPUtlObject* pIt = spRoot->mpNext;

    while (pIt != NULL) {
        RPUtlObject* pNext = pIt->mpNext;

        if (pIt->mState == STATE_ACTIVE) {
            pIt->OnUserDraw();
        }

        pIt = pNext;
    }
}

/**
 * @brief Runs the debug draw of the active objects
 */
void RPUtlObject::DebugDrawAll() {
    RPUtlObject* pIt = spRoot->mpNext;

    while (pIt != NULL) {
        RPUtlObject* pNext = pIt->mpNext;

        if (pIt->mState == STATE_ACTIVE) {
            pIt->OnDebugDraw();
        }

        pIt = pNext;
    }
}

/**
 * @brief Forgets the root object at the end of the scene
 */
void RPUtlObject::ClearRoot() {
    spRoot = NULL;
}

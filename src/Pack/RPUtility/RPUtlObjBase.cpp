#include <Pack/RPUtility.h>
#include <Pack/RPUtility/RPUtlObject.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

RPUtlObject* RPUtlObject::spRoot = NULL;
void* RPUtlObject::spOwner = NULL;
RPUtlObjectConfig RPUtlObject::sConfig;

RPUtlObject::RPUtlObject()
    : mpPrev(NULL), mpNext(NULL), mPriority(-1), mState(STATE_NONE) {}

RPUtlObject::~RPUtlObject() {}

void RPUtlObject::VF_0xC() {}

void RPUtlObject::VF_0x10() {}

void RPUtlObject::VF_0x14() {}

BOOL RPUtlObject::VF_0x18() {
    return FALSE;
}

BOOL RPUtlObject::VF_0x1C() {
    return FALSE;
}

BOOL RPUtlObject::VF_0x20() {
    return FALSE;
}

void RPUtlObject::VF_0x24() {}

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

void RPUtlObject::SetName(const char* /* pName */) {
    // Stubbed for release
}

bool RPUtlObject::Remove() {
    if (mState == STATE_ACTIVE) {
        mState = STATE_REMOVING;
        return true;
    }

    return false;
}

bool RPUtlObject::IsRegistered() const {
    return mState != STATE_NONE;
}

void RPUtlObject::Init(void* pOwner, RPUtlObject* pRoot) {
    spRoot = pRoot;
    spOwner = pOwner;
}

void RPUtlObject::SetConfig(const RPUtlObjectConfig& rConfig) {
    sConfig = rConfig;
}

void RPUtlObject::RemoveAll() {
    RPUtlObject* pIt = spRoot->mpNext;

    while (pIt != NULL) {
        RPUtlObject* pNext = pIt->mpNext;
        pIt->Unlink();
        pIt = pNext;
    }
}

bool RPUtlObject::UpdateAll() {
    RPUtlObject* pIt = spRoot->mpNext;

    while (pIt != NULL) {
        RPUtlObject* pNext = pIt->mpNext;

        switch (pIt->mState) {
        case STATE_NONE:
            break;
        case STATE_ACTIVE:
            pIt->VF_0x18();
            break;
        case STATE_REMOVING:
            pIt->Unlink();
            break;
        }

        pIt = pNext;
    }

    return true;
}

void RPUtlObject::CalcAll() {
    RPUtlObject* pIt = spRoot->mpNext;

    while (pIt != NULL) {
        RPUtlObject* pNext = pIt->mpNext;

        if (pIt->mState == STATE_ACTIVE) {
            pIt->VF_0x1C();
        }

        pIt = pNext;
    }
}

void RPUtlObject::DrawAll() {
    RPUtlObject* pIt = spRoot->mpNext;

    while (pIt != NULL) {
        RPUtlObject* pNext = pIt->mpNext;

        if (pIt->mState == STATE_ACTIVE) {
            pIt->VF_0x20();
        }

        pIt = pNext;
    }
}

void RPUtlObject::ClearRoot() {
    spRoot = NULL;
}

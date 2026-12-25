#include <Pack/RPUtility.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

RPUtlDohObjBase* RPUtlDohObjBase::spActiveHead = NULL;
RPUtlDohObjBase* RPUtlDohObjBase::spActiveTail = NULL;
RPUtlDohObjBase* RPUtlDohObjBase::spHead = NULL;
RPUtlDohObjBase* RPUtlDohObjBase::spTail = NULL;

RPUtlDohObjBase::RPUtlDohObjBase()
    : mpNextActive(NULL), mpNext(NULL), mFlags(0) {
    if (spHead != NULL) {
        spTail->mpNext = this;
    } else {
        spHead = this;
    }

    spTail = this;
}

void RPUtlDohObjBase::Activate() {
    if (spActiveHead != NULL) {
        spActiveTail->mpNextActive = this;
    } else {
        spActiveHead = this;
    }

    spActiveTail = this;
    mFlags |= FLAG_ACTIVE;
}

void RPUtlDohObjBase::ClearActive() {
    for (RPUtlDohObjBase* pIt = spActiveHead; pIt != NULL;) {
        RPUtlDohObjBase* pNext = pIt->mpNextActive;
        pIt->mpNextActive = NULL;
        pIt->mFlags &= ~FLAG_ACTIVE;
        pIt = pNext;
    }

    spActiveTail = NULL;
    spActiveHead = NULL;
}

#include <Pack/RPUtility.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

RP_DEBUG_STUB_6* RP_DEBUG_STUB_6::spActiveHead = NULL;
RP_DEBUG_STUB_6* RP_DEBUG_STUB_6::spActiveTail = NULL;
RP_DEBUG_STUB_6* RP_DEBUG_STUB_6::spHead = NULL;
RP_DEBUG_STUB_6* RP_DEBUG_STUB_6::spTail = NULL;

RP_DEBUG_STUB_6::RP_DEBUG_STUB_6()
    : mpNextActive(NULL), mpNext(NULL), mFlags(0) {
    if (spHead != NULL) {
        spTail->mpNext = this;
    } else {
        spHead = this;
    }

    spTail = this;
}

void RP_DEBUG_STUB_6::Activate() {
    if (spActiveHead != NULL) {
        spActiveTail->mpNextActive = this;
    } else {
        spActiveHead = this;
    }

    spActiveTail = this;
    mFlags |= FLAG_ACTIVE;
}

void RP_DEBUG_STUB_6::ClearActive() {
    for (RP_DEBUG_STUB_6* pIt = spActiveHead; pIt != NULL;) {
        RP_DEBUG_STUB_6* pNext = pIt->mpNextActive;
        pIt->mpNextActive = NULL;
        pIt->mFlags &= ~FLAG_ACTIVE;
        pIt = pNext;
    }

    spActiveTail = NULL;
    spActiveHead = NULL;
}

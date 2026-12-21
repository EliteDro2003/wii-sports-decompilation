#include <Pack/RPUtility.h>
#include <Pack/RPUtility/RPUtlBaseSequence.h>
#include <Pack/RPUtility/RP_DEBUG_STUB_4.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

void RPUtlBaseSequence::CalcInit() {}

void RPUtlBaseSequence::EnterInit() {}

RPUtlBaseSequence::~RPUtlBaseSequence() {}

template <> void RPUtlSequenceState<RPUtlBaseSequence>::Calc() {
    (mpOwner->*mCalcFunc)();
}

template <> void RPUtlSequenceState<RPUtlBaseSequence>::Enter() {
    (mpOwner->*mEnterFunc)();
}

RPUtlBaseSequence::RPUtlBaseSequence() {
    mInitState.Set(this, &RPUtlBaseSequence::EnterInit,
                   &RPUtlBaseSequence::CalcInit);
    Reset();
}

void RPUtlBaseSequence::Calc() {
    if (mpNextState != NULL) {
        RPUtlSequenceStateBase* pNext = mpNextState;
        mpCurrentState = pNext;
        mpNextState = NULL;
        pNext->Enter();
    }

    mpCurrentState->Calc();
}

bool RPUtlBaseSequence::Reset() {
    mpCurrentState = &mInitState;
    mpNextState = NULL;
    return true;
}

bool RPUtlBaseSequence::IsCurrentState(
    const RPUtlSequenceStateBase* pState) const {
    return mpCurrentState == pState;
}

bool RP_DEBUG_STUB_5::SetPointer(void* p) {
    mpPtr = p;
    return true;
}

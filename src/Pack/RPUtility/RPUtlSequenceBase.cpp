#include <Pack/RPUtility.h>
#include <Pack/RPUtility/RPUtlBaseSequence.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

template <> void RPUtlSequenceState<RPUtlBaseSequence>::Calc() {
    (mpOwner->*mCalcFunc)();
}

template <> void RPUtlSequenceState<RPUtlBaseSequence>::Enter() {
    (mpOwner->*mEnterFunc)();
}

/**
 * @brief Starts in the initial state
 */
RPUtlBaseSequence::RPUtlBaseSequence() {
    mInitState.Set(this, &RPUtlBaseSequence::EnterInit,
                   &RPUtlBaseSequence::CalcInit);
    Reset();
}

/**
 * @brief Starts the requested state, if there is one, and updates the present
 * one
 */
void RPUtlBaseSequence::Calc() {
    if (mpNextState != NULL) {
        RPUtlSequenceStateBase* pNext = mpNextState;
        mpCurrentState = pNext;
        mpNextState = NULL;
        pNext->Enter();
    }

    mpCurrentState->Calc();
}

/**
 * @brief Goes back to the initial state without a call of its Enter
 *
 * @return Always true
 */
bool RPUtlBaseSequence::Reset() {
    mpCurrentState = &mInitState;
    mpNextState = NULL;
    return true;
}

/**
 * @brief Whether a state is the present one
 */
bool RPUtlBaseSequence::IsCurrentState(
    const RPUtlSequenceStateBase* pState) const {
    return mpCurrentState == pState;
}

/**
 * @brief Requests a state for the next Calc
 *
 * @return Always true
 */
bool RPUtlBaseSequence::SetNextState(RPUtlSequenceStateBase* pState) {
    mpNextState = pState;
    return true;
}

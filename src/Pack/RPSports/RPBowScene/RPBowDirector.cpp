#include <Pack/RPSports/RPBowScene/RPBowGameModeState.h>

// NOTE: No official symbols exist for these functions. Names are guesses.
// TODO: The debug overlay draw fn_8032F514, the large update fn_8032F6F8,
// fn_803305D8 and this unit's .bss are not decompiled.

extern "C" {

void fn_8033082C() {}

/**
 * @brief Stores the startup mode
 */
void fn_80330824(RPBowGameModeState* pState, void* pStartupMode) {
    pState->startupModePtr = pStartupMode;
}

/**
 * @brief Selects the second mode slot
 */
void fn_8032F6DC(RPBowGameModeState* pState, UnkModeVal5* pModeVal5,
                 void* pMode) {
    pState->modeVal2 = pMode;
    pState->modeVal1 = NULL;
    pState->modeVal3 = NULL;
    pState->modeVal4 = pMode;
    pState->modeVal5 = pModeVal5;
}

/**
 * @brief Selects the first mode slot
 */
void fn_8032F6C0(RPBowGameModeState* pState, UnkModeVal5* pModeVal5,
                 void* pMode) {
    pState->modeVal1 = pMode;
    pState->modeVal2 = NULL;
    pState->modeVal3 = NULL;
    pState->modeVal4 = pMode;
    pState->modeVal5 = pModeVal5;
}

/**
 * @brief Selects the third mode slot
 */
void fn_8032F6A4(RPBowGameModeState* pState, UnkModeVal5* pModeVal5,
                 void* pMode) {
    pState->modeVal3 = pMode;
    pState->modeVal1 = NULL;
    pState->modeVal2 = NULL;
    pState->modeVal4 = pMode;
    pState->modeVal5 = pModeVal5;
}

} // extern "C"

#ifndef RP_SPORTS_TNS_SEQUENCE_COMMON_H
#define RP_SPORTS_TNS_SEQUENCE_COMMON_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPSportsCommon/RPSportsStaticMem.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsWipeText3D.h>
#include <Pack/RPSports/RPTnsScene/RPTnsAudience.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCameraGameSet.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCameraIntro.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCameraNormal.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCameraReplay.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCtrlCpuTrainer.h>
#include <Pack/RPSports/RPTnsScene/RPTnsDemoCameraCtrl.h>
#include <Pack/RPSports/RPTnsScene/RPTnsLytBase.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsNameIcon2D.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerMoveSelect.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSequenceManager.h>

#include <Pack/RPSports/RPTnsScene/RPTnsRuleMatch.h>

#include <nw4r/math.h>

//! @addtogroup rp_tns
//! @{

// NOTE: Shared helpers for the phases of the tennis sequences. All names are
// guesses.
//
// The Calc function of a phase runs from its first line in every frame. The
// helpers with a key make a part of it run only once, or stop there for a
// while. See RPTnsSequenceManager for the counters behind them. Each call in a
// phase needs its own key. The keys are the line numbers of the calls in the
// original source, so the original helpers were macros with __LINE__.

//! View of the layouts, for the transitions that cover the whole screen
static const u8 VIEW_ALL = 7;

/**
 * @brief Tests whether the current phase passes this key for the first time
 */
static inline BOOL IsFirst(int key) {
    return RPTnsMain::GetInstance()->GetSequenceManager()->IsFirst(key);
}

/**
 * @brief Tests whether the current phase still has to wait
 *
 * @param key Unique key
 * @param frames Length of the wait, 0 to go on at once
 */
static inline BOOL Wait(int key, int frames) {
    return RPTnsMain::GetInstance()->GetSequenceManager()->Wait(key, frames);
}

/**
 * @brief Changes the phase on the next frame
 */
static inline void SetNextPhase(int phase) {
    RPTnsMain::GetInstance()->GetSequenceManager()->SetNextPhase(phase);
}

/**
 * @brief Gets the color for StartCrossFade
 */
// MATCH: A literal returned by value gives every fade its own constant, placed
// with the constants of the function that uses it.
static inline GXColor GetWhite() {
    return (GXColor){255, 255, 255, 255};
}

/**
 * @brief Starts a cross fade: the picture of this frame disappears slowly over
 * the new one
 *
 * @details The color tints the old picture, and white leaves it as it is. The
 * callers wait one frame before they change the scene, because the old picture
 * is captured when this frame is drawn.
 *
 * @param pWipe Wipe of the scene
 * @param target View number, for example VIEW_ALL
 * @param speed Index of the length. Both lengths (0 and 1) are 30 frames
 */
static inline void StartCrossFade(RPSportsWipeText3D* pWipe, u8 target,
                                  int speed) {
    pWipe->StartFade(target, speed, GetWhite());
}

/**
 * @brief Rounds a value to the nearest integer
 */
static inline int Round(f32 x) {
    return x >= 0.0f ? static_cast<int>(0.5f + x) : static_cast<int>(x - 0.5f);
}

/**
 * @brief Saves the result of an event of the fitness test and leaves the scene
 *
 * @param score Score (0-1), saved as 0-1000
 */
static inline void FinishPhysical(f32 score) {
    RPSportsStaticMem* pStaticMem = RPSportsStaticMem::instance();
    f32 points = 1000.0f * score;
    pStaticMem->SetCurrentPhysicalScore(Round(points));
    pStaticMem->ChangePhysicalScene();
}

/**
 * @brief Leaves the phase function while a condition is true, until it has been
 * false once
 *
 * @param KEY Unique key
 * @param COND Condition
 */
#define TNS_WAIT_WHILE(KEY, COND)                                              \
    if (RPTnsMain::GetInstance()->GetSequenceManager()->IsCounterOn(KEY)) {    \
        BOOL isWait = COND;                                                    \
        if (isWait) {                                                          \
            return;                                                            \
        }                                                                      \
        RPTnsMain::GetInstance()->GetSequenceManager()->SetCounter(KEY,        \
                                                                   isWait);    \
    }

/**
 * @brief Leaves the phase function until a condition has been true once
 *
 * @param KEY Unique key
 * @param COND Condition
 */
#define TNS_WAIT_UNTIL(KEY, COND) TNS_WAIT_WHILE(KEY, !(COND))

//! @}

#endif

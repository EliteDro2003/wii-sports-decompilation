#ifndef RP_SPORTS_TNS_SEQUENCE_COMMON_H
#define RP_SPORTS_TNS_SEQUENCE_COMMON_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSequenceManager.h>

//! @addtogroup rp_tns
//! @{

// NOTE: Shared helpers for the phases of the tennis sequences. All names are
// guesses.
//
// The original keys are the line numbers of the calls (they fall as the
// address rises, like the source order does), so they were macros with
// __LINE__. Here the keys are written out.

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
 * @param frames Length of the wait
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
 * @brief Leaves the phase function until a condition has been true once
 *
 * @param KEY Unique key
 * @param COND Condition
 */
#define TNS_WAIT_UNTIL(KEY, COND)                                              \
    if (RPTnsMain::GetInstance()->GetSequenceManager()->IsCounterOn(KEY)) {    \
        BOOL isWait = !(COND);                                                 \
        if (isWait) {                                                          \
            return;                                                            \
        }                                                                      \
        RPTnsMain::GetInstance()->GetSequenceManager()->SetCounter(KEY,        \
                                                                   isWait);    \
    }

//! @}

#endif

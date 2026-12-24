#ifndef RP_SPORTS_BOX_TRAINING_H
#define RP_SPORTS_BOX_TRAINING_H
#include <Pack/types_pack.h>

//! @addtogroup rp_box
//! @{

// NOTE: No official symbols exist for this class or its file. The name is a
// guess.

/**
 * @brief Drives one of the training modes and counts its score
 * @details The second boxer's controller does it for the mitts, the ball
 * manager for the ball throwing and the sandbag class for the sandbags. See
 * RPBoxObjManager::GetTraining. RPBoxMain clears the score, starts and finishes
 * the training and shows the result.
 */
class RPBoxTraining {
public:
    //! Result. mPoints - mPenalty (at least 0), or the broken sandbags
    f32 mScore;   // at 0x0
    u16 mPoints;  // at 0x4, for good hits, dodged balls or broken sandbags
    u16 mPenalty; // at 0x6, for mistakes, not used by the sandbags
    u16 mCount;   // at 0x8, broken sandbags or thrown balls

public:
    virtual ~RPBoxTraining() {} // at 0x8

    /**
     * @brief Starts the training, the score begins to count
     */
    virtual void Start() = 0;    // at 0xC
    /**
     * @brief Ends the training when the time is over
     */
    virtual void Finish() = 0;   // at 0x10
    /**
     * @brief Tests whether the training has finished
     */
    virtual BOOL IsFinish() = 0; // at 0x14
};

//! @}

#endif

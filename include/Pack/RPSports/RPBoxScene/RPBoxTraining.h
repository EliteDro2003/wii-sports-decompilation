#ifndef RP_SPORTS_BOX_TRAINING_H
#define RP_SPORTS_BOX_TRAINING_H
#include <Pack/types_pack.h>

//! @addtogroup rp_box
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

// NOTE: No official symbols exist for this class or its file. The name is a
// guess.

/**
 * @brief Drives one of the training modes
 * @details The second boxer's controller does it for the mitts, the ball
 * manager for the ball throwing and the sandbag class for the sandbags. See
 * RPBoxObjManager::GetTraining.
 */
class RPBoxTraining {
public:
    f32 mScore; // at 0x0
    u16 mPoints;   // at 0x4
    u16 mPenalty;   // at 0x6
    u16 mCount;   // at 0x8

public:
    virtual ~RPBoxTraining() {} // at 0x8

    virtual void Start() = 0;    // at 0xC
    virtual void Finish() = 0;   // at 0x10
    virtual BOOL IsFinish() = 0; // at 0x14
};

//! @}

#endif

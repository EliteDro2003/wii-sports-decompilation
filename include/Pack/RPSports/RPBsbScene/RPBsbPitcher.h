#ifndef RP_SPORTS_BSB_PITCHER_H
#define RP_SPORTS_BSB_PITCHER_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBsbScene/RPBsbFielder.h>

//! @addtogroup rp_bsb
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Pitcher
 */
class RPBsbPitcher : public RPBsbFielder {
public:
    RPBsbPitcher();

    /**
     * @brief Returns to the wait animation
     */
    void StartWait();
    /**
     * @brief Hides the drops of sweat
     */
    void ResetSweat();

    // TODO: The overrides, states and other members are not known yet.

public:
    char UNK_0x414[0x485 - 0x414];
    bool mIsReleased; // at 0x485, whether the ball left the hand
    f32 mStartFrame;  // at 0x488
    f32 unk48C;       // at 0x48C
    char UNK_0x490[0x498 - 0x490];
};

//! @}

#endif

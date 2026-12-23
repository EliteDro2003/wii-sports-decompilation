#ifndef RP_SPORTS_BSB_PITCHER_H
#define RP_SPORTS_BSB_PITCHER_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBsbScene/RPBsbAvatar.h>

//! @addtogroup rp_bsb
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Pitcher
 */
class RPBsbPitcher : public RPBsbAvatar {
public:
    RPBsbPitcher();

    // TODO: The overrides, states and other members are not known yet.

public:
    char UNK_0x158[0x485 - 0x158];
    bool mIsReleased; // at 0x485, whether the ball left the hand
    char UNK_0x486[0x498 - 0x486];
};

//! @}

#endif

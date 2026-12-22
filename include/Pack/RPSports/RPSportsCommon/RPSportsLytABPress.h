#ifndef RP_SPORTS_COMMON_LYT_AB_PRESS_H
#define RP_SPORTS_COMMON_LYT_AB_PRESS_H
#include <Pack/types_pack.h>

//! @addtogroup rp_sports
//! @{

// Forward declarations
class RPSysAvatar;

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.
// TODO: This is a partial layout. It holds what the other units
// need until RPSportsLytABPress.cpp is written.

/**
 * @brief Layout that asks the players to press the A and B Buttons
 */
class RPSportsLytABPress {
public:
    /**
     * @brief Sets the Mii that is shown for a player
     *
     * @param player Player index
     * @param pAvatar Player's Mii
     */
    void SetAvatar(int player, RPSysAvatar* pAvatar) {
        mPlayers[player].pAvatar = pAvatar;
    }

private:
    static const int PLAYER_MAX = 4;

    struct Player {
        u8 _00[0x48];
        RPSysAvatar* pAvatar; // at 0x48
    };

private:
    int mState; // at 0x0
    u8 _04[0x30 - 0x4];
    Player mPlayers[PLAYER_MAX]; // at 0x30
};

//! @}

#endif

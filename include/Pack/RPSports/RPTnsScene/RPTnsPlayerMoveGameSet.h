#ifndef RP_SPORTS_TNS_PLAYER_MOVE_GAME_SET_H
#define RP_SPORTS_TNS_PLAYER_MOVE_GAME_SET_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPTnsScene/RPTnsPlayerMoveBase.h>

//! @addtogroup rp_tns
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Movement of a player in the scene after a game
 */
class RPTnsPlayerMoveGameSet : public RPTnsPlayerMoveBase {
public:
    RPTnsPlayerMoveGameSet();
    virtual ~RPTnsPlayerMoveGameSet() {} // at 0x8

    virtual void OnReset();      // at 0xC
    virtual void Calc();         // at 0x18
    virtual void OnStartPoint(); // at 0x1C
};

//! @}

#endif

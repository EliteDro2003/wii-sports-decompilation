#ifndef RP_SPORTS_TNS_PLAYER_MOVE_FIXED_H
#define RP_SPORTS_TNS_PLAYER_MOVE_FIXED_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPTnsScene/RPTnsPlayerMoveBase.h>

//! @addtogroup rp_tns
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Movement of a player that stays at one position
 */
class RPTnsPlayerMoveFixed : public RPTnsPlayerMoveBase {
public:
    enum { cStateNum = 4 };

public:
    RPTnsPlayerMoveFixed();
    virtual ~RPTnsPlayerMoveFixed() {} // at 0x8

    virtual void OnReset();                    // at 0xC
    virtual void OnStartPoint();               // at 0x1C
    virtual void OnTeamShot(RPTnsBall* pBall); // at 0x28
    /**
     * @brief Saves the state of this object
     */
    virtual void SaveState(); // at 0x2C
    /**
     * @brief Loads the state of this object
     */
    virtual void LoadState(); // at 0x30

private:
    u8* mpState; // at 0x4C, room for cStateNum copies of this object
};

//! @}

#endif

#ifndef RP_SPORTS_TNS_PLAYER_MOVE_NORMAL_H
#define RP_SPORTS_TNS_PLAYER_MOVE_NORMAL_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPTnsScene/RPTnsPlayerMoveWalkBase.h>

//! @addtogroup rp_tns
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Movement of a player in a match
 *
 * @details RPTnsPlayerManager has one for each player. It uses all four
 * positions of the court. After a shot, the player at the baseline goes back to
 * the middle. The player at the net covers the side that the partner leaves
 * open.
 */
class RPTnsPlayerMoveNormal : public RPTnsPlayerMoveWalkBase {
public:
    enum { cStateNum = 4 };

public:
    RPTnsPlayerMoveNormal();
    virtual ~RPTnsPlayerMoveNormal() {} // at 0x8

    virtual void OnReset();                     // at 0xC
    virtual void OnStartPoint();                // at 0x1C
    virtual void OnEnemyShot(RPTnsBall* pBall); // at 0x20
    virtual void SaveState();                   // at 0x2C
    virtual void LoadState();                   // at 0x30
    virtual void OnSwing();                     // at 0x34
    virtual void VF_0x48();                     // at 0x48
    virtual void StartReturn();                 // at 0x4C

private:
    // Room for cStateNum copies of this object, but only the first one is used
    u8* mpState; // at 0x358
};

//! @}

#endif

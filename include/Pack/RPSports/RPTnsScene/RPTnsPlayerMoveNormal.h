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
    /**
     * @brief Saves the state of this object
     */
    virtual void SaveState(); // at 0x2C
    /**
     * @brief Loads the state of this object
     */
    virtual void LoadState();     // at 0x30
    virtual void OnSwing();       // at 0x34
    virtual void CalcWalkSpeed(); // at 0x48
    virtual void VF_0x4C();       // at 0x4C

private:
    u8* mpState; // at 0x358, room for cStateNum copies of this object
};

//! @}

#endif

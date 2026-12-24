#ifndef RP_SPORTS_TNS_PLAYER_MOVE_KABEUCHI_H
#define RP_SPORTS_TNS_PLAYER_MOVE_KABEUCHI_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPTnsScene/RPTnsPlayerMoveWalkBase.h>

//! @addtogroup rp_tns
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Movement of the player in the wall practice training
 *
 * @details Unlike in a match, the player goes on to the next ball right after
 * its own shot, because the wall sends the ball back to it.
 */
class RPTnsPlayerMoveKabeuchi : public RPTnsPlayerMoveWalkBase {
public:
    enum { cStateNum = 4 };

public:
    RPTnsPlayerMoveKabeuchi();
    virtual ~RPTnsPlayerMoveKabeuchi() {} // at 0x8

    virtual void OnReset();                                // at 0xC
    virtual void SubCalc();                                // at 0x14
    virtual void OnStartPoint();                           // at 0x1C
    virtual void OnTeamShot(RPTnsBall* pBall);             // at 0x28
    virtual void SaveState();                              // at 0x2C
    virtual void LoadState();                              // at 0x30
    virtual void OnTeamBallPath(RPTnsBall* pBall);         // at 0x3C
    virtual void CalcWalkSpeed();                          // at 0x48
    virtual BOOL IsLeftSide(const nw4r::math::VEC3* pPos); // at 0x50

private:
    //! Room for cStateNum copies of this object. Only the first is used
    u8* mpState; // at 0x358
};

//! @}

#endif

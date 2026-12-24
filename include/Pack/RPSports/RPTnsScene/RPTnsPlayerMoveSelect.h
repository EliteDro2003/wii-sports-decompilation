#ifndef RP_SPORTS_TNS_PLAYER_MOVE_SELECT_H
#define RP_SPORTS_TNS_PLAYER_MOVE_SELECT_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPTnsScene/RPTnsPlayerMoveBase.h>

//! @addtogroup rp_tns
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Movement of a player on the screen where the positions are picked
 *
 * @details RPTnsPlayerManager has one for each player. A button here is the
 * place of a character on the layout RPTnsLytPosSelect. The players stand in
 * front of the camera there, so that they fit to the layout. After the choice
 * they stand on the court.
 */
class RPTnsPlayerMoveSelect : public RPTnsPlayerMoveBase {
public:
    /**
     * @brief Where the player is
     */
    enum EState {
        EState_Button, //!< On a button of the layout
        EState_Court,
    };

public:
    RPTnsPlayerMoveSelect();
    virtual ~RPTnsPlayerMoveSelect() {} // at 0x8

    virtual void OnReset(); // at 0xC
    virtual void Calc();    // at 0x18

    void SetHover(BOOL isHover);

    /**
     * @brief Moves the player from the button to the court
     */
    void SetCourt() {
        mState = EState_Court;
    }

private:
    void CalcScreenPos(f32 x, f32 y);

private:
    // The members with a placeholder name are written, but never read
    nw4r::math::VEC3 unk4C; // at 0x4C, copy of mPos
    nw4r::math::VEC3 unk58; // at 0x58, zero
    int mState;             // at 0x64, see EState
    RPUtlDir unk68;         // at 0x68, copy of mDir
    nw4r::math::VEC3 unk8C; // at 0x8C, sDirection with length 1
    f32 unk98;              // at 0x98, zero
    // From the camera, 1 is the near plane. A small one makes the player large
    f32 mDistance; // at 0x9C
    BOOL mIsHover; // at 0xA0, a cursor is on the button
};

//! @}

#endif

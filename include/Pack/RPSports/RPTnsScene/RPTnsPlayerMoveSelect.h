#ifndef RP_SPORTS_TNS_PLAYER_MOVE_SELECT_H
#define RP_SPORTS_TNS_PLAYER_MOVE_SELECT_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPTnsScene/RPTnsPlayerMoveBase.h>

//! @addtogroup rp_tns
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Movement of a player in the position select scene
 */
class RPTnsPlayerMoveSelect : public RPTnsPlayerMoveBase {
public:
    enum EState {
        EState_Button, // On a button of the select layout
        EState_Court,  // On the court
    };

public:
    RPTnsPlayerMoveSelect();
    virtual ~RPTnsPlayerMoveSelect() {} // at 0x8

    virtual void OnReset(); // at 0xC
    virtual void Calc();    // at 0x18

    /**
     * @brief Sets whether a cursor is on the player's button
     */
    void SetHover(BOOL isHover);

    /**
     * @brief Moves the player from the button to the court
     */
    void SetCourt() {
        mState = EState_Court;
    }

private:
    /**
     * @brief Puts the player in front of the camera
     *
     * @param x Horizontal position on the screen
     * @param y Vertical position on the screen
     */
    void CalcScreenPos(f32 x, f32 y);

private:
    nw4r::math::VEC3 unk4C; // at 0x4C, copy of mPos
    nw4r::math::VEC3 unk58; // at 0x58
    int mState;             // at 0x64, EState
    RPUtlDir unk68;         // at 0x68, copy of mDir
    nw4r::math::VEC3 unk8C; // at 0x8C, direction
    f32 unk98;              // at 0x98
    f32 mDistance;          // at 0x9C, from the camera
    BOOL mIsHover;          // at 0xA0
};

//! @}

#endif

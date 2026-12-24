#ifndef RP_SPORTS_TNS_CTRL_CPU_H
#define RP_SPORTS_TNS_CTRL_CPU_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPTnsScene/RPTnsCtrl.h>

#include <nw4r/math.h>

//! @addtogroup rp_tns
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Controls a computer player
 *
 * @details In a rally, it simulates a swing in every frame and swings when the
 * shot comes closest to a random target in the other half. The player at the
 * net leaves some balls to the partner. The abilities of the player (see
 * RPTnsPlayer::Ability) set how well it plays.
 *
 * Positions and directions are in the player's own half.
 */
class RPTnsCtrlCpu : public RPTnsCtrl {
public:
    enum EState {
        EState_Rally, //!< Waits for a ball to hit
        EState_Toss,  //!< Waits to toss the ball for a serve
        EState_Serve, //!< Waits to hit the tossed ball
        EState_Swing, //!< Waits after a swing

        EState_Max
    };

public:
    RPTnsCtrlCpu();
    virtual ~RPTnsCtrlCpu(); // at 0x8

    virtual void Reset();   // at 0xC
    virtual void PreCalc(); // at 0x14

    virtual void OnServe(RPTnsBall* pBall); // at 0x20
    virtual void OnHit(RPTnsBall* pBall);   // at 0x24
    virtual void OnEnemyShot();             // at 0x2C

private:
    typedef void (RPTnsCtrlCpu::*StateFunc)();

    void SetState(int state);
    void StateRally();
    void StateToss();
    void StateServe();
    void StateSwing();

    int SelectSwing();
    void SelectChase();
    void SelectTarget();
    void SimulateShot();
    BOOL RandomRare();

private:
    int mState;                  // at 0xC, see EState
    int mTimer;                  // at 0x10, frames left, not in EState_Rally
    BOOL mIsChase;               // at 0x14, goes for the ball
    nw4r::math::VEC3 mTarget;    // at 0x18, random, new in each frame
    nw4r::math::VEC3 mTargetDir; // at 0x24, from mLastPos to mTarget
    nw4r::math::VEC3 mLastDir;   // at 0x30, mDir of the last frame
    nw4r::math::VEC3 mLastPos;   // at 0x3C, mHitPos of the last frame
    nw4r::math::VEC3 mDir;       // at 0x48, simulated shot, zero without a hit
    nw4r::math::VEC3 mHitPos;    // at 0x54, ball at the simulated hit
    // Direction of the next shot. When Z is 0, OnHit takes it from the racket
    nw4r::math::VEC3 mShotDir;   // at 0x60
    int mSide;                   // at 0x6C, simulated swing that hits, or -1
    int mDelay;                  // at 0x70, frames before the swing
    int mSwing;                  // at 0x74, picked swing, or -1

    static StateFunc sStateFuncs[EState_Max];
};

//! @}

#endif

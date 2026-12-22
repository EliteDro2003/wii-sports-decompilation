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
 */
class RPTnsCtrlCpu : public RPTnsCtrl {
public:
    enum EState {
        EState_Rally,
        EState_Toss,
        EState_Serve,
        EState_Swing,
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
    /**
     * @brief Waits for the moment to swing at the ball
     */
    void StateRally();
    /**
     * @brief Waits, then tosses the ball for a serve
     */
    void StateToss();
    /**
     * @brief Waits, then hits the tossed ball
     */
    void StateServe();
    /**
     * @brief Waits for the end of a swing
     */
    void StateSwing();

    /**
     * @brief Picks the swing for this frame
     *
     * @return RPTnsSwing::EState, or -1 to wait
     */
    int SelectSwing();
    /**
     * @brief Picks whether this player or the partner goes for the ball
     */
    void SelectChase();
    /**
     * @brief Picks a point in the court of the other team to aim at
     */
    void SelectTarget();
    /**
     * @brief Finds where the ball would go with a swing in this frame
     */
    void SimulateShot();
    BOOL RandomRare();

private:
    int mState;                  // at 0xC, see EState
    int mTimer;                  // at 0x10
    BOOL mIsChase;               // at 0x14, goes for the ball
    nw4r::math::VEC3 mTarget;    // at 0x18
    nw4r::math::VEC3 mTargetDir; // at 0x24, from the ball to mTarget
    nw4r::math::VEC3 mLastDir;   // at 0x30, mDir of the last frame
    nw4r::math::VEC3 mLastPos;   // at 0x3C, mHitPos of the last frame
    nw4r::math::VEC3 mDir;       // at 0x48, direction of a shot now
    nw4r::math::VEC3 mHitPos;    // at 0x54, position of the ball at the hit
    nw4r::math::VEC3 mShotDir;   // at 0x60
    int mSide;                   // at 0x6C, side of the body, or -1
    int mDelay;                  // at 0x70, frames before the swing
    int mSwing;                  // at 0x74, picked swing, or -1

    static StateFunc sStateFuncs[EState_Max];
};

//! @}

#endif

#ifndef RP_SPORTS_BSB_BALL_H
#define RP_SPORTS_BSB_BALL_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBsbScene/RPBsbKCol.h>
#include <Pack/RPUtility/RPUtlModelDebug.h>
#include <Pack/RPUtility/RPUtlVec.h>
#include <egg/math.h>
#include <nw4r/math.h>

//! @addtogroup rp_bsb
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.


/**
 * @brief Position, velocity and spin of the ball
 */
class RPBsbBallPhysics {
public:
    RPUtlVec3 GetPos() const;
    RPUtlVec3 GetVel() const;
    void SetPos(const nw4r::math::VEC3& rPos);

    void Init();
    void Calc(f32 step);
    void Move(f32 step);
    void SetSpin(const nw4r::math::VEC3& rAxis, f32 spin);
    void SetFlying();
    f32 GetSpeedRatio() const;
    bool IsHeldBy(int owner) const;

    void SetOwner(int owner) {
        mIsHeld = true;
        mOwner = owner;
    }

    void SetSlow(f32 timer, f32 rate) {
        mSlowTimer = timer;
        mSlowRate = rate;
    }

public:
    EGG::Matrix34f mMtx;       // at 0x0
    nw4r::math::MTX34 mMtx30;  // at 0x30
    nw4r::math::VEC3 mAccel;   // at 0x60
    nw4r::math::VEC3 mVel;     // at 0x6C
    nw4r::math::VEC3 mSpin;    // at 0x78
    nw4r::math::VEC3 mSpinAcc; // at 0x84
    nw4r::math::VEC3 mAddVel;  // at 0x90
    nw4r::math::VEC3 mNextSpinAcc; // at 0x9C
    bool mIsHeld;              // at 0xA8
    bool unkA9;                // at 0xA9
    bool unkAA;                // at 0xAA
    bool unkAB;                // at 0xAB
    bool unkAC;                // at 0xAC
    bool mIsFlying;            // at 0xAD
    f32 mSlowTimer;            // at 0xB0
    f32 mSlowRate;             // at 0xB4
    f32 mTime;                 // at 0xB8
    f32 mAddTimer;             // at 0xBC
    int mOwner;                // at 0xC0
};

/**
 * @brief Ball
 */
class RPBsbBall : public RPUtlModelDebug {
public:
    RPBsbBall();
    virtual ~RPBsbBall(); // at 0x8

    virtual void Create();       // at 0xC
    virtual void LoadResource(); // at 0x10
    virtual void Reset();        // at 0x14
    virtual void Calc(f32 step); // at 0x18
    virtual void CalcView();     // at 0x1C

    /**
     * @brief Copies the state of another ball
     */
    void Copy(const RPBsbBall& rOther);
    void DrawShadow();
    /**
     * @brief Turns the effects of a batted ball on or off
     */
    void SetHitEffect(bool on);
    /**
     * @brief Sets the pitch of the flight sound from the speed
     */
    void CalcSpeedSound();
    void Hide(bool fade);
    /**
     * @brief Bounces two balls off each other
     */
    void SetSide(int side);
    void CollideBall(RPBsbBall* pOther);
    /**
     * @brief Plays the sound of a throw
     */
    void PlayThrowSound();

    // TODO: The other members are not known yet.


public:
    RPBsbBallPhysics* mpPhysics; // at 0x8
    bool unkC;                   // at 0xC
    bool mIsVisible;             // at 0xD
    bool unkE;                   // at 0xE, a fielder dropped the ball
    char UNK_0xF[0x14 - 0xF];
    f32 mRadius;                 // at 0x14
    nw4r::math::VEC3 mScale;     // at 0x18
    char UNK_0x24[0x78 - 0x24];
    f32 unk78;                   // at 0x78, timer
    RPBsbKCol::Result* mpHit;    // at 0x7C, last contact
    char UNK_0x80[0x94 - 0x80];
};

//! @}

#endif

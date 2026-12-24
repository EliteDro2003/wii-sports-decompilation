#ifndef RP_SPORTS_BSB_BALL_H
#define RP_SPORTS_BSB_BALL_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBsbScene/RPBsbKCol.h>
#include <Pack/RPUtility/RPUtlModelDebug.h>
#include <Pack/RPUtility/RPUtlVec.h>
#include <egg/math.h>
#include <nw4r/math.h>
#include <revolution/GX.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPBsbSound3DActor;
class RPBsbSoundActor;
class RPGrpShadowTexture;
class RPSysEffect;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief How a pitch flies
 * @details RPBsbCtrl::CreatePitch makes it, RPBsbBall::SetPitch uses it. A
 * breaking ball changes its velocity or its spin during the flight.
 */
struct RPBsbPitch {
    RPBsbPitch() : changeTime(-1.0f) {
        vel.x = vel.y = vel.z = 0.0f;
        spin.x = spin.y = spin.z = 0.0f;
        spinAcc.x = spinAcc.y = spinAcc.z = 0.0f;
        addVel.x = addVel.y = addVel.z = 0.0f;
        nextSpinAcc.x = nextSpinAcc.y = nextSpinAcc.z = 0.0f;
    }

    RPUtlVec3 vel;         // at 0x0, per frame
    RPUtlVec3 spin;        // at 0xC, axis times strength
    RPUtlVec3 spinAcc;     // at 0x18, change of the spin per frame
    RPUtlVec3 addVel;      // at 0x24, added after changeTime
    RPUtlVec3 nextSpinAcc; // at 0x30, replaces spinAcc after changeTime
    f32 changeTime;        // at 0x3C, in frames, or -1 for no change
    int unk40;             // at 0x40, never set or read
};

/**
 * @brief Position, velocity and spin of a ball
 * @details Each RPBsbBall owns one. The ball flies in two ways:
 * - A pitch has little gravity, no air drag, and its spin bends the path a lot.
 * - A batted ball (mIsFlying) has more gravity, air drag, and less side bend.
 *
 * This class does not know the stadium: RPBsbField::CheckBall tests for contact
 * and bounces the ball. A player who holds the ball sets mMtx in each frame.
 */
class RPBsbBallPhysics {
public:
    RPUtlVec3 GetPos();
    RPUtlVec3 GetVel();
    void SetPos(const nw4r::math::VEC3& rPos);

    void Init();
    void Calc(f32 step);
    void Move(f32 step);
    void SetSpin(const RPUtlVec3& rAxis, f32 spin);
    void SetFlying();
    f32 GetSpeedRatio() const;
    bool IsHeldBy(int owner) const;

    /**
     * @brief Gives the ball to a player
     *
     * @param owner RPBsbAvatar::mPlayerNo
     */
    void SetOwner(int owner) {
        mIsHeld = true;
        mOwner = owner;
    }

    /**
     * @brief Slows the ball down for a short time
     *
     * @param timer Time in frames
     * @param rate Scale of the time step
     */
    void SetSlow(f32 timer, f32 rate) {
        mSlowTimer = timer;
        mSlowRate = rate;
    }

public:
    EGG::Matrix34f mMtx;        // at 0x0, position and rotation
    EGG::Matrix34f mHeldRotMtx; // at 0x30, rotation in the pitcher's hand
    RPUtlVec3 mAccel;           // at 0x60, the gravity
    RPUtlVec3 mVel;             // at 0x6C, per frame
    RPUtlVec3 mSpin;            // at 0x78, axis times strength
    RPUtlVec3 mSpinAcc;         // at 0x84, change of mSpin per frame
    RPUtlVec3 mAddVel;          // at 0x90, added when mAddTimer ends
    RPUtlVec3 mNextSpinAcc;     // at 0x9C, for mSpinAcc when mAddTimer ends
    bool mIsHeld;               // at 0xA8, a player has it, so it does not move
    bool mIsCaught;    // at 0xA9, a glove has reached it, cleared by a drop
    bool mIsTouching;  // at 0xAA, touched the stadium since the last Move
    bool mIsLanded;    // at 0xAB, has bounced off the stadium, cleared by a hit
    bool mIsJustHit;   // at 0xAC, hit by the bat since the last Calc
    bool mIsFlying;    // at 0xAD, hit by the bat since the last Init
    f32 mSlowTimer;    // at 0xB0, frames left with mSlowRate
    f32 mSlowRate;     // at 0xB4
    f32 mTime;         // at 0xB8, frames since the last reset of the time
    f32 mAddTimer;     // at 0xBC, frames until a pitch changes, or -1
    int mOwner;        // at 0xC0, RPBsbAvatar::mPlayerNo, or -1
};

/**
 * @brief Baseball with its model, effects and sounds
 * @details The sequence owns the ball in play. It calls Calc one or more times
 * per frame, and then CalcView to draw it.
 *
 * Other classes have a ball without a model, only to predict the flight: they
 * Copy the real ball and move it ahead. They do not call Create, so its effects
 * and sounds are NULL.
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

    void Copy(RPBsbBall& rOther);
    void DrawShadow();
    void SetHitEffect(bool on);
    void PlayMittSound();
    void Hide(bool force);
    void SetSide(int side);
    void CollideBall(RPBsbBall* pOther);

    void Show();
    void SetRandomRotation();
    void SetPitch(const RPBsbPitch& rPitch);
    void PlayGloveSound();
    void StartBoundEffect(int attribute);
    void PlayBoundSound();

    // MATCH: Some callers need this function, others need the member. The
    // choice changes their registers.
    RPBsbBallPhysics* GetPhysics() const {
        return mpPhysics;
    }

private:
    void CalcEffectMtx();

public:
    RPBsbBallPhysics* mpPhysics; // at 0x8
    bool mIsModelVisible;        // at 0xC, FALSE hides the model only
    bool mIsVisible;             // at 0xD, FALSE also stops the ball
    bool mIsDropped;             // at 0xE, a fielder made an error
    u8 unkF[3];                  // at 0xF, a color, never read
    f32 mRadius;                 // at 0x14
    RPUtlVec3 mScale;            // at 0x18
    RPUtlVec3 unk24;             // at 0x24, set to 0, never read
    nw4r::math::MTX34 mTailMtx;  // at 0x30, matrix of mpTailEffect
    RPUtlVec3 mEffectPos;        // at 0x60, position of the other effects
    RPSysEffect* mpTailEffect;   // at 0x6C, only for a batted ball
    RPSysEffect* mpGlowEffect;   // at 0x70
    RPSysEffect* mpPointEffect;  // at 0x74
    f32 mHitEffectTimer;         // at 0x78, frames until the effects end, or -1
    RPBsbKCol::Result* mpHit;    // at 0x7C, last contact with the stadium
    RPGrpShadowTexture* mpShadowTexture; // at 0x80, never created
    RPBsbSound3DActor* mpSound3D;        // at 0x84
    RPBsbSoundActor* mpSound;            // at 0x88
    int mSide;          // at 0x8C, 1 or 2 after SetSide, never read
    int mHighBallSound; // at 0x90, -1 until the sound of a high ball, then 0
};

//! @}

#endif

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
 */
struct RPBsbPitch {
    RPBsbPitch() : changeTime(-1.0f) {
        vel.x = vel.y = vel.z = 0.0f;
        spin.x = spin.y = spin.z = 0.0f;
        spinAcc.x = spinAcc.y = spinAcc.z = 0.0f;
        addVel.x = addVel.y = addVel.z = 0.0f;
        nextSpinAcc.x = nextSpinAcc.y = nextSpinAcc.z = 0.0f;
    }

    RPUtlVec3 vel;         // at 0x0
    RPUtlVec3 spin;        // at 0xC
    RPUtlVec3 spinAcc;     // at 0x18
    RPUtlVec3 addVel;      // at 0x24, added after changeTime
    RPUtlVec3 nextSpinAcc; // at 0x30, replaces spinAcc after changeTime
    f32 changeTime;        // at 0x3C, or -1 for a pitch that does not change
    int unk40;             // at 0x40, never set
};

/**
 * @brief Position, velocity and spin of the ball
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
    EGG::Matrix34f mMtx30;     // at 0x30
    RPUtlVec3 mAccel;   // at 0x60
    RPUtlVec3 mVel;     // at 0x6C
    RPUtlVec3 mSpin;    // at 0x78
    RPUtlVec3 mSpinAcc; // at 0x84
    RPUtlVec3 mAddVel;  // at 0x90
    RPUtlVec3 mNextSpinAcc; // at 0x9C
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
    void Copy(RPBsbBall& rOther);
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
    void SetSide(int side);
    /**
     * @brief Bounces two balls off each other
     */
    void CollideBall(RPBsbBall* pOther);

    void Show();
    /**
     * @brief Turns the model to a random angle
     */
    void SetRandomRotation();
    /**
     * @brief Sets the velocity and the spin of a pitch
     */
    void SetPitch(const RPBsbPitch& rPitch);
    /**
     * @brief Plays the sound of a throw
     */
    void PlayThrowSound();
    /**
     * @brief Starts the smoke or the grass of a bounce
     *
     * @param attribute Collision attribute of what the ball hits
     */
    void StartBoundEffect(int attribute);
    /**
     * @brief Plays the sound of the last contact
     */
    void PlayBoundSound();

    // Reading the member through this decides registers in the callers
    RPBsbBallPhysics* GetPhysics() const {
        return mpPhysics;
    }

private:
    /**
     * @brief Turns the tail of the ball to the flight direction
     */
    void CalcEffectMtx();

public:
    RPBsbBallPhysics* mpPhysics; // at 0x8
    bool unkC;                   // at 0xC
    bool mIsVisible;             // at 0xD
    bool unkE;                   // at 0xE, a fielder dropped the ball
    u8 unkF[3];                  // at 0xF, a color
    f32 mRadius;                 // at 0x14
    RPUtlVec3 mScale;            // at 0x18
    RPUtlVec3 unk24;             // at 0x24
    nw4r::math::MTX34 mTailMtx;  // at 0x30, matrix of mpTailEffect
    RPUtlVec3 mEffectPos;        // at 0x60, position of the other effects
    RPSysEffect* mpTailEffect;   // at 0x6C
    RPSysEffect* mpGlowEffect;   // at 0x70
    RPSysEffect* mpPointEffect;  // at 0x74
    f32 unk78;                   // at 0x78, timer
    RPBsbKCol::Result* mpHit;    // at 0x7C, last contact
    RPGrpShadowTexture* mpShadowTexture; // at 0x80
    RPBsbSound3DActor* mpSound3D; // at 0x84
    RPBsbSoundActor* mpSound;    // at 0x88
    int mSide;                   // at 0x8C
    int unk90;                   // at 0x90, 0 after the high ball sound
};

//! @}

#endif

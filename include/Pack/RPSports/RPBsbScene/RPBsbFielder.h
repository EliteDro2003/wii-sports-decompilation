#ifndef RP_SPORTS_BSB_FIELDER_H
#define RP_SPORTS_BSB_FIELDER_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBsbScene/RPBsbAvatar.h>
#include <Pack/RPUtility/RPUtlModelDebug.h>
#include <Pack/RPUtility/RPUtlObject.h>
#include <Pack/RPUtility/RPUtlVec.h>
#include <egg/math.h>
#include <nw4r/math.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPBsbFielderManager;
class RPBsbFielderSequence;
class RPSysEffect;

// NOTE: Only the names of RPBsbFielder and RPBsbFielderSequence are official
// (from the unit names). The rest are guesses.

/**
 * @brief Model that a fielder wears (glove, and the gear of the catcher)
 * @details The fielder sets mMtx to the matrix of the glove, the head or the
 * body in each frame.
 */
class RPBsbGlove : public RPUtlModelDebug {
public:
    RPBsbGlove();
    virtual ~RPBsbGlove(); // at 0x8

    virtual void Load(const char* pFileName, const char* pModelName,
                      const char* pAnmName); // at 0xC
    virtual void LoadAnm(const char* pFileName, const char* pModelName,
                         const char* pAnmName, int frame); // at 0x10
    virtual void Reset(); // at 0x14
    virtual void Calc();  // at 0x18
    virtual void Draw();  // at 0x1C

public:
    EGG::Matrix34f mMtx; // at 0x8
};

/**
 * @brief Creates an effect after a few frames
 * @details It is only in the object list between Start and the effect.
 */
class RPBsbDelayedEffect : public RPUtlObject {
public:
    explicit RPBsbDelayedEffect(RPSysEffect* pEffect);
    virtual ~RPBsbDelayedEffect(); // at 0x8

    virtual BOOL OnCalculate(); // at 0x18

    /**
     * @brief Starts the wait
     *
     * @param delay Time in frames. The effect comes 2 frames after it.
     */
    void Start(f32 delay) {
        mTimer = delay;
        mStep = 0;
        Insert(0x4000, NULL);
    }

public:
    int mStep;             // at 0x14
    f32 mTimer;            // at 0x18
    RPSysEffect* mpEffect; // at 0x1C
};

/**
 * @brief Player in the field, or runner between the bases
 * @details RPBsbSequenceVs creates nine for each team. The training has none,
 * except for the pitcher (RPBsbPitcher derives from this class). The same
 * objects have two roles:
 * - Fielder, while the other team bats. RPBsbFielderManager calls Move and
 *   CalcFace.
 * - Runner, while the own team bats. RPBsbRunnerManager calls MoveRunner and
 *   CalcRunnerFace.
 *
 * RPBsbFielderSequence has the states of both roles. It decides where to run
 * and sets the velocity, the directions of the body and the target of the
 * glove. This class then moves the body and the glove.
 *
 * The glove is not on the hand of the body animation, except in RPBsbPitcher.
 * Its matrix comes from three steps, which start at the shoulder: mToMtx0
 * (nothing), mToMtx1 (turns the X axis to the ball or to a fixed direction) and
 * mToMtx2 (moves by mGloveDist along this axis). After a new target the glove
 * blends from the mFromMtx matrices to the new ones.
 */
class RPBsbFielder : public RPBsbAvatar {
public:
    /**
     * @brief Position numbers (mPosition)
     */
    enum EPosition {
        EPosition_Pitcher = 1,
        EPosition_Catcher,
        EPosition_First,
        EPosition_Second,
        EPosition_Third,
        EPosition_Short, //!< The last infielder
        EPosition_Left,
        EPosition_Center,
        EPosition_Right,
    };

    /**
     * @brief Where the fielder looks (mLookMode)
     */
    enum ELookMode {
        ELookMode_Ball = 0,
        ELookMode_CameraSlow = 10,
        ELookMode_Camera = 20,
        //! Looks ahead, closes the eyes and then looks down, after a hit
        ELookMode_AheadStart = 30,
        ELookMode_Ahead,
        ELookMode_Down,
        ELookMode_First = 40, //!< First base
    };

    RPBsbFielder();
    virtual ~RPBsbFielder(); // at 0x8

    virtual void LoadResource(); // at 0x24
    virtual void Create();       // at 0x28
    virtual void Reset();        // at 0x2C
    virtual void Move(f32 step); // at 0x30
    virtual void CalcFace();     // at 0x34
    virtual void CalcLookPos();  // at 0x3C
    virtual void CalcParts();    // at 0x40

    // The functions from 0x4C to 0x60 ask for the state of mpSequence
    virtual void StartReady();      // at 0x44
    virtual void DrawShadow();      // at 0x48
    virtual bool IsWaiting();       // at 0x4C
    virtual bool HasCaught();       // at 0x50
    virtual bool IsJumping();       // at 0x54
    virtual bool IsDiving();        // at 0x58
    virtual bool IsDropping();      // at 0x5C
    virtual bool IsDropping2();     // at 0x60
    virtual void CalcGloveMtx(f32); // at 0x64
    virtual void CalcHeldBall(f32); // at 0x68

    void CreateKokeshi(const RPSysKokeshiGenInfo& rInfo);
    void LoadGlove() DECOMP_DONT_INLINE;
    void CalcGlove();

    void SetSpeed(f32 speed, f32 anmRate);
    void SetGravity();
    void ResetLastPos();
    void CalcPos(f32 step);

    void StartReturn(const RPUtlVec3& rPos, bool turn);
    void ReturnHome();
    void ResetToHome();

    void MoveRunner(f32 step);
    void CalcRunnerFace();
    void StartBaseRun(int num);
    bool IsRunning();
    bool IsRunner();

    bool IsCatcherCatch();
    bool IsInfielder() const;

    bool IsGloveLow() const;
    void StartGloveFollow(bool isMitt);

    void SetTargetFront(const RPUtlVec3& rDir, f32 ratio);
    void SetTargetUp(const RPUtlVec3& rDir, f32 ratio);

    void ResetWaitAnm();
    void StartWaitAnm();
    void StartRunAnm();
    void StartRunAnmAuto();
    void StartBaseRunAnm();
    void StartHappyAnm();
    void StartCatcherWaitAnm();

    f32 GetJumpSpeed() const;
    bool CanCatch(bool isBatted);
    bool CanJump();
    int GetDiveSide();
    void CheckBallPassed();
    bool IsError(f32 scale);
    f32 GetErrorRatio() DECOMP_DONT_INLINE;
    void BounceBall();

    void CalcTurn(f32 step);

    void SetGloveTarget(f32 dist, const RPUtlVec3& rDir, bool isMitt);
    void GetGloveBaseMtx(nw4r::math::MTX34* pOut);
    RPUtlVec3 GetBallOffset();
    void CalcGloveDir(const RPUtlVec3& rDir, nw4r::math::MTX34* pOut);
    void CalcGloveToBall(const nw4r::math::MTX34& rBase,
                         const RPUtlVec3& rOffset);
    void CalcShoulderPos();

    void StartRunEffect(bool isSmoke);
    void StopRunEffect();
    void StartShock();
    void PlayThrowSound();
    RPUtlVec3 GetBasePos(int base);

    RPUtlVec3 GetVel() {
        return static_cast<const nw4r::math::VEC3&>(mVel);
    }

    RPUtlVec3 GetHomePos() {
        return static_cast<const nw4r::math::VEC3&>(mHomePos);
    }

public:
    RPUtlVec3 mVel;          // at 0x164, per frame
    RPUtlVec3 mAccel;        // at 0x170, the gravity, 0 for a runner
    RPUtlVec3 mLastPos;      // at 0x17C, position after the last move
    RPUtlVec3 mTargetPos;    // at 0x188, where to run
    RPUtlVec3 mTargetFront;  // at 0x194, the body turns to it
    RPUtlVec3 mTargetUp;     // at 0x1A0, the body tilts to it
    RPUtlVec3 unk1AC;        // at 0x1AC, set to the Y axis, never read
    RPUtlVec3 mHomePos;      // at 0x1B8, place before the pitch
    RPUtlVec3 mShadowPos;    // at 0x1C4, same as mLastPos
    RPUtlVec3 mEffectOffset; // at 0x1D0, from mShadowPos to the run effects
    EGG::Matrix34f mHeadMtx; // at 0x1DC
    RPUtlVec3 mShoulderPos;  // at 0x20C, the ball goes here before a throw
    RPUtlVec3 unk218;        // at 0x218, set to 0, never read
    f32 mSpeed;              // at 0x224, running speed per frame
    f32 mFrontRatio;         // at 0x228, part of the turn per frame
    f32 mUpRatio;            // at 0x22C, part of the tilt per frame
    RPBsbFielderSequence* mpSequence;   // at 0x230
    RPBsbFielderManager* mpManager;     // at 0x234
    RPSysEffect* mpSmokeEffect;         // at 0x238
    RPSysEffect* mpGrassEffect;         // at 0x23C
    RPSysEffect* mpShockEffect;         // at 0x240, for an error
    void* unk244;                       // at 0x244, set to NULL, never read
    bool mIsRunEffect;                  // at 0x248
    int mRunAttr;                       // at 0x24C, ground under the effects
    RPBsbDelayedEffect* mpDelayedShock; // at 0x250, starts mpShockEffect
    void* unk254;                       // at 0x254, set to NULL, never read
    RPBsbGlove* mpGlove;                // at 0x258, glove or mitt
    EGG::Matrix34f mGloveMtx;           // at 0x25C
    RPBsbGlove* mpMask;                 // at 0x28C, only for the catcher
    RPBsbGlove* mpProtector;            // at 0x290, only for the catcher
    // The glove blends from the first three matrices to the last three. See the
    // comment of the class.
    EGG::Matrix34f mFromMtx0; // at 0x294, always the identity
    EGG::Matrix34f mFromMtx1; // at 0x2C4
    EGG::Matrix34f mFromMtx2; // at 0x2F4
    EGG::Matrix34f mToMtx0;   // at 0x324, always the identity
    EGG::Matrix34f mToMtx1;   // at 0x354
    EGG::Matrix34f mToMtx2;   // at 0x384
    RPUtlVec3 mGloveOffset;   // at 0x3B4, from the shoulder joint, body axes
    RPUtlVec3 mGlovePush;     // at 0x3C0, the caught ball pushes the glove
    RPUtlVec3 mGlovePushVel;  // at 0x3CC
    f32 mGloveDistMax;        // at 0x3D8
    f32 mGloveDist;           // at 0x3DC, from the shoulder
    bool mIsGloveFollow;      // at 0x3E0, whether the glove follows the ball
    bool mIsBallCaught; // at 0x3E1, an error holds the ball for one Move
    f32 mGloveRatio;    // at 0x3E4, from the mFromMtx to the mToMtx matrices
    f32 mGloveBallRatio; // at 0x3E8, 1 = the glove reaches the ball
    int mDiveSide;       // at 0x3EC, result of GetDiveSide
    int mLookMode;       // at 0x3F0, ELookMode
    int mNextLookMode;   // at 0x3F4, ELookMode after a catch
    f32 mLookTimer;      // at 0x3F8, frames in the look mode
    bool mIsCollidable;  // at 0x3FC, whether RPBsbField moves him out
    bool mIsBallPassed;  // at 0x3FD, set until the next chase
    bool mIsPitched;     // at 0x3FE, for the catcher: the ball is on its way
    bool mIsRunScored;   // at 0x3FF, true for one Move of a runner
    int mRank;           // at 0x400, 0 = nearest to mpPredictBall, or -1
    int mGroupRank;      // at 0x404, by angle, in the infield or outfield
    bool mIsThrowToFirst; // at 0x408, the batter will be out at first base
    bool mIsBallTaken;    // at 0x409, the ball has left the glove for a throw
    int mBase;            // at 0x40C, last base of the runner, 0 = home base
    int mRunNum;          // at 0x410, bases left to run
};

//! @}

#endif

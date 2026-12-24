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
 */
class RPBsbDelayedEffect : public RPUtlObject {
public:
    explicit RPBsbDelayedEffect(RPSysEffect* pEffect);
    virtual ~RPBsbDelayedEffect(); // at 0x8

    virtual BOOL VF_0x18(); // at 0x18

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
 * @brief Fielder. The pitcher is a fielder too.
 */
class RPBsbFielder : public RPBsbAvatar {
public:
    RPBsbFielder();
    virtual ~RPBsbFielder(); // at 0x8

    virtual void LoadResource(); // at 0x24
    virtual void Create();       // at 0x28
    virtual void Reset();        // at 0x2C
    virtual void Move(f32 step); // at 0x30
    virtual void CalcFace();     // at 0x34
    virtual void CalcLookPos();  // at 0x3C
    virtual void CalcParts();    // at 0x40

    // The functions from 0x44 to 0x60 ask or change the state of mpSequence
    virtual void StartReady();         // at 0x44
    virtual void DrawShadow();         // at 0x48
    virtual bool IsWaiting();         // at 0x4C
    virtual bool HasCaught();         // at 0x50
    virtual bool IsJumping();         // at 0x54
    virtual bool IsDiving();         // at 0x58
    virtual bool IsDropping();         // at 0x5C
    virtual bool IsDropping2();         // at 0x60
    /**
     * @brief Moves the glove to the hand
     */
    virtual void CalcGloveMtx(f32); // at 0x64
    /**
     * @brief Moves the ball that the player holds
     */
    virtual void CalcHeldBall(f32); // at 0x68

    /**
     * @brief Creates the Mii, the gear, the effects and the sequence
     *
     * @param rInfo Mii to use, the settings of the body are changed
     */
    void CreateKokeshi(const RPSysKokeshiGenInfo& rInfo);
    /**
     * @brief Loads the glove and the gear
     */
    void LoadGlove() DECOMP_DONT_INLINE;
    /**
     * @brief Updates the model of the glove
     */
    void CalcGlove();

    /**
     * @brief Sets the running speed and matches the animation to it
     */
    void SetSpeed(f32 speed, f32 anmRate);
    /**
     * @brief Turns the gravity on
     */
    void SetGravity();
    /**
     * @brief Makes the current position the last one, too
     */
    void ResetLastPos();
    /**
     * @brief Adds the velocity to the position
     */
    void CalcPos(f32 step);

    /**
     * @brief Runs to a position
     *
     * @param turn Whether to face the position
     */
    void StartReturn(const RPUtlVec3& rPos, bool turn);
    /**
     * @brief Ends the play, the fielder walks home
     */
    void ReturnHome();
    /**
     * @brief Puts the fielder on the home position
     */
    void ResetToHome();

    /**
     * @brief Move for a runner (batting team)
     */
    void MoveRunner(f32 step);
    /**
     * @brief CalcFace for a runner (batting team)
     */
    void CalcRunnerFace();
    /**
     * @brief Starts running around the bases
     *
     * @param num Number of bases to run
     */
    void StartBaseRun(int num);
    /**
     * @brief Tests whether the runner is between the bases
     */
    bool IsRunning();
    /**
     * @brief Tests whether the runner takes part in the play
     */
    bool IsRunner();

    bool IsCatcherCatch();
    bool IsInfielder() const;

    /**
     * @brief Tests whether the glove is close to the ground
     */
    bool IsGloveLow() const;
    /**
     * @brief Moves the glove toward the ball from now on
     *
     * @param isMitt Whether to use the glove position of the catcher
     */
    void StartGloveFollow(bool isMitt);

    /**
     * @brief Turns the body to a direction
     *
     * @param ratio Part of the way for each frame
     */
    void SetTargetFront(const RPUtlVec3& rDir, f32 ratio);
    /**
     * @brief Tilts the body to a direction
     */
    void SetTargetUp(const RPUtlVec3& rDir, f32 ratio);

    void ResetWaitAnm();
    void StartWaitAnm();
    void StartRunAnm();
    void StartRunAnmAuto();
    void StartBaseRunAnm();
    void StartHappyAnm();
    void StartCatcherWaitAnm();

    /**
     * @brief Gets the first vertical speed of a jump
     */
    f32 GetJumpSpeed() const;
    /**
     * @brief Tests whether the ball is close enough to the glove
     *
     * @param isFly Whether to accept only a ball that has not bounced
     */
    bool CanCatch(bool isFly);
    /**
     * @brief Tests whether a jump reaches the ball
     */
    bool CanJump();
    /**
     * @brief Tests whether a dive reaches the ball
     *
     * @return 0 = no, 1 and 2 = side of the dive
     */
    int GetDiveSide();
    /**
     * @brief Tests whether the ball flew past the fielder
     */
    void CheckBallPassed();
    /**
     * @brief Chooses by chance whether the fielder drops the ball
     *
     * @param scale Scale of the chance
     */
    bool IsError(f32 scale);
    /**
     * @brief Gets the chance to drop the ball
     */
    f32 GetErrorRatio() DECOMP_DONT_INLINE;
    /**
     * @brief Bounces the ball off the glove
     */
    void BounceBall();

    /**
     * @brief Turns the body toward the target directions
     */
    void CalcTurn(f32 step);

    /**
     * @brief Points the glove in a direction
     *
     * @param dist Distance from the shoulder to the glove
     */
    void SetGloveTarget(f32 dist, const RPUtlVec3& rDir, bool isMitt);
    /**
     * @brief Gets the matrix of the shoulder that carries the glove
     */
    void GetGloveBaseMtx(nw4r::math::MTX34* pOut);
    /**
     * @brief Gets the position of the ball in the glove
     */
    RPUtlVec3 GetBallOffset();
    /**
     * @brief Builds the rotation of the glove from a direction
     */
    void CalcGloveDir(const RPUtlVec3& rDir, nw4r::math::MTX34* pOut);
    /**
     * @brief Points the glove at the ball
     */
    void CalcGloveToBall(const nw4r::math::MTX34& rBase,
                         const RPUtlVec3& rOffset);
    /**
     * @brief Updates mShoulderPos
     */
    void CalcShoulderPos();

    /**
     * @brief Starts the effects of the running feet
     *
     * @param isSmoke Whether to show smoke on any ground
     */
    void StartRunEffect(bool isSmoke);
    void StopRunEffect();
    /**
     * @brief Shows the effect of an error after a few frames
     */
    void StartShock();
    void PlayThrowSound();
    /**
     * @brief Gets the position of a base
     */
    RPUtlVec3 GetBasePos(int base);

    // NOTE: Name is a guess (RPBsbField).
    RPUtlVec3 GetVel() {
        return static_cast<const nw4r::math::VEC3&>(mVel);
    }

    RPUtlVec3 GetHomePos() {
        return static_cast<const nw4r::math::VEC3&>(mHomePos);
    }

public:
    RPUtlVec3 mVel;                 // at 0x164, a velocity
    RPUtlVec3 mAccel;                 // at 0x170, an acceleration
    RPUtlVec3 mLastPos;                 // at 0x17C, the last position
    RPUtlVec3 mTargetPos;                 // at 0x188
    RPUtlVec3 mTargetFront;           // at 0x194
    RPUtlVec3 mTargetUp;              // at 0x1A0
    RPUtlVec3 unk1AC;                 // at 0x1AC
    RPUtlVec3 mHomePos;               // at 0x1B8
    RPUtlVec3 mShadowPos;                 // at 0x1C4, the shadow position
    RPUtlVec3 mEffectOffset;                 // at 0x1D0
    EGG::Matrix34f mHeadMtx;          // at 0x1DC
    RPUtlVec3 mShoulderPos;           // at 0x20C
    RPUtlVec3 unk218;                 // at 0x218
    f32 mSpeed;                       // at 0x224
    f32 mFrontRatio;                  // at 0x228
    f32 mUpRatio;                     // at 0x22C
    RPBsbFielderSequence* mpSequence; // at 0x230
    RPBsbFielderManager* mpManager;   // at 0x234
    RPSysEffect* mpSmokeEffect;       // at 0x238
    RPSysEffect* mpGrassEffect;       // at 0x23C
    RPSysEffect* mpShockEffect;       // at 0x240
    void* unk244;                     // at 0x244
    bool mIsRunEffect;                // at 0x248
    int mRunAttr;                     // at 0x24C, ground under the effects
    RPBsbDelayedEffect* mpDelayedShock; // at 0x250
    void* unk254;                     // at 0x254
    RPBsbGlove* mpGlove;              // at 0x258
    EGG::Matrix34f mGloveMtx;         // at 0x25C
    RPBsbGlove* mpMask;               // at 0x28C, only for the catcher
    RPBsbGlove* mpProtector;          // at 0x290, only for the catcher
    // The glove moves from the first three matrices to the last three
    EGG::Matrix34f mFromMtx0;         // at 0x294
    EGG::Matrix34f mFromMtx1;         // at 0x2C4
    EGG::Matrix34f mFromMtx2;         // at 0x2F4
    EGG::Matrix34f mToMtx0;           // at 0x324
    EGG::Matrix34f mToMtx1;           // at 0x354
    EGG::Matrix34f mToMtx2;           // at 0x384
    RPUtlVec3 mGloveOffset;           // at 0x3B4
    RPUtlVec3 mGlovePush;             // at 0x3C0, the ball pushes the glove
    RPUtlVec3 mGlovePushVel;          // at 0x3CC
    f32 mGloveDistMax;                // at 0x3D8
    f32 mGloveDist;                   // at 0x3DC
    bool mIsGloveFollow;              // at 0x3E0
    bool mIsBallCaught;               // at 0x3E1
    f32 mGloveRatio;                  // at 0x3E4, 1 = at the last matrices
    f32 mGloveBallRatio;              // at 0x3E8, 1 = reaches the ball
    int mDiveSide;                    // at 0x3EC
    int mLookMode;                    // at 0x3F0
    int mNextLookMode;                // at 0x3F4
    f32 mLookTimer;                   // at 0x3F8
    bool mIsCollidable;                      // at 0x3FC
    bool mIsBallPassed;               // at 0x3FD
    bool mIsPitched;                      // at 0x3FE
    bool mIsRunScored;                      // at 0x3FF
    int mRank;                        // at 0x400, 0 = nearest to the ball
    int mGroupRank;                   // at 0x404, same for infield or outfield
    bool mIsThrowToFirst;                      // at 0x408
    bool mIsBallTaken;                      // at 0x409
    int mBase;                        // at 0x40C, base of the runner
    int mRunNum;                      // at 0x410, bases left to run
};

//! @}

#endif

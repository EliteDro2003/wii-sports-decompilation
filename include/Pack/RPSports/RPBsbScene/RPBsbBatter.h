#ifndef RP_SPORTS_BSB_BATTER_H
#define RP_SPORTS_BSB_BATTER_H
#include <Pack/types_pack.h>

#include <Pack/RPGraphics/IRPGrpModelCallback.h>
#include <Pack/RPKernel/RPSysEffectBase.h>
#include <Pack/RPSports/RPBsbScene/RPBsbAvatar.h>
#include <Pack/RPUtility/RPUtlBaseSequence.h>
#include <Pack/RPUtility/RPUtlModelDebug.h>
#include <Pack/RPUtility/RPUtlVec.h>
#include <egg/math.h>
#include <nw4r/math.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPBsbBall;
class RPBsbPitcher;
class RPBsbSound3DActor;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Bat of a batter
 */
class RPBsbBat : public RPUtlModelDebug {
public:
    RPBsbBat()
        : mpSound3D(NULL),
          mpEffect(NULL),
          mLength(8.2f),
          mLengthSq(8.2f * 8.2f) {}
    virtual ~RPBsbBat(); // at 0x8

    virtual void LoadResource(); // at 0xC
    virtual void Create();       // at 0x10
    virtual void Reset();        // at 0x14
    virtual void Calc();         // at 0x18
    virtual void Draw();         // at 0x1C

    /**
     * @brief Turns the trail of the bat on or off
     */
    void SetVisible(bool visible);

    /**
     * @brief Sets how visible the trail of the bat is
     */
    void SetEffectAlpha(int alpha) {
        if (mpEffect != NULL) {
            mpEffect->setColor(255, 255, 255, alpha);
        }
    }

public:
    EGG::Matrix34f mMtx;          // at 0x8
    RPBsbSound3DActor* mpSound3D; // at 0x38
    RPSysEffect* mpEffect;        // at 0x3C
    EGG::Matrix34f mEffectMtx;    // at 0x40
    f32 mLength;                  // at 0x70
    f32 mLengthSq;                // at 0x74
};

/**
 * @brief Interpolates two vectors
 */
RPUtlVec3 RPBsbLerp(const RPUtlVec3& rFrom, const RPUtlVec3& rTo, f32 t);

/**
 * @brief Batter
 */
class RPBsbBatter : public RPBsbAvatar, public IRPGrpModelCallback {
public:
    enum { HISTORY_MAX = 3 };

    RPBsbBatter();
    virtual ~RPBsbBatter(); // at 0x8

    virtual void CalcInit(); // at 0x14

    virtual void LoadResource(); // at 0x24
    virtual void Create();       // at 0x28
    virtual void Reset();        // at 0x2C
    virtual void Move(f32 /* step */) {} // at 0x30
    virtual void CalcFace();     // at 0x34
    /**
     * @brief Chooses what the batter looks at
     */
    virtual void VF_0x3C(); // at 0x3C
    /**
     * @brief Poses the head and the hand
     */
    virtual void VF_0x40(); // at 0x40

    virtual void EnterWait();       // at 0x60
    virtual void CalcWait();        // at 0x64
    virtual void EnterBunt();       // at 0x68
    virtual void CalcBunt();        // at 0x6C
    virtual void EnterBuntEnd();    // at 0x70
    virtual void CalcBuntEnd();     // at 0x74
    virtual void EnterSwing();      // at 0x78
    virtual void CalcSwingState();  // at 0x7C
    virtual void EnterFollow();     // at 0x80
    virtual void CalcFollow();      // at 0x84
    virtual void EnterWatch();      // at 0x88
    virtual void CalcWatch();       // at 0x8C
    virtual void EnterReturn();     // at 0x90
    virtual void CalcReturn();      // at 0x94
    virtual void EnterStandby();    // at 0x98
    virtual void CalcStandby();     // at 0x9C

    /**
     * @brief Leans the chest, and moves the shoulders with it
     */
    virtual void EditWorldMtx(RPGrpModel* pModel); // at 0xA0

    /**
     * @brief Moves the batter for a part of a frame
     *
     * @param unk Whether to start the wait animation without blending
     * @param time Time since the start of the frame
     */
    void CalcSwing(bool unk, f32 step, f32 time);

    /**
     * @brief Tests whether the remote is held for a bunt
     */
    bool IsBuntPose();
    void AddHistory(int value);
    int GetHistory(int idx);
    /**
     * @brief Waits outside of the box
     */
    void StartStandby();

    /**
     * @brief Places the bat in the hand
     */
    void CalcBatMtx(f32 step);

    RPUtlVec3 GetAcc(f32 time);
    RPUtlVec3 GetSway(const RPUtlVec3& rAcc, f32 step);
    RPUtlVec3 GetBuntSway(const RPUtlVec3& rAcc, f32 step);
    /**
     * @brief Turns the bat to the direction of the remote
     */
    void CalcBatDir(const RPUtlVec3& rAcc, f32 step, f32 limitY, f32 limitZ,
                    int signY, int signZ);
    void CalcBuntDir(const RPUtlVec3& rAcc, f32 step, f32 max, f32 min);

    /**
     * @brief Gets the power of a hit
     *
     * @param ratio Where the ball hits the bat, from 0 (grip) to 1
     */
    f32 GetHitPower(f32 ratio) DECOMP_DONT_INLINE;
    /**
     * @brief Tests whether the bat hits the ball
     *
     * @param pNormal Direction from the bat to the ball
     * @param pVel New velocity of the ball
     * @param pAngle Angle between pNormal and the old velocity
     * @param pIsJust Whether the hit is perfect
     */
    bool CheckHit(f32 step, const RPUtlVec3& rPos, const RPUtlVec3& rVel,
                  f32 radius, RPUtlVec3* pNormal, RPUtlVec3* pVel, f32* pAngle,
                  bool* pIsJust);
    /**
     * @brief Hits the ball if the bat touches it
     */
    bool HitBall(f32 step);
    /**
     * @brief Slows the time down after a hit
     */
    void StartSlow(f32 ratio, f32 angle);
    /**
     * @brief Sets how long and how much the batter is slowed down
     */
    void SetSlow(f32 timer, f32 rate) {
        mSlowTimer = timer;
        mSlowRate = rate;
    }

    void CalcHeadMtx(EGG::Matrix34f* pOut);
    /**
     * @brief Gets the two ends of the bat
     */
    void GetBatEnds(const nw4r::math::MTX34& rMtx, RPUtlVec3* pGrip,
                    RPUtlVec3* pTip);
    RPUtlVec3 GetLookPos();
    RPUtlVec3 GetBatAxis();
    /**
     * @brief Chooses how to move the bat so that it goes through a position
     */
    void SetSwingTarget(const RPUtlVec3& rPos);
    /**
     * @brief Moves a copy of the ball to the home plate
     *
     * @param pDrop How much the ball falls in the last step
     */
    RPUtlVec3 PredictBallPos(f32* pDrop);

    bool IsBunt() const {
        return unk286 && unk285;
    }

    bool IsBuntStart();
    bool IsBuntEnd();
    bool IsBallBehind();
    /**
     * @brief Tests whether a position is behind the home plate
     */
    bool IsBehindPlate(const RPUtlVec3& rPos);
    void CalcStance(f32 step);
    void CalcEffectIn(f32 time);
    void CalcEffectOut(f32 time);

    /**
     * @brief Moves the bat in the hand
     *
     * @param t How much to move, 1 = all the way
     */
    void SetBatPos(const RPUtlVec3& rPos, f32 t);

    void CalcLerps(f32 step) {
        mBatAxis.Calc(step);
        mBatPos.Calc(step);
    }

public:
    RPUtlSequenceState<RPBsbBatter> mWaitState;    // at 0x168
    RPUtlSequenceState<RPBsbBatter> mBuntState;    // at 0x188
    RPUtlSequenceState<RPBsbBatter> mBuntEndState; // at 0x1A8
    RPUtlSequenceState<RPBsbBatter> mSwingState;   // at 0x1C8
    RPUtlSequenceState<RPBsbBatter> mFollowState;  // at 0x1E8
    RPUtlSequenceState<RPBsbBatter> mWatchState;   // at 0x208
    RPUtlSequenceState<RPBsbBatter> mReturnState;  // at 0x228
    RPUtlSequenceState<RPBsbBatter> mStandbyState; // at 0x248

    // Declared here because the vtables come out in this order

    /**
     * @brief Moves a vector from one value to another
     */
    class LerpVec3 {
    public:
        LerpVec3() : mTime(0.0f), mSpeed(0.0f) {}

        virtual RPUtlVec3 Get(); // at 0x8

        void Set(const RPUtlVec3& rFrom, const RPUtlVec3& rTo, f32 time,
                 f32 speed) {
            mFrom = rFrom;
            mTo = rTo;
            mTime = time;
            mSpeed = speed;
        }

        /**
         * @brief Starts to move from the last target to a new one
         */
        void SetNext(const RPUtlVec3& rTo, f32 time, f32 speed) {
            mFrom = mTo;
            mTo = rTo;
            mTime = time;
            mSpeed = speed;
        }

        void Calc(f32 step) {
            mTime += mSpeed * step;

            f32 time = mTime;
            if (time > 1.0f) {
                time = 1.0f;
            } else if (time < 0.0f) {
                time = 0.0f;
            }
            mTime = time;
        }

    public:
        RPUtlVec3 mFrom; // at 0x4
        RPUtlVec3 mTo;   // at 0x10
        f32 mTime;       // at 0x1C, from 0 to 1
        f32 mSpeed;      // at 0x20
    };

    /**
     * @brief Moves a number from one value to another
     */
    class LerpF32 {
    public:
        LerpF32() : mTime(0.0f), mSpeed(0.0f) {}

        virtual f32 Get(); // at 0x8

        void Set(const f32& rFrom, const f32& rTo, f32 time, f32 speed) {
            mFrom = rFrom;
            mTo = rTo;
            mTime = time;
            mSpeed = speed;
        }

        /**
         * @brief Starts to move from the last target to a new one
         */
        void SetNext(const f32& rTo, f32 time, f32 speed) {
            mFrom = mTo;
            mTo = rTo;
            mTime = time;
            mSpeed = speed;
        }

        void Calc(f32 step) {
            mTime += mSpeed * step;

            f32 time = mTime;
            if (time > 1.0f) {
                time = 1.0f;
            } else if (time < 0.0f) {
                time = 0.0f;
            }
            mTime = time;
        }

    public:
        f32 mFrom;  // at 0x4
        f32 mTo;    // at 0x8
        f32 mTime;  // at 0xC, from 0 to 1
        f32 mSpeed; // at 0x10
    };

    f32 unk268;              // at 0x268, the last time of CalcSwing
    f32 mSwingStart;         // at 0x26C, time when the swing starts
    f32 mSlowTimer;          // at 0x270
    f32 mSlowRate;           // at 0x274
    f32 mSwingTiming;        // at 0x278
    f32 unk27C;              // at 0x27C
    bool mIsSwing;           // at 0x280
    bool unk281;             // at 0x281, whether the bat hit the ball
    bool unk282;             // at 0x282
    bool unk283;             // at 0x283
    bool unk284;             // at 0x284, whether the player can bunt
    bool unk285;             // at 0x285, whether the player bunts
    bool unk286;             // at 0x286
    bool mIsBatVisible;      // at 0x287
    bool unk288;             // at 0x288
    f32 mFollowTime;         // at 0x28C
    f32 mReturnBlend;        // at 0x290
    f32 mReturnFrame;        // at 0x294
    f32 mWatchTime;          // at 0x298
    f32 mReturnRate;         // at 0x29C
    f32 unk2A0;              // at 0x2A0
    f32 unk2A4;              // at 0x2A4
    RPBsbBat* mpBat;         // at 0x2A8
    void* unk2AC;            // at 0x2AC
    RPBsbBall* mpNextBall;   // at 0x2B0, moves ahead of the real ball
    RPBsbPitcher* mpPitcher; // at 0x2B4
    RPUtlVec3 mBatDir;       // at 0x2B8
    RPUtlVec3 mTargetDir;    // at 0x2C4
    RPUtlVec3 mChestDir;     // at 0x2D0
    EGG::Matrix34f unk2DC;   // at 0x2DC
    f32 mStanceRatio;        // at 0x30C, 1 = bunt
    EGG::Matrix34f mBatMtx;  // at 0x310
    EGG::Matrix34f mLastBatMtx;  // at 0x340
    EGG::Matrix34f mBatRotMtx;   // at 0x370
    EGG::Matrix34f mSwingFromMtx; // at 0x3A0
    EGG::Matrix34f mBatHoldMtx;  // at 0x3D0
    EGG::Matrix34f mSwingToMtx;  // at 0x400
    EGG::Matrix34f mHandMtx;     // at 0x430
    f32 mHandRatio;              // at 0x460, 1 = the hand is at mHandMtx
    f32 mPredictTimer;           // at 0x464
    RPUtlVec3 mNextBallPos;      // at 0x468
    LerpVec3 mBatPos;       // at 0x474
    LerpVec3 mBatAxis;      // at 0x498
    LerpF32 mBatAngle;      // at 0x4BC
    int mHistory[HISTORY_MAX];   // at 0x4D0
    int unk4DC;                  // at 0x4DC, number in the batting order
    RPUtlVec3 mStandbyLookPos;   // at 0x4E0
    bool unk4EC;                 // at 0x4EC
};

//! @}

#endif

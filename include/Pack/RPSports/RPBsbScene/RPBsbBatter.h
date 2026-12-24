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
 * @brief Bat of a batter, with the trail that it leaves in the air
 * @details Each RPBsbBatter owns one. It only draws: RPBsbBatter::CalcFace
 * gives it the matrix, and RPBsbBatter::CheckHit tests the contact with the
 * ball.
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

    void SetTrail(bool on);

    /**
     * @brief Sets how visible the trail is
     *
     * @param alpha From 0 to 255
     */
    void SetEffectAlpha(int alpha) {
        if (mpEffect != NULL) {
            mpEffect->setColor(255, 255, 255, alpha);
        }
    }

public:
    EGG::Matrix34f mMtx;          // at 0x8
    RPBsbSound3DActor* mpSound3D; // at 0x38, created, but never used
    RPSysEffect* mpEffect;        // at 0x3C, the trail
    EGG::Matrix34f mEffectMtx;    // at 0x40
    f32 mLength;                  // at 0x70, the part that can hit the ball
    f32 mLengthSq;                // at 0x74, square of mLength
};

RPUtlVec3 RPBsbLerp(const RPUtlVec3& rFrom, const RPUtlVec3& rTo, f32 t);

/**
 * @brief Player at bat
 * @details The sequence owns the batters and calls CalcSwing one or more times
 * per frame: until the ball is hit, a frame of the play has 20 parts. Then it
 * calls CalcFace once to draw. mpCtrl (a player or the CPU) decides when the
 * batter swings.
 *
 * States:
 * - Wait: the bat follows the tilt of the remote. A fast motion starts a swing.
 * - Swing: the first frames, in which the bat gets into line with the hand.
 * - Follow: the rest of the swing.
 * - Watch: stands still after a hit. Only when mIsWatchEnabled is set.
 * - Return: goes back to the pose of Wait.
 * - Bunt and BuntEnd: nothing sets mIsBuntEnabled, so the game never uses them.
 * - Standby: stands without a bat, for the line-up before a game.
 *
 * The game helps the player to meet the ball: a copy of the ball flies ahead
 * (PredictBallPos), and the swing moves the bat to that place (SetSwingTarget).
 * The controller adds an error to the height.
 *
 * Whether the bat hits the ball comes from the real positions of both, in any
 * state (CheckHit).
 *
 * The home base is at the origin and the pitch comes along the axis (1, 0, 1).
 */
class RPBsbBatter : public RPBsbAvatar, public IRPGrpModelCallback {
public:
    enum { HISTORY_MAX = 3 };

    /**
     * @brief Results of the earlier times at bat, for mHistory
     */
    enum EHistory {
        EHistory_None = -1,
        EHistory_StrikeOut,
        EHistory_Walk,
        EHistory_Out,
        EHistory_Hit1,
        EHistory_Hit2, //!< Also when a fair ball bounces out of the field
        EHistory_Hit3,
        EHistory_Homerun,
        EHistory_BigHomerun,
    };

    RPBsbBatter();
    virtual ~RPBsbBatter(); // at 0x8

    virtual void CalcInit(); // at 0x14

    virtual void LoadResource(); // at 0x24
    virtual void Create();       // at 0x28
    virtual void Reset();        // at 0x2C
    //! Empty, CalcSwing moves the batter
    virtual void Move(f32 /* step */) {} // at 0x30
    virtual void CalcFace();             // at 0x34
    virtual void CalcLookPos();          // at 0x3C
    virtual void CalcParts();            // at 0x40

    virtual void EnterWait();      // at 0x60
    virtual void CalcWait();       // at 0x64
    virtual void EnterBunt();      // at 0x68
    virtual void CalcBunt();       // at 0x6C
    virtual void EnterBuntEnd();   // at 0x70
    virtual void CalcBuntEnd();    // at 0x74
    virtual void EnterSwing();     // at 0x78
    virtual void CalcSwingState(); // at 0x7C
    virtual void EnterFollow();    // at 0x80
    virtual void CalcFollow();     // at 0x84
    virtual void EnterWatch();     // at 0x88
    virtual void CalcWatch();      // at 0x8C
    virtual void EnterReturn();    // at 0x90
    virtual void CalcReturn();     // at 0x94
    virtual void EnterStandby();   // at 0x98
    virtual void CalcStandby();    // at 0x9C

    virtual void EditWorldMtx(RPGrpModel* pModel); // at 0xA0

    void CalcSwing(bool isNoBlend, f32 step, f32 time);

    bool IsBuntPose();
    void AddHistory(int value);
    int GetHistory(int idx);
    void StartStandby();

    void CalcBatMtx(f32 step);

    RPUtlVec3 GetAcc(f32 time);
    RPUtlVec3 GetSway(const RPUtlVec3& rAcc, f32 step);
    RPUtlVec3 GetBuntSway(const RPUtlVec3& rAcc, f32 step);
    void CalcBatDir(const RPUtlVec3& rAcc, f32 step, f32 limitY, f32 limitZ,
                    int signY, int signZ);
    void CalcBuntDir(const RPUtlVec3& rAcc, f32 step, f32 minY, f32 maxY);

    f32 GetHitPower(f32 ratio) DECOMP_DONT_INLINE;
    bool CheckHit(f32 step, const RPUtlVec3& rPos, const RPUtlVec3& rVel,
                  f32 radius, RPUtlVec3* pNormal, RPUtlVec3* pVel, f32* pAngle,
                  bool* pIsJust);
    bool HitBall(f32 step);
    void StartSlow(f32 ratio, f32 angle);
    /**
     * @brief Slows the batter down for a short time
     *
     * @param timer Time in frames
     * @param rate Scale of the time step
     */
    void SetSlow(f32 timer, f32 rate) {
        mSlowTimer = timer;
        mSlowRate = rate;
    }

    void CalcHeadMtx(EGG::Matrix34f* pOut);
    void GetBatEnds(nw4r::math::MTX34& rMtx, RPUtlVec3* pGrip,
                    RPUtlVec3* pTip);
    RPUtlVec3 GetLookPos();
    RPUtlVec3 GetBatAxis();
    void SetSwingTarget(const RPUtlVec3& rPos);
    RPUtlVec3 PredictBallPos(f32* pDrop);

    bool IsBunt() const {
        return mIsBuntHitEnabled && mIsBunting;
    }

    bool IsBuntStart();
    bool IsBuntEnd();
    bool IsBallBehind();
    bool IsBehindPlate(const RPUtlVec3& rPos);
    void CalcStance(f32 step);
    void CalcEffectIn(f32 time);
    void CalcEffectOut(f32 time);

    void SetBatPos(const RPUtlVec3& rPos, f32 t);

    /**
     * @brief Moves the bat towards the place where it meets the ball
     */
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
     * @details Nothing moves until Calc advances the time.
     */
    class LerpVec3 {
    public:
        LerpVec3() : mTime(0.0f), mSpeed(0.0f) {}

        virtual RPUtlVec3 Get(); // at 0x8

        void Set(const RPUtlVec3& rFrom, const RPUtlVec3& rTo, f32 time) {
            mFrom = rFrom;
            mTo = rTo;
            mTime = time;
        }

        /**
         * @brief Starts to move from the last target to a new one
         */
        void SetNext(const RPUtlVec3& rTo, f32 time) {
            mFrom = mTo;
            mTo = rTo;
            mTime = time;
        }

        void SetSpeed(f32 speed) {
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
        f32 mSpeed;      // at 0x20, change of mTime per frame
    };

    /**
     * @brief Moves a number from one value to another
     */
    class LerpF32 {
    public:
        LerpF32() : mTime(0.0f), mSpeed(0.0f) {}

        virtual f32 Get(); // at 0x8

        void Set(const f32& rFrom, const f32& rTo, f32 time) {
            mFrom = rFrom;
            mTo = rTo;
            mTime = time;
        }

        /**
         * @brief Starts to move from the last target to a new one
         */
        void SetNext(const f32& rTo, f32 time) {
            mFrom = mTo;
            mTo = rTo;
            mTime = time;
        }

        void SetSpeed(f32 speed) {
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
        f32 mSpeed; // at 0x10, change of mTime per frame
    };

    f32 mFrameTime; // at 0x268, time since the start of the frame
    //! Part of the frame when the swing starts, or 99.9
    f32 mSwingStart; // at 0x26C
    f32 mSlowTimer;  // at 0x270, frames left with mSlowRate
    f32 mSlowRate;   // at 0x274, scale of the time step
    //! Frames since the swing began, Watch and Return restart it
    f32 mSwingTime; // at 0x278
    f32 unk27C;     // at 0x27C, set to 0, never read
    bool mIsSwing;  // at 0x280, has started a swing since the last pitch
    bool mIsHit; // at 0x281, the bat hit the ball since the start of the swing
    bool mIsWatchEnabled;   // at 0x282, uses the Watch state after a hit
    bool mIsFollowing;      // at 0x283, in the Follow state
    bool mIsBuntEnabled;    // at 0x284, never TRUE
    bool mIsBunting;        // at 0x285, in the Bunt state
    bool mIsBuntHitEnabled; // at 0x286, a hit in the Bunt state is a bunt
    //! FALSE hides the bat and the hand that holds it
    bool mIsBatVisible; // at 0x287
    bool mIsNoBlend;    // at 0x288, start the animation of Wait without a blend
    f32 mFollowTime;    // at 0x28C, value of mSwingTime at which Follow ends
    f32 mReturnBlend; // at 0x290, frames of the blend into the Return animation
    f32 mReturnFrame; // at 0x294, first frame of the Return animation
    f32 mWatchTime;   // at 0x298, longest time in the Watch state
    f32 mReturnRate;  // at 0x29C, speed of the Return animation
    f32 unk2A0;       // at 0x2A0, set to 0, never read
    f32 unk2A4;       // at 0x2A4, set to 0, never read
    RPBsbBat* mpBat;  // at 0x2A8
    void* unk2AC;     // at 0x2AC, set to NULL, never read
    RPBsbBall* mpPredictBall; // at 0x2B0, copy that flies ahead of the ball
    RPBsbPitcher* mpPitcher;  // at 0x2B4, of the other team, may be NULL

    //! Way down as the remote feels it, (0, -1, 0) = the remote points up.
    //! It tilts the bat in the Wait, Return and bunt states. mBatDir follows
    //! mTargetDir.
    RPUtlVec3 mBatDir;     // at 0x2B8
    RPUtlVec3 mTargetDir;  // at 0x2C4
    RPUtlVec3 mChestDir;   // at 0x2D0, follows mTargetDir, leans the chest
    EGG::Matrix34f unk2DC; // at 0x2DC, set to identity, never read
    f32 mStanceRatio;      // at 0x30C, 1 = the head turns as in a bunt
    //! Hand that holds the bat, Y = along the bat
    EGG::Matrix34f mBatMtx;     // at 0x310
    EGG::Matrix34f mLastBatMtx; // at 0x340, mBatMtx of the last CalcSwing
    EGG::Matrix34f mBatRotMtx; // at 0x370, from mBatMtx to the model of the bat
    EGG::Matrix34f mSwingFromMtx; // at 0x3A0, mBatHoldMtx when the swing starts
    //! Tilt and offset from the hand of the body
    EGG::Matrix34f mBatHoldMtx; // at 0x3D0
    EGG::Matrix34f mSwingToMtx; // at 0x400, for the end of Swing, the identity
    EGG::Matrix34f mHandMtx;    // at 0x430, replaces the hand of the animation
    f32 mHandRatio;             // at 0x460, 1 = the hand is at mHandMtx
    f32 mPredictTimer;     // at 0x464, counts 10 frames from the pitch, or -1
    RPUtlVec3 mPredictPos; // at 0x468, where the bat can meet the pitch, or 0

    //! How the swing differs from the animation, to meet the ball
    LerpVec3 mBatPos;  // at 0x474, offset of the bat
    LerpVec3 mBatAxis; // at 0x498, direction that replaces GetBatAxis
    LerpF32 mBatAngle; // at 0x4BC, tilt of the swing around the bat (radians)
    int mHistory[HISTORY_MAX]; // at 0x4D0, EHistory, the oldest first
    int mBattingNo;            // at 0x4DC, number in the batting order, from 1
    RPUtlVec3 mStandbyLookPos; // at 0x4E0, what the batter looks at in Standby
    bool mHasSeenCamera;       // at 0x4EC, has looked at the camera in Standby
};

//! @}

#endif

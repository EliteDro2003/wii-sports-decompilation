#ifndef RP_SPORTS_GOL_SWING_H
#define RP_SPORTS_GOL_SWING_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel/RPSysController.h>
#include <Pack/RPSports/RPGolScene/RPGolBall.h>
#include <Pack/RPSports/RPGolScene/RPGolDebugObject.h>
#include <Pack/RPSports/RPGolScene/RPGolModel.h>
#include <Pack/RPSports/RPGolScene/RPGolTypes.h>

#include <egg/core.h>
#include <nw4r/math.h>

//! @addtogroup rp_gol
//! @{

// Forward declarations
class RPSysEffect;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Swing of a player, and the power gauge
 * @details Each RPGolPlayer has one. The models and effects of the gauge are
 * shared, and only the current player draws them.
 *
 * Calc reads the samples of the Wii Remote and moves an angle (mAngle): 0 is at
 * the ball, negative is the back swing, positive the follow-through. This
 * becomes the place in the animation of the avatar.
 * - Before the swing the club follows the Wii Remote. The strength of the
 *   motion (mSpeed) must pass a threshold (mShotSpeed) to start the swing. The
 *   threshold is higher after a wide back swing.
 * - Then the club moves on its own. The power is the highest strength of the
 *   motion. It can still grow after the club has hit the ball, until the
 *   follow-through starts. RPGolBall changes the shot until then.
 * - Power over the limit of the club bends the gauge, and gives the ball a side
 *   spin (mOverPower, mOverSide). The putter has neither.
 *
 * All timers count samples of the controller, not frames.
 */
class RPGolSwing : public RPGolDebugObject {
public:
    /**
     * @brief Swing phase
     */
    enum EPhase {
        EPhase_Ready,  //!< The club follows the Wii Remote
        EPhase_Down,   //!< The club moves to the ball
        EPhase_Impact, //!< The club has passed the ball, the power can grow
        EPhase_Follow, //!< Follow-through. The power is final
        EPhase_Return, //!< The club goes back to the ball
    };

    /**
     * @brief Side to which excess power bends the shot
     */
    enum ESide {
        ESide_None,
        ESide_Left,
        ESide_Right,
    };

    //! Number of parts of the gauge
    enum { BAR_NUM = 8 };

    /**
     * @brief Smoothed acceleration along the swing (CalcAccel)
     */
    struct AccelFilter {
        f32 prevZ;      // at 0x0
        f32 prevAcross; // at 0x4, length of the part across the swing
        f32 up;         // at 0x8, falling sum of the positive values
        f32 down;       // at 0xC, falling sum of the negative values
        f32 out;        // at 0x10, -1 (down) to 1 (up)
    };

public:
    RPGolSwing();
    virtual ~RPGolSwing() {} // at 0x8

    void InitController();
    static void LoadResource();
    static void CreateEffect();
    void StartEffect();
    static void RestartEffect();
    void KillEffect();

    void Reset(u8 hand);
    void OnChangeClub();
    void SetHit();

    BOOL Calc(RPSysCoreController* pController, f32* pRate);
    BOOL CanAddress() const;

    void CalcModel();

    f32 GetShotPower(BOOL assist) const;

    void Finish();
    BOOL IsFinish() const;

private:
    /**
     * @brief State of the motion of the Wii Remote (mSide)
     */
    enum EMove {
        EMove_None,
        EMove_Min,  //!< More to the negative side of mSideAxis
        EMove_Max,  //!< More to the positive side of mSideAxis
        EMove_Stop, //!< The strength of the motion no longer grows
    };

    void InitParam();
    void ResetSpeed();
    void ResetShot();
    inline void ResetAll();

    void CalcSide(const EGG::CoreStatus* pStatus);
    BOOL CalcStatus(const EGG::CoreStatus* pStatus, f32* pRate);
    void CalcAccel(const RPGolVec3& rAccel);
    void CalcPosture(const RPGolVec3& rAccel);
    void CalcReady(f32* pRate);
    void CheckShot(u16 attr);
    BOOL CalcShot(f32* pRate);
    void CalcGauge();
    inline void CalcRate();
    inline void CalcGaugeEnd();
    // NOTE: These three have no symbols, because they are inlined. The order of
    // the constants shows where they are in the source.
    void CalcSpeed(const EGG::CoreStatus* pStatus);
    void CalcUpSwing(const RPGolVec3& rAccel);
    void CalcReturn(f32* pRate);

    void MakeGauge(nw4r::math::MTX34* pBars, nw4r::math::MTX34* pFrame,
                   nw4r::math::MTX34* pRange, nw4r::math::MTX34* pOver);

public:
    // NOTE: The clubs read these two as their lowest power.
    static const f32 MIN_POWER_PT; //!< 0.1, putter
    static const f32 MIN_POWER;    //!< 0.08, other clubs
    //! 0.9, lowest shot power for the praise after a tee shot
    static const f32 NICE_SHOT_POWER;

public:
    f32 mGauge;     // at 0x4, power that the gauge shows
    f32 mSpeed;     // at 0x8, strength of the motion, starts the swing
    f32 mPower;     // at 0xC, highest strength, the swing power
    f32 mShotPower; // at 0x10, mPower when the follow-through starts
    f32 mShotSpeed; // at 0x14, mSpeed that is needed to start the swing

    //! Strength of the motion (CalcSpeed). The values with a 2 are the same,
    //! but the back movement does not lower them
    f32 mMaxAccel;     // at 0x18
    f32 mMaxAccel2;    // at 0x1C
    f32 mAccelSum;     // at 0x20
    f32 mAccelSum2;    // at 0x24
    f32 mMaxAccelSum;  // at 0x28
    f32 mMaxAccelSum2; // at 0x2C

    f32 mSideMax;        // at 0x30
    f32 mSideMin;        // at 0x34
    RPGolVec2 mSideAxis; // at 0x38
    bool mHasHit;        // at 0x40, this swing has hit the ball
    f32 mGaugeX;         // at 0x44, center of the gauge on the screen

    //! Settings of the club (InitParam)
    f32 mAngleMax;      // at 0x48, how close the club returns to the ball
    f32 mAngleRange;    // at 0x4C, angle for a rate of 0 or 1
    f32 mAngleHalf;     // at 0x50
    f32 mAngleBack;     // at 0x54, limit of the posture angle
    f32 mSpeedMin;      // at 0x58, mShotSpeed near the ball
    f32 mGravityBias;   // at 0x5C
    f32 mGravityRate;   // at 0x60, how fast mGravity follows
    f32 unk64;          // at 0x64, not used
    f32 mOutBias;       // at 0x68, curve of the rate for the pose
    f32 mPostureOffset; // at 0x6C, posture that still counts as down
    f32 mBackStart;     // at 0x70, mFilter.out that starts the back movement
    f32 mBackScale;     // at 0x74, from mFilter.down to mAngleAccel
    f32 mStillRate;     // at 0x78, change of mShotSpeedRate when held still
    f32 mSpeedMax;      // at 0x7C, mShotSpeed after a full back swing
    f32 mSideScale;     // at 0x80, from the X acceleration to mAngleAccel
    f32 mMiddleRate;    // at 0x84, rate where the two curves of the pose meet
    f32 mImpactRate;    // at 0x88, rate of the pose where the club hits

    int mSide;                           // at 0x8C, see EMove
    int mMaxSide;                        // at 0x90, never read
    int mStopCount;                      // at 0x94, samples
    f32 mSpeedDiff;                      // at 0x98
    RPGolRing<nw4r::math::VEC2> mAccels; // at 0x9C
    u8 mIsLeft;                          // at 0xA8, RPSportsPlayerData::EHand
    AccelFilter mFilter;                 // at 0xAC

    f32 mAngle;          // at 0xC0, angle of the club
    f32 mRate;           // at 0xC4, mAngle from 0 to 1, 0.5 at the ball
    RPGolVec3 mGravity;  // at 0xC8, smoothed direction of the acceleration
    f32 mPostureAngle;   // at 0xD4, angle of the club from mGravity
    f32 mAccelDiff;      // at 0xD8, difference of the acceleration from 1 g
    f32 mMaxAccelDiff;   // at 0xDC, slowly falling maximum of it
    RPGolVec3 mSwingDir; // at 0xE0, axis for mFilter
    f32 mPeakAngle;      // at 0xEC, slowly falling maximum of |mAngle|
    f32 mStartRate;      // at 0xF0, mRate when Down or Return started
    f32 mStartOutRate;   // at 0xF4, rate of the pose at that time
    f32 mShotSpeedRate;  // at 0xF8, how fast mShotSpeed falls
    f32 mPrevAccelX;     // at 0xFC
    f32 unk100;          // at 0x100, never read
    f32 mStartSpeed;     // at 0x104, never read
    f32 mPowers[32];     // at 0x108, never read
    int mPowerNum;       // at 0x188
    int mFrame;          // at 0x18C, samples since the start of the phase
    bool mIsBackMove;    // at 0x190
    f32 mAngleAccel;     // at 0x194
    f32 mAngleSpeed;     // at 0x198, radians per sample
    f32 mBackWeight;     // at 0x19C, 1 at the start of the back movement, falls
    f32 mBackDown;       // at 0x1A0, lowest mFilter.down in the back movement
    int mPhase;          // at 0x1A4, see EPhase

    //! Excess power, which bends the gauge and the shot to one side
    f32 mOverPower; // at 0x1A8, power over the limit (RPGolClub::CalcOverPower)
    f32 mGaugeOver; // at 0x1AC, mOverPower for the gauge, smoothed
    f32 mGaugeBend; // at 0x1B0, positive to the right
    f32 mGaugeWave; // at 0x1B4, sine of mWavePhase
    f32 mWavePhase; // at 0x1B8
    int mOverSide;  // at 0x1BC, see ESide

    //! Limit of the excess of the power, also used by the clubs
    static f32 sOverMax;

private:
    static RPSysEffect* spDiaEffect;
    static RPSysEffect* spDotEffect;
    static bool sIsRestartEffect;
};

//! @}

#endif

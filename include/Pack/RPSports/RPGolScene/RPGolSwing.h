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
 */
class RPGolSwing : public RPGolDebugObject {
public:
    /**
     * @brief Swing phase
     */
    enum EPhase {
        EPhase_Ready,  //!< Before the swing
        EPhase_Down,   //!< The club moves to the ball
        EPhase_Impact, //!< The club hit the ball
        EPhase_Follow, //!< After the shot
        EPhase_Return, //!< The club goes back
    };

    enum { BAR_NUM = 8 };

    /**
     * @brief Smoothed acceleration along the swing
     */
    struct AccelFilter {
        f32 prevZ;      // at 0x0
        f32 prevAcross; // at 0x4, length of the part across the swing
        f32 up;         // at 0x8
        f32 down;       // at 0xC
        f32 out;        // at 0x10, -1 (down) to 1 (up)
    };

public:
    RPGolSwing();
    virtual ~RPGolSwing() {} // at 0x8

    /**
     * @brief Sets the smoothing of the controllers of every player
     */
    void InitController();
    static void LoadResource();
    static void CreateEffect();
    void StartEffect();
    static void RestartEffect();
    void KillEffect();

    /**
     * @brief Prepares the swing of a player
     *
     * @param isLeft Whether the player is left-handed
     */
    void Reset(u8 hand);
    void OnChangeClub();
    /**
     * @brief Starts the practice mode
     */
    void StartPractice();

    /**
     * @brief Reads every new sample of the controller
     *
     * @param pController Controller of the player
     * @param[out] pRate Position of the swing (0 to 1)
     * @return Whether the club hits the ball
     */
    BOOL Calc(RPSysCoreController* pController, f32* pRate);
    /**
     * @brief Tests whether the controller points down at rest
     */
    BOOL CanAddress() const;

    /**
     * @brief Draws the power gauge
     */
    void CalcModel();

    /**
     * @brief Gets the power of the shot in the current phase
     *
     * @param assist Whether to always apply the assist of the club manager
     */
    f32 GetShotPower(BOOL assist) const;

    /**
     * @brief Ends the current phase
     */
    void Finish();
    /**
     * @brief Tests whether the follow-through is over
     */
    BOOL IsFinish() const;

private:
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
                   nw4r::math::MTX34* pFill, nw4r::math::MTX34* pOver);

public:
    // NOTE: The clubs read these two as their lowest power.
    static const f32 MIN_POWER_PT; //!< 0.1, putter
    static const f32 MIN_POWER;    //!< 0.08, other clubs
    static const f32 UNK_0_9;      // 0.9, used by RPGolSequenceStroke

public:
    f32 mGauge;           // at 0x4
    f32 mSpeed;           // at 0x8
    f32 mPower;           // at 0xC
    f32 mShotPower;       // at 0x10
    f32 mShotSpeed;       // at 0x14, speed that starts the swing
    f32 mMaxAccel;        // at 0x18
    f32 mMaxAccel2;       // at 0x1C
    f32 mAccelSum;        // at 0x20
    f32 mAccelSum2;       // at 0x24
    f32 mMaxAccelSum;     // at 0x28
    f32 mMaxAccelSum2;    // at 0x2C
    f32 mSideMax;         // at 0x30
    f32 mSideMin;         // at 0x34
    RPGolVec2 mSideAxis;  // at 0x38
    bool mIsPractice;     // at 0x40
    f32 mGaugeX;          // at 0x44
    f32 mAngleMax;        // at 0x48
    f32 mAngleRange;      // at 0x4C
    f32 mAngleHalf;       // at 0x50
    f32 mAngleBack;       // at 0x54
    f32 mSpeedMin;        // at 0x58
    f32 unk5C;            // at 0x5C
    f32 unk60;            // at 0x60
    f32 unk64;            // at 0x64, not used
    f32 unk68;            // at 0x68
    f32 unk6C;            // at 0x6C
    f32 unk70;            // at 0x70
    f32 unk74;            // at 0x74
    f32 unk78;            // at 0x78
    f32 mSpeedMax;        // at 0x7C
    f32 unk80;            // at 0x80
    f32 unk84;            // at 0x84
    f32 mImpactRate;      // at 0x88
    int mSide;            // at 0x8C, 0-3
    int mMaxSide;         // at 0x90
    int mStopCount;       // at 0x94
    f32 mSpeedDiff;       // at 0x98
    RPGolRing<nw4r::math::VEC2> mAccels; // at 0x9C
    u8 mIsLeft;           // at 0xA8, RPSportsPlayerData::EHand
    AccelFilter mFilter;  // at 0xAC
    f32 mAngle;           // at 0xC0
    f32 mRate;            // at 0xC4
    RPGolVec3 mGravity;   // at 0xC8
    f32 mPostureAngle;    // at 0xD4
    f32 mAccelDiff;       // at 0xD8
    f32 mMaxAccelDiff;    // at 0xDC
    RPGolVec3 mSwingDir;  // at 0xE0
    f32 unkEC;            // at 0xEC
    f32 mStartRate;       // at 0xF0
    f32 mStartOutRate;    // at 0xF4
    f32 unkF8;            // at 0xF8
    f32 mPrevAccelX;      // at 0xFC
    f32 unk100;           // at 0x100
    f32 mStartSpeed;      // at 0x104
    f32 mPowers[32];      // at 0x108
    int mPowerNum;        // at 0x188
    int mFrame;           // at 0x18C
    bool unk190;          // at 0x190
    f32 unk194;           // at 0x194
    f32 mAngleSpeed;      // at 0x198
    f32 unk19C;           // at 0x19C
    f32 unk1A0;           // at 0x1A0
    int mPhase;           // at 0x1A4, see EPhase
    f32 unk1A8;           // at 0x1A8
    f32 unk1AC;           // at 0x1AC
    f32 unk1B0;           // at 0x1B0
    f32 unk1B4;           // at 0x1B4
    f32 unk1B8;           // at 0x1B8
    int unk1BC;           // at 0x1BC

    //! Limit of the excess of the power, also used by the clubs
    static f32 sOverMax;

private:
    static RPSysEffect* spDiaEffect;
    static RPSysEffect* spDotEffect;
    static bool sIsRestartEffect;
};

//! @}

#endif

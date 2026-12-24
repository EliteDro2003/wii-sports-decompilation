#include <Pack/RPSports/RPGolScene/RPGolSwing.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPAudio/archive/rp_Gol_sound.h>
#include <Pack/RPGraphics/RPGrpScreen.h>
#include <Pack/RPKernel/RPSysEffectBase.h>
#include <Pack/RPSports/RPGolScene/RPGolBall.h>
#include <Pack/RPSports/RPGolScene/RPGolBallManager.h>
#include <Pack/RPSports/RPGolScene/RPGolCameraManager.h>
#include <Pack/RPSports/RPGolScene/RPGolClub.h>
#include <Pack/RPSports/RPGolScene/RPGolClubManager.h>
#include <Pack/RPSports/RPGolScene/RPGolConfig.h>
#include <Pack/RPSports/RPGolScene/RPGolCup.h>
#include <Pack/RPSports/RPGolScene/RPGolDrawManager.h>
#include <Pack/RPSports/RPGolScene/RPGolFieldManager.h>
#include <Pack/RPSports/RPGolScene/RPGolGlobal.h>
#include <Pack/RPSports/RPGolScene/RPGolKColManager.h>
#include <Pack/RPSports/RPGolScene/RPGolMathTrig.h>
#include <Pack/RPSports/RPGolScene/RPGolPlayer.h>
#include <Pack/RPSports/RPGolScene/RPGolPlayerManager.h>
#include <Pack/RPSports/RPGolScene/RPGolResourceManager.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlInline.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlVec.h>

#include <egg/gfxe.h>
#include <egg/math.h>
#include <nw4r/math.h>

// NOTE: The functions are written in reverse address order (-inline deferred).

// Limits a value to a range. Defined in RPGolTree.cpp.
extern "C" {
f32 RPGolTreeClamp(f32 x, f32 min, f32 max);
}

const f32 RPGolSwing::MIN_POWER_PT = 0.1f;
const f32 RPGolSwing::MIN_POWER = 0.08f;
const f32 RPGolSwing::NICE_SHOT_POWER = 0.9f;

f32 RPGolSwing::sOverMax = 2.6f;

//! Length of the follow-through, in samples of the controller
static const int FOLLOW_TIME = 70;

static RPGolModel sBarModels[RPGolSwing::BAR_NUM];
static RPGolModel sOverModel;  // Background above the power limit
static RPGolModel sRangeModel; // Background up to the power limit
static RPGolModel sFrameModel;

//! Priorities of the models of the gauge, the highest one is drawn last
enum {
    PRIORITY_OVER,
    PRIORITY_RANGE,
    PRIORITY_FRAME,
    PRIORITY_BAR,
};

// NOTE: The original has 0x88 bytes here that no code uses. The type is a
// guess.
static f32 sUnused[2][17];

RPSysEffect* RPGolSwing::spDiaEffect;
RPSysEffect* RPGolSwing::spDotEffect;
bool RPGolSwing::sIsRestartEffect;

static inline f32 Abs(f32 x) {
    x = x > 0.0f ? x : -x;
    return x;
}

/**
 * @brief Raises a maximum
 *
 * @return Whether the value is a new maximum
 */
static inline BOOL UpdateMax(f32* pMax, f32 x) {
    if (x > *pMax) {
        *pMax = x;
        return TRUE;
    }
    return FALSE;
}

/**
 * @brief Moves a value toward a target
 */
static inline f32 Approach(f32 value, f32 target, f32 rate) {
    return value + rate * (target - value);
}

/**
 * @brief Blends two values
 */
static inline f32 Lerp(f32 from, f32 to, f32 rate) {
    return from + rate * (to - from);
}

static inline nw4r::math::VEC2 Scale(f32 scale, const nw4r::math::VEC2& rVec) {
    return nw4r::math::VEC2(scale * rVec.x, scale * rVec.y);
}

static inline RPGolPlayer* GetPlayer() {
    return RPGolPlayerManager::GetInstance()->GetCurrentPlayer();
}

static inline BOOL IsPutter() {
    return RPGolClubManager::GetInstance()->GetClubType() ==
           RPGolClubManager::EClub_PT;
}

//! Sets the frame of the texture animation of a bar
static inline void SetBarFrame(u16 idx, f32 frame) {
    sBarModels[idx].GetModel()->GetModelAnm()->SetFrame(
        RPGrpModelAnm::Anm_TexPat, 0, frame);
}

static inline void SetBarFrames(f32 frame) {
    for (u32 i = 0; i < RPGolSwing::BAR_NUM; i++) {
        SetBarFrame(i, frame);
    }
}

RPGolSwing::RPGolSwing() : mAccels(32) {}

/**
 * @brief Sets the three smoothed copies of the acceleration that Calc reads
 * @details The last number is the share of a change that each sample takes
 * over. A change of less than 0.1 g is weakened much more.
 */
void RPGolSwing::InitController() {
    for (int i = 0; i < 4; i++) {
        RPSysCoreController* pController = static_cast<RPSysCoreController*>(
            RPGolPlayerManager::GetInstance()->GetPlayer(i).GetController());
        pController->setExAccParam(1, 0.1f, 0.044f);
        pController->setExAccParam(2, 0.1f, 0.05f);
        pController->setExAccParam(3, 0.1f, 1.0f);
    }
}

/**
 * @brief Sets the parameters for the current club
 */
void RPGolSwing::InitParam() {
    if (IsPutter()) {
        mAngleMax = NW4R_MATH_DEG_TO_RAD(-10.0f);
        mAngleRange = NW4R_MATH_DEG_TO_RAD(45.0f);
        mSpeedMin = 0.1f;
        mGravityRate = 0.1f;
        mGravityBias = 0.8f;
        mAngleBack = NW4R_MATH_DEG_TO_RAD(90.0f);
        mOutBias = 0.5f;
        mPostureOffset = 0.0f;
        mBackStart = 0.001f;
        mBackScale = 0.0016f;
        mStillRate = 0.0007f;
        mSpeedMax = 0.5f;
        mSideScale = -0.013f;
        mMiddleRate = 0.388889f;
        mImpactRate = 0.46f;
    } else {
        mAngleMax = NW4R_MATH_DEG_TO_RAD(-20.0f);
        mAngleRange = NW4R_MATH_DEG_TO_RAD(270.0f);
        mSpeedMin = 0.08f;
        mGravityRate = 0.3f;
        mGravityBias = 0.4f;
        mAngleBack = NW4R_MATH_DEG_TO_RAD(270.0f);
        mOutBias = 0.7f;
        mPostureOffset = NW4R_MATH_DEG_TO_RAD(30.0f);
        mBackStart = 0.005f;
        mBackScale = 0.0008f;
        mStillRate = 0.01f;
        mSpeedMax = 0.3f;
        mSideScale = -0.003f;
        mMiddleRate = 0.5f;
        mImpactRate = 0.5f;
    }

    mAngleHalf = 0.5f * mAngleRange;
}

/**
 * @brief Prepares the swing of a player
 *
 * @param hand Hand of the player (RPSportsPlayerData::EHand)
 */
void RPGolSwing::Reset(u8 hand) {
    mIsLeft = hand;
    ResetAll();
}

/**
 * @brief Clears the measured strength of the motion
 */
void RPGolSwing::ResetSpeed() {
    mAccels.Fill(nw4r::math::VEC2(0.0f, 0.0f));
    mSpeed = 0.0f;
    mPower = 0.0f;
    mMaxAccel = 0.0f;
    mMaxAccel2 = 0.0f;
    mAccelSum = 0.0f;
    mAccelSum2 = 0.0f;
    mMaxAccelSum = 0.0f;
    mMaxAccelSum2 = 0.0f;
    mSideMax = 0.0f;
    mSideMin = 0.0f;
    mSideAxis.x = mSideAxis.y = 0.0f;
    mSide = EMove_None;
    mMaxSide = EMove_None;
    mStopCount = 0;
    mSpeedDiff = 0.0f;
}

/**
 * @brief Clears the state of the back movement, the shot and the side of the
 * gauge
 */
void RPGolSwing::ResetShot() {
    mIsBackMove = false;
    mBackWeight = mBackDown = 0.0f;
    mOverPower = 0.0f;
    mOverSide = ESide_None;
    mGaugeOver = 0.0f;
    mGaugeBend = 0.0f;
    mGaugeWave = 0.0f;
    mWavePhase = 0.0f;
    mPeakAngle = 0.0f;
    mStartRate = 0.0f;
    mStartOutRate = 0.0f;
    mStartSpeed = 0.0f;
    mPowerNum = 0;
    mFrame = 0;
    mPrevAccelX = 0.0f;
    unk100 = 0.0f;
    mShotSpeed = 1.0f;
    mShotSpeedRate = 0.0f;
    mShotPower = 0.0f;
    if (IsPutter()) {
        mAngleAccel = 0.0f;
        mAngleSpeed = 0.0f;
    }
}

/**
 * @brief Marks this swing as the one that has hit the ball
 * @details The club then stays in the follow-through until the next shot, and
 * the gauge shows the assisted power.
 */
void RPGolSwing::SetHit() {
    mHasHit = true;
    mWavePhase = 0.0f;
}

/**
 * @brief Reads every new sample of the controller, the oldest first
 *
 * @param pController Controller of the player
 * @param[out] pRate Place in the swing animation (0-1). It stays unset when
 * there is no new sample
 * @return Whether the club gets to the ball
 */
BOOL RPGolSwing::Calc(RPSysCoreController* pController, f32* pRate) {
    int i = pController->getReadLength();
    BOOL shot = FALSE;
    while (--i >= 0) {
        EGG::CoreStatus* pSmooth = pController->getExCoreStatus(1, i);
        EGG::CoreStatus* pMiddle = pController->getExCoreStatus(2, i);
        EGG::CoreStatus* pRaw = pController->getExCoreStatus(3, i);

        CalcSide(pSmooth);

        CalcSpeed(pMiddle);

        f32 speed =
            mMaxAccelSum *
            (mMaxAccel *
             RPGolClubManager::GetInstance()->GetClub()->GetSpeedScale());
        f32 power =
            mMaxAccelSum2 *
            (mMaxAccel2 *
             RPGolClubManager::GetInstance()->GetClub()->GetSpeedScale());
        mSpeedDiff = speed - mSpeed;
        if (speed > mSpeed) {
            mSpeed = speed;
        }
        if (power > mPower) {
            mPower = power;
        }
        shot = CalcStatus(pRaw, pRate) || shot;
    }
    return shot;
}

/**
 * @brief Finds out whether the motion has stopped (mSide)
 * @details The motion counts as stopped after its strength has not grown for 5
 * to 31 samples. A stronger motion takes longer.
 *
 * The function also compares the change of the acceleration over ten samples to
 * both sides, but the game never uses that result.
 */
void RPGolSwing::CalcSide(const EGG::CoreStatus* pStatus) {
    EGG::Vector3f accel = pStatus->getAccel();
    if (mIsLeft) {
        accel.x = -accel.x;
    }
    mAccels.Push(nw4r::math::VEC2(accel.x, accel.y));

    // The axis is a quarter turn from the mean acceleration
    const nw4r::math::VEC2& rNew = mAccels.GetLast(0);
    const nw4r::math::VEC2& rOld = mAccels.GetLast(10);
    nw4r::math::VEC2 vec = Scale(0.5f, rNew + rOld);
    f32 len = nw4r::math::FSqrt(vec.x * vec.x + vec.y * vec.y);
    if (len != 0.0f) {
        f32 inv = 1.0f / len;
        mSideAxis.x = -vec.y * inv;
        mSideAxis.y = vec.x * inv;
    }

    vec.x = rNew.x - rOld.x;
    vec.y = rNew.y - rOld.y;
    f32 side = mSideAxis.x * vec.x + mSideAxis.y * vec.y;
    if (side > mSideMax) {
        mSideMax = side;
    }
    if (side < mSideMin) {
        mSideMin = side;
    }

    f32 max = Abs(mSideMax);
    f32 min = Abs(mSideMin);
    mSide = EMove_None;
    if (max >= 0.15f) {
        if (max > min) {
            mSide = EMove_Max;
        }
        if (max < min) {
            mSide = EMove_Min;
        }
    }

    if (mSpeedDiff < 0.0003f) {
        int frame = RPGolUtlInline::Clamp(
            RPGolUtlInline::Map(4.0f, 30.0f, 0.1f, 0.15f, mSpeed), 4.0f, 30.0f);
        if (++mStopCount > frame) {
            mSide = EMove_Stop;
        }
    } else {
        mStopCount = 0;
    }

    if (mSide > mMaxSide) {
        mMaxSide = mSide;
    }
}

/**
 * @brief Updates the values for the strength of the motion
 * @details The strength is the highest acceleration, times the highest value of
 * a falling sum of the changes of the acceleration (see Calc).
 */
void RPGolSwing::CalcSpeed(const EGG::CoreStatus* pStatus) {
    if (pStatus->acc_value > mMaxAccel) {
        mMaxAccel = pStatus->acc_value;
    }
    if (pStatus->acc_value > mMaxAccel2) {
        mMaxAccel2 = pStatus->acc_value;
    }

    mAccelSum *= 0.992f;
    mAccelSum2 *= 0.992f;
    mAccelSum += pStatus->acc_speed;
    mAccelSum2 += pStatus->acc_speed;
    if (mAccelSum > mMaxAccelSum) {
        mMaxAccelSum = mAccelSum;
    }
    if (mAccelSum2 > mMaxAccelSum2) {
        mMaxAccelSum2 = mAccelSum2;
    }
}

/**
 * @brief Tests whether the player holds the Wii Remote down and still
 */
BOOL RPGolSwing::CanAddress() const {
    RPGolVec3 accel = static_cast<RPSysCoreController*>(
                          GetPlayer()->GetController())
                          ->getExCoreStatus(2, 0)
                          ->getAccel();
    if (accel.z < 0.3f) {
        return FALSE;
    }
    if (accel.z > 1.2f) {
        return FALSE;
    }
    if (Abs(accel.x) > 0.5f) {
        return FALSE;
    }
    if (mMaxAccelDiff > 0.2f) {
        return FALSE;
    }
    return TRUE;
}

/**
 * @brief Finds the angle of the club from the direction of gravity
 * @details While the Wii Remote moves, the acceleration is not only gravity.
 * Then the direction (mGravity) follows it more slowly.
 *
 * @param rAccel Acceleration, mirrored for a left-handed player
 */
void RPGolSwing::CalcPosture(const RPGolVec3& rAccel) {
    RPGolVec3 dir;
    mAccelDiff = Abs(1.0f - RPGolUtlVec::Normalize(rAccel, &dir));
    if (!UpdateMax(&mMaxAccelDiff, mAccelDiff)) {
        mMaxAccelDiff += 0.03f * (mAccelDiff - mMaxAccelDiff);
    }

    f32 rate = mGravityRate /
               (1.0f + RPGolUtlInline::MapBias(mGravityBias, 0.0f, 10.0f, 0.0f,
                                               2.0f, mAccelDiff));
    mGravity *= 1.0f - rate;
    mGravity += static_cast<const nw4r::math::VEC3&>(dir) * rate;
    RPGolUtlVec::Normalize(mGravity, &mGravity);

    // Axis for the next CalcAccel. It turns from X at the ball to -Y at half of
    // the range, and on from there. At rest it depends on the posture, in a
    // strong motion on the angle of the club. The putter keeps X.
    f32 half = mAngleHalf;
    f32 posture = Abs(mPostureAngle);
    f32 angle = Abs(mAngle);
    f32 blend;
    if (mAccelDiff < 1.0f) {
        blend = RPGolUtlInline::Clamp(posture + mAccelDiff * (angle - posture),
                                      posture, angle);
    } else {
        blend = angle;
    }

    if (IsPutter()) {
        mSwingDir.Set(1.0f, 0.0f, 0.0f);
    } else {
        f32 x = RPGolUtlInline::Map(1.0f, 0.0f, 0.0f, half, blend);
        f32 y = RPGolUtlInline::Map(0.0f, -1.0f, 0.0f, half, blend);
        mSwingDir.Set(x, y, 0.0f);
        RPGolUtlVec::Normalize(mSwingDir, &mSwingDir);
    }

    // Angle of the Wii Remote. A far back swing goes on below -180 degrees.
    f32 rad;
    if (IsPutter()) {
        rad = nw4r::math::Atan2Rad(-mGravity.x, mGravity.z);
    } else {
        rad = nw4r::math::Atan2Rad(mGravity.y, mGravity.z);
    }

    if (rad > 0.0f && mPostureAngle < NW4R_MATH_DEG_TO_RAD(-90.0f)) {
        rad -= NW4R_MATH_DEG_TO_RAD(360.0f);
    } else if (!IsPutter() && rad > NW4R_MATH_DEG_TO_RAD(45.0f)) {
        rad -= NW4R_MATH_DEG_TO_RAD(360.0f);
    }

    // Turn it into the angle of the club. Angles smaller than the offset give
    // 0, and the curve keeps the angle at half of the range.
    f32 sum = mPostureOffset + rad;
    f32 back = sum > 0.0f ? 0.0f : -sum;
    f32 x = RPGolUtlInline::Map(0.0f, mAngleRange, 0.0f,
                                mAngleRange - mPostureOffset, back);
    f32 y = RPGolUtlInline::Map(0.0f, mAngleRange, mPostureOffset, mAngleRange,
                                mAngleHalf);
    f32 angle2 = RPGolMathTrig::InvBias(y / mAngleRange, x / mAngleRange);
    angle2 = -mAngleRange * angle2;
    mPostureAngle = RPGolUtlInline::Clamp(angle2, -mAngleBack, mAngleMax);
}

/**
 * @brief Converts the angle of the club to a rate from 0 to 1
 * @details The putter can go back farther than its range. The angles from 80
 * percent of the range up to the limit share the rates from 0.1 to 0.
 */
inline void RPGolSwing::CalcRate() {
    f32 limit = 0.8f * -mAngleRange;
    if (IsPutter() && mAngle < limit) {
        mRate = RPGolUtlInline::MapBiasClamp(0.2f, 0.0f, 0.5f * (1.0f - 0.8f),
                                             -mAngleBack, limit, mAngle);
    } else {
        mRate = RPGolUtlInline::Clamp(0.5f * (1.0f + mAngle / mAngleRange),
                                      0.0f, 1.0f);
    }
}

/**
 * @brief Empties the gauge while no swing runs, and lets its wave fade out
 */
inline void RPGolSwing::CalcGaugeEnd() {
    mGauge = Approach(mGauge, 0.0f, 0.05f);
    mGaugeOver = Approach(mGaugeOver, 0.0f, 0.1f);
    mWavePhase += Lerp(0.03f, 0.1f, mGaugeOver);
    f32 sin = nw4r::math::SinRad(mWavePhase);
    if (mGauge >= 0.1f) {
        mGaugeBend = 5.0f * (mGaugeOver * RPGolMathTrig::Bias(0.55f, sin));
    } else {
        mGaugeBend = 0.0f;
        mWavePhase = 0.0f;
    }
}

/**
 * @brief Updates the club and the phase for one sample
 *
 * @param pStatus Sample of the controller
 * @param[out] pRate Place in the swing animation (0-1)
 * @return Whether the club gets to the ball
 */
BOOL RPGolSwing::CalcStatus(const EGG::CoreStatus* pStatus, f32* pRate) {
    BOOL shot = FALSE;
    RPGolVec3 accel = pStatus->getAccel();
    if (mIsLeft) {
        accel.x = -accel.x;
    }

    CalcAccel(accel);

    CalcUpSwing(accel);
    CalcPosture(accel);

    switch (mPhase) {
    case EPhase_Ready:
        CalcReady(pRate);
        break;
    case EPhase_Down:
    case EPhase_Impact:
    case EPhase_Follow:
        shot = CalcShot(pRate);
        break;
    case EPhase_Return:
        CalcReturn(pRate);
        break;
    }

    // The putter has its own curves for the pose, in all phases
    if (IsPutter()) {
        if (*pRate < mMiddleRate) {
            *pRate = RPGolUtlInline::MapBiasClamp(
                mOutBias, 0.0f, mMiddleRate, 0.0f, mMiddleRate, *pRate);
        } else {
            *pRate = RPGolUtlInline::MapBiasClamp(
                0.2f, mMiddleRate, 1.0f, mMiddleRate, 0.6f, *pRate);
        }
    }
    return shot;
}

/**
 * @brief Moves the club with the Wii Remote before the swing
 *
 * @param[out] pRate Place in the swing animation (0-1)
 */
void RPGolSwing::CalcReady(f32* pRate) {
    u16 attr = GetPlayer()->mGroundAttr;

    // Start or end the back movement. While it runs, the measured strength is
    // lowered, so that a back swing does not start the shot.
    if (mIsBackMove) {
        if (mFilter.out > -mBackStart) {
            mIsBackMove = false;
            mBackDown = 0.0f;
        } else {
            f32 rate;
            if (mSpeed < 0.1f) {
                rate = 0.0f;
            } else {
                rate = RPGolUtlInline::MapBiasClamp(0.95f, 0.95f, 0.99f, 0.1f,
                                                    0.15f, mSpeed);
            }
            mMaxAccel *= rate;
            mSpeed *= rate;
            mAccelSum *= rate;
            mMaxAccelSum *= rate;
        }
    } else if (mFilter.out < -mBackStart) {
        mIsBackMove = true;
        mBackWeight = 1.0f;
        mAngleAccel = 0.0f;
    }

    // Each new low of the filter pushes the club back
    if (mIsBackMove) {
        f32 diff = mFilter.down - mBackDown;
        if (diff < 0.0f) {
            mBackDown = mFilter.down;
            mAngleAccel +=
                mBackScale *
                (diff * RPGolUtlInline::MapBias(0.75f, 1.0f, 0.05f, 0.0f,
                                                0.002f, Abs(mAngleAccel)));
        }
    }

    mAngleSpeed += mAngleAccel;
    mAngleSpeed = RPGolUtlInline::Clamp(mAngleSpeed, -0.06f, 0.12f);
    mAngleAccel *= 0.99f;
    mBackWeight *= RPGolUtlInline::Clamp(Lerp(0.99f, 0.999f, mAccelDiff), 0.99f,
                                         0.999f);

    // The longer ago the back movement started, the more the club follows the
    // posture. It does not go closer to the ball than mAngleMax.
    f32 rate = RPGolMathTrig::Bias(0.3f, 1.0f - mBackWeight);
    mAngleSpeed += 0.006f * rate * (mPostureAngle - mAngle);
    mAngleSpeed *= Lerp(0.9f, 0.99f, mBackWeight);
    if (mAngle + mAngleSpeed < mAngleMax || mAngleSpeed < 0.0f) {
        mAngle += mAngleSpeed;
    }

    CheckShot(attr);
    if (mSide == EMove_Stop) {
        ResetSpeed();
    }

    // Pose of the avatar. CalcStatus does the curve of the putter.
    CalcRate();
    if (IsPutter()) {
        *pRate = mRate;
    } else if (mRate < mMiddleRate) {
        *pRate = RPGolUtlInline::MapBias(mOutBias, 0.0f, mMiddleRate, 0.0f,
                                         mMiddleRate, mRate);
    } else {
        *pRate = RPGolUtlInline::MapBias(1.0f - mOutBias, mMiddleRate, 1.0f,
                                         mMiddleRate, 1.0f, mRate);
    }

    if (mPhase == EPhase_Down) {
        mStartRate = mRate;
        mStartOutRate = *pRate;
    }
    CalcGaugeEnd();
}

/**
 * @brief Starts the swing when the motion is strong enough
 * @details The strength that is needed (mShotSpeed) grows with the width of the
 * back swing. It rises at once and falls with mShotSpeedRate. This rate starts
 * at 0 and grows with time, faster while the Wii Remote is still. For a putt it
 * hardly grows once mShotSpeed is below the best power for the cup.
 *
 * @param attr Ground attribute under the ball
 */
void RPGolSwing::CheckShot(u16 attr) {
    if (!UpdateMax(&mPeakAngle, Abs(mAngle))) {
        mPeakAngle *= 0.99f;
    }

    f32 speed = RPGolUtlInline::MapBiasClamp(
        0.4f, mSpeedMin, mSpeedMax, Abs(mAngleMax), mAngleRange, mPeakAngle);
    if (!UpdateMax(&mShotSpeed, speed)) {
        mShotSpeed = Approach(mShotSpeed, speed, mShotSpeedRate);
    }

    f32 rate = RPGolUtlInline::MapBiasClamp(0.1f, 0.0001f, mStillRate, 0.5f,
                                            0.0f, mMaxAccelDiff);
    if (IsPutter() &&
        RPGolClubManager::GetInstance()->GetBestSwingPower(attr) > mShotSpeed) {
        rate = 0.00001f;
    }
    mShotSpeedRate = Approach(mShotSpeedRate, 1.0f, rate);

    if (mSpeed > mShotSpeed) {
        mPhase = EPhase_Down;
        mStartSpeed = mSpeed;
        mGauge = 0.0f;
        RPGolClubManager::GetInstance()->StartSwingSound(mPower, attr);
    }
}

static inline BOOL IsStrokeMode() {
    int mode = RPGolConfig::GetInstance()->GetMode();
    return mode == RPGolConfig::EMode_NineHoles ||
           mode == RPGolConfig::EMode_Beginner ||
           mode == RPGolConfig::EMode_Intermediate ||
           mode == RPGolConfig::EMode_Expert;
}

static inline BOOL IsParThree() {
    return RPGolConfig::GetCurrentPar() == 3;
}

/**
 * @brief Tests whether two points on the ground are closer than a distance
 */
static inline BOOL IsNearXZ(const RPGolVec3& rA, const RPGolVec3& rB,
                            f32 dist) {
    RPGolVec2 diff(rA.x - rB.x, rA.z - rB.z);
    return diff.LenSq() < dist * dist;
}

/**
 * @brief Moves the club from the start of the swing to the end of the
 * follow-through
 * @details The angle goes toward an end that depends on the power. When the
 * pose passes mImpactRate, the club gets to the ball.
 *
 * @param[out] pRate Place in the swing animation (0-1)
 * @return Whether the club gets to the ball
 */
BOOL RPGolSwing::CalcShot(f32* pRate) {
    u16 attr = GetPlayer()->mGroundAttr;
    BOOL shot = FALSE;

    // Move the club. In the down swing the swing power is 0, so the end is
    // close to the ball.
    f32 range = mAngleRange - NW4R_MATH_DEG_TO_RAD(40.0f);
    f32 end = range * RPGolUtlInline::Clamp(GetShotPower(FALSE), 0.0f, 1.0f);
    mAngleSpeed += 0.005f * (end - mAngle);
    mAngleSpeed *= 0.92f;
    mAngle += mAngleSpeed;

    switch (mPhase) {
    case EPhase_Down:
        break;
    case EPhase_Impact: {
        // The power can grow for 75 to 100 samples, or until the motion stops
        // or the ball is in the cup. More than a full shot takes less time.
        BOOL finish = FALSE;
        if (mFrame % 5 == 0) {
            mPowers[mPowerNum++] = mPower;
        }
        mFrame++;

        f32 power = GetShotPower(FALSE);
        int frame = RPGolUtlInline::Clamp(
            RPGolUtlInline::Map(75.0f, 100.0f, RPGolGlobal::MAX_POWER, 1.0f,
                                power),
            75.0f, 100.0f);
        if (mFrame > frame) {
            finish = TRUE;
        }
        if (mSide == EMove_Stop) {
            finish = TRUE;
        }

        RPGolBall* pBall = RPGolBallManager::GetInstance()->GetCurrentBall();
        if (pBall->mIsMoving) {
            const RPGolVec3& rPos = pBall->GetPos();
            const RPGolVec3& rPin =
                RPGolFieldManager::GetInstance()->GetPinPos();
            if (rPos.y < rPin.y &&
                IsNearXZ(rPos, rPin, RPGolCup::GetRadius())) {
                finish = TRUE;
            }
        }

        if (finish) {
            mFrame = 0;
            mPhase = EPhase_Follow;
            mShotPower = mPower;
        }
        break;
    }
    case EPhase_Follow:
        // "Nice shot" for a tee shot with the wood at 90 to 100 percent, but
        // not on a par 3
        mFrame++;
        if (mFrame == 1 && IsStrokeMode() && !IsParThree() &&
            GetPlayer()->mGroundAttr == RPGolKColManager::EAttribute_Tee &&
            RPGolClubManager::GetInstance()->GetClubType() ==
                RPGolClubManager::EClub_WD &&
            RPGolBallManager::GetInstance()->GetCurrentBall()->mIsMoving) {
            f32 power = GetShotPower(FALSE);
            if (0.9f < power && power < 1.0f) {
                RP_GET_INSTANCE(RPSndAudioMgr)->startSystemSe(
                    static_cast<u32>(VOICE_TR_Nice_Shot));
            }
        }
        // A practice swing goes back to the ball
        if (mFrame > FOLLOW_TIME && !mHasHit) {
            mPhase = EPhase_Return;
            mAngleSpeed = 0.0f;
        }
        break;
    }

    // Pose, and the change of the phase
    CalcRate();
    *pRate = RPGolUtlInline::Map(mStartOutRate, 1.0f, mStartRate, 1.0f, mRate);
    if (mPhase == EPhase_Down && *pRate > mImpactRate) {
        mPhase = EPhase_Impact;
        mFrame = 0;
        shot = TRUE;
    }
    if (mPhase == EPhase_Return) {
        mStartRate = mRate;
        mStartOutRate = *pRate;
    }

    // Excess power. The side is random: it depends on the sample in which the
    // power passes the limit.
    f32 limit = RPGolClubManager::GetPowerLimit();
    f32 power = GetShotPower(FALSE);
    if (power > limit) {
        mOverPower = RPGolClubManager::GetInstance()->GetClub()->CalcOverPower(
            limit, power, attr);
        mOverPower = mOverPower > sOverMax ? sOverMax : mOverPower;
        if (mOverSide == ESide_None) {
            int side = ESide_Right;
            if (mFrame & 1) {
                side = ESide_Left;
            }
            mOverSide = side;
        }
    } else {
        mOverSide = ESide_None;
        mOverPower = 0.0f;
    }

    CalcGauge();
    return shot;
}

/**
 * @brief Starts a sound that can also play on the current player's Wii Remote
 */
static inline void StartRemoteSe(unsigned int id) {
    u32 remote = 1 << GetPlayer()->mChannel;
    RP_GET_INSTANCE(RPSndAudioMgr)->startSystemSeWithRemote(id, remote);
}

/**
 * @brief Moves the gauge toward the power of the swing
 * @details Excess power makes the gauge bend from side to side, except with the
 * putter. After a hit this wave slows down, and stops with the gauge bent to
 * the side of the shot.
 */
void RPGolSwing::CalcGauge() {
    f32 power = GetShotPower(FALSE);
    if (power > 1.0f) {
        power = RPGolUtlInline::Map(1.03f, 1.25f, 1.0f, 1.25f, power);
    }

    f32 prev = mGauge;
    f32 min = IsPutter() ? 0.1f : 0.08f;
    mGauge = Approach(mGauge, power, power <= min ? 0.01f : 0.05f);

    f32 limit = RPGolClubManager::GetPowerLimit();
    f32 over = mGauge >= limit ? mOverPower : 0.0f;
    if (over > 0.0f) {
        if (over > 1.0f) {
            over =
                RPGolUtlInline::MapClamp(1.0f, 1.5f, 1.0f, sOverMax, over);
        } else {
            over = RPGolUtlInline::MapClamp(0.15f, 1.0f, 0.0f, 1.0f, over);
        }
    }

    // Sound, rumble and other bars when the gauge passes the limit
    f32 prevOver = mGaugeOver;
    mGaugeOver = Approach(mGaugeOver, over, 0.1f);
    if ((prevOver == 0.0f && mGaugeOver > 0.0f) ||
        (prev < limit && mGauge >= limit)) {
        StartRemoteSe(SE_TR_SwingOver);
        StartRemoteSe(SE_TR_SwingOver_TVSP);
        RPGolClubManager::GetInstance()->StartOverRumble();
        SetBarFrames(1.0f);
    }

    if (!IsPutter()) {
        mGauge = mGauge > 1.0f ? 1.0f : mGauge;
    }

    // Wave of the gauge
    if (mGauge >= 0.75f * limit) {
        f32 step = Lerp(0.03f, 0.1f, mGaugeOver);
        step = step > 0.1f ? 0.1f : step;
        if (mHasHit) {
            if (mOverSide == ESide_None) {
                mGaugeWave = 0.0f;
            } else if (Abs(mWavePhase) < 3.5f * NW4R_MATH_PI) {
                step *= RPGolUtlInline::MapBiasClamp(
                    0.85f, 0.05f, 1.0f, 3.5f * NW4R_MATH_PI, 0.0f,
                    Abs(mWavePhase));
                if (mOverSide == ESide_Left) {
                    mWavePhase += step;
                } else {
                    mWavePhase -= step;
                }
            }
        } else {
            mWavePhase += step;
        }

        mGaugeWave = nw4r::math::SinRad(mWavePhase);
        mGaugeBend =
            5.0f * (mGaugeOver * RPGolMathTrig::Bias(0.55f, mGaugeWave));
    }

    if (mGauge < 0.5f * limit && mGauge > prev) {
        SetBarFrames(0.0f);
    }
}

/**
 * @brief Moves the club back to the ball after a practice swing
 *
 * @param[out] pRate Place in the swing animation (0-1)
 */
void RPGolSwing::CalcReturn(f32* pRate) {
    f32 speed = 0.008f * mAngle;
    speed = speed > 0.005f ? 0.005f : speed;
    mAngleSpeed -= speed;
    mAngleSpeed *= 0.9f;
    mAngle += mAngleSpeed;
    CalcRate();
    *pRate =
        RPGolUtlInline::Map(mStartOutRate, 0.5f, mStartRate, 0.5f, mRate);
    ResetSpeed();

    f32 end = IsPutter() ? NW4R_MATH_DEG_TO_RAD(0.1f)
                         : NW4R_MATH_DEG_TO_RAD(2.0f);
    if (mAngle < end) {
        mPhase = EPhase_Ready;
        ResetShot();
    }
    CalcGaugeEnd();
}

/**
 * @brief Gets how much the angle and the pull of the controller slow a swing
 */
static inline f32 GetSlowRate(f32 pull, f32 angle) {
    return 1.0f + RPGolUtlInline::MapBias(0.8f, 0.0f, 6.0f, 0.0f, 2.0f, pull) +
           4.0f * angle;
}

/**
 * @brief Lets a growing acceleration to the side (X) push the club back
 *
 * @param rAccel Acceleration, mirrored for a left-handed player
 */
void RPGolSwing::CalcUpSwing(const RPGolVec3& rAccel) {
    f32 diff = rAccel.x - mPrevAccelX;
    if (diff > 0.0f && rAccel.x > 0.0f) {
        f32 angle = Abs(mAngle);
        mAngleAccel +=
            diff * mSideScale / GetSlowRate(Abs(rAccel.z - 1.0f), angle);
    }
    mPrevAccelX = rAccel.x;
}

/**
 * @brief Gets the shot power in the current phase
 * @details In the down swing it is the result for a swing power of 0.
 *
 * @param assist Whether to apply the assist of RPGolClubManager. After the club
 * has hit the ball it always applies.
 */
f32 RPGolSwing::GetShotPower(BOOL assist) const {
    f32 power = 0.0f;
    switch (mPhase) {
    case EPhase_Down:
        power = 0.0f;
        break;
    case EPhase_Impact:
        power = mPower;
        break;
    case EPhase_Follow:
        power = mShotPower;
        break;
    default:
        power = mShotPower;
        break;
    }

    u16 attr = GetPlayer()->mGroundAttr;
    if (assist || mHasHit) {
        return RPGolClubManager::GetInstance()->AssistPower(power, attr);
    } else {
        return RPGolClubManager::GetInstance()->ToShotPower(power, attr);
    }
}

/**
 * @brief Removes the part of a vector along a direction
 *
 * @return Length of the part along the direction
 */
static inline f32 Split(const RPGolVec3& rVec, const RPGolVec3& rDir,
                        RPGolVec3* pAcross) {
    f32 dot = nw4r::math::VEC3Dot(&rVec, &rDir);
    nw4r::math::VEC3Scale(pAcross, &rDir, dot);
    nw4r::math::VEC3Sub(pAcross, &rVec, pAcross);
    return dot;
}

/**
 * @brief Filters the acceleration along the swing (mFilter)
 * @details The value along mSwingDir is weighted with the change of the other
 * parts, so a controller at rest has no effect. The positive and the negative
 * values add up in two falling sums. Each sum makes the other one grow less.
 *
 * @param rAccel Acceleration, mirrored for a left-handed player
 */
void RPGolSwing::CalcAccel(const RPGolVec3& rAccel) {
    AccelFilter& rFilter = mFilter;
    f32& rPrevLen = rFilter.prevAcross;
    f32& rUp = rFilter.up;
    f32& rDown = rFilter.down;
    f32& rOut = rFilter.out;

    RPGolVec3 across;
    f32 value = -Split(RPGolVec3(rAccel.x, rAccel.y, 0.0f), mSwingDir, &across);
    f32 len = nw4r::math::VEC3Len(&across);

    value += 0.70710677f;
    f32 lenDiff = len - rPrevLen;
    f32 zDiff = rAccel.z - rFilter.prevZ;
    rFilter.prevZ = rAccel.z;
    rPrevLen = len;
    BOOL isUp = value > 0.0f;

    RPGolVec2 diff(zDiff, 2.2f * lenDiff);
    f32 speed = nw4r::math::FSqrt(diff.LenSq());
    value *= RPGolTreeClamp(
        RPGolUtlInline::MapBias(0.5f, 0.0f, 0.2f, 0.0f, 0.2f, speed), 0.0f,
        0.2f);

    rUp *= 0.97f;
    rDown *= 0.95f;
    if (isUp) {
        rUp += value /
               (1.0f + RPGolTreeClamp(
                           RPGolUtlInline::MapBias(0.4f, 0.0f, 10.0f, 0.0f,
                                                   1.0f, -rDown),
                           0.0f, 10.0f));
    } else {
        f32 rate = 1.0f + RPGolTreeClamp(
                              RPGolUtlInline::MapBias(0.6f, 0.0f, 20.0f, 0.0f,
                                                      1.0f, rUp),
                              0.0f, 20.0f);
        rate *= RPGolTreeClamp(RPGolUtlInline::MapBias(0.1f, 0.03f, 1.0f, 0.0f,
                                                       mAngleHalf, Abs(mAngle)),
                               0.03f, 1.0f);
        rDown += value / rate;
        rDown = rDown < -12.0f ? -12.0f : rDown;
    }

    f32 sum = rUp + rDown;
    f32 rate = RPGolTreeClamp(
        RPGolUtlInline::MapBias(0.3f, 0.0f, 1.0f, 0.0f, 1.0f, Abs(sum)), 0.0f,
        1.0f);
    f32 sign = sum > 0.0f ? 1.0f : -1.0f;
    rate = sign * rate;
    rOut *= 0.9f;
    rOut += 0.1f * rate;
}

void RPGolSwing::OnChangeClub() {
    ResetAll();
}

/**
 * @brief Puts the club to the ball, for a new shot or another club
 */
inline void RPGolSwing::ResetAll() {
    InitParam();
    ResetSpeed();
    mPhase = EPhase_Ready;
    mFilter.prevZ = mFilter.prevAcross = mFilter.up = mFilter.down =
        mFilter.out = 0.0f;
    mAngle = 0.0f;
    mRate = 0.0f;
    mGravity.Set(0.0f, 0.0f, 0.0f);
    mPostureAngle = 0.0f;
    mAccelDiff = 0.0f;
    mMaxAccelDiff = 0.0f;
    mSwingDir.Set(0.0f, 0.0f, 0.0f);
    mAngleAccel = 0.0f;
    mAngleSpeed = 0.0f;
    ResetShot();
    SetBarFrames(0.0f);
    mHasHit = false;
    mAngle = 0.0f;
    mGauge = 0.0f;
}

void RPGolSwing::CreateEffect() {
    spDiaEffect = new RPSysEffect("Gol_powerbar_dia", 2, 0);
    spDotEffect = new RPSysEffect("Gol_powerbar_dot", 2, 0);
}

/**
 * @brief Loads the models of the gauge
 */
void RPGolSwing::LoadResource() {
    RPGrpHandle handle = RPGolResourceManager::createModel(
        "G3D/glf_bar_tex.brres", RPGolResourceManager::EArchive_GameCommon);
    const char* pName = "golf_powerbar_tex01";
    for (int i = 0; i < BAR_NUM; i++) {
        sBarModels[i].Construct(handle, pName, 1, 2, 1, 0, 0, 1);
        sBarModels[i].RegistAnim(handle, RPGrpModelAnm::Anm_TexPat, pName,
                                 true);
        sBarModels[i].GetModel()->SetPriorityXlu(PRIORITY_BAR);
    }

    handle = RPGolResourceManager::createModel(
        "G3D/glf_bar_tex_bg.brres", RPGolResourceManager::EArchive_GameCommon);
    sOverModel.Construct(handle, "golf_powerbar_tex01bg", 1, 2, 1, 0x108, 0, 1);
    sRangeModel.Construct(handle, "golf_powerbar_tex01bg", 1, 2, 1, 0x108, 0,
                          1);
    sOverModel.GetModel()->SetPriorityXlu(PRIORITY_OVER);
    sRangeModel.GetModel()->SetPriorityXlu(PRIORITY_RANGE);
    GXColorS10 color = {160, 160, 160, 60};
    sOverModel.SetTevColor(0, color);

    handle = RPGolResourceManager::createModel(
        "G3D/glf_bar_frame.brres", RPGolResourceManager::EArchive_GameCommon);
    sFrameModel.Construct(handle, "golf_powerbar_tex01frame", 1, 2, 1, 0, 0, 1);
    sFrameModel.RegistAnim(handle, RPGrpModelAnm::Anm_TexPat,
                           "golf_powerbar_tex01frame", true);
    sFrameModel.GetModel()->SetPriorityXlu(PRIORITY_FRAME);
}

void RPGolSwing::StartEffect() {
    spDiaEffect->create();
    spDotEffect->create();
}

/**
 * @brief Restarts the blinking effect in the next CalcModel
 */
void RPGolSwing::RestartEffect() {
    sIsRestartEffect = true;
}

void RPGolSwing::KillEffect() {
    spDiaEffect->forceKill();
    spDotEffect->forceKill();
    spDiaEffect->update();
    spDotEffect->update();
}

static inline void CalcModelMtx(RPGolModel& rModel,
                                const nw4r::math::MTX34& rMtx) {
    rModel.SetMtx(rMtx);
    rModel.UpdateMtx();
    rModel.Calc();
}

/**
 * @brief Updates the models and the effects of the gauge
 */
void RPGolSwing::CalcModel() {
    nw4r::math::MTX34 bars[BAR_NUM];
    nw4r::math::MTX34 frameMtx;
    nw4r::math::MTX34 rangeMtx;
    nw4r::math::MTX34 overMtx;
    MakeGauge(bars, &frameMtx, &rangeMtx, &overMtx);

    for (int i = 0; i < BAR_NUM; i++) {
        CalcModelMtx(sBarModels[i], bars[i]);
    }

    if (sIsRestartEffect) {
        sIsRestartEffect = false;
        spDiaEffect->forceKill();
        spDiaEffect->create();
    }
    spDiaEffect->setMtx(frameMtx);
    spDotEffect->setMtx(frameMtx);
    spDiaEffect->update();
    spDotEffect->update();

    CalcModelMtx(sOverModel, overMtx);
    CalcModelMtx(sRangeModel, rangeMtx);

    f32 limit = RPGolClubManager::GetPowerLimit();
    f32 offset = 0.5f;
    if (mIsLeft) {
        offset = GetPlayer()->IsOnGreen() ? 0.2f : 0.1f;
    }
    frameMtx._03 += offset;
    frameMtx._13 += 0.8f;

    // The frame has a picture for each quarter of the power limit
    int frame;
    if (limit > 0.875f) {
        frame = 0;
    } else if (limit > 0.625f) {
        frame = 1;
    } else if (limit > 0.375f) {
        frame = 2;
    } else if (limit > 0.125f) {
        frame = 3;
    } else {
        frame = 4;
    }
    sFrameModel.GetModel()->GetModelAnm()->SetFrame(RPGrpModelAnm::Anm_TexPat,
                                                    0, frame);
    CalcModelMtx(sFrameModel, frameMtx);
}

static inline f32 StepUp(f32 x, f32 step, f32 max) {
    f32 next = x + step;
    return next > max ? max : next;
}

static inline f32 StepDown(f32 x, f32 step, f32 min) {
    f32 next = x - step;
    return next < min ? min : next;
}

/**
 * @brief Makes a matrix that puts a model at (x0, y0)
 * @details One unit of the model gets the size of the rectangle up to (x1, y1).
 */
static inline void MakeQuad(EGG::Screen* pScreen, nw4r::math::MTX34* pMtx,
                            f32 x0, f32 y0, f32 x1, f32 y1) {
    pScreen->CalcMatrixForDrawQuad(pMtx, x0, y0, nw4r::math::FAbs(x1 - x0),
                                   nw4r::math::FAbs(y1 - y0));
}

/**
 * @brief Makes the matrices of the parts of the gauge, in pixels
 * @details The gauge is at the left edge of the screen, or at the right edge
 * for a left-handed player. In the high view of the shot camera it is closer to
 * the middle, except in a 4:3 picture when the player is not on the green.
 *
 * @param[out] pBars Matrices of the BAR_NUM bars
 * @param[out] pFrame Matrix of the frame, also for the effects
 * @param[out] pRange Matrix of the background up to the power limit
 * @param[out] pOver Matrix of the background above the power limit
 */
void RPGolSwing::MakeGauge(nw4r::math::MTX34* pBars, nw4r::math::MTX34* pFrame,
                           nw4r::math::MTX34* pRange,
                           nw4r::math::MTX34* pOver) {
    // Place for the low view and for the other cameras
    BOOL shot = RPGolCameraManager::IsShot();
    bool wide = EGG::Screen::GetTVMode() == EGG::Screen::TV_MODE_WIDE;
    f32 x = wide ? (mIsLeft ? 60.3f : 51.3f) : 51.5f;
    f32 width = wide ? (mIsLeft ? 831.85f : 832.0f) : 608.0f;
    if (mIsLeft) {
        x = width - x;
    }

    if (shot) {
        f32 rate = RPGolCameraManager::GetShotLowRate();
        f32 highX;
        if (GetPlayer()->IsOnGreen()) {
            highX = wide ? (mIsLeft ? 251.4f : 251.6f) : 140.0f;
        } else {
            highX = wide ? 196.0f : 51.5f;
        }
        if (mIsLeft) {
            highX = width - highX;
        }
        mGaugeX = highX + rate * (x - highX);
    } else if (mIsLeft) {
        mGaugeX = StepUp(mGaugeX, 6.0f, x);
    } else {
        mGaugeX = StepDown(mGaugeX, 6.0f, x);
    }

    // Size of the gauge, and how much each bar moves to the side
    f32 left = mGaugeX - 8.3f;
    f32 right = 8.3f + mGaugeX;
    f32 top = 174.0f;
    f32 bottom = 299.0f;
    f32 bend = 0.5f;
    f32 curve = Abs(mGaugeBend);
    if (curve > 1.0f) {
        curve = nw4r::math::FExp(2.0f / 9.0f * nw4r::math::FLog(curve));
    } else {
        curve = 0.0f;
    }
    f32 step = mGauge / 8.0f;

    // Frame and background. One unit is an eighth of the gauge, and the
    // negative _11 makes the models go up from their start.
    EGG::Screen* pScreen = RPGolDrawManager::GetInstance()->GetGaugeScreen();
    f32 limit = RPGolClubManager::GetPowerLimit();
    f32 center = mGaugeX;
    f32 unit = 16.0f;
    f32 frameY = bottom - unit;
    f32 frameX = 8.3f + right;
    f32 rangeY = bottom - unit * limit;
    f32 height = 7.0f * (unit * limit);
    f32 overY0 = rangeY - height;
    f32 overY1 = frameY - height;

    MakeQuad(pScreen, pFrame, center, bottom, frameX, frameY);
    pFrame->_11 = -pFrame->_11;
    MakeQuad(pScreen, pRange, center, bottom, frameX, rangeY);
    pRange->_11 = -pRange->_11;
    MakeQuad(pScreen, pOver, center, overY0, frameX, overY1);
    pOver->_11 = -pOver->_11;

    // Bars from the bottom to the top. In a bent gauge each one moves farther
    // to the side than the one below it, and leans to that side.
    left += 2.4900002f;
    right -= 2.4900002f;
    MakeQuad(pScreen, &pBars[0], left, bottom + step * (top - bottom), right,
             bottom);

    nw4r::math::MTX34* pBar = &pBars[1];
    for (int i = 1; i < BAR_NUM; i++, pBar++) {
        bend *= curve;
        if (mGaugeBend > 0.0f) {
            bend = Abs(bend);
        } else {
            bend = -Abs(bend);
        }
        left += bend;
        right += bend;
        f32 y0 = bottom + step * i * (top - bottom);
        f32 y1 = bottom + step * (i + 1) * (top - bottom);
        MakeQuad(pScreen, pBar, left, y1, right, y0);
        if (pBar->_11 > 0.0f) {
            pBar->_01 =
                2.0f * (mGauge * (-bend * mGauge)) / (step * pBar->_11);
        }
    }
}

/**
 * @brief Ends the swing
 * @details Before a swing, this clears the measured motion. A running swing
 * goes to the end of the follow-through.
 */
void RPGolSwing::Finish() {
    switch (mPhase) {
    case EPhase_Ready:
        ResetSpeed();
        ResetShot();
        break;
    case EPhase_Down:
    case EPhase_Impact:
    case EPhase_Follow:
        mPhase = EPhase_Follow;
        mFrame = FOLLOW_TIME;
        mShotPower = mPower;
        break;
    case EPhase_Return:
        break;
    }
}

/**
 * @brief Tests whether the follow-through of a shot is over
 * @details A practice swing returns to the ball instead, so this is false.
 */
BOOL RPGolSwing::IsFinish() const {
    return mPhase == EPhase_Follow && mFrame > FOLLOW_TIME;
}

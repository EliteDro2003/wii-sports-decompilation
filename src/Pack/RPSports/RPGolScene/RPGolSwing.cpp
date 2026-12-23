#include <Pack/RPSports/RPGolScene/RPGolSwing.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>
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

// TODO: This belongs to a unit that has no header yet.
extern "C" {
f32 fn_8029683C(f32 x, f32 min, f32 max); // clamp
}

const f32 RPGolSwing::MIN_POWER_PT = 0.1f;
const f32 RPGolSwing::MIN_POWER = 0.08f;
const f32 RPGolSwing::UNK_0_9 = 0.9f;

f32 RPGolSwing::sOverMax = 2.6f;

static RPGolModel sBarModels[RPGolSwing::BAR_NUM];
static RPGolModel sFillModel;
static RPGolModel sOverModel;
static RPGolModel sFrameModel;

// NOTE: The original has 0x88 bytes here that no code uses. The type is a guess.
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
 * @brief Maps a value along a bias curve, and limits it to the output range
 */
static inline f32 MapBiasClamp(f32 bias, f32 x, f32 inMin, f32 inMax,
                               f32 outMin, f32 outMax) {
    return RPGolUtlInline::Clamp(
        RPGolUtlInline::MapBias(bias, x, inMin, inMax, outMin, outMax), outMin,
        outMax);
}

/**
 * @brief Maps a value from one range to another, without a limit
 */
static inline f32 MapRange(f32 x, f32 inMin, f32 inMax, f32 outMin,
                           f32 outMax) {
    inMax -= inMin;
    if (0.0f == inMax) {
        return outMin;
    }
    return outMin + (outMax - outMin) * (x - inMin) / inMax;
}

/**
 * @brief Moves a value toward a target
 */
static inline f32 Approach(f32 value, f32 target, f32 rate) {
    return value + rate * (target - value);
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

void RPGolSwing::InitController() {
    for (int i = 0; i < 4; i++) {
        RPSysCoreController* pController = static_cast<RPSysCoreController*>(
            RPGolPlayerManager::GetInstance()->GetPlayer(i).GetController());
        pController->setExAccParam(1, 0.1f, 0.044f);
        pController->setExAccParam(2, 0.1f, 0.05f);
        pController->setExAccParam(3, 0.1f, 1.0f);
    }
}

void RPGolSwing::InitParam() {
    if (IsPutter()) {
        mAngleMax = NW4R_MATH_DEG_TO_RAD(-10.0f);
        mAngleRange = NW4R_MATH_DEG_TO_RAD(45.0f);
        mSpeedMin = 0.1f;
        unk60 = 0.1f;
        unk5C = 0.8f;
        mAngleBack = NW4R_MATH_DEG_TO_RAD(90.0f);
        unk68 = 0.5f;
        unk6C = 0.0f;
        unk70 = 0.001f;
        unk74 = 0.0016f;
        unk78 = 0.0007f;
        mSpeedMax = 0.5f;
        unk80 = -0.013f;
        unk84 = 0.388889f;
        mImpactRate = 0.46f;
    } else {
        mAngleMax = NW4R_MATH_DEG_TO_RAD(-20.0f);
        mAngleRange = NW4R_MATH_DEG_TO_RAD(270.0f);
        mSpeedMin = 0.08f;
        unk60 = 0.3f;
        unk5C = 0.4f;
        mAngleBack = NW4R_MATH_DEG_TO_RAD(270.0f);
        unk68 = 0.7f;
        unk6C = NW4R_MATH_DEG_TO_RAD(30.0f);
        unk70 = 0.005f;
        unk74 = 0.0008f;
        unk78 = 0.01f;
        mSpeedMax = 0.3f;
        unk80 = -0.003f;
        unk84 = 0.5f;
        mImpactRate = 0.5f;
    }

    mAngleHalf = 0.5f * mAngleRange;
}

void RPGolSwing::Reset(bool isLeft) {
    mIsLeft = isLeft;
    ResetAll();
}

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
    mSide = 0;
    mMaxSide = 0;
    mStopCount = 0;
    mSpeedDiff = 0.0f;
}

void RPGolSwing::ResetShot() {
    unk190 = false;
    unk19C = unk1A0 = 0.0f;
    unk1A8 = 0.0f;
    unk1BC = 0;
    unk1AC = 0.0f;
    unk1B0 = 0.0f;
    unk1B4 = 0.0f;
    unk1B8 = 0.0f;
    unkEC = 0.0f;
    mStartRate = 0.0f;
    mStartOutRate = 0.0f;
    mStartSpeed = 0.0f;
    mPowerNum = 0;
    mFrame = 0;
    mPrevAccelX = 0.0f;
    unk100 = 0.0f;
    mShotSpeed = 1.0f;
    unkF8 = 0.0f;
    mShotPower = 0.0f;
    if (IsPutter()) {
        unk194 = 0.0f;
        mAngleSpeed = 0.0f;
    }
}

void RPGolSwing::StartPractice() {
    mIsPractice = true;
    unk1B8 = 0.0f;
}

BOOL RPGolSwing::Calc(RPSysCoreController* pController, f32* pRate) {
    int i = pController->getReadLength();
    BOOL shot = FALSE;
    while (--i >= 0) {
        EGG::CoreStatus* pSmooth = pController->getExCoreStatus(1, i);
        EGG::CoreStatus* pMiddle = pController->getExCoreStatus(2, i);
        EGG::CoreStatus* pRaw = pController->getExCoreStatus(3, i);

        CalcSide(pSmooth);

        if (pMiddle->acc_value > mMaxAccel) {
            mMaxAccel = pMiddle->acc_value;
        }
        if (pMiddle->acc_value > mMaxAccel2) {
            mMaxAccel2 = pMiddle->acc_value;
        }

        mAccelSum *= 0.992f;
        mAccelSum2 *= 0.992f;
        mAccelSum += pMiddle->acc_speed;
        mAccelSum2 += pMiddle->acc_speed;
        if (mAccelSum > mMaxAccelSum) {
            mMaxAccelSum = mAccelSum;
        }
        if (mAccelSum2 > mMaxAccelSum2) {
            mMaxAccelSum2 = mAccelSum2;
        }

        f32 speed =
            mMaxAccelSum *
            (mMaxAccel *
             RPGolClubManager::GetInstance()->GetClub()->VF_0x38());
        f32 power =
            mMaxAccelSum2 *
            (mMaxAccel2 *
             RPGolClubManager::GetInstance()->GetClub()->VF_0x38());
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

// NOTE: Does not match yet. The load order inside the ring and the registers of
// the range differ.
void RPGolSwing::CalcSide(const EGG::CoreStatus* pStatus) {
    EGG::Vector3f accel = pStatus->getAccel();
    if (mIsLeft) {
        accel.x = -accel.x;
    }
    mAccels.Push(nw4r::math::VEC2(accel.x, accel.y));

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
    mSide = 0;
    if (max >= 0.15f) {
        if (max > min) {
            mSide = 2;
        }
        if (max < min) {
            mSide = 1;
        }
    }

    if (mSpeedDiff < 0.0003f) {
        int frame = RPGolUtlInline::Clamp(
            MapRange(mSpeed, 0.1f, 0.15f, 4.0f, 30.0f), 4.0f, 30.0f);
        if (++mStopCount > frame) {
            mSide = 3;
        }
    } else {
        mStopCount = 0;
    }

    if (mSide > mMaxSide) {
        mMaxSide = mSide;
    }
}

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

// NOTE: Does not match yet. The original copies mAngleRange for the last range,
// ours does not. Eleven forms of the range helper were tried.
void RPGolSwing::CalcPosture(const RPGolVec3& rAccel) {
    RPGolVec3 dir;
    mAccelDiff = Abs(1.0f - RPGolUtlVec::Normalize(rAccel, &dir));
    if (!UpdateMax(&mMaxAccelDiff, mAccelDiff)) {
        mMaxAccelDiff += 0.03f * (mAccelDiff - mMaxAccelDiff);
    }

    f32 rate = unk60 / (1.0f + RPGolUtlInline::MapBias(unk5C, mAccelDiff, 0.0f,
                                                       2.0f, 0.0f, 10.0f));
    mGravity *= 1.0f - rate;
    mGravity += static_cast<const nw4r::math::VEC3&>(dir) * rate;
    RPGolUtlVec::Normalize(mGravity, &mGravity);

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
        f32 x = MapRange(blend, 0.0f, half, 1.0f, 0.0f);
        f32 y = MapRange(blend, 0.0f, half, 0.0f, -1.0f);
        mSwingDir.Set(x, y, 0.0f);
        RPGolUtlVec::Normalize(mSwingDir, &mSwingDir);
    }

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

    f32 sum = unk6C + rad;
    f32 back = sum > 0.0f ? 0.0f : -sum;
    f32 x = MapRange(back, 0.0f, mAngleRange - unk6C, 0.0f,
                                mAngleRange);
    f32 y = MapRange(mAngleHalf, unk6C, mAngleRange, 0.0f,
                                mAngleRange);
    f32 angle2 = RPGolMathTrig::fn_802A3BF4(y / mAngleRange, x / mAngleRange);
    angle2 = -mAngleRange * angle2;
    mPostureAngle = RPGolUtlInline::Clamp(angle2, -mAngleBack, mAngleMax);
}

inline void RPGolSwing::CalcRate() {
    f32 limit = 0.8f * -mAngleRange;
    if (IsPutter() && mAngle < limit) {
        mRate = MapBiasClamp(0.2f, mAngle, -mAngleBack, limit, 0.0f,
                             0.5f * (1.0f - 0.8f));
    } else {
        mRate = RPGolUtlInline::Clamp(0.5f * (1.0f + mAngle / mAngleRange),
                                      0.0f, 1.0f);
    }
}

inline void RPGolSwing::CalcGaugeEnd() {
    unk1AC = Approach(unk1AC, 0.0f, 0.1f);
    mGauge = Approach(mGauge, 0.0f, 0.05f);
    unk1B8 += unk1AC * 0.07f + 0.03f;
    f32 sin = nw4r::math::SinRad(unk1B8);
    if (mGauge >= 0.1f) {
        unk1B0 = 5.0f * (unk1AC * RPGolMathTrig::fn_802A3CF4(0.55f, sin));
    } else {
        unk1B0 = 0.0f;
        unk1B8 = 0.0f;
    }
}

// NOTE: Does not match yet. The registers of the angle and its difference are
// swapped.
BOOL RPGolSwing::CalcStatus(const EGG::CoreStatus* pStatus, f32* pRate) {
    BOOL shot = FALSE;
    RPGolVec3 accel = pStatus->getAccel();
    if (mIsLeft) {
        accel.x = -accel.x;
    }

    CalcAccel(accel);

    f32 diff = accel.x - mPrevAccelX;
    if (diff > 0.0f && accel.x > 0.0f) {
        f32 angle = Abs(mAngle);
        f32 rate = RPGolUtlInline::MapBias(0.8f, Abs(accel.z - 1.0f), 0.0f,
                                           2.0f, 0.0f, 6.0f);
        unk194 += diff * unk80 / (1.0f + rate + 4.0f * angle);
    }
    mPrevAccelX = accel.x;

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
    case EPhase_Return: {
        f32 speed = 0.008f * mAngle;
        speed = speed > 0.005f ? 0.005f : speed;
        mAngleSpeed -= speed;
        mAngleSpeed *= 0.9f;
        mAngle += mAngleSpeed;
        CalcRate();
        *pRate = MapRange(mRate, mStartRate, 0.5f, mStartOutRate,
                                     0.5f);
        ResetSpeed();

        f32 end = IsPutter() ? NW4R_MATH_DEG_TO_RAD(0.1f)
                             : NW4R_MATH_DEG_TO_RAD(2.0f);
        if (mAngle < end) {
            mPhase = EPhase_Ready;
            ResetShot();
        }
        CalcGaugeEnd();
        break;
    }
    }

    if (IsPutter()) {
        if (*pRate < unk84) {
            *pRate = MapBiasClamp(unk68, *pRate, 0.0f, unk84, 0.0f, unk84);
        } else {
            *pRate = MapBiasClamp(0.2f, *pRate, unk84, 0.6f, unk84, 1.0f);
        }
    }
    return shot;
}

// NOTE: Does not match yet. Registers after the clamp of mAngleSpeed and in the
// final blend differ.
void RPGolSwing::CalcReady(f32* pRate) {
    u16 attr = GetPlayer()->mGroundAttr;

    if (unk190) {
        if (unkBC > -unk70) {
            unk190 = false;
            unk1A0 = 0.0f;
        } else {
            f32 rate;
            if (mSpeed < 0.1f) {
                rate = 0.0f;
            } else {
                rate = MapBiasClamp(0.95f, mSpeed, 0.1f, 0.15f, 0.95f, 0.99f);
            }
            mMaxAccel *= rate;
            mSpeed *= rate;
            mAccelSum *= rate;
            mMaxAccelSum *= rate;
        }
    } else if (unkBC < -unk70) {
        unk190 = true;
        unk19C = 1.0f;
        unk194 = 0.0f;
    }

    if (unk190) {
        f32 diff = unkB8 - unk1A0;
        if (diff < 0.0f) {
            unk1A0 = unkB8;
            unk194 += unk74 * (diff * RPGolUtlInline::MapBias(
                                          0.75f, Abs(unk194), 0.0f, 0.002f,
                                          1.0f, 0.05f));
        }
    }

    mAngleSpeed += unk194;
    mAngleSpeed = RPGolUtlInline::Clamp(mAngleSpeed, -0.06f, 0.12f);
    unk194 *= 0.99f;
    unk19C *= RPGolUtlInline::Clamp(mAccelDiff * (0.999f - 0.99f) + 0.99f,
                                    0.99f, 0.999f);

    f32 rate = 0.006f * RPGolMathTrig::fn_802A3CF4(0.3f, 1.0f - unk19C);
    mAngleSpeed = (rate * (mPostureAngle - mAngle) + mAngleSpeed) *
                  (unk19C * (0.99f - 0.9f) + 0.9f);
    if (mAngle + mAngleSpeed < mAngleMax || mAngleSpeed < 0.0f) {
        mAngle += mAngleSpeed;
    }

    CheckShot(attr);
    if (mSide == 3) {
        ResetSpeed();
    }

    CalcRate();
    if (IsPutter()) {
        *pRate = mRate;
    } else if (mRate < unk84) {
        *pRate = RPGolUtlInline::MapBias(unk68, mRate, 0.0f, unk84, 0.0f,
                                         unk84);
    } else {
        *pRate = RPGolUtlInline::MapBias(1.0f - unk68, mRate, unk84, 1.0f,
                                         unk84, 1.0f);
    }

    if (mPhase == EPhase_Down) {
        mStartRate = mRate;
        mStartOutRate = *pRate;
    }
    CalcGaugeEnd();
}

// NOTE: Does not match yet. The original loads mSpeedMin and mSpeedMax later.
// Tried locals for each argument and five forms of the biased range helper.
void RPGolSwing::CheckShot(u16 attr) {
    if (!UpdateMax(&unkEC, Abs(mAngle))) {
        unkEC *= 0.99f;
    }

    f32 angle = unkEC;
    f32 speed = MapBiasClamp(0.4f, angle, Abs(mAngleMax), mAngleRange,
                             mSpeedMin, mSpeedMax);
    if (!UpdateMax(&mShotSpeed, speed)) {
        mShotSpeed = Approach(mShotSpeed, speed, unkF8);
    }

    f32 rate = MapBiasClamp(0.1f, mMaxAccelDiff, 0.5f, 0.0f, 0.0001f, unk78);
    if (IsPutter() &&
        RPGolClubManager::GetInstance()->GetBestSwingPower(attr) > mShotSpeed) {
        rate = 0.00001f;
    }
    unkF8 = Approach(unkF8, 1.0f, rate);

    if (mSpeed > mShotSpeed) {
        mPhase = EPhase_Down;
        mStartSpeed = mSpeed;
        mGauge = 0.0f;
        RPGolClubManager::GetInstance()->StartPracticeSound(mPower, attr);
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

// NOTE: Does not match yet. The original loads MAX_POWER into another register,
// and mRate and mStartRate swap registers. Tried other range helpers and extra
// locals.
BOOL RPGolSwing::CalcShot(f32* pRate) {
    u16 attr = GetPlayer()->mGroundAttr;
    BOOL shot = FALSE;

    f32 range = mAngleRange - NW4R_MATH_DEG_TO_RAD(40.0f);
    f32 end = range * RPGolUtlInline::Clamp(GetShotPower(FALSE), 0.0f, 1.0f);
    mAngleSpeed += 0.005f * (end - mAngle);
    mAngleSpeed *= 0.92f;
    mAngle += mAngleSpeed;

    switch (mPhase) {
    case EPhase_Down:
        break;
    case EPhase_Impact: {
        BOOL finish = FALSE;
        if (mFrame % 5 == 0) {
            mPowers[mPowerNum++] = mPower;
        }
        mFrame++;

        f32 power = GetShotPower(FALSE);
        int frame = RPGolUtlInline::Clamp(
            MapRange(power, RPGolGlobal::MAX_POWER,
                                1.0f, 75.0f, 100.0f),
            75.0f, 100.0f);
        if (mFrame > frame) {
            finish = TRUE;
        }
        if (mSide == 3) {
            finish = TRUE;
        }

        RPGolBall* pBall = RPGolBallManager::GetInstance()->GetCurrentBall();
        if (pBall->mIsMoving) {
            const RPGolVec3& rPos = pBall->GetPos();
            const RPGolVec3& rPin =
                RPGolFieldManager::GetInstance()->GetPinPos();
            if (rPos.y < rPin.y &&
                IsNearXZ(rPos, rPin, RPGolCup::fn_802B7448())) {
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
        mFrame++;
        if (mFrame == 1 && IsStrokeMode() && !IsParThree() &&
            GetPlayer()->mGroundAttr == RPGolKColManager::EAttribute_Tee &&
            RPGolClubManager::GetInstance()->GetClubType() ==
                RPGolClubManager::EClub_WD &&
            RPGolBallManager::GetInstance()->GetCurrentBall()->mIsMoving) {
            f32 power = GetShotPower(FALSE);
            if (0.9f < power && power < 1.0f) {
                RP_GET_INSTANCE(RPSndAudioMgr)->startSystemSe(0x7E);
            }
        }
        if (mFrame > 70 && !mIsPractice) {
            mPhase = EPhase_Return;
            mAngleSpeed = 0.0f;
        }
        break;
    }

    CalcRate();
    *pRate = MapRange(mRate, mStartRate, 1.0f, mStartOutRate, 1.0f);
    if (mPhase == EPhase_Down && *pRate > mImpactRate) {
        mPhase = EPhase_Impact;
        mFrame = 0;
        shot = TRUE;
    }
    if (mPhase == EPhase_Return) {
        mStartRate = mRate;
        mStartOutRate = *pRate;
    }

    f32 limit = RPGolClubManager::GetPowerLimit();
    f32 power = GetShotPower(FALSE);
    if (power > limit) {
        unk1A8 = RPGolClubManager::GetInstance()->GetClub()->VF_0x14(limit, power,
                                                                     attr);
        unk1A8 = unk1A8 > sOverMax ? sOverMax : unk1A8;
        if (unk1BC == 0) {
            int side = 2;
            if (mFrame & 1) {
                side = 1;
            }
            unk1BC = side;
        }
    } else {
        unk1BC = 0;
        unk1A8 = 0.0f;
    }

    CalcGauge();
    return shot;
}

static inline void StartRemoteSe(unsigned int id) {
    u32 remote = 1 << GetPlayer()->mChannel;
    RP_GET_INSTANCE(RPSndAudioMgr)->startSystemSeWithRemote(id, remote);
}

// NOTE: Does not match yet. Registers of the last gauge value and the load
// order of mGauge differ. All forms of the range helper were tried.
void RPGolSwing::CalcGauge() {
    f32 power = GetShotPower(FALSE);
    if (power > 1.0f) {
        power = RPGolUtlInline::Map(power, 1.0f, 1.25f, 1.03f, 1.25f);
    }

    f32 prev = mGauge;
    mGauge = Approach(mGauge, power,
                      power <= (IsPutter() ? 0.1f : 0.08f) ? 0.01f : 0.05f);

    f32 limit = RPGolClubManager::GetPowerLimit();
    f32 over = mGauge >= limit ? unk1A8 : 0.0f;
    if (over > 0.0f) {
        if (over > 1.0f) {
            over = RPGolUtlInline::Clamp(
                RPGolUtlInline::Map(over, 1.0f, sOverMax, 1.0f, 1.5f), 1.0f,
                1.5f);
        } else {
            over = RPGolUtlInline::Clamp(
                RPGolUtlInline::Map(over, 0.0f, 1.0f, 0.15f, 1.0f), 0.15f,
                1.0f);
        }
    }

    f32 prevOver = unk1AC;
    unk1AC = Approach(unk1AC, over, 0.1f);
    if ((prevOver == 0.0f && unk1AC > 0.0f) ||
        (prev < limit && mGauge >= limit)) {
        StartRemoteSe(0x27);
        StartRemoteSe(0x28);
        RPGolClubManager::GetInstance()->StartOverRumble();
        SetBarFrames(1.0f);
    }

    if (!IsPutter()) {
        mGauge = mGauge > 1.0f ? 1.0f : mGauge;
    }

    if (mGauge >= 0.75f * limit) {
        f32 step = unk1AC * 0.07f + 0.03f;
        step = step > 0.1f ? 0.1f : step;
        if (mIsPractice) {
            if (unk1BC == 0) {
                unk1B4 = 0.0f;
            } else if (Abs(unk1B8) < 3.5f * NW4R_MATH_PI) {
                step *= MapBiasClamp(0.85f, Abs(unk1B8), 3.5f * NW4R_MATH_PI,
                                     0.0f, 0.05f, 1.0f);
                if (unk1BC == 1) {
                    unk1B8 += step;
                } else {
                    unk1B8 -= step;
                }
            }
        } else {
            unk1B8 += step;
        }

        unk1B4 = nw4r::math::SinRad(unk1B8);
        unk1B0 = 5.0f * (unk1AC * RPGolMathTrig::fn_802A3CF4(0.55f, unk1B4));
    }

    if (mGauge < 0.5f * limit && mGauge > prev) {
        SetBarFrames(0.0f);
    }
}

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
    if (assist || mIsPractice) {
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

// NOTE: Does not match yet. The original keeps the addresses of the four
// filters in registers. References, pointers and an inline with pointer
// arguments all fold them.
void RPGolSwing::CalcAccel(const RPGolVec3& rAccel) {
    f32& rPrevLen = unkB0;
    f32& rUp = unkB4;
    f32& rDown = unkB8;
    f32& rOut = unkBC;

    RPGolVec3 across;
    f32 value = -Split(RPGolVec3(rAccel.x, rAccel.y, 0.0f), mSwingDir, &across);
    f32 len = nw4r::math::VEC3Len(&across);

    value += 0.70710677f;
    f32 lenDiff = len - rPrevLen;
    f32 zDiff = rAccel.z - unkAC;
    unkAC = rAccel.z;
    rPrevLen = len;
    BOOL isUp = value > 0.0f;

    RPGolVec2 diff(zDiff, 2.2f * lenDiff);
    f32 speed = nw4r::math::FSqrt(diff.LenSq());
    value *= fn_8029683C(
        RPGolUtlInline::MapBias(0.5f, speed, 0.0f, 0.2f, 0.0f, 0.2f), 0.0f,
        0.2f);

    rUp *= 0.97f;
    rDown *= 0.95f;
    if (isUp) {
        rUp += value / (1.0f + fn_8029683C(RPGolUtlInline::MapBias(
                                               0.4f, -rDown, 0.0f, 1.0f, 0.0f,
                                               10.0f),
                                           0.0f, 10.0f));
    } else {
        f32 rate = 1.0f + fn_8029683C(RPGolUtlInline::MapBias(0.6f, rUp, 0.0f,
                                                              1.0f, 0.0f,
                                                              20.0f),
                                      0.0f, 20.0f);
        rate *= fn_8029683C(RPGolUtlInline::MapBias(0.1f, Abs(mAngle), 0.0f,
                                                    mAngleHalf, 0.03f, 1.0f),
                            0.03f, 1.0f);
        rDown += value / rate;
        rDown = rDown < -12.0f ? -12.0f : rDown;
    }

    f32 sum = rUp + rDown;
    f32 rate = fn_8029683C(
        RPGolUtlInline::MapBias(0.3f, Abs(sum), 0.0f, 1.0f, 0.0f, 1.0f), 0.0f,
        1.0f);
    rate *= sum > 0.0f ? 1.0f : -1.0f;
    rOut = rOut * 0.9f + 0.1f * rate;
}

void RPGolSwing::OnChangeClub() {
    ResetAll();
}

inline void RPGolSwing::ResetAll() {
    InitParam();
    ResetSpeed();
    mPhase = EPhase_Ready;
    unkAC = unkB0 = unkB4 = unkB8 = unkBC = 0.0f;
    mAngle = 0.0f;
    mRate = 0.0f;
    mGravity.Set(0.0f, 0.0f, 0.0f);
    mPostureAngle = 0.0f;
    mAccelDiff = 0.0f;
    mMaxAccelDiff = 0.0f;
    mSwingDir.Set(0.0f, 0.0f, 0.0f);
    unk194 = 0.0f;
    mAngleSpeed = 0.0f;
    ResetShot();
    SetBarFrames(0.0f);
    mIsPractice = false;
    mAngle = 0.0f;
    mGauge = 0.0f;
}

void RPGolSwing::CreateEffect() {
    spDiaEffect = new RPSysEffect("Gol_powerbar_dia", 2, 0);
    spDotEffect = new RPSysEffect("Gol_powerbar_dot", 2, 0);
}

void RPGolSwing::LoadResource() {
    RPGrpHandle handle = RPGolResourceManager::createModel(
        "G3D/glf_bar_tex.brres", RPGolResourceManager::EArchive_GameCommon);
    const char* pName = "golf_powerbar_tex01";
    for (int i = 0; i < BAR_NUM; i++) {
        sBarModels[i].Construct(handle, pName, 1, 2, 1, 0, 0, 1);
        sBarModels[i].RegistAnim(handle, RPGrpModelAnm::Anm_TexPat, pName,
                                 true);
        sBarModels[i].GetModel()->SetUnk4(3);
    }

    handle = RPGolResourceManager::createModel(
        "G3D/glf_bar_tex_bg.brres", RPGolResourceManager::EArchive_GameCommon);
    sFillModel.Construct(handle, "golf_powerbar_tex01bg", 1, 2, 1, 0x108, 0, 1);
    sOverModel.Construct(handle, "golf_powerbar_tex01bg", 1, 2, 1, 0x108, 0, 1);
    sFillModel.GetModel()->SetUnk4(0);
    sOverModel.GetModel()->SetUnk4(1);
    GXColorS10 color = {160, 160, 160, 60};
    sFillModel.SetTevColor(0, color);

    handle = RPGolResourceManager::createModel(
        "G3D/glf_bar_frame.brres", RPGolResourceManager::EArchive_GameCommon);
    sFrameModel.Construct(handle, "golf_powerbar_tex01frame", 1, 2, 1, 0, 0, 1);
    sFrameModel.RegistAnim(handle, RPGrpModelAnm::Anm_TexPat,
                           "golf_powerbar_tex01frame", true);
    sFrameModel.GetModel()->SetUnk4(2);
}

void RPGolSwing::StartEffect() {
    spDiaEffect->create();
    spDotEffect->create();
}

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

void RPGolSwing::CalcModel() {
    nw4r::math::MTX34 bars[BAR_NUM];
    nw4r::math::MTX34 frameMtx;
    nw4r::math::MTX34 overMtx;
    nw4r::math::MTX34 fillMtx;
    MakeGauge(bars, &frameMtx, &overMtx, &fillMtx);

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

    CalcModelMtx(sFillModel, fillMtx);
    CalcModelMtx(sOverModel, overMtx);

    f32 limit = RPGolClubManager::GetPowerLimit();
    f32 offset = 0.5f;
    if (mIsLeft) {
        offset = GetPlayer()->IsOnGreen() ? 0.2f : 0.1f;
    }
    frameMtx._03 += offset;
    frameMtx._13 += 0.8f;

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

static inline void MakeQuad(EGG::Screen* pScreen, nw4r::math::MTX34* pMtx,
                            f32 x0, f32 y0, f32 x1, f32 y1) {
    pScreen->CalcMatrixForDrawQuad(pMtx, x0, y0, nw4r::math::FAbs(x1 - x0),
                                   nw4r::math::FAbs(y1 - y0));
}

// NOTE: Does not match yet. One instruction is missing, and the registers
// differ because of it.
void RPGolSwing::MakeGauge(nw4r::math::MTX34* pBars, nw4r::math::MTX34* pFrame,
                           nw4r::math::MTX34* pOver,
                           nw4r::math::MTX34* pFill) {
    BOOL shot = RPGolCameraManager::IsShot();
    BOOL wide = EGG::Screen::GetTVMode() == EGG::Screen::TV_MODE_WIDE;
    f32 x = wide ? (mIsLeft ? 60.3f : 51.3f) : 51.5f;
    f32 width = wide ? (mIsLeft ? 831.85f : 832.0f) : 608.0f;
    if (mIsLeft) {
        x = width - x;
    }

    if (shot) {
        f32 rate = RPGolCameraManager::GetShotLowRate();
        f32 lowX;
        if (GetPlayer()->IsOnGreen()) {
            lowX = wide ? (mIsLeft ? 251.4f : 251.6f) : 140.0f;
        } else {
            lowX = wide ? 196.0f : 51.5f;
        }
        if (mIsLeft) {
            lowX = width - lowX;
        }
        mGaugeX = lowX + rate * (x - lowX);
    } else if (mIsLeft) {
        f32 next = mGaugeX + 6.0f;
        mGaugeX = next > x ? x : next;
    } else {
        f32 next = mGaugeX - 6.0f;
        mGaugeX = next < x ? x : next;
    }

    f32 left = mGaugeX - 8.3f;
    f32 right = 8.3f + mGaugeX;
    f32 top = 174.0f;
    f32 bottom = 299.0f;
    f32 bend = 0.5f;
    f32 curve = Abs(unk1B0);
    if (curve > 1.0f) {
        curve = nw4r::math::FExp(2.0f / 9.0f * nw4r::math::FLog(curve));
    } else {
        curve = 0.0f;
    }
    f32 step = mGauge * 0.125f;

    EGG::Screen* pScreen = RPGolDrawManager::GetInstance()->GetBase2Screen();
    f32 limit = RPGolClubManager::GetPowerLimit();
    f32 center = mGaugeX;
    f32 frameY = bottom - 16.0f;
    f32 frameX = 8.3f + right;
    f32 overY = bottom - 16.0f * limit;
    f32 fillY0 = overY - 7.0f * (16.0f * limit);
    f32 fillY1 = frameY - 7.0f * (16.0f * limit);

    MakeQuad(pScreen, pFrame, center, bottom, frameX, frameY);
    pFrame->_11 = -pFrame->_11;
    MakeQuad(pScreen, pOver, center, bottom, frameX, overY);
    pOver->_11 = -pOver->_11;
    MakeQuad(pScreen, pFill, center, fillY0, frameX, fillY1);
    pFill->_11 = -pFill->_11;

    left += 2.4900002f;
    right -= 2.4900002f;
    MakeQuad(pScreen, &pBars[0], left, bottom + step * (top - bottom), right,
             bottom);

    nw4r::math::MTX34* pBar = &pBars[1];
    for (int i = 1; i < BAR_NUM; i++, pBar++) {
        bend *= curve;
        if (unk1B0 > 0.0f) {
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
        mFrame = 70;
        mShotPower = mPower;
        break;
    case EPhase_Return:
        break;
    }
}

BOOL RPGolSwing::IsFinish() const {
    return mPhase == EPhase_Follow && mFrame > 70;
}

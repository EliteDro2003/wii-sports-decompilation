#include <Pack/RPSports/RPBoxScene/RPBoxArm.h>
#include <Pack/RPSports/RPBoxScene/RPBoxBodyPart.h>
#include <Pack/RPSports/RPBoxScene/RPBoxBoxer.h>
#include <Pack/RPSports/RPBoxScene/RPBoxCtrl.h>
#include <Pack/RPSports/RPBoxScene/RPBoxCtrlCpu.h>
#include <Pack/RPSports/RPBoxScene/RPBoxCurve.h>
#include <Pack/RPSports/RPBoxScene/RPBoxDirector.h>
#include <Pack/RPSports/RPBoxScene/RPBoxMain.h>
#include <Pack/RPSports/RPBoxScene/RPBoxPosture.h>
#include <Pack/RPSports/RPBoxScene/RPBoxPunch.h>
#include <Pack/RPSports/RPBoxScene/RPBoxScene.h>
#include <Pack/RPSports/RPBoxScene/RPBoxUtl.h>
#include <Pack/RPUtility/RPUtlDohMath.h>
#include <Pack/RPUtility/RPUtlRandom.h>
#include <Pack/RPUtility/RP_DEBUG_STUB_7.h>

#include <nw4r/math.h>

//! Speed of mShakePhase
static const nw4r::math::_VEC2 sShakeSpeed = {0.03f, 0.03f};
//! Size of the shake of the gloves
static const nw4r::math::_VEC2 sShakeSize = {0.05f, 0.05f};
//! Shortest side step
static const nw4r::math::_VEC2 sStepMin = {0.3f, 0.2f};
//! Longest side step
static const nw4r::math::_VEC2 sStepMax = {1.0f, 0.5f};
//! Size of each arm motion
static const nw4r::math::_VEC2 sMotionBoth = {0.2f, 0.8f};
static const nw4r::math::_VEC2 sMotionOne = {0.1f, 0.8f};
static const nw4r::math::_VEC2 sMotionCircle = {0.6f, 0.5f};

//! Behavior for each skill
static const RPBoxCpuParam PARAMS[RPBoxCtrlCpu::LEVEL_MAX] = {
    {20, 10, 1, 20, 0, 100, 200, 240, 80, 40, 20, 0, 20, 0, 0, 0, 20, 255, 255},
    {60, 15, 1, 50, 60, 120, 160, 180, 100, 80, 50, 0, 60, 20, 0, 0, 20, 255,
     200},
    {100, 80, 10, 100, 120, 140, 120, 160, 100, 100, 60, 10, 110, 60, 10, 20,
     40, 255, 180},
    {180, 140, 120, 80, 170, 160, 80, 140, 120, 120, 100, 80, 160, 100, 80, 20,
     80, 255, 160},
    {220, 200, 220, 160, 220, 180, 60, 150, 120, 120, 120, 90, 200, 200, 160,
     60, 120, 255, 120},
    {255, 255, 255, 255, 255, 255, 40, 128, 240, 240, 255, 100, 250, 255, 255,
     255, 255, 255, 0},
};

//! Behavior of each character
static const RPBoxCpuStyle STYLES[RPBoxCtrlCpu::STYLE_MAX] = {
    {255, 160, 100},
    {64, 180, 255},
    {34, 128, 230},
    {128, 160, 64},
    {128, 64, 160},
    {255, 128, 180},
    {10, 110, 100},
    {150, 128, 20},
    {160, 160, 96},
    {220, 80, 180},
    {210, 128, 128},
    {200, 175, 50},
    {180, 128, 32},
    {140, 60, 144},
    {34, 128, 160},
    {255, 110, 120},
    {40, 128, 140},
    {4, 128, 30},
    {120, 128, 64},
    {130, 80, 255},
    {170, 110, 110},
    {96, 128, 128},
    {64, 222, 100},
    {32, 128, 128},
    {80, 200, 200},
    {128, 128, 128},
    {64, 190, 30},
    {140, 40, 230},
    {128, 160, 190},
    {230, 180, 40},
    {160, 4, 220},
    {30, 30, 10},
    {230, 190, 100},
    {128, 128, 128},
    {80, 255, 64},
    {128, 128, 160},
    {80, 80, 0},
    {128, 200, 200},
    {80, 80, 100},
};

//! Speeds up at the start and slows down at the end
static RPBoxCurve sCurveSway(0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f);

/**
 * @brief Gets the lean of a boxer to the front, from -1 to 1 (guess)
 */
static f32 GetLeanY(const RPBoxBoxer* pBoxer) {
    return 2.0f * -pBoxer->mpPosture->mLean.z;
}
static inline f32 GetLeanX(const RPBoxBoxer* pBoxer) {
    return pBoxer->mpPosture->mLean.x;
}

/**
 * @brief Gets the lean of the opponent as seen by a boxer
 */
static inline f32 GetFoeLeanX(const RPBoxBoxer* pBoxer) {
    return -GetLeanX(pBoxer->mpOpponent);
}


static inline f32 GetDiff(f32 a, f32 b) {
    return a - b;
}
/**
 * @brief Converts a parameter to a ratio
 */
static f32 GetRate(u8 value) {
    return value / 255.0f;
}

/**
 * @brief Blends two sets of parameters
 */
void BlendParam(RPBoxCpuParam* pOut, const RPBoxCpuParam* pFrom,
                const RPBoxCpuParam* pTo, f32 ratio) {
#define BLEND(x) RPBoxLerp(ratio, pFrom->x, pTo->x)
    pOut->attack = BLEND(attack);
    pOut->move = BLEND(move);
    pOut->guardWidth = BLEND(guardWidth);
    pOut->reaction = BLEND(reaction);
    pOut->power = BLEND(power);
    pOut->startNear = BLEND(startNear);
    pOut->startFar = BLEND(startFar);
    pOut->mainHand = BLEND(mainHand);
    pOut->again = BLEND(again);
    pOut->combo = BLEND(combo);
    pOut->attackSpeed = BLEND(attackSpeed);
    pOut->closeA = BLEND(closeA);
    pOut->counter = BLEND(counter);
    pOut->speed = BLEND(speed);
    pOut->speedY = BLEND(speedY);
    pOut->shift = BLEND(shift);
    pOut->dodge = BLEND(dodge);
    pOut->unk11 = BLEND(unk11);
    pOut->motionTime = BLEND(motionTime);
#undef BLEND
}

static inline f32 GetRateMax1(u8 value) {
    f32 rate = value / 255.0f;
    if (rate > 1.0f) {
        rate = 1.0f;
    }
    return rate;
}

// NOTE: Guessed helper
static inline f32 GetDistance(f32 a, f32 b) {
    return nw4r::math::FAbs(a - b);
}

static inline f32 RandF(f32 max) {
    return max * RPUtlRandom::getF32();
}

//! Tests a random value against a parameter
#define IS_CHANCE(value) (GetRate(value) > RPUtlRandom::getF32())

static f32 GetSwayWidth(u8 width, u8 move, f32 scale = 1.0f) {
    f32 moveRate = GetRate(move);
    f32 widthRate = GetRate(width);
    return scale * RPBoxLerp(widthRate, 0.6f, 1.0f) *
           RPBoxLerp(moveRate, 0.1f, 0.8f);
}
static f32 GetSwaySpeed(u8 speed, f32 scale = 1.0f) {
    return scale * RPBoxLerp(GetRate(speed), 0.02f, 0.08f);
}

/**
 * @brief Gets a random scale around one
 */
static f32 GetRandomScale() {
    return 1.0f + RandF(0.2f) - 0.1f;
}

/**
 * @brief Gets how far the gloves are up, from 0 to 2 (guess)
 */
f32 RPBoxCtrlCpu::GetGuardRatio() const {
    f32 rad = NW4R_MATH_PI * (2.0f * mGuardPhase);
    return 2.0f * RPBoxGetRatio(nw4r::math::SinRad(rad), 0.0f, 1.0f);
}
/**
 * @brief Gets how far the gloves are down, from 0 to 2 (guess)
 */
inline f32 RPBoxCtrlCpu::GetGuardRatioNeg() const {
    return 2.0f * RPBoxGetRatio(-nw4r::math::SinRad(NW4R_MATH_PI * (2.0f * mGuardPhase)), 0.0f, 1.0f);
}

static inline bool IsLeftHand(const RPBoxBoxer* pBoxer) {
    return pBoxer->mModeFlags & RPBoxBoxer::EFlag_LeftHand;
}
/**
 * @brief Tests whether the right hand of a boxer is used more
 * @details Not RPBoxBoxer::GetMainSide, which gives other instructions.
 */
static inline bool IsRightHand(const RPBoxBoxer* pBoxer) {
    return IsLeftHand(pBoxer) ^ 1;
}

/**
 * @brief Gets a random sign
 */
static inline f32 GetRandomSign() {
    f32 value = RPUtlRandom::getF32() - 0.5f;
    return value > 0.0f ? 1.0f : -1.0f;
}

/**
 * @brief Gets a random speed close to a value, in a random direction
 */
static inline f32 GetRandomSpeed(f32 speed) {
    f32 change = RandF(0.2f);
    f32 sign = GetRandomSign();
    return sign * (speed * (1.0f + change - 0.1f));
}

static inline f32 GetSign(f32 value) {
    return value > 0.0f ? 1.0f : -1.0f;
}

static inline f32 Wrap(f32 value) {
    while (value > 1.0f) {
        value -= 2.0f;
    }
    while (value < -1.0f) {
        value += 2.0f;
    }
    return value;
}

/**
 * @brief Gets a random value in a range, or its negative
 */
static inline f32 GetRandomBoth(f32 from, f32 to) {
    f32 value = RPBoxLerp(RPUtlRandom::getF32(), from, to);
    f32 sign = GetRandomSign();
    f32 result = sign * value;
    return result;
}

/**
 * @brief Tests whether the boxers fight right now
 */
static inline bool IsFight(const RPBoxDirector* pDirector) {
    return (pDirector->mStatus & RPBoxDirector::EStatus_0) &&
           !(pDirector->mStatus & RPBoxDirector::EStatus_5);
}

static inline bool IsNear(f32 a, f32 b) {
    return nw4r::math::FAbs(a - b) <= 0.1f;
}

/**
 * @brief Moves the sway on
 */
inline void RPBoxCtrlCpu::CalcSway() {
    f32 value = nw4r::math::SinRad(
        0.5f *
        (NW4R_MATH_PI * nw4r::math::CosRad(NW4R_MATH_PI * mSwayPhase)));

    if (value > 0.0f) {
        value = sCurveSway.Get(value);
    } else {
        value = -value;
        value = -sCurveSway.Get(value);
    }
    value *= mSwayWidth;
    mSway.x = value;
    mSwayPhase = Wrap(mSwayPhase + mSwaySpeed * GetRandomScale() *
                                       RP_DEBUG_STUB_7::GetFrameStep());
    mSwayRatio = 1.0f;
}

/**
 * @brief Picks the size and speed of the sway
 */
inline void RPBoxCtrlCpu::StartSway() {
    mSwayWidth = GetSwayWidth(mStyle.swayWidth, mParam.move) * (1.0f + RandF(0.2f) - 0.1f);
    f32 change = RandF(0.2f);
    f32 speed = GetSwaySpeed(mParam.speed);
    f32 sign = GetRandomSign();
    mSwaySpeed = sign * (speed * (1.0f + change - 0.1f));
}

/**
 * @brief Moves the middle of the sway at random
 */
inline void RPBoxCtrlCpu::ShiftBase() {
    nw4r::math::VEC2 move(GetRandomBoth(0.2f, 0.8f), GetRandomBoth(0.2f, 0.8f));

    mBaseLean.x = Wrap(mBaseLean.x + move.x * GetRateMax1(mParam.shift));
    mBaseLean.y =
        Wrap(mBaseLean.y + move.y * (0.3f * GetRateMax1(mParam.shift)));
}

/**
 * @brief Gets how close the opponent has to be for a punch
 *
 * @param target Lean of the opponent
 */
inline f32 RPBoxCtrlCpu::GetReach(f32 target) const {
    return RPBoxLerp(nw4r::math::FAbs(target), 0.1f, 0.2f) *
           RPBoxLerp(GetRate(mParam.speed), 2.0f, 1.0f);
}

void RPBoxCtrlCpu::MotionOne(f32 /* frame */, f32 ratio) {
    f32 value = nw4r::math::SinRad(
        NW4R_MATH_PI *
        nw4r::math::SinRad(0.5f * (NW4R_MATH_PI * ratio)));

    mMotionTilt[mMotionHand].x =
        gRPBoxSideSigns[mMotionHand] * (value * sMotionOne.x);
    mMotionTilt[mMotionHand].y = value * sMotionOne.y;
    mMotionRatio[mMotionHand].y = 1.0f;
}

void RPBoxCtrlCpu::MotionCircle(f32 /* frame */, f32 ratio) {
    mMotionTilt[mMotionHand].x =
        gRPBoxSideSigns[mMotionHand] *
        (sMotionCircle.x *
         nw4r::math::CosRad(2.0f * (NW4R_MATH_PI * ratio)));
    mMotionTilt[mMotionHand].y =
        sMotionCircle.y * nw4r::math::SinRad(2.0f * (NW4R_MATH_PI * ratio));
}

void RPBoxCtrlCpu::MotionBoth(f32 /* frame */, f32 ratio) {
    f32 value = nw4r::math::SinRad(
        NW4R_MATH_PI *
        nw4r::math::SinRad(0.5f * (NW4R_MATH_PI * ratio)));

    for (int i = 0; i < HAND_MAX; i++) {
        mMotionTilt[i].x = gRPBoxSideSigns[i] * (value * sMotionBoth.x);
        mMotionTilt[i].y = value * sMotionBoth.y;
        mMotionRatio[i].x = 1.0f;
        mMotionRatio[i].y = 1.0f;
    }
}

void RPBoxCtrlCpu::MotionNone(f32 /* frame */, f32 /* ratio */) {
    for (int i = 0; i < HAND_MAX; i++) {
        mMotionTilt[i].x = 0.0f;
        mMotionTilt[i].y = 0.0f;
        mMotionRatio[i].x = GetRandomSign();
        mMotionRatio[i].y = GetRandomSign();
    }
}

static inline f32 LerpSpeed(int speed, f32 from, f32 to) {
    return from * (1.0f - speed / 255.0f) + to * (speed / 255.0f);
}
void RPBoxCtrlCpu::MoveY(int speed, f32 target, BOOL unused) {
    if (nw4r::math::FAbs(speed) > 255.0f) {
        speed = 255.0f * GetSign(speed);
    }

    f32 lean = GetLeanY(mpCtrl->mpBoxer);

    if (speed >= 0) {
        f32 ratio = LerpSpeed(speed, 0.2f, 1.2f);
        if (ratio > 1.0f) {
            ratio = 1.0f;
        }

        target = ratio * (target - lean);
        if (target < -1.0f) {
            target = -1.0f;
        } else if (target > 1.0f) {
            target = 1.0f;
        }
        mMove.y = target;

        f32 next = lean - target;
        if (next < -0.6f) {
            next = -0.6f;
        }
        mLean.y = next;
        mMove.y = ratio;
    } else {
        f32 rate = RPBoxLerp(nw4r::math::FAbs(speed) / 255.0f, 0.3f, 0.5f);

        if (nw4r::math::FAbs(mAwayLean.y - target) < 2.0f * rate) {
            mAwayLean.y = rate * -GetSign(target);
        }
        MoveY(-speed, mAwayLean.y, unused);
    }
}

void RPBoxCtrlCpu::MoveX(int speed, f32 target, BOOL unused) {
    if (nw4r::math::FAbs(speed) > 255.0f) {
        speed = 255.0f * GetSign(speed);
    }

    f32 lean = GetLeanX(mpCtrl->mpBoxer);

    if (speed >= 0) {
        f32 ratio = LerpSpeed(speed, RPBoxLerp(nw4r::math::FAbs(target), 0.2f, 1.2f), 1.2f);
        if (ratio > 1.0f) {
            ratio = 1.0f;
        }

        target = ratio * (target - lean);
        if (target < -1.0f) {
            target = -1.0f;
        } else if (target > 1.0f) {
            target = 1.0f;
        }
        mMove.x = target;
        mLean.x = lean + target;
    } else {
        f32 rate = RPBoxLerp(nw4r::math::FAbs(speed) / 255.0f, 0.3f, 0.5f);
        f32 diff = mAwayLean.x - target;

        if (nw4r::math::FAbs(diff) < 2.0f * rate) {
            mAwayLean.x = Wrap(target + rate * GetSign(diff));
        }
        MoveX(-speed, mAwayLean.x, unused);
    }
}

/**
 * @brief Gets the factor of a harder punch (guess)
 */
static f32 GetHardPower() {
    return 1.8f;
}
/**
 * @brief Punches with mPunchHand
 */
inline void RPBoxCtrlCpu::Punch() {
    mLastHand = mPunchHand;
    mpInputs[mPunchHand].flags |= RPBoxArmInput::EFlag_Punch;
    f32 change = RandF(0.2f);
    mpInputs[mPunchHand].power = mParam.power / 255.0f * (1.0f + change - 0.1f);

    if (mpInputs[mPunchHand].power < 0.0f) {
        mpInputs[mPunchHand].power = 0.0f;
    } else if (mpInputs[mPunchHand].power > 1.0f) {
        mpInputs[mPunchHand].power = 1.0f;
    }

    if (mBoxId == 0 && RPBoxScene::GetInstance()->GetMain()->Stub_802CB9C4()) {
        mpInputs[mPunchHand].power *= GetHardPower();
    }

    f32 scale = mPunchCount == 0 ? 0.5f : 1.0f;
    if (mParam.closeA / 255.0f * scale > RPUtlRandom::getF32()) {
        mpInputs[mPunchHand].flags |= RPBoxArmInput::EFlag_CloseA;
    }
}

void RPBoxCtrlCpu::StateIdle(int /* step */, f32 /* frame */, f32 stepFrame) {
    if (0.0f == stepFrame) {
        mSwayWidth = 0.1f;
        mSway.x = mSway.y = 0.0f;
        mSwaySpeed = GetRandomSpeed(0.02f);
    }

    CalcSway();

    if (!(RPBoxScene::GetInstance()->GetDirector()->mStatus &
          RPBoxDirector::EStatus_5) &&
        mMotionMgr.GetState() == EMotion_None &&
        RPUtlRandom::getF32() < 0.005f) {
        int hand = IsRightHand(mpCtrl->mpBoxer);
        if (!IS_CHANCE(mParam.mainHand)) {
            hand = !hand ? EHand_Right : EHand_Left;
        }
        mPunchHand = hand;
        Punch();
    }

    if (RPUtlRandom::getF32() < 0.01f &&
        mMotionMgr.GetState() == EMotion_None) {
        f32 motion = EMotion_Max * RPUtlRandom::getF32();
        mMotionHand =
            RPUtlRandom::getF32() > 0.5f ? EHand_Left : EHand_Right;
        mMotionMgr.ChangeState(static_cast<EMotion>(static_cast<int>(motion)));
    }

    if (IsFight(RPBoxScene::GetInstance()->GetDirector())) {
        mStateMgr.ChangeState(EState_Watch);
    }
}

void RPBoxCtrlCpu::StateDodge(int step, f32 /* frame */, f32 stepFrame) {
    int speed = mParam.move + mParam.speed;
    f32 time = RPBoxLerp(GetRate(mParam.move), 120.0f, 60.0f);

    MoveY(speed, GetLeanY(mpCtrl->mpBoxer->mpOpponent), FALSE);
    CalcSway();

    switch (step) {
    case 0: {
        if (0.0f == stepFrame) {
            mDodgeLean.x = GetFoeLeanX(mpCtrl->mpBoxer);
        }

        if (mpCtrl->mpBoxer->mActionMgr.GetState() == 2) {
            if (IS_CHANCE(mParam.move)) {
                f32 sign = GetRandomSign();
                mBaseLean.x =
                    0.5f * (mParam.counter / 255.0f * sign) +
                    GetLeanX(mpCtrl->mpBoxer);
                mStepMgr.ChangeState(3);
            } else {
                mStepMgr.ChangeState(1);
            }
        } else if (!IS_CHANCE(mStyle.step)) {
            mStepMgr.ChangeState(1);
        } else {
            mStepMgr.ChangeState(2);
        }
        break;
    }

    case 1: {
        if (0.0f == stepFrame) {
            mAwayLean.x = GetLeanX(mpCtrl->mpBoxer);
            mAwayLean.y = GetLeanY(mpCtrl->mpBoxer);
        }

        MoveX(-speed, GetFoeLeanX(mpCtrl->mpBoxer), FALSE);
        if (stepFrame >= time * GetRandomScale()) {
            mStepMgr.ChangeState(4);
        }
        break;
    }

    case 2: {
        MoveX(speed, GetFoeLeanX(mpCtrl->mpBoxer), FALSE);
        if (!mpCtrl->mpBoxer->IsAction(27) &&
            stepFrame >= time * GetRandomScale()) {
            mStepMgr.ChangeState(4);
        }
        break;
    }

    case 3: {
        if (0.0f == stepFrame) {
            StartSway();
        }
        if (stepFrame >= time * GetRandomScale()) {
            mStepMgr.ChangeState(4);
        }
        break;
    }

    case 4: {
        ShiftBase();
        mStateMgr.ChangeState(EState_Watch);
        break;
    }
    }

    f32 diff = mDodgeLean.x - GetFoeLeanX(mpCtrl->mpBoxer);
    if (nw4r::math::FAbs(diff) >= 0.3f && IS_CHANCE(mParam.move)) {
        mStepMgr.ChangeState(4);
    }
}

void RPBoxCtrlCpu::StateAttack(int step, f32 frame, f32 stepFrame) {
    if (0.0f == frame) {
        mPunchCount = 0;
        mLastHand = -1;
        unkC0.x = GetLeanX(mpCtrl->mpBoxer);
        unkC0.y = GetLeanY(mpCtrl->mpBoxer);
        mAwayLean.x = GetLeanX(mpCtrl->mpBoxer);
        mAwayLean.y = GetLeanY(mpCtrl->mpBoxer);
    }

    int speed = mParam.attackSpeed + mParam.attack;
    f32 lean = mpCtrl->mpBoxer->mpOpponent->unk10C;
    f32 rate = 1.0f + mParam.attack / 255.0f * (1.0f - lean);

    if (mPunchCount != 0) {
        // The result is not used
        BOOL unused = IS_CHANCE(mParam.combo);
    }

    MoveX(speed * rate, GetFoeLeanX(mpCtrl->mpBoxer), FALSE);
    MoveY(-static_cast<int>(speed * rate),
          GetLeanY(mpCtrl->mpBoxer->mpOpponent), FALSE);

    switch (step) {
    case 0: {
        const RPBoxBoxer* pBoxer = mpCtrl->mpBoxer;

        if (RPBoxScene::GetInstance()->GetDirector()->IsAction2(
                pBoxer->unk18)) {
            if (IS_CHANCE(mParam.reaction) && stepFrame >= 13.0f) {
                mStepMgr.ChangeState(2);
            }
        } else {
            f32 target = GetFoeLeanX(pBoxer);
            f32 dist = nw4r::math::FAbs(GetLeanX(pBoxer) - target);

            if (dist <= GetReach(target)) {
                mStepMgr.ChangeState(1);
            } else {
                f32 time = RPBoxLerp(GetRate(mParam.attack), 90.0f, 30.0f);

                if (stepFrame >= time * GetRandomScale()) {
                    if (!IS_CHANCE(mStyle.rhythm)) {
                        mStepMgr.ChangeState(5);
                    } else {
                        mStepMgr.ChangeState(1);
                    }
                }
            }
        }
        break;
    }

    case 1: {
        if (0.0f == stepFrame) {
            if (mPunchCount == 0) {
                int hand = IsRightHand(mpCtrl->mpBoxer);
                if (!IS_CHANCE(mParam.mainHand)) {
                    hand = !hand ? EHand_Right : EHand_Left;
                }
                mPunchHand = mMotionHand = hand;
                mMotionMgr.ChangeState(static_cast<EMotion>(
                    static_cast<int>(EMotion_Max * RPUtlRandom::getF32())));
            } else {
                if (IS_CHANCE(mParam.attack)) {
                    ShiftBase();
                }
                s8 last = mLastHand;
                mStepMgr.ChangeState(2);
                mPunchHand = !last;
            }
        } else if (mMotionMgr.GetState() == EMotion_None &&
                   mMotionMgr.GetNextState() ==
                       RPBoxStateMgr<EMotion>::STATE_NONE) {
            mStepMgr.ChangeState(2);
        }
        break;
    }

    case 2: {
        Punch();
        mStepMgr.ChangeState(3);
        mPunchCount++;
        break;
    }

    case 3: {
        BOOL isMiss = FALSE;
        BOOL isHit = FALSE;
        EHand hand = static_cast<EHand>(mLastHand);
        RPBoxArm* pArm = mpCtrl->mpBoxer->GetArm(hand);
        f32 wait = 1.0f + 2.0f * RPBoxLerp(1.0f - GetRate(mParam.reaction),
                                           0.01f, 0.99f);
        f32 punchFrame = pArm->GetPunchFrame();

        f32 frame2 = mpCtrl->mpBoxer->unk3CC;
        if (0.0f == frame2 || punchFrame > wait ||
            pArm->GetAction() == RPBoxArm::EAction_Guard) {
            if (static_cast<RPBoxPunch::EResult>(pArm->mPunch.mResult) == RPBoxPunch::EResult_Body ||
                static_cast<RPBoxPunch::EResult>(pArm->mPunch.mResult) == RPBoxPunch::EResult_Head) {
                isHit = TRUE;
            } else if (static_cast<RPBoxPunch::EResult>(pArm->mPunch.mResult) == RPBoxPunch::EResult_Glove) {
                mPunchCount = 0;
                isMiss = TRUE;
            } else if (!IS_CHANCE(mParam.attack)) {
                mPunchCount = 0;
                isMiss = TRUE;
            } else {
                mStateMgr.ChangeState(EState_Dodge);
            }
        }

        if (isHit) {
            if (IS_CHANCE(mParam.combo)) {
                mStepMgr.ChangeState(1);
            } else {
                mStepMgr.ChangeState(5);
            }
        } else if (isMiss) {
            if (GetGuardRatioNeg() > RPUtlRandom::getF32()) {
                mStepMgr.ChangeState(5);
            } else if (IS_CHANCE(mParam.again) &&
                       GetGuardRatio()) {
                mStepMgr.ChangeState(0);
            } else {
                mStepMgr.ChangeState(5);
            }
        }
        break;
    }

    case 5: {
        mStateMgr.ChangeState(EState_Watch);
        break;
    }
    }
}

// NOTE: Not matching. Near the end the original keeps the boxer in r3 and the
// opponent in r4 (6 instructions). Own locals for the boxers, the postures and
// the leans, helpers, const forms and other orders (about 230) were tried, and
// two runs of match.py permute. Reading GetLeanX(pBoxer) into an unused local
// before the target leaves only r3 and r4 swapped. Really using that local, or
// reading both leans in one inline, also changes float registers. Moving the
// test into a method and declaring isAttack later did not help either.
void RPBoxCtrlCpu::StateWatch(int step, f32 /* frame */, f32 stepFrame) {
    BOOL isMoveY = TRUE;
    BOOL isSway = TRUE;
    BOOL isStart = FALSE;
    f32 time = RPBoxLerp(GetRate(mParam.reaction), 120.0f, 60.0f);
    bool isTime = stepFrame >= time * GetRandomScale();

    switch (step) {
    case 0: {
        if (0.0f == stepFrame) {
            StartSway();
            ShiftBase();
            isStart = TRUE;
        }

        if (isTime) {
            if (GetGuardRatio() >= 0.0f) {
                mStepMgr.ChangeState(2);
            } else {
                mStepMgr.ChangeState(1);
            }
        }
        break;
    }

    case 1: {
        if (0.0f == stepFrame) {
            mAwayLean.x = GetLeanX(mpCtrl->mpBoxer);
            mAwayLean.y = GetLeanY(mpCtrl->mpBoxer);
        } else if (isTime) {
            mStepMgr.ChangeState(0);
        }
        MoveX(-mParam.speed, GetFoeLeanX(mpCtrl->mpBoxer), FALSE);
        break;
    }

    case 2: {
        MoveX(mParam.speed, GetFoeLeanX(mpCtrl->mpBoxer), FALSE);
        if (isTime) {
            mStepMgr.ChangeState(0);
        }
        isSway = FALSE;
        break;
    }

    case 3: {
        if (0.0f == stepFrame) {
            f32 shift = GetRateMax1(mParam.shift);

            mStepStart.x = GetLeanX(mpCtrl->mpBoxer);
            mStepStart.y = GetLeanY(mpCtrl->mpBoxer);
            mAwayLean.x = GetLeanX(mpCtrl->mpBoxer);
            mAwayLean.y = GetLeanY(mpCtrl->mpBoxer);

            mStepEnd.x = GetRandomBoth(
                sStepMin.x, RPBoxLerp(shift, sStepMin.x, sStepMax.x));
            mStepEnd.y = GetRandomBoth(
                sStepMin.y, RPBoxLerp(shift, sStepMin.y, sStepMax.y));

            f32 endX = mStepEnd.x + GetLeanX(mpCtrl->mpBoxer);
            endX = Wrap(endX * 2.0f);
            endX *= 0.5f;
            mStepEnd.x = endX;
            f32 endY = mStepEnd.y + GetLeanY(mpCtrl->mpBoxer);
            endY = Wrap(endY * 2.0f);
            endY *= 0.5f;
            mStepEnd.y = endY;
        }

        MoveX(mParam.speed, mStepEnd.x, FALSE);
        MoveY(mParam.speed, mStepEnd.y, FALSE);

        if (isTime && (nw4r::math::FAbs(GetLeanX(mpCtrl->mpBoxer) - mStepEnd.x) <= 0.1f ||
                       nw4r::math::FAbs(GetLeanY(mpCtrl->mpBoxer) - mStepEnd.y) <= 0.1f)) {
            mStepMgr.ChangeState(4);
        }
        isMoveY = FALSE;
        break;
    }

    case 4: {
        MoveX(mParam.speed, mStepStart.x, FALSE);
        MoveY(mParam.speed, mStepStart.y, FALSE);

        if (nw4r::math::FAbs(GetLeanX(mpCtrl->mpBoxer) - mStepStart.x) <= 0.1f ||
            nw4r::math::FAbs(GetLeanY(mpCtrl->mpBoxer) - mStepStart.y) <= 0.1f || isTime) {
            mStepMgr.ChangeState(0);
            isStart = TRUE;
        }
        isMoveY = FALSE;
        break;
    }
    }

    if (isStart) {
        f32 chance = 0.03f * GetRateMax1(mParam.shift);
        if (chance >= RPUtlRandom::getF32()) {
            mStepMgr.ChangeState(3);
        }
    }

    if (isMoveY) {
        MoveY(mParam.speedY, GetLeanY(mpCtrl->mpBoxer->mpOpponent), FALSE);
    }
    if (isSway) {
        CalcSway();
    }

    BOOL isAttack = FALSE;
    const RPBoxBoxer* pBoxer = mpCtrl->mpBoxer;
    f32 target = GetFoeLeanX(pBoxer);
    f32 diff = GetDiff(GetLeanX(pBoxer), target);
    f32 reach = 1.0f - nw4r::math::FAbs(diff) / GetReach(target);
    if (reach > 0.0f) {
        f32 chance = 0.99f * mParam.startNear / 255.0f;
        if (chance * reach > RPUtlRandom::getF32()) {
            isAttack = TRUE;
        }
    } else {
        f32 chance = 0.99f * mParam.startFar / 255.0f;
        if (chance > RPUtlRandom::getF32()) {
            isAttack = TRUE;
        }
    }

    if (isAttack && GetGuardRatio() > 0.0f) {
        mStateMgr.ChangeState(EState_Attack);
    }
}

// NOTE: Not matching. Only float registers differ, in the reach test of the
// dodge (5 instructions). About 250 forms were tried: helpers for the distance,
// other declaration orders, reused locals, other forms of GetReach and of the
// lean getters, the whole test as an inline method. Three runs of match.py
// permute found nothing, one of them on that method. A local for the difference
// or the own lean puts the rate in f6, as in the original, but not the rest.
void RPBoxCtrlCpu::Think() {
    RPBoxBoxer* pBoxer = mpCtrl->mpBoxer;
    f32 frame = pBoxer->mActionMgr.GetFrame();

    switch (pBoxer->mActionMgr.GetState()) {
    case 1: {
        if (IsFight(RPBoxScene::GetInstance()->GetDirector())) {
            if (0.0f == frame && pBoxer->mActionMgr.GetPrevState() != 2) {
                mStateMgr.ChangeState(EState_Watch);
            }

            if (RPBoxScene::GetInstance()->GetDirector()->IsAction2(
                    mpCtrl->mpBoxer->unk18) &&
                IS_CHANCE(mParam.counter)) {
                mStateMgr.ChangeState(EState_Attack);
            }

            if (mpCtrl->mpBoxer->IsAction(13)) {
                if (IS_CHANCE(mParam.dodge)) {
                    f32 target = GetFoeLeanX(mpCtrl->mpBoxer);
                    f32 dist = GetDistance(GetLeanX(mpCtrl->mpBoxer), target);
                    if (dist > GetReach(target)) {
                        mStateMgr.ChangeState(EState_Attack);
                    } else {
                        mStateMgr.ChangeState(EState_Dodge);
                    }
                }
            } else if (mpCtrl->mpBoxer->mpOpponent->IsAction(16)) {
                f32 rhythm = (mStyle.rhythm - 128) / 255;
                f32 ratio = GetGuardRatioNeg();

                if (ratio > 0.0f && rhythm > 0.0f) {
                    mGuardSpeed += 2.0f * (0.005f * rhythm);
                } else {
                    ratio = GetGuardRatio();
                    if ((rhythm < 0.0f) & (ratio > 0.0f)) {
                        mGuardSpeed -= 2.0f * (0.005f * rhythm);
                    }
                }
            } else {
                RPBoxBoxer* pOpponent = mpCtrl->mpBoxer->mpOpponent;

                if (pOpponent->unk3CC > 1.0f &&
                    pOpponent->GetHitArm()->mPunch.mResult ==
                        RPBoxPunch::EResult_None &&
                    2.0f * (1.0f - mStyle.rhythm / 255.0f +
                            mParam.reaction / 255.0f)) {
                    mStateMgr.ChangeState(EState_Attack);
                }
            }

            f32 chance = RandF(GetRate(mParam.attack));
            f32 lean = mpCtrl->mpBoxer->mpOpponent->unk10C;
            if (lean <= chance &&
                IS_CHANCE(mParam.startNear)) {
                const RPBoxBoxer* pSelf = mpCtrl->mpBoxer;
                f32 target = GetFoeLeanX(pSelf);
                f32 diff = GetDiff(GetLeanX(pSelf), target);
                if (diff <= GetReach(target)) {
                    mStateMgr.ChangeState(EState_Attack);
                }
            }
        } else {
            mStateMgr.ChangeState(EState_Idle);
        }
        break;
    }

    case 4:
    case 5:
    case 6:
    case 8: {
        if (0.0f == frame) {
            mStateMgr.ChangeState(EState_Idle);
        }
        break;
    }

    case 7: {
        if (0.0f == frame) {
            mStateMgr.ChangeState(EState_Watch);
        }
        break;
    }
    }
}

void RPBoxCtrlCpu::SetupParam() {
    mStyle = STYLES[mBoxId];

    f32 level1 = 0.1f;
    f32 level2 = 1.0f / 3.0f;
    f32 level3 = 2.0f / 3.0f;

    if (mLevel < level1) {
        BlendParam(&mParam, &PARAMS[0], &PARAMS[1],
                   RPBoxGetRatio(mLevel, 0.0f, level1));
    } else if (mLevel < level2) {
        BlendParam(&mParam, &PARAMS[1], &PARAMS[2],
                   RPBoxGetRatio(mLevel, level1, level2));
    } else if (mLevel < level3) {
        BlendParam(&mParam, &PARAMS[2], &PARAMS[3],
                   RPBoxGetRatio(mLevel, level2, level3));
    } else if (mLevel < 1.0f) {
        BlendParam(&mParam, &PARAMS[3], &PARAMS[4],
                   RPBoxGetRatio(mLevel, level3, 1.0f));
    } else {
        BlendParam(&mParam, &PARAMS[5], &PARAMS[5], 0.0f);
    }
}

void RPBoxCtrlCpu::FinishMitt() {
    mpMittPattern->mStateMgr.ChangeState(RPBoxMittPattern::EState_Stop);
}

void RPBoxCtrlCpu::StartMitt() {
    mpMittPattern->mStateMgr.ChangeState(RPBoxMittPattern::EState_Hold);
}

/**
 * @brief Points a glove at a mitt
 */
static inline void SetTilt(RPBoxArmInput* pInput, const nw4r::math::VEC3& rPos) {
    pInput->tilt.x = rPos.x;
    pInput->tilt.y = rPos.y;
    pInput->tilt.z = rPos.y;
}
void RPBoxCtrlCpu::CalcMitt() {
    for (int i = 0; i < HAND_MAX; i++) {
        RPBoxArm* pArm = mpCtrl->mpBoxer->GetArm(i);

        if (pArm->IsFlag2(1 << 24)) {
            if (mpMittPattern->IsReady(i) &&
                !mpMittPattern->IsStop()) {
                mpCtrl->unk4 += RPBoxMittPattern::sHitScore;
            }
            mpMittPattern->GetMitt(i).mFlags |=
                RPBoxMitt::EFlag_Close | RPBoxMitt::EFlag_Hit;
        } else if (pArm->IsFlag2(1 << 25)) {
            if (!mpMittPattern->IsStop()) {
                mpCtrl->unk6 += RPBoxMittPattern::sBadScore;
            }
            mpMittPattern->unkF2 |= 1;
        }
    }

    if (mpCtrl->mpBoxer->IsAction(13)) {
        if (!mpMittPattern->IsStop()) {
            mpCtrl->unk6 += RPBoxMittPattern::sMissScore;
        }
        mpMittPattern->unkF2 |= 1;
    }

    mpCtrl->mScore = mpCtrl->unk4 - mpCtrl->unk6;
    if (mpCtrl->mScore < 0.0f) {
        mpCtrl->mScore = 0.0f;
    }

    mpMittPattern->Calc(mpCtrl->mScore);

    for (int i = 0; i < HAND_MAX; i++) {
        SetTilt(&mpInputs[i], mpMittPattern->GetMitt(i).mPos);
        if (mpMittPattern->IsReady(i)) {
            mpInputs[i].flags |= RPBoxArmInput::EFlag_Special;
        }
    }
}

void RPBoxCtrlCpu::Calc() {
    static const StateFunc STATE_FUNCS[EState_Max] = {
        &RPBoxCtrlCpu::StateWatch,
        &RPBoxCtrlCpu::StateAttack,
        &RPBoxCtrlCpu::StateDodge,
        &RPBoxCtrlCpu::StateIdle,
    };
    static const MotionFunc MOTION_FUNCS[EMotion_Max] = {
        &RPBoxCtrlCpu::MotionNone,
        &RPBoxCtrlCpu::MotionBoth,
        &RPBoxCtrlCpu::MotionCircle,
        &RPBoxCtrlCpu::MotionOne,
    };

    nw4r::math::VEC2 last = mLean;
    mMove.x = mMove.y = 0.0f;
    mSwayRatio = 0.0f;
    mLean = RPUtlDohMath::VEC2_ZERO;

    f32 height = (mStyle.step - 128) / 128.0f;
    for (int i = 0; i < HAND_MAX; i++) {
        mGuardTilt[i].x =
            -gRPBoxSideSigns[i] *
            RPBoxLerp(GetRate(mParam.guardWidth), -0.12f, 0.35f);
        mGuardTilt[i].y = -height * (height >= 0.0f ? 0.3f : 0.6f);
    }

    f32 guard = GetGuardRatio();
    mGuardTilt[IsRightHand(mpCtrl->mpBoxer)].y += -0.05f * guard;

    mGuardSpeed = RPBoxLerp(0.01f, mGuardSpeed, 0.005f);
    mGuardPhase = Wrap(mGuardPhase + mGuardSpeed);

    Think();

    mStateMgr.Calc();
    if (0.0f == mStateMgr.GetFrame()) {
        mStepMgr.Reset(0);
    }

    mMotionMgr.Calc();

    f32 length = 45.0f * (GetRate(mParam.motionTime));
    if (!IsFight(RPBoxScene::GetInstance()->GetDirector())) {
        length = 45.0f;
    }
    f32 ratio = 1.0f;
    if (length > 0.0f) {
        ratio = RPBoxGetRatio(mMotionMgr.GetFrame(), 0.0f, length);
    }
    (this->*MOTION_FUNCS[mMotionMgr.GetState()])(mMotionMgr.GetFrame(), ratio);
    if (ratio >= 1.0f && mMotionMgr.GetState() != EMotion_None) {
        mMotionMgr.ChangeState(EMotion_None);
    }

    mStepMgr.Calc();
    (this->*STATE_FUNCS[mStateMgr.GetState()])(
        mStepMgr.GetState(), mStateMgr.GetFrame(), mStepMgr.GetFrame());

    if (mLean.x * last.x < 0.0f) {
        mLean.x = RPBoxLerp(0.2f, last.x, mLean.x);
    }

    for (int i = 0; i < HAND_MAX; i++) {
        mShakePhase[i].x =
            Wrap(mShakePhase[i].x +
                 sShakeSpeed.x * (RP_DEBUG_STUB_7::GetFrameStep() *
                                  RPUtlRandom::getF32()));
        mShakePhase[i].y =
            Wrap(mShakePhase[i].y +
                 sShakeSpeed.y * (RP_DEBUG_STUB_7::GetFrameStep() *
                                  RPUtlRandom::getF32()));
    }

    f32 active = 1.0f;
    if (!IsFight(RPBoxScene::GetInstance()->GetDirector())) {
        active = 0.0f;
    }
    mActiveRatio = RPBoxLerp(0.1f, mActiveRatio, active);

    nw4r::math::VEC2 lean(GetLeanX(mpCtrl->mpBoxer),
                          GetLeanY(mpCtrl->mpBoxer));
    lean.x = nw4r::math::FAbs(lean.x) *
             (GetSign(lean.x) * (2.0f - nw4r::math::FAbs(lean.x)));
    lean.y = nw4r::math::FAbs(lean.y) *
             (GetSign(lean.y) * (2.0f - nw4r::math::FAbs(lean.y)));

    nw4r::math::VEC2 sway(mSwayRatio * mSway.x, mSwayRatio * mSway.y);
    nw4r::math::VEC2 still(1.0f - nw4r::math::FAbs(mMove.x),
                           1.0f - nw4r::math::FAbs(mMove.y));
    still.x = still.x * still.x;
    still.y = still.y * still.y;
    still.x = still.x * still.x;
    still.y = still.y * still.y;

    for (int i = 0; i < HAND_MAX; i++) {
        nw4r::math::VEC2 guardTilt(
            mGuardTilt[i].x * RPBoxLerp(nw4r::math::FAbs(mMove.x), 1.0f, 0.0f),
            mGuardTilt[i].y * RPBoxLerp(nw4r::math::FAbs(mMove.y), 1.0f, 0.0f));
        if (!IsFight(RPBoxScene::GetInstance()->GetDirector())) {
            guardTilt.y = -0.2f;
        }

        nw4r::math::VEC2 motion(mMotionRatio[i].x * mMotionTilt[i].x,
                                mMotionRatio[i].y * mMotionTilt[i].y);

        nw4r::math::VEC3 tilt(
            RPBoxLerp(1.0f - still.x, sway.x + (mBaseLean.x + motion.x),
                      mLean.x),
            0.0f, RPBoxLerp(1.0f - still.y, motion.y + sway.y, -mLean.y));

        tilt.x = guardTilt.x +
                 RPBoxLerp(mActiveRatio, sway.x + motion.x, tilt.x) +
                 sShakeSize.x *
                     nw4r::math::CosRad(NW4R_MATH_PI * mShakePhase[i].x);
        tilt.y = RPBoxLerp(mActiveRatio, 0.0f, tilt.y);
        tilt.z = guardTilt.y +
                 RPBoxLerp(mActiveRatio, sway.y + motion.y, tilt.z) +
                 sShakeSize.y *
                     nw4r::math::CosRad(NW4R_MATH_PI * mShakePhase[i].y);

        f32 length = PSVECMag(tilt);
        if (length > 1.0f) {
            tilt /= length;
            length = 1.0f;
        }
        tilt.y = nw4r::math::FSqrt(1.0f - length * length);

        f32 rate = 0.95f * RP_DEBUG_STUB_7::GetFrameStep();
        mpInputs[i].tilt.x =
            RPBoxLerp(rate, mpLastInputs[i].tilt.x, tilt.x);
        mpInputs[i].tilt.y =
            RPBoxLerp(rate, mpLastInputs[i].tilt.y, tilt.y);
        mpInputs[i].tilt.z =
            RPBoxLerp(rate, mpLastInputs[i].tilt.z, tilt.z);
    }
}

void RPBoxCtrlCpu::Restart() {
    mPunchCount = 0;
    mSwayPhase = 0.0f;
    mSwaySpeed = 0.0f;
    mSwayWidth = 0.0f;
    mLastHand = 0;

    mMove = mDodgeLean = mAwayLean = mBaseLean = mStepStart = mStepEnd =
        unkC0 = RPUtlDohMath::VEC2_ZERO;
    mSway = RPUtlDohMath::VEC2_ZERO;
    mLean = RPUtlDohMath::VEC2_ZERO;

    for (int i = 0; i < HAND_MAX; i++) {
        mGuardTilt[i] = RPUtlDohMath::VEC2_ZERO;
        mShakePhase[i] = RPUtlDohMath::VEC2_ZERO;
        mMotionTilt[i] = RPUtlDohMath::VEC2_ZERO;
        mMotionRatio[i] = RPUtlDohMath::VEC2_ZERO;
        unk138[i] = RPUtlDohMath::VEC2_ZERO;
    }

    mPunchHand = mMotionHand = IsRightHand(mpCtrl->mpBoxer);
    mGuardSpeed = 0.005f;
    mGuardPhase = 0.0f;
    mActiveRatio = 0.0f;
    mSwayRatio = 0.0f;

    SetupParam();
}

void RPBoxCtrlCpu::Reset() {
    mStateMgr.Reset(EState_Watch);
    mMotionMgr.Reset(EMotion_None);

    if (mpMittPattern != NULL) {
        mpMittPattern->Reset();
    }

    mBoxId = 0;
    mLevel = 0.0f;
    Restart();
}

RPBoxCtrlCpu::RPBoxCtrlCpu(RPBoxCtrl* pCtrl)
    : mpCtrl(pCtrl), mpInputs(NULL), mpMittPattern(NULL), unk84(0.0f) {
    if (pCtrl->mpBoxer->GetNo() == 2) {
        mpMittPattern = new RPBoxMittPattern();
    }

    mpInputs = pCtrl->mInputs;
    mpLastInputs = pCtrl->mLastInputs;
}

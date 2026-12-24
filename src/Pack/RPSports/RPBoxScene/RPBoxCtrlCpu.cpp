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

/**
 * @brief Behavior at six skills, SetupParam blends between two of them
 * @details Columns: attack, move, guardClose, reaction, power, startInLine,
 * startOffLine, mainHand, again, combo, attackSpeed, closeA, counter, speed,
 * speedY, shift, dodge, unk11, motionTime.
 */
static const RPBoxCpuParam PARAMS[RPBoxCtrlCpu::LEVEL_MAX] = {
    // Skill 0
    {20, 10, 1, 20, 0, 100, 200, 240, 80, 40, 20, 0, 20, 0, 0, 0, 20, 255, 255},
    // Skill 0.1
    {60, 15, 1, 50, 60, 120, 160, 180, 100, 80, 50, 0, 60, 20, 0, 0, 20, 255,
     200},
    // Skill 1/3
    {100, 80, 10, 100, 120, 140, 120, 160, 100, 100, 60, 10, 110, 60, 10, 20,
     40, 255, 180},
    // Skill 2/3
    {180, 140, 120, 80, 170, 160, 80, 140, 120, 120, 100, 80, 160, 100, 80, 20,
     80, 255, 160},
    // Just below skill 1
    {220, 200, 220, 160, 220, 180, 60, 150, 120, 120, 120, 90, 200, 200, 160,
     60, 120, 255, 120},
    // Skill 1, not blended with the row above
    {255, 255, 255, 255, 255, 255, 40, 128, 240, 240, 255, 100, 250, 255, 255,
     255, 255, 255, 0},
};

//! Behavior of each character: rhythm, swayWidth, step. The last two are zero.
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
 * @brief Arguments of RPBoxBoxer::IsAction that this file uses
 * @details The names are guesses.
 */
enum {
    EBoxerIs_Hit = 13,        //!< A punch hit its head or body
    EBoxerIs_PunchStart = 16, //!< It has just started a punch
    EBoxerIs_Block = 27,      //!< A punch has just hit a glove of its guard
};

/**
 * @brief Gets how far a boxer leans, from -1 (forwards) to 1 (backwards)
 */
static f32 GetLeanY(const RPBoxBoxer* pBoxer) {
    return 2.0f * -pBoxer->mpPosture->mLean.z;
}
/**
 * @brief Gets how far a boxer leans to its left (positive) or right
 */
static inline f32 GetLeanX(const RPBoxBoxer* pBoxer) {
    return pBoxer->mpPosture->mLean.x;
}

/**
 * @brief Gets the sideways lean that puts a boxer in line with its opponent
 * @details The boxers face each other, so the sign of the opponent's lean
 * changes.
 */
static inline f32 GetFoeLeanX(const RPBoxBoxer* pBoxer) {
    return -GetLeanX(pBoxer->mpOpponent);
}

static inline f32 GetDiff(f32 a, f32 b) {
    return a - b;
}

/**
 * @brief Converts a parameter to a ratio, 255 is one
 */
static f32 GetRate(u8 value) {
    return value / 255.0f;
}

/**
 * @brief Blends two sets of parameters
 *
 * @param[out] pOut Blended set
 * @param pFrom Set at zero
 * @param pTo Set at one
 * @param ratio Blend ratio
 */
void BlendParam(RPBoxCpuParam* pOut, const RPBoxCpuParam* pFrom,
                const RPBoxCpuParam* pTo, f32 ratio) {
#define BLEND(x) RPBoxLerp(ratio, pFrom->x, pTo->x)
    pOut->attack = BLEND(attack);
    pOut->move = BLEND(move);
    pOut->guardClose = BLEND(guardClose);
    pOut->reaction = BLEND(reaction);
    pOut->power = BLEND(power);
    pOut->startInLine = BLEND(startInLine);
    pOut->startOffLine = BLEND(startOffLine);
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

/**
 * @brief Converts a parameter to a ratio, at most one
 */
static inline f32 GetRateMax1(u8 value) {
    f32 rate = value / 255.0f;
    if (rate > 1.0f) {
        rate = 1.0f;
    }
    return rate;
}

/**
 * @brief Gets a random value from zero up to a maximum
 */
static inline f32 RandF(f32 max) {
    return max * RPUtlRandom::getF32();
}

//! Draws a random number: true in value / 255 of all cases
#define IS_CHANCE(value) (GetRate(value) > RPUtlRandom::getF32())

/**
 * @brief Gets how far the boxer sways to each side
 *
 * @param width RPBoxCpuStyle::swayWidth
 * @param move RPBoxCpuParam::move
 * @param scale Scale of the result
 */
static f32 GetSwayWidth(u8 width, u8 move, f32 scale = 1.0f) {
    f32 moveRate = GetRate(move);
    f32 widthRate = GetRate(width);
    return scale * RPBoxLerp(widthRate, 0.6f, 1.0f) *
           RPBoxLerp(moveRate, 0.1f, 0.8f);
}

/**
 * @brief Gets how much mSwayPhase changes per frame
 *
 * @param speed RPBoxCpuParam::speed
 * @param scale Scale of the result
 */
static f32 GetSwaySpeed(u8 speed, f32 scale = 1.0f) {
    return scale * RPBoxLerp(GetRate(speed), 0.02f, 0.08f);
}

/**
 * @brief Gets a random scale from 0.9 to 1.1
 */
static f32 GetRandomScale() {
    return 1.0f + RandF(0.2f) - 0.1f;
}

/**
 * @brief Gets how much the boxer wants to attack, from 0 to 2
 * @details Zero in the half of the rhythm where GetRestRhythm is not.
 */
f32 RPBoxCtrlCpu::GetAttackRhythm() const {
    f32 rad = NW4R_MATH_PI * (2.0f * mRhythmPhase);
    return 2.0f * RPBoxGetRatio(nw4r::math::SinRad(rad), 0.0f, 1.0f);
}

/**
 * @brief Gets how much the boxer wants to rest, from 0 to 2
 */
inline f32 RPBoxCtrlCpu::GetRestRhythm() const {
    return 2.0f *
           RPBoxGetRatio(
               -nw4r::math::SinRad(NW4R_MATH_PI * (2.0f * mRhythmPhase)), 0.0f,
               1.0f);
}

static inline bool IsLeftHand(const RPBoxBoxer* pBoxer) {
    return pBoxer->mModeFlags & RPBoxBoxer::EFlag_LeftHand;
}

/**
 * @brief Tests whether the right hand of a boxer is used more
 * @details The result is also the index of that hand, see EHand.
 */
// MATCH: RPBoxBoxer::GetMainSide gives other instructions here.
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
 * @brief Gets a random speed within a tenth of a value, in a random direction
 */
static inline f32 GetRandomSpeed(f32 speed) {
    f32 change = RandF(0.2f);
    f32 sign = GetRandomSign();
    return sign * (speed * (1.0f + change - 0.1f));
}

/**
 * @brief Gets the sign of a value, -1 for zero
 */
static inline f32 GetSign(f32 value) {
    return value > 0.0f ? 1.0f : -1.0f;
}

/**
 * @brief Keeps a phase between -1 and 1 by going around
 */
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
 * @details RPBoxMain sets EStatus_0 while a round runs, and EStatus_5 while it
 * explains the controls.
 */
static inline bool IsFight(const RPBoxDirector* pDirector) {
    return (pDirector->mStatus & RPBoxDirector::EStatus_0) &&
           !(pDirector->mStatus & RPBoxDirector::EStatus_5);
}

/**
 * @brief Moves the sway to the side on by one frame
 * @details mSwayPhase runs around in units of half a turn. The cosine, the sine
 * and the curve together make the boxer slow at both ends.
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
 * @brief Picks a random size, speed and direction for the sway
 */
inline void RPBoxCtrlCpu::StartSway() {
    mSwayWidth = GetSwayWidth(mStyle.swayWidth, mParam.move) *
                 (1.0f + RandF(0.2f) - 0.1f);
    f32 change = RandF(0.2f);
    f32 speed = GetSwaySpeed(mParam.speed);
    f32 sign = GetRandomSign();
    mSwaySpeed = sign * (speed * (1.0f + change - 0.1f));
}

/**
 * @brief Moves the middle of the sway at random
 * @details Only the X of mBaseLean is used.
 */
inline void RPBoxCtrlCpu::ShiftBase() {
    nw4r::math::VEC2 move(GetRandomBoth(0.2f, 0.8f), GetRandomBoth(0.2f, 0.8f));

    mBaseLean.x = Wrap(mBaseLean.x + move.x * GetRateMax1(mParam.shift));
    mBaseLean.y =
        Wrap(mBaseLean.y + move.y * (0.3f * GetRateMax1(mParam.shift)));
}

/**
 * @brief Gets the scale of GetAlignRange, from 2 for a slow boxer to 1
 */
inline f32 RPBoxCtrlCpu::GetSpeedScale() const {
    return RPBoxLerp(GetRate(mParam.speed), 2.0f, 1.0f);
}

/**
 * @brief Gets how far the boxer may be out of line for a good punch
 * @details Compared with the difference between GetLeanX and GetFoeLeanX. The
 * range is wider when the opponent leans further.
 */
inline f32 RPBoxCtrlCpu::GetAlignRange() const {
    f32 target = GetFoeLeanX(mpCtrl->mpBoxer);
    return RPBoxLerp(nw4r::math::FAbs(target), 0.1f, 0.2f) * GetSpeedScale();
}

/**
 * @brief Moves one glove up and back once
 * @details The two sines make it fast on the way up, which ends after a third
 * of the time.
 *
 * @param ratio Progress of the motion, from 0 to 1
 */
void RPBoxCtrlCpu::MotionOne(f32 /* frame */, f32 ratio) {
    f32 value = nw4r::math::SinRad(
        NW4R_MATH_PI *
        nw4r::math::SinRad(0.5f * (NW4R_MATH_PI * ratio)));

    mMotionTilt[mMotionHand].x =
        gRPBoxSideSigns[mMotionHand] * (value * sMotionOne.x);
    mMotionTilt[mMotionHand].y = value * sMotionOne.y;
    mMotionSign[mMotionHand].y = 1.0f;
}

/**
 * @brief Moves one glove around a circle once
 * @details The direction depends on the signs that the motion before has left,
 * which are random after MotionNone.
 *
 * @param ratio Progress of the motion, from 0 to 1
 */
void RPBoxCtrlCpu::MotionCircle(f32 /* frame */, f32 ratio) {
    mMotionTilt[mMotionHand].x =
        gRPBoxSideSigns[mMotionHand] *
        (sMotionCircle.x *
         nw4r::math::CosRad(2.0f * (NW4R_MATH_PI * ratio)));
    mMotionTilt[mMotionHand].y =
        sMotionCircle.y * nw4r::math::SinRad(2.0f * (NW4R_MATH_PI * ratio));
}

/**
 * @brief Moves both gloves up and back once, with the timing of MotionOne
 *
 * @param ratio Progress of the motion, from 0 to 1
 */
void RPBoxCtrlCpu::MotionBoth(f32 /* frame */, f32 ratio) {
    f32 value = nw4r::math::SinRad(
        NW4R_MATH_PI *
        nw4r::math::SinRad(0.5f * (NW4R_MATH_PI * ratio)));

    for (int i = 0; i < HAND_MAX; i++) {
        mMotionTilt[i].x = gRPBoxSideSigns[i] * (value * sMotionBoth.x);
        mMotionTilt[i].y = value * sMotionBoth.y;
        mMotionSign[i].x = 1.0f;
        mMotionSign[i].y = 1.0f;
    }
}

/**
 * @brief Keeps the gloves still and draws the signs for the next motion
 */
void RPBoxCtrlCpu::MotionNone(f32 /* frame */, f32 /* ratio */) {
    for (int i = 0; i < HAND_MAX; i++) {
        mMotionTilt[i].x = 0.0f;
        mMotionTilt[i].y = 0.0f;
        mMotionSign[i].x = GetRandomSign();
        mMotionSign[i].y = GetRandomSign();
    }
}

/**
 * @brief Blends two values with a speed, 0 to 255
 */
static inline f32 LerpSpeed(int speed, f32 from, f32 to) {
    return from * (1.0f - speed / 255.0f) + to * (speed / 255.0f);
}

/**
 * @brief Leans forwards or backwards, to a target or away from it
 * @details A negative speed moves to mAwayLean.y instead. That point jumps to
 * the other side of zero when it is too close to the target.
 *
 * Unlike in MoveX the step is subtracted here, and mMove.y gets the speed
 * instead of the step. Whether the original wanted that is unknown.
 *
 * @param speed Speed up to 255, negative to get away
 * @param target Target, in the units of GetLeanY
 * @param unused Not used, always false
 */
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

        // Too close to the target, so pick the other side
        if (nw4r::math::FAbs(mAwayLean.y - target) < 2.0f * rate) {
            mAwayLean.y = rate * -GetSign(target);
        }
        MoveY(-speed, mAwayLean.y, unused);
    }
}

/**
 * @brief Leans to the side, to a target or away from it
 * @details A negative speed moves to mAwayLean.x instead. That point jumps away
 * when it is too close to the target.
 *
 * @param speed Speed up to 255, negative to get away
 * @param target Target, in the units of GetLeanX
 * @param unused Not used, always false
 */
void RPBoxCtrlCpu::MoveX(int speed, f32 target, BOOL unused) {
    if (nw4r::math::FAbs(speed) > 255.0f) {
        speed = 255.0f * GetSign(speed);
    }

    f32 lean = GetLeanX(mpCtrl->mpBoxer);

    if (speed >= 0) {
        // A target far to the side is reached faster
        f32 ratio = LerpSpeed(
            speed, RPBoxLerp(nw4r::math::FAbs(target), 0.2f, 1.2f), 1.2f);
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
 * @brief Gets the scale of the power for a harder opponent (guess)
 * @details Never applied, because Stub_802CB9C4 is always false.
 */
static f32 GetHardPower() {
    return 1.8f;
}

/**
 * @brief Punches with mPunchHand
 * @details The power is random, within a tenth of the parameter.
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

    // Only half the chance for the first punch of an attack
    f32 scale = mPunchCount == 0 ? 0.5f : 1.0f;
    if (mParam.closeA / 255.0f * scale > RPUtlRandom::getF32()) {
        mpInputs[mPunchHand].flags |= RPBoxArmInput::EFlag_CloseA;
    }
}

/**
 * @brief Warms up while there is nothing to fight
 * @details Sways a little and sometimes punches the air or moves a glove. Goes
 * to EState_Watch when the fight runs.
 *
 * @param stepFrame Frames since the step began
 */
void RPBoxCtrlCpu::StateIdle(int /* step */, f32 /* frame */, f32 stepFrame) {
    if (0.0f == stepFrame) {
        mSwayWidth = 0.1f;
        mSway.x = mSway.y = 0.0f;
        mSwaySpeed = GetRandomSpeed(0.02f);
    }

    CalcSway();

    // No punches while the game explains the controls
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

/**
 * @brief Gets away from the opponent, then goes back to EState_Watch
 * @details After a hit the boxer may sway around a new middle. Otherwise the
 * character decides: it moves away, or it stays in line with the opponent. The
 * dodge can end early once the opponent has moved to the side.
 *
 * @param step EDodgeStep
 * @param stepFrame Frames since the step began
 */
void RPBoxCtrlCpu::StateDodge(int step, f32 /* frame */, f32 stepFrame) {
    int speed = mParam.move + mParam.speed;
    // Length of a step: from two seconds down to one
    f32 time = RPBoxLerp(GetRate(mParam.move), 120.0f, 60.0f);

    MoveY(speed, GetLeanY(mpCtrl->mpBoxer->mpOpponent), FALSE);
    CalcSway();

    switch (step) {
    case EDodgeStep_Select: {
        if (0.0f == stepFrame) {
            mDodgeLean.x = GetFoeLeanX(mpCtrl->mpBoxer);
        }

        if (mpCtrl->mpBoxer->mActionMgr.GetState() == RPBoxBoxer::EAction_Hit) {
            if (IS_CHANCE(mParam.move)) {
                f32 sign = GetRandomSign();
                mBaseLean.x =
                    0.5f * (mParam.counter / 255.0f * sign) +
                    GetLeanX(mpCtrl->mpBoxer);
                mStepMgr.ChangeState(EDodgeStep_Sway);
            } else {
                mStepMgr.ChangeState(EDodgeStep_Away);
            }
        } else if (!IS_CHANCE(mStyle.step)) {
            mStepMgr.ChangeState(EDodgeStep_Away);
        } else {
            mStepMgr.ChangeState(EDodgeStep_Follow);
        }
        break;
    }

    case EDodgeStep_Away: {
        if (0.0f == stepFrame) {
            mAwayLean.x = GetLeanX(mpCtrl->mpBoxer);
            mAwayLean.y = GetLeanY(mpCtrl->mpBoxer);
        }

        MoveX(-speed, GetFoeLeanX(mpCtrl->mpBoxer), FALSE);
        if (stepFrame >= time * GetRandomScale()) {
            mStepMgr.ChangeState(EDodgeStep_End);
        }
        break;
    }

    case EDodgeStep_Follow: {
        MoveX(speed, GetFoeLeanX(mpCtrl->mpBoxer), FALSE);
        if (!mpCtrl->mpBoxer->IsAction(EBoxerIs_Block) &&
            stepFrame >= time * GetRandomScale()) {
            mStepMgr.ChangeState(EDodgeStep_End);
        }
        break;
    }

    case EDodgeStep_Sway: {
        if (0.0f == stepFrame) {
            StartSway();
        }
        if (stepFrame >= time * GetRandomScale()) {
            mStepMgr.ChangeState(EDodgeStep_End);
        }
        break;
    }

    case EDodgeStep_End: {
        ShiftBase();
        mStateMgr.ChangeState(EState_Watch);
        break;
    }
    }

    // The opponent has moved to the side since the dodge began
    f32 diff = mDodgeLean.x - GetFoeLeanX(mpCtrl->mpBoxer);
    if (nw4r::math::FAbs(diff) >= 0.3f && IS_CHANCE(mParam.move)) {
        mStepMgr.ChangeState(EDodgeStep_End);
    }
}

/**
 * @brief Gets in line with the opponent and punches, maybe several times
 * @details Aim, wind up, punch, judge the result. A hit can lead to the next
 * punch with the other hand, a failed punch to a new attack. All else ends in
 * EState_Watch or EState_Dodge.
 *
 * @param step EAttackStep
 * @param frame Frames since the attack began
 * @param stepFrame Frames since the step began
 */
void RPBoxCtrlCpu::StateAttack(int step, f32 frame, f32 stepFrame) {
    if (0.0f == frame) {
        mPunchCount = 0;
        mLastHand = -1;
        mAttackLean.x = GetLeanX(mpCtrl->mpBoxer);
        mAttackLean.y = GetLeanY(mpCtrl->mpBoxer);
        mAwayLean.x = GetLeanX(mpCtrl->mpBoxer);
        mAwayLean.y = GetLeanY(mpCtrl->mpBoxer);
    }

    int speed = mParam.attackSpeed + mParam.attack;
    // Move up to twice as fast when the opponent's gloves are apart. unk10C is
    // one when they are together
    f32 foeGuard = mpCtrl->mpBoxer->mpOpponent->unk10C;
    f32 rate = 1.0f + mParam.attack / 255.0f * (1.0f - foeGuard);

    if (mPunchCount != 0) {
        // MATCH: The result is not used, but the random number is drawn
        BOOL unused = IS_CHANCE(mParam.combo);
    }

    MoveX(speed * rate, GetFoeLeanX(mpCtrl->mpBoxer), FALSE);
    MoveY(-static_cast<int>(speed * rate),
          GetLeanY(mpCtrl->mpBoxer->mpOpponent), FALSE);

    switch (step) {
    case EAttackStep_Aim: {
        const RPBoxBoxer* pBoxer = mpCtrl->mpBoxer;

        // While the boxer dodges a punch, it waits a moment and punches back
        if (RPBoxScene::GetInstance()->GetDirector()->IsAction2(
                pBoxer->unk18)) {
            if (IS_CHANCE(mParam.reaction) && stepFrame >= 13.0f) {
                mStepMgr.ChangeState(EAttackStep_Punch);
            }
        } else {
            f32 target = GetFoeLeanX(pBoxer);
            f32 dist = nw4r::math::FAbs(GetLeanX(pBoxer) - target);

            if (dist <= GetAlignRange()) {
                mStepMgr.ChangeState(EAttackStep_WindUp);
            } else {
                // Out of line for too long: give up, or punch anyway
                f32 time = RPBoxLerp(GetRate(mParam.attack), 90.0f, 30.0f);

                if (stepFrame >= time * GetRandomScale()) {
                    if (!IS_CHANCE(mStyle.rhythm)) {
                        mStepMgr.ChangeState(EAttackStep_End);
                    } else {
                        mStepMgr.ChangeState(EAttackStep_WindUp);
                    }
                }
            }
        }
        break;
    }

    case EAttackStep_WindUp: {
        if (0.0f == stepFrame) {
            if (mPunchCount == 0) {
                // First punch: move the gloves, and punch when they stop
                int hand = IsRightHand(mpCtrl->mpBoxer);
                if (!IS_CHANCE(mParam.mainHand)) {
                    hand = !hand ? EHand_Right : EHand_Left;
                }
                mPunchHand = mMotionHand = hand;
                mMotionMgr.ChangeState(static_cast<EMotion>(
                    static_cast<int>(EMotion_Max * RPUtlRandom::getF32())));
            } else {
                // Next punch: the other hand, at once
                if (IS_CHANCE(mParam.attack)) {
                    ShiftBase();
                }
                s8 last = mLastHand;
                mStepMgr.ChangeState(EAttackStep_Punch);
                mPunchHand = !last;
            }
        } else if (mMotionMgr.GetState() == EMotion_None &&
                   mMotionMgr.GetNextState() ==
                       RPBoxStateMgr<EMotion>::STATE_NONE) {
            mStepMgr.ChangeState(EAttackStep_Punch);
        }
        break;
    }

    case EAttackStep_Punch: {
        Punch();
        mStepMgr.ChangeState(EAttackStep_Judge);
        mPunchCount++;
        break;
    }

    case EAttackStep_Judge: {
        BOOL isMiss = FALSE;
        BOOL isHit = FALSE;
        EHand hand = static_cast<EHand>(mLastHand);
        RPBoxArm* pArm = mpCtrl->mpBoxer->GetArm(hand);
        // GetPunchFrame runs from 0 to 3: the arm starts to return at 2. A slow
        // reaction waits longer
        f32 wait = 1.0f + 2.0f * RPBoxLerp(1.0f - GetRate(mParam.reaction),
                                           0.01f, 0.99f);
        f32 punchFrame = pArm->GetPunchFrame();

        // The boxer reads its progress before the arm starts to punch, so it is
        // still 0 in the first frame of this step, unless an earlier punch is
        // still under way. The result is then judged before the punch can land
        f32 progress = mpCtrl->mpBoxer->unk3CC;
        if (0.0f == progress || punchFrame > wait ||
            pArm->GetAction() == RPBoxArm::EAction_Guard) {
            if (static_cast<RPBoxPunch::EResult>(pArm->mPunch.mResult) ==
                    RPBoxPunch::EResult_Body ||
                static_cast<RPBoxPunch::EResult>(pArm->mPunch.mResult) ==
                    RPBoxPunch::EResult_Head) {
                isHit = TRUE;
            } else if (static_cast<RPBoxPunch::EResult>(
                           pArm->mPunch.mResult) ==
                       RPBoxPunch::EResult_Glove) {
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
                mStepMgr.ChangeState(EAttackStep_WindUp);
            } else {
                mStepMgr.ChangeState(EAttackStep_End);
            }
        } else if (isMiss) {
            // Rest, or start over if the rhythm allows an attack
            if (GetRestRhythm() > RPUtlRandom::getF32()) {
                mStepMgr.ChangeState(EAttackStep_End);
            } else if (IS_CHANCE(mParam.again) &&
                       GetAttackRhythm()) {
                mStepMgr.ChangeState(EAttackStep_Aim);
            } else {
                mStepMgr.ChangeState(EAttackStep_End);
            }
        }
        break;
    }

    case EAttackStep_End: {
        mStateMgr.ChangeState(EState_Watch);
        break;
    }
    }
}

/**
 * @brief Moves in front of the opponent and waits for a chance to attack
 * @details Takes turns between swaying and getting in line with the opponent,
 * and now and then steps to the side and back. Each frame it may start an
 * attack, if the rhythm allows one. The chance depends on how well the boxers
 * are in line.
 *
 * @param step EWatchStep
 * @param stepFrame Frames since the step began
 */
void RPBoxCtrlCpu::StateWatch(int step, f32 /* frame */, f32 stepFrame) {
    BOOL isMoveY = TRUE;
    BOOL isSway = TRUE;
    BOOL isStart = FALSE;
    // Length of a step: from two seconds down to one
    f32 time = RPBoxLerp(GetRate(mParam.reaction), 120.0f, 60.0f);
    bool isTime = stepFrame >= time * GetRandomScale();

    switch (step) {
    case EWatchStep_Sway: {
        if (0.0f == stepFrame) {
            StartSway();
            ShiftBase();
            isStart = TRUE;
        }

        if (isTime) {
            // @bug Always true, since the value is never negative. So
            // EWatchStep_Away is never used
            if (GetAttackRhythm() >= 0.0f) {
                mStepMgr.ChangeState(EWatchStep_Follow);
            } else {
                mStepMgr.ChangeState(EWatchStep_Away);
            }
        }
        break;
    }

    case EWatchStep_Away: {
        if (0.0f == stepFrame) {
            mAwayLean.x = GetLeanX(mpCtrl->mpBoxer);
            mAwayLean.y = GetLeanY(mpCtrl->mpBoxer);
        } else if (isTime) {
            mStepMgr.ChangeState(EWatchStep_Sway);
        }
        MoveX(-mParam.speed, GetFoeLeanX(mpCtrl->mpBoxer), FALSE);
        break;
    }

    case EWatchStep_Follow: {
        MoveX(mParam.speed, GetFoeLeanX(mpCtrl->mpBoxer), FALSE);
        if (isTime) {
            mStepMgr.ChangeState(EWatchStep_Sway);
        }
        isSway = FALSE;
        break;
    }

    case EWatchStep_Side: {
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

            // Keep the end between -0.5 and 0.5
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

        if (isTime &&
            (nw4r::math::FAbs(GetLeanX(mpCtrl->mpBoxer) - mStepEnd.x) <=
                 0.1f ||
             nw4r::math::FAbs(GetLeanY(mpCtrl->mpBoxer) - mStepEnd.y) <=
                 0.1f)) {
            mStepMgr.ChangeState(EWatchStep_Return);
        }
        isMoveY = FALSE;
        break;
    }

    case EWatchStep_Return: {
        MoveX(mParam.speed, mStepStart.x, FALSE);
        MoveY(mParam.speed, mStepStart.y, FALSE);

        if (nw4r::math::FAbs(GetLeanX(mpCtrl->mpBoxer) - mStepStart.x) <=
                0.1f ||
            nw4r::math::FAbs(GetLeanY(mpCtrl->mpBoxer) - mStepStart.y) <=
                0.1f ||
            isTime) {
            mStepMgr.ChangeState(EWatchStep_Sway);
            isStart = TRUE;
        }
        isMoveY = FALSE;
        break;
    }
    }

    // At most 3% of the starts turn into a step to the side
    if (isStart) {
        f32 chance = 0.03f * GetRateMax1(mParam.shift);
        if (chance >= RPUtlRandom::getF32()) {
            mStepMgr.ChangeState(EWatchStep_Side);
        }
    }

    if (isMoveY) {
        MoveY(mParam.speedY, GetLeanY(mpCtrl->mpBoxer->mpOpponent), FALSE);
    }
    if (isSway) {
        CalcSway();
    }

    // Look for a chance to attack: one draw per frame. In line, the chance
    // grows the better the boxers are lined up
    BOOL isAttack = FALSE;
    RPBoxBoxer* pBoxer = mpCtrl->mpBoxer;
    f32 diff = GetDiff(GetLeanX(pBoxer), GetFoeLeanX(pBoxer));
    f32 align = 1.0f - nw4r::math::FAbs(diff) / GetAlignRange();
    if (align > 0.0f) {
        f32 chance = 0.99f * mParam.startInLine / 255.0f;
        if (chance * align > RPUtlRandom::getF32()) {
            isAttack = TRUE;
        }
    } else {
        f32 chance = 0.99f * mParam.startOffLine / 255.0f;
        if (chance > RPUtlRandom::getF32()) {
            isAttack = TRUE;
        }
    }

    if (isAttack && GetAttackRhythm() > 0.0f) {
        mStateMgr.ChangeState(EState_Attack);
    }
}

/**
 * @brief Reacts to what the boxers do and may change the state
 * @details Runs before the state function. Several rules can match in one
 * frame, and the last one wins.
 */
void RPBoxCtrlCpu::Think() {
    RPBoxBoxer* pBoxer = mpCtrl->mpBoxer;
    f32 frame = pBoxer->mActionMgr.GetFrame();

    switch (pBoxer->mActionMgr.GetState()) {
    case RPBoxBoxer::EAction_1: {
        if (IsFight(RPBoxScene::GetInstance()->GetDirector())) {
            // Start with watching, but keep the state after a hit
            if (0.0f == frame && pBoxer->mActionMgr.GetPrevState() !=
                                     RPBoxBoxer::EAction_Hit) {
                mStateMgr.ChangeState(EState_Watch);
            }

            // Counter while this boxer dodges a punch
            if (RPBoxScene::GetInstance()->GetDirector()->IsAction2(
                    mpCtrl->mpBoxer->unk18) &&
                IS_CHANCE(mParam.counter)) {
                mStateMgr.ChangeState(EState_Attack);
            }

            if (mpCtrl->mpBoxer->IsAction(EBoxerIs_Hit)) {
                // Hit: get away, or strike back if the boxers are out of line
                if (IS_CHANCE(mParam.dodge)) {
                    // MATCH: Read the leans in place and keep both pointers
                    // const. GetLeanX and GetFoeLeanX change the registers.
                    const RPBoxBoxer* pSelf = mpCtrl->mpBoxer;
                    const RPBoxBoxer* pFoe = pSelf->mpOpponent;
                    f32 target = -pFoe->mpPosture->mLean.x;
                    f32 lean = pSelf->mpPosture->mLean.x;
                    if (nw4r::math::FAbs(lean - target) > GetAlignRange()) {
                        mStateMgr.ChangeState(EState_Attack);
                    } else {
                        mStateMgr.ChangeState(EState_Dodge);
                    }
                }
            } else if (mpCtrl->mpBoxer->mpOpponent->IsAction(
                           EBoxerIs_PunchStart)) {
                // The opponent starts a punch: meant to speed the rhythm up.
                // @bug The integer division always gives zero, so neither
                // branch below ever runs
                f32 rhythm = (mStyle.rhythm - 128) / 255;
                f32 ratio = GetRestRhythm();

                if (ratio > 0.0f && rhythm > 0.0f) {
                    mRhythmSpeed += 2.0f * (0.005f * rhythm);
                } else {
                    ratio = GetAttackRhythm();
                    if ((rhythm < 0.0f) & (ratio > 0.0f)) {
                        mRhythmSpeed -= 2.0f * (0.005f * rhythm);
                    }
                }
            } else {
                RPBoxBoxer* pOpponent = mpCtrl->mpBoxer->mpOpponent;

                // Attack when a punch of the opponent has hit nothing.
                // @bug The last value is not compared with a random number, so it
                // is no chance: only rhythm 255 with reaction 0 prevents this
                if (pOpponent->unk3CC > 1.0f &&
                    pOpponent->GetHitArm()->mPunch.mResult ==
                        RPBoxPunch::EResult_None &&
                    2.0f * (1.0f - mStyle.rhythm / 255.0f +
                            mParam.reaction / 255.0f)) {
                    mStateMgr.ChangeState(EState_Attack);
                }
            }

            // Attack when the opponent's gloves are apart, see StateAttack
            f32 chance = RandF(GetRate(mParam.attack));
            f32 foeGuard = mpCtrl->mpBoxer->mpOpponent->unk10C;
            if (foeGuard <= chance && IS_CHANCE(mParam.startInLine)) {
                const RPBoxBoxer* pSelf = mpCtrl->mpBoxer;
                f32 target = GetFoeLeanX(pSelf);
                f32 diff = GetDiff(GetLeanX(pSelf), target);
                // The sign stays here, unlike in the other tests: every
                // negative difference passes
                if (diff <= GetAlignRange()) {
                    mStateMgr.ChangeState(EState_Attack);
                }
            }
        } else {
            mStateMgr.ChangeState(EState_Idle);
        }
        break;
    }

    case RPBoxBoxer::EAction_Down:
    case RPBoxBoxer::EAction_GetUp:
    case RPBoxBoxer::EAction_6:
    case RPBoxBoxer::EAction_8: {
        if (0.0f == frame) {
            mStateMgr.ChangeState(EState_Idle);
        }
        break;
    }

    case RPBoxBoxer::EAction_7: {
        if (0.0f == frame) {
            mStateMgr.ChangeState(EState_Watch);
        }
        break;
    }
    }
}

/**
 * @brief Sets up the behavior for the skill (mLevel) and the character (mBoxId)
 */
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
 * @brief Points a glove of the trainer at the place of its mitt
 */
static inline void SetTilt(RPBoxArmInput* pInput,
                           const nw4r::math::VEC3& rPos) {
    pInput->tilt.x = rPos.x;
    pInput->tilt.y = rPos.y;
    pInput->tilt.z = rPos.y;
}

/**
 * @brief Updates the trainer in the mitt training
 * @details Counts the points of the player, lets the pattern move the mitts and
 * holds the gloves there.
 */
void RPBoxCtrlCpu::CalcMitt() {
    for (int i = 0; i < HAND_MAX; i++) {
        RPBoxArm* pArm = mpCtrl->mpBoxer->GetArm(i);

        if (pArm->IsFlag2(RPBoxArm::EFlag2_24)) {
            // The player hit the mitt while it was held out
            if (mpMittPattern->IsReady(i) &&
                !mpMittPattern->IsStop()) {
                mpCtrl->unk4 += RPBoxMittPattern::sHitScore;
            }
            mpMittPattern->GetMitt(i).mFlags |=
                RPBoxMitt::EFlag_Close | RPBoxMitt::EFlag_Hit;
        } else if (pArm->IsFlag2(RPBoxArm::EFlag2_25)) {
            // The player hit it at any other time
            if (!mpMittPattern->IsStop()) {
                mpCtrl->unk6 += RPBoxMittPattern::sBadScore;
            }
            mpMittPattern->unkF2 |= 1;
        }
    }

    // The player hit the trainer
    if (mpCtrl->mpBoxer->IsAction(EBoxerIs_Hit)) {
        if (!mpMittPattern->IsStop()) {
            mpCtrl->unk6 += RPBoxMittPattern::sMissScore;
        }
        mpMittPattern->unkF2 |= 1;
    }

    // Points won less points lost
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

/**
 * @brief Updates a CPU boxer in a match and writes the input of both arms
 * @details Picks a state, runs its function and the one of the glove motion,
 * then mixes guard, sway, lean, motion and shake into the tilt of each glove.
 */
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

    // Guard: skill holds the gloves together, a high mStyle.step holds them low
    f32 height = (mStyle.step - 128) / 128.0f;
    for (int i = 0; i < HAND_MAX; i++) {
        mGuardTilt[i].x =
            -gRPBoxSideSigns[i] *
            RPBoxLerp(GetRate(mParam.guardClose), -0.12f, 0.35f);
        mGuardTilt[i].y = -height * (height >= 0.0f ? 0.3f : 0.6f);
    }

    // The better hand drops a little when the boxer wants to attack
    f32 guard = GetAttackRhythm();
    mGuardTilt[IsRightHand(mpCtrl->mpBoxer)].y += -0.05f * guard;

    // One turn of the rhythm takes 200 frames, half of them allow an attack
    mRhythmSpeed = RPBoxLerp(0.01f, mRhythmSpeed, 0.005f);
    mRhythmPhase = Wrap(mRhythmPhase + mRhythmSpeed);

    Think();

    // A new state begins with its first step
    mStateMgr.Calc();
    if (0.0f == mStateMgr.GetFrame()) {
        mStepMgr.Reset(0);
    }

    mMotionMgr.Calc();

    // Glove motion: up to 45 frames, and always 45 outside the fight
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

    // Slow down when the lean changes sides
    if (mLean.x * last.x < 0.0f) {
        mLean.x = RPBoxLerp(0.2f, last.x, mLean.x);
    }

    // Shake of the gloves, at a random speed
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

    // Blends from the idle pose to the fight
    f32 active = 1.0f;
    if (!IsFight(RPBoxScene::GetInstance()->GetDirector())) {
        active = 0.0f;
    }
    mActiveRatio = RPBoxLerp(0.1f, mActiveRatio, active);

    // MATCH: The lean is not used below, but the original calculates it
    nw4r::math::VEC2 lean(GetLeanX(mpCtrl->mpBoxer),
                          GetLeanY(mpCtrl->mpBoxer));
    lean.x = nw4r::math::FAbs(lean.x) *
             (GetSign(lean.x) * (2.0f - nw4r::math::FAbs(lean.x)));
    lean.y = nw4r::math::FAbs(lean.y) *
             (GetSign(lean.y) * (2.0f - nw4r::math::FAbs(lean.y)));

    // The less the state moves the body, the more the sway counts. The fourth
    // power makes even a small move take over
    nw4r::math::VEC2 sway(mSwayRatio * mSway.x, mSwayRatio * mSway.y);
    nw4r::math::VEC2 still(1.0f - nw4r::math::FAbs(mMove.x),
                           1.0f - nw4r::math::FAbs(mMove.y));
    still.x = still.x * still.x;
    still.y = still.y * still.y;
    still.x = still.x * still.x;
    still.y = still.y * still.y;

    // Mix the tilt of each glove
    for (int i = 0; i < HAND_MAX; i++) {
        nw4r::math::VEC2 guardTilt(
            mGuardTilt[i].x * RPBoxLerp(nw4r::math::FAbs(mMove.x), 1.0f, 0.0f),
            mGuardTilt[i].y * RPBoxLerp(nw4r::math::FAbs(mMove.y), 1.0f, 0.0f));
        if (!IsFight(RPBoxScene::GetInstance()->GetDirector())) {
            guardTilt.y = -0.2f;
        }

        nw4r::math::VEC2 motion(mMotionSign[i].x * mMotionTilt[i].x,
                                mMotionSign[i].y * mMotionTilt[i].y);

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

        // A real controller gives a vector of length one, so Y takes the rest
        f32 length = PSVECMag(tilt);
        if (length > 1.0f) {
            tilt /= length;
            length = 1.0f;
        }
        tilt.y = nw4r::math::FSqrt(1.0f - length * length);

        // Follow the new tilt with a small delay
        f32 rate = 0.95f * RP_DEBUG_STUB_7::GetFrameStep();
        mpInputs[i].tilt.x =
            RPBoxLerp(rate, mpLastInputs[i].tilt.x, tilt.x);
        mpInputs[i].tilt.y =
            RPBoxLerp(rate, mpLastInputs[i].tilt.y, tilt.y);
        mpInputs[i].tilt.z =
            RPBoxLerp(rate, mpLastInputs[i].tilt.z, tilt.z);
    }
}

/**
 * @brief Clears the movement and sets the behavior up again
 * @details RPBoxCtrl::Restart sets mBoxId and mLevel before.
 */
void RPBoxCtrlCpu::Restart() {
    mPunchCount = 0;
    mSwayPhase = 0.0f;
    mSwaySpeed = 0.0f;
    mSwayWidth = 0.0f;
    mLastHand = 0;

    mMove = mDodgeLean = mAwayLean = mBaseLean = mStepStart = mStepEnd =
        mAttackLean = RPUtlDohMath::VEC2_ZERO;
    mSway = RPUtlDohMath::VEC2_ZERO;
    mLean = RPUtlDohMath::VEC2_ZERO;

    for (int i = 0; i < HAND_MAX; i++) {
        mGuardTilt[i] = RPUtlDohMath::VEC2_ZERO;
        mShakePhase[i] = RPUtlDohMath::VEC2_ZERO;
        mMotionTilt[i] = RPUtlDohMath::VEC2_ZERO;
        mMotionSign[i] = RPUtlDohMath::VEC2_ZERO;
        unk138[i] = RPUtlDohMath::VEC2_ZERO;
    }

    mPunchHand = mMotionHand = IsRightHand(mpCtrl->mpBoxer);
    mRhythmSpeed = 0.005f;
    mRhythmPhase = 0.0f;
    mActiveRatio = 0.0f;
    mSwayRatio = 0.0f;

    SetupParam();
}

/**
 * @brief Resets everything, as the first character with no skill
 * @details RPBoxCtrl::Restart sets the real ones afterwards.
 */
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
    // Boxer 2 is the trainer
    if (pCtrl->mpBoxer->GetNo() == 2) {
        mpMittPattern = new RPBoxMittPattern();
    }

    mpInputs = pCtrl->mInputs;
    mpLastInputs = pCtrl->mLastInputs;
}

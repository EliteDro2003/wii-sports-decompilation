#include <Pack/RPSports/RPBoxScene/RPBoxUtl.h>
#include <Pack/RPSports/RPBoxScene/RPBoxWeave.h>
#include <Pack/RPUtility/RPUtlDohMath.h>
#include <Pack/RPUtility/RPUtlDohObjMgrBase.h>

/**
 * @brief Multiplies two vectors by component
 */
inline void MultVec(nw4r::math::VEC3* pOut, const nw4r::math::VEC3& rA,
                    const nw4r::math::VEC3& rB) {
    pOut->x = rA.x * rB.x;
    pOut->y = rA.y * rB.y;
    pOut->z = rA.z * rB.z;
}

/**
 * @brief Moves a value from one range to another and limits it to that
 */
inline f32 MapRange(f32 value, f32 start, f32 end, f32 outStart, f32 outEnd) {
    return RPBoxLerp(RPBoxGetRatio(value, start, end), outStart, outEnd);
}

/**
 * @brief Gets the sign of a value
 */
inline f32 GetSign(f32 value) {
    return value > 0.0f ? 1.0f : -1.0f;
}

/**
 * @brief Calculates the lean and the turn from the tilt of the hands
 *
 * @param mode Strengths to use
 * @param rate Part of the way to the new lean in this frame, 0 to 1
 */
void RPBoxWeave::Calc(EMode mode, f32 rate) {
    f32 paramRate = mParamRate * RPUtlDohObjMgrBase::GetFrameStep();
    nw4r::math::VEC3 sizes[SIDE_MAX];

    // Move the strengths to the ones of the mode
    nw4r::math::VEC3 lean;
    nw4r::math::VEC3 angle;
    lean = mParams[mode].lean;
    angle = mParams[mode].angle;
    mAngleRate.x = RPBoxLerp(paramRate, mAngleRate.x, angle.x);
    mAngleRate.y = RPBoxLerp(paramRate, mAngleRate.y, angle.y);
    mAngleRate.z = RPBoxLerp(paramRate, mAngleRate.z, angle.z);
    mLeanRate.x = RPBoxLerp(paramRate, mLeanRate.x, lean.x);
    mLeanRate.y = RPBoxLerp(paramRate, mLeanRate.y, lean.y);
    mLeanRate.z = RPBoxLerp(paramRate, mLeanRate.z, lean.z);

    // Sum and difference of the hands. In X, the difference compares only how
    // far the hands tilt, not to which side
    for (int i = 0; i < SIDE_MAX; i++) {
        sizes[i].x = nw4r::math::FAbs(mTilts[i].x);
        sizes[i].y = mTilts[i].y;
        sizes[i].z = mTilts[i].z;
    }

    nw4r::math::VEC3 sum;
    nw4r::math::VEC3Add(&sum, &mTilts[0], &mTilts[1]);
    sum.y = MapRange(sum.y, -0.8f, 1.0f, -1.0f, 1.0f);
    nw4r::math::VEC3 diff;
    nw4r::math::VEC3Sub(&diff, &sizes[0], &sizes[1]);

    // The more the hands differ, the less the body tilts and leans
    nw4r::math::VEC3 weight(
        1.0f - RPBoxGetRatio(nw4r::math::FAbs(diff.x), 0.0f, mAngleMax.x),
        1.0f - RPBoxGetRatio(nw4r::math::FAbs(diff.y), 0.0f, mAngleMax.y),
        0.0f);
    nw4r::math::VEC3 target(0.5f * sum.y * weight.y, 0.5f * diff.y,
                            0.5f * sum.x * weight.x);

    nw4r::math::VEC3 leanWeight(
        1.0f - RPBoxGetRatio(nw4r::math::FAbs(diff.x), 0.0f, mLeanMax.x),
        1.0f - RPBoxGetRatio(nw4r::math::FAbs(diff.y), 0.0f, mLeanMax.y),
        0.0f);
    nw4r::math::VEC3 leanTarget(0.5f * sum.x * leanWeight.x, 0.0f,
                                0.5f * -sum.y * leanWeight.y);

    // The lean follows its target, the angle takes it over at once
    f32 angleRate = 1.0f;
    mAngleBase.x = RPBoxLerp(angleRate, mAngleBase.x, target.x);
    mAngleBase.y = RPBoxLerp(angleRate, mAngleBase.y, target.y);
    mAngleBase.z = RPBoxLerp(angleRate, mAngleBase.z, target.z);
    mLeanBase.x = RPBoxLerp(rate, mLeanBase.x, leanTarget.x);
    mLeanBase.z = RPBoxLerp(rate, mLeanBase.z, leanTarget.z);
    // Leaning also moves the body down. The Z part uses the last lean
    f32 down = mLean.z > 0.0f ? mDownFront : mDownBack;
    f32 height = mLeanBase.z * down;
    mLeanBase.y = mDownX * nw4r::math::FAbs(mLeanBase.x) + height;

    // Apply the strengths
    MultVec(&mAngle, mAngleBase, mAngleRate);
    MultVec(&mLean, mLeanBase, mLeanRate);

    // Compare the lean with the one of a few frames ago
    if (RPUtlDohObjMgrBase::IsFrameTick()) {
        mpHistory->push(&mLean);
    }

    nw4r::math::VEC3Sub(&mMove, &mLean, mpHistory->get(mMoveFrame));
    mMove.x = GetSign(mMove.x) * RPBoxGetRatio(nw4r::math::FAbs(mMove.x),
                                                  mMoveMin.x, mMoveMax.x);
    mMove.y = GetSign(mMove.y) * RPBoxGetRatio(nw4r::math::FAbs(mMove.y),
                                                  mMoveMin.y, mMoveMax.y);
    mMove.z = GetSign(mMove.z) * RPBoxGetRatio(nw4r::math::FAbs(mMove.z),
                                                  mMoveMin.z, mMoveMax.z);
    mMoveLength = RPBoxGetRatio(PSVECMag(mMove), 0.5f, 2.0f);

    // Find the hand with an old tilt
    if (mOldTiltRates[0] > mOldTiltRates[1]) {
        mOldTiltSide = mOldTiltRates[0];
    } else {
        mOldTiltSide = -mOldTiltRates[1];
    }
    mOldTiltSide = GetSign(mOldTiltSide) *
                   RPBoxGetRatio(nw4r::math::FAbs(mOldTiltSide), 0.0f, 1.0f);
}

/**
 * @brief Sets how one hand is tilted
 *
 * @param side Hand
 * @param pTilt Tilt after the correction
 * @param pRawTilt Tilt from the controller
 * @param rate 1 for an old tilt, 0 for a current one
 */
void RPBoxWeave::SetTilt(u8 side, const nw4r::math::VEC3* pTilt,
                         const nw4r::math::VEC3* pRawTilt, f32 rate) {
    mTilts[side] = *pTilt;
    mRawTilts[side] = *pRawTilt;
    mOldTiltRates[side] = rate;
}

/**
 * @brief Goes back to no lean and no turn, with the full strengths
 */
void RPBoxWeave::Reset() {
    for (int i = 0; i < SIDE_MAX; i++) {
        mTilts[i] = RPUtlDohMath::VEC3_ZERO;
        mRawTilts[i] = RPUtlDohMath::AXIS_YP;
        mOldTiltRates[i] = 0.0f;
    }

    mLean = mAngle = mLeanBase = mAngleBase = mMove = RPUtlDohMath::VEC3_ZERO;
    mLeanRate.x = mLeanRate.y = mLeanRate.z = 1.0f;
    mAngleRate.x = mAngleRate.y = mAngleRate.z = 1.0f;
    mpHistory->clear();
    mOldTiltSide = unk90 = 0.0f;
}

/**
 * @brief Sets the ranges and the strengths of all modes
 */
RPBoxWeave::RPBoxWeave() {
    mDownX = 0.5f;
    mDownFront = 0.8f;
    mDownBack = 0.6f;
    mAngleMax.x = 0.8f;
    mAngleMax.y = 1.0f;
    mAngleMax.z = 1.0f;
    mLeanMax.x = 1.2f;
    mLeanMax.y = 1.0f;
    mLeanMax.z = 1.0f;
    mParamRate = 0.05f;
    mMoveFrame = 6;

    // The upper limit of X is below the lower one, so X jumps from 0 to 1 above
    // 0.6
    nw4r::math::_VEC3 moveMin = {0.6f, 0.0f, 0.6f};
    mMoveMin.x = moveMin.x;
    mMoveMin.y = moveMin.y;
    mMoveMin.z = moveMin.z;
    nw4r::math::_VEC3 moveMax = {0.1f, 4.0f, 1.0f};
    mMoveMax.x = moveMax.x;
    mMoveMax.y = moveMax.y;
    mMoveMax.z = moveMax.z;

    Param normal = {{1.0f, 1.0f, 1.0f}, {1.0f, 1.0f, 1.0f}};
    mParams[EMode_Normal] = normal;
    Param noLean = {{0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f}};
    mParams[EMode_NoLean] = noLean;
    Param still = {{0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f}};
    mParams[EMode_Still] = still;
    Param mitt = {{0.0f, 0.4f, 0.0f}, {0.05f, 2.0f, 0.05f}};
    mParams[EMode_Mitt] = mitt;
    Param half = {{0.5f, 1.0f, 0.5f}, {0.5f, 1.0f, 0.5f}};
    mParams[EMode_Half] = half;

    mpHistory = new RPUtlRingBuffer<nw4r::math::VEC3>(60);
}

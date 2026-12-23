#include <Pack/RPSports/RPBoxScene/RPBoxUtl.h>
#include <Pack/RPSports/RPBoxScene/RPBoxWeave.h>
#include <Pack/RPUtility/RPUtlDohMath.h>
#include <Pack/RPUtility/RP_DEBUG_STUB_7.h>

/**
 * @brief Moves a vector towards another one
 */
inline void LerpTo(nw4r::math::VEC3* pVec, f32 ratio,
                   const nw4r::math::VEC3& rTo) {
    pVec->x = RPBoxLerp(ratio, pVec->x, rTo.x);
    pVec->y = RPBoxLerp(ratio, pVec->y, rTo.y);
    pVec->z = RPBoxLerp(ratio, pVec->z, rTo.z);
}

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
 * @brief Gets how far the size of a value is between two others, with the sign
 * of the value
 */
inline f32 GetSignRatio(const f32& rValue, f32 start, f32 end) {
    f32 ratio = RPBoxGetRatio(nw4r::math::FAbs(rValue), start, end);
    f32 sign;
    if (rValue > 0.0f) {
        sign = 1.0f;
    } else {
        sign = -1.0f;
    }
    return sign * ratio;
}

/**
 * @brief Moves a value from one range to another
 */
inline f32 MapRange(f32 value, f32 start, f32 end, f32 outStart, f32 outEnd) {
    return RPBoxLerp(RPBoxGetRatio(value, start, end), outStart, outEnd);
}

// NOTE: Only float registers differ: the two weights with the lerp of
// mAngleBase, the first GetSignRatio call and two loads of LerpTo. About 60
// variants tried: weights and targets with constructors, by member and in
// helpers, shared or separate locals for the ratios, the order of the lerps,
// and GetSignRatio with references, locals and a void return.
void RPBoxWeave::Calc(EMode mode, f32 rate) {
    f32 paramRate = mParamRate * RP_DEBUG_STUB_7::GetFrameStep();
    nw4r::math::VEC3 sizes[SIDE_MAX];
    nw4r::math::VEC3 lean;
    nw4r::math::VEC3 angle;
    lean = mParams[mode].lean;
    angle = mParams[mode].angle;
    LerpTo(&mAngleRate, paramRate, angle);
    LerpTo(&mLeanRate, paramRate, lean);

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

    f32 ratioX = RPBoxGetRatio(nw4r::math::FAbs(diff.x), 0.0f, mAngleMax.x);
    f32 ratioY = RPBoxGetRatio(nw4r::math::FAbs(diff.y), 0.0f, mAngleMax.y);
    nw4r::math::VEC3 weight(1.0f - ratioX, 1.0f - ratioY, 0.0f);
    nw4r::math::VEC3 target(0.5f * sum.y * weight.y, 0.5f * diff.y,
                            0.5f * sum.x * weight.x);

    f32 leanRatioX = RPBoxGetRatio(nw4r::math::FAbs(diff.x), 0.0f, mLeanMax.x);
    f32 leanRatioY = RPBoxGetRatio(nw4r::math::FAbs(diff.y), 0.0f, mLeanMax.y);
    nw4r::math::VEC3 leanWeight(1.0f - leanRatioX, 1.0f - leanRatioY, 0.0f);
    nw4r::math::VEC3 leanTarget(0.5f * sum.x * leanWeight.x, 0.0f,
                                0.5f * -sum.y * leanWeight.y);

    f32 angleRate = 1.0f;
    mAngleBase.x = RPBoxLerp(angleRate, mAngleBase.x, target.x);
    mAngleBase.y = RPBoxLerp(angleRate, mAngleBase.y, target.y);
    mAngleBase.z = RPBoxLerp(angleRate, mAngleBase.z, target.z);
    mLeanBase.x = RPBoxLerp(rate, mLeanBase.x, leanTarget.x);
    mLeanBase.z = RPBoxLerp(rate, mLeanBase.z, leanTarget.z);
    f32 down = mLean.z > 0.0f ? mDownFront : mDownBack;
    f32 height = mLeanBase.z * down;
    mLeanBase.y = mDownX * nw4r::math::FAbs(mLeanBase.x) + height;

    MultVec(&mAngle, mAngleBase, mAngleRate);
    MultVec(&mLean, mLeanBase, mLeanRate);

    if (RP_DEBUG_STUB_7::IsFrameTick()) {
        mpHistory->push(&mLean);
    }

    nw4r::math::VEC3Sub(&mMove, &mLean, mpHistory->get(mMoveFrame));
    mMove.x = GetSignRatio(mMove.x, mMoveMin.x, mMoveMax.x);
    mMove.y = GetSignRatio(mMove.y, mMoveMin.y, mMoveMax.y);
    mMove.z = GetSignRatio(mMove.z, mMoveMin.z, mMoveMax.z);
    mMoveLength = RPBoxGetRatio(PSVECMag(mMove), 0.5f, 2.0f);

    if (mRates[0] > mRates[1]) {
        unk8C = mRates[0];
    } else {
        unk8C = -mRates[1];
    }
    unk8C = GetSignRatio(unk8C, 0.0f, 1.0f);
}

void RPBoxWeave::SetTilt(u8 side, const nw4r::math::VEC3* pTilt,
                         const nw4r::math::VEC3* pRawTilt, f32 rate) {
    mTilts[side] = *pTilt;
    mRawTilts[side] = *pRawTilt;
    mRates[side] = rate;
}

void RPBoxWeave::Reset() {
    for (int i = 0; i < SIDE_MAX; i++) {
        mTilts[i] = RPUtlDohMath::VEC3_ZERO;
        mRawTilts[i] = RPUtlDohMath::AXIS_YP;
        mRates[i] = 0.0f;
    }

    mLean = mAngle = mLeanBase = mAngleBase = mMove = RPUtlDohMath::VEC3_ZERO;
    mLeanRate.x = mLeanRate.y = mLeanRate.z = 1.0f;
    mAngleRate.x = mAngleRate.y = mAngleRate.z = 1.0f;
    mpHistory->clear();
    unk8C = unk90 = 0.0f;
}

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
    Param param1 = {{0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f}};
    mParams[EMode_1] = param1;
    Param param2 = {{0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f}};
    mParams[EMode_2] = param2;
    Param param3 = {{0.0f, 0.4f, 0.0f}, {0.05f, 2.0f, 0.05f}};
    mParams[EMode_3] = param3;
    Param param4 = {{0.5f, 1.0f, 0.5f}, {0.5f, 1.0f, 0.5f}};
    mParams[EMode_4] = param4;

    mpHistory = new RPUtlRingBuffer<nw4r::math::VEC3>(60);
}

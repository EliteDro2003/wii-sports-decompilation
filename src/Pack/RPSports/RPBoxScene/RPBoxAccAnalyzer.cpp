#include <Pack/RPSports/RPBoxScene/RPBoxAccAnalyzer.h>
#include <Pack/RPSports/RPBoxScene/RPBoxUtl.h>
#include <Pack/RPUtility/RPUtlDohMath.h>

#include <nw4r/math.h>

extern "C" {

// Both in RPUtl_801C72A0
void fn_801C72A0(void* pTracker);
void fn_801C72E8(void* pTracker, int arg);
}

f32 RPBoxAccSampler::sSamples[SAMPLE_MAX];

/**
 * @brief Tests whether two values are in order
 */
static inline bool IsLessEqual(f32 a, f32 b) {
    return a <= b;
}

static inline int FindMin(const f32* pValues, int num) {
    int idx = 0;
    for (int i = 1; i < num; i++) {
        if (IsLessEqual(pValues[i], pValues[idx])) {
            idx = i;
        }
    }
    return idx;
}

static inline int FindMax(const f32* pValues, int num) {
    int idx = 0;
    for (int i = 1; i < num; i++) {
        if (IsLessEqual(pValues[idx], pValues[i])) {
            idx = i;
        }
    }
    return idx;
}

/**
 * @brief Gets the rotation that turns one direction into another
 *
 * @param[out] pQuat Rotation
 * @param pFrom Start direction
 * @param pTo End direction
 * @param rate Part of the rotation
 */
static inline void MakeRotation(nw4r::math::QUAT* pQuat,
                                const nw4r::math::VEC3* pFrom,
                                const nw4r::math::VEC3* pTo, f32 rate) {
    nw4r::math::VEC3 axis;
    nw4r::math::VEC3Cross(&axis, pFrom, pTo);

    f32 len = nw4r::math::VEC3Len(&axis);
    if (len <= RPUtlDohMath::FLOAT_EPSILON) {
        pQuat->x = pQuat->y = pQuat->z = 0.0f;
        pQuat->w = 1.0f;
        return;
    }

    f32 angle = rate * nw4r::math::Atan2Rad(len, nw4r::math::VEC3Dot(pFrom, pTo));

    f32 s, c;
    nw4r::math::SinCosRad(&s, &c, 0.5f * angle);
    f32 scale = s / len;

    pQuat->x = axis.x * scale;
    pQuat->y = axis.y * scale;
    pQuat->z = axis.z * scale;
    pQuat->w = c;
}

static inline void GetAxes(const nw4r::math::MTX34& rMtx,
                           nw4r::math::VEC3* pX, nw4r::math::VEC3* pY,
                           nw4r::math::VEC3* pZ) {
    if (pX != NULL) {
        pX->x = rMtx._00;
        pX->y = rMtx._10;
        pX->z = rMtx._20;
    }
    if (pY != NULL) {
        pY->x = rMtx._01;
        pY->y = rMtx._11;
        pY->z = rMtx._21;
    }
    if (pZ != NULL) {
        pZ->x = rMtx._02;
        pZ->y = rMtx._12;
        pZ->z = rMtx._22;
    }
}

/**
 * @brief Gets the point of a plane that is closest to another point
 */
static inline void ProjectToPlane(nw4r::math::VEC3* pOut,
                                  const nw4r::math::VEC3& rPos,
                                  const nw4r::math::VEC3& rNormal, f32 dist) {
    f32 height = nw4r::math::VEC3Dot(&rNormal, &rPos) - dist;
    pOut->x = rPos.x - height * rNormal.x;
    pOut->y = rPos.y - height * rNormal.y;
    pOut->z = rPos.z - height * rNormal.z;
}

/**
 * @brief Gets the angle between two directions around an axis
 */
static inline f32 GetAngle(const nw4r::math::VEC3* pFrom,
                           const nw4r::math::VEC3* pTo,
                           const nw4r::math::VEC3* pAxis) {
    f32 c = nw4r::math::VEC3Dot(pFrom, pTo);
    nw4r::math::VEC3 cross;
    nw4r::math::VEC3Cross(&cross, pFrom, pTo);
    return nw4r::math::Atan2Rad(nw4r::math::VEC3Dot(&cross, pAxis), c);
}

void RPBoxAccPeak::Calc(f32 value) {
    f32 move = value - mBase;
    f32 speed = value - mValue;
    mValue = value;

    f32 diff = nw4r::math::FAbs(move);
    f32 sign = move > 0.0f ? 1.0f : -1.0f;

    switch (mState) {
    case EState_Wait: {
        if (0.0f != mBase) {
            mBase = 0.0f;
        }

        if (nw4r::math::FAbs(speed) >= mStartSpeed) {
            mSign = sign;
            mBase = value;
            mPeak = 0.0f;
            mState = EState_Start;
            mFrame = 0;
        }
        break;
    }

    case EState_Start: {
        if (mSign * sign > 0.0f) {
            if (diff >= mSwingRange) {
                mFrame = 0;
                mState = EState_Swing;
            } else if (nw4r::math::FAbs(speed) < mStartSpeed) {
                mState = EState_Wait;
            }
        } else {
            mState = EState_Wait;
        }
        break;
    }

    case EState_Swing: {
        if (diff >= mSwingRange) {
            if (diff >= mPeak) {
                mPeak = diff;
            }
            if (++mFrame >= 10) {
                mState = EState_Wait;
            }
        } else {
            mFrame = 0;
            mState = EState_Return;
        }
        break;
    }

    case EState_Return: {
        if (sign * mSign < 0.0f && diff >= mReturnRange) {
            mState = EState_Found;
            mFrame = 0;
        } else if (++mFrame >= mReturnFrame) {
            mState = EState_Wait;
        }
        break;
    }

    case EState_Found: {
        mState = EState_End;
        break;
    }

    case EState_End: {
        if (++mFrame > 5) {
            mState = EState_Wait;
        }
        break;
    }
    }
}

void RPBoxAccPeak::Reset() {
    mValue = 0.0f;
    mBase = 0.0f;
    mState = EState_Wait;
    mSwingRange = 1.05f;
    mReturnRange = 0.4f;
    mStartSpeed = 0.1f;
    mFrame = 0;
    mReturnFrame = 6;
    mPeak = 0.0f;
    mSign = 0;
}

void RPBoxAccSmooth::Reset() {
    mValue.x = mValue.y = 0.0f;
    mStableRange = 0.3f;
    mStep = 0.01f;
    mStableFrame = 0;
    mStableFrameMax = 10;
}

RPBoxAccSampler::~RPBoxAccSampler() {}

RPBoxAccSampler::RPBoxAccSampler(RPBoxAccAnalyzer* pAnalyzer, u32 start,
                                 u32 num, int type, s8 sign) {
    for (u32 i = 0; i < num; i++) {
        const nw4r::math::VEC3* pAcc =
            pAnalyzer->mpAccBuffer->get(start + num - 1 - i);

        switch (type) {
        case EType_X: {
            sSamples[i] = sign * pAcc->x;
            break;
        }

        case EType_Y: {
            sSamples[i] = sign * pAcc->y;
            break;
        }

        case EType_Z: {
            sSamples[i] = sign * pAcc->z;
            break;
        }

        case EType_Len: {
            sSamples[i] = nw4r::math::VEC3Len(pAcc);
            break;
        }
        }
    }
}

inline RPBoxAccStat::RPBoxAccStat(RPBoxAccAnalyzer* pAnalyzer, u32 start,
                                  u32 num, int type, s8 sign)
    : RPBoxAccSampler(pAnalyzer, start, num, type, sign) {
    mSum = 0.0f;
    for (int i = 0; i < num; i++) {
        mSum += sSamples[i];
    }

    mMin = sSamples[FindMin(sSamples, num)];
    mMax = sSamples[FindMax(sSamples, num)];
}

void RPBoxAccAnalyzer::CalcAttitude() {
    nw4r::math::MTX34Identity(&mpAttitude->mMtx);

    if (mAverageAccLen > 0.0f) {
        nw4r::math::MTX34 rot;
        nw4r::math::VEC3 x;
        nw4r::math::VEC3 y;
        nw4r::math::VEC3 z;
        nw4r::math::VEC3 dir;
        nw4r::math::VEC3 down = sRestAcc;
        nw4r::math::VEC3 signs(1.0f, 1.0f, 1.0f);

        f32 len = mAverageAccLen;
        nw4r::math::VEC3Scale(&dir, &mAverageAcc, 1.0f / len);

        if (nw4r::math::VEC3Dot(&sRestAcc, &dir) > 0.0f) {
            nw4r::math::QUAT quat;
            MakeRotation(&quat, &down, &dir, 1.0f);
            nw4r::math::QUATToMTX34(&mpAttitude->mMtx, &quat);
            mpAttitude->mDir = dir;
        } else {
            dir *= -1.0f;

            nw4r::math::QUAT quat;
            MakeRotation(&quat, &dir, &down, 1.0f);
            nw4r::math::QUATToMTX34(&mpAttitude->mMtx, &quat);

            GetAxes(mpAttitude->mMtx, &x, &y, &z);

            if (mpAttitude->mTwistRate * nw4r::math::FAbs(mpAttitude->mDir.z) -
                    (1.0f - mpAttitude->mTwistRate) *
                        nw4r::math::FAbs(mpAttitude->mDir.x) >
                0.0f) {
                nw4r::math::VEC3 side;
                ProjectToPlane(&side, y, RPUtlDohMath::AXIS_XP, 0.0f);
                nw4r::math::VEC3Normalize(&side, &side);
                f32 angle = GetAngle(&side, &RPUtlDohMath::AXIS_ZP,
                                     &RPUtlDohMath::AXIS_XP);
                PSMTXRotRad(rot, 'x', -2.0f * (NW4R_MATH_PI - angle));
                signs.z = -1.0f;
            } else {
                nw4r::math::VEC3 side;
                ProjectToPlane(&side, y, RPUtlDohMath::AXIS_ZP, 0.0f);
                nw4r::math::VEC3Normalize(&side, &side);
                f32 angle = GetAngle(&side, &RPUtlDohMath::AXIS_XP,
                                     &RPUtlDohMath::AXIS_ZP);
                PSMTXRotRad(rot, 'z', -2.0f * (NW4R_MATH_PI - angle));
                signs.x = -1.0f;
            }

            nw4r::math::MTX34Mult(&mpAttitude->mMtx, &mpAttitude->mMtx, &rot);
        }

        GetAxes(mpAttitude->mMtx, &x, &y, &z);
        nw4r::math::VEC3Scale(&mpAttitude->mUp, &y, -1.0f);

        mpAttitude->mAngle.x = mpAttitude->mUp.x;
        mpAttitude->mAngle.z = mpAttitude->mUp.z;
        mpAttitude->mAngle.x =
            nw4r::math::Atan2Rad(
                mpAttitude->mAngle.x,
                signs.x * (1.0f - mpAttitude->mAngle.x * mpAttitude->mAngle.x)) /
            NW4R_MATH_PI;
        mpAttitude->mAngle.z =
            nw4r::math::Atan2Rad(
                mpAttitude->mAngle.z,
                signs.z * (1.0f - mpAttitude->mAngle.z * mpAttitude->mAngle.z)) /
            NW4R_MATH_PI;
    } else {
        mpAttitude->mUp = RPUtlDohMath::VEC3_ZERO;
    }
}

void RPBoxAccAnalyzer::calc() {
    RPUtlAccAnalyzer::calc();

    int sign = 1;
    if (mSide == 0) {
        sign = -1;
    }

    nw4r::math::VEC2 xy(mAverageAcc.x, mAverageAcc.y);
    nw4r::math::VEC2 xz(mAverageAcc.x, mAverageAcc.z);
    nw4r::math::VEC2 yz(mAverageAcc.y, mAverageAcc.z);

    if (mpSmooths != NULL) {
        mpSmooths->xy.mStableFrameMax = mpSmooths->xz.mStableFrameMax =
            mpSmooths->yz.mStableFrameMax = mSmoothParam.stableFrame;
        mpSmooths->xy.mStableRange = mpSmooths->xz.mStableRange =
            mpSmooths->yz.mStableRange = mSmoothParam.stableRange;
        mpSmooths->xy.mStep = mpSmooths->xz.mStep = mpSmooths->yz.mStep =
            mSmoothParam.step;

        mpSmooths->xy.Calc(xy);
        mpSmooths->xz.Calc(xz);
        mpSmooths->yz.Calc(yz);
    }

    if (mpPeaks != NULL) {
        mpPeaks->x.Calc(mAverageAcc.x);
        mpPeaks->y.Calc(mAverageAcc.y);
        mpPeaks->z.Calc(mAverageAcc.z);
    }

    if (mpAttitude != NULL) {
        CalcAttitude();
    }

    mPunch = EPunch_None;
    u8 flag = 0;

    if (mWaitFrame == 0) {
        const u32 longNum = 80;
        const u32 shortNum = 6;

        RPBoxAccStat longX(this, shortNum, longNum, RPBoxAccSampler::EType_X,
                           sign);
        RPBoxAccStat longY(this, shortNum, longNum, RPBoxAccSampler::EType_Y,
                           1);
        RPBoxAccStat longZ(this, shortNum, longNum, RPBoxAccSampler::EType_Z,
                           1);
        RPBoxAccStat longLen(this, shortNum, longNum,
                             RPBoxAccSampler::EType_Len, 1);

        f32 averages[4];
        averages[0] = longX.mSum / longNum;
        averages[1] = longY.mSum / longNum;
        averages[2] = longZ.mSum / longNum;
        averages[3] = longLen.mSum / longNum;

        RPBoxAccStat shortX(this, 0, shortNum, RPBoxAccSampler::EType_X, sign);
        RPBoxAccStat shortY(this, 0, shortNum, RPBoxAccSampler::EType_Y, 1);
        RPBoxAccStat shortZ(this, 0, shortNum, RPBoxAccSampler::EType_Z, 1);
        RPBoxAccStat shortLen(this, 0, shortNum, RPBoxAccSampler::EType_Len, 1);

        f32 diffs[4];
        diffs[0] = shortX.mSum / shortNum - averages[0];
        diffs[1] = shortY.mSum / shortNum - averages[1];
        diffs[2] = shortZ.mSum / shortNum - averages[2];
        diffs[3] = shortLen.mSum / shortNum - averages[3];

        if (unk92 >= 0) {
            unk92--;
        } else if (unk94 > 0) {
            unk94--;
        } else {
            unk94 = 0;
            unk92 = 0;
        }

        if (diffs[1] < -10.0f) {
            mWaitFrame = 20;
            flag = 2;
        } else {
            if (diffs[3] > 1.6f && unk92 >= 0 && diffs[1] <= 0.0f &&
                (diffs[0] <= 0.0f || nw4r::math::FAbs(diffs[2]) >= 0.0f)) {
                mPunch = EPunch_2;
                flag = 1;
            }

            if (flag == 0 && diffs[3] > 0.4f && unk92 >= 0 &&
                diffs[1] >= 0.0f) {
                mPunch = EPunch_1;
                flag = 1;
            }

            if (flag == 1) {
                unk94 = 0;
                unk92 = 0;
                mWaitFrame = 20;

                f32 power = nw4r::math::FAbs(shortLen.mMax - averages[3]);
                if (power <= 0.4f) {
                    mPower = 0.0f;
                } else if (power >= 1.6f) {
                    mPower = 1.0f;
                } else {
                    mPower = (power - 0.4f) / (1.6f - 0.4f);
                }
            }
        }

        if (diffs[3] > 0.4f && unk92 == 0 && unk94 == 0) {
            flag = 2;
            unk92 = 0;
            unk94 = 0;
        }
    }

    if (mWaitFrame != 0) {
        mWaitFrame--;
    }

    mpFlagBuffer->set(&flag, 0);
    mFrame++;
}

void RPBoxAccAnalyzer::onReset() {
    mpSmooths->xy.Reset();
    mpSmooths->xz.Reset();
    mpSmooths->yz.Reset();

    mpPeaks->z.Reset();
    mpPeaks->z.mSwingRange = 0.6f;
    mpPeaks->z.mReturnRange = 0.6f;
    mpPeaks->z.mStartSpeed = 0.2f;
    mpPeaks->z.mReturnFrame = 10;

    nw4r::math::MTX34Identity(&mpAttitude->mMtx);
    mpAttitude->mUp = RPUtlDohMath::VEC3_ZERO;
    mpAttitude->mAngle = RPUtlDohMath::VEC3_ZERO;
    mpAttitude->mDir.y = 0.0f;
    mpAttitude->mDir.x = 0.0f;
    mpAttitude->mDir.z = 1.0f;
    mpAttitude->unk54.z = 1.0f;
    mpAttitude->unk54.y = 1.0f;
    mpAttitude->unk54.x = 1.0f;
    mpAttitude->mTwistRate = 0.4f;

    mWaitFrame = 100;
    mPower = 0.0f;
    mFrame = 0;
    fn_801C72A0(mpTracker);

    unk96 = 0;
    unk94 = 0;
    unk92 = 0;
}

void RPBoxAccAnalyzer::reset() {
    mAverageNum = 1;
    mAccRate = 0.5f;
    RPUtlAccAnalyzer::reset();
    mPunch = EPunch_None;
}

RPBoxAccAnalyzer::RPBoxAccAnalyzer(u32 flags, u16 history, u8 side)
    : RPUtlAccAnalyzer(history), mSide(side), mFlags(flags), mHistory(history),
      mpSmooths(NULL), mpAttitude(NULL), mpPeaks(NULL) {
    if (flags & EFlag_Attitude) {
        mpAttitude = new RPBoxAccAttitude;
    }
    if (flags & EFlag_Peak) {
        mpPeaks = new PeakSet;
    }
    if (flags & EFlag_Smooth) {
        mpSmooths = new SmoothSet;
    }

    mSmoothParam.unkC = 0.01f;
    mSmoothParam.stableFrame = 30;
    mSmoothParam.stableRange = 0.2f;
    mSmoothParam.step = 0.1f;

    mpTracker = new RPBoxAccTracker();
    fn_801C72E8(mpTracker, 0);
}

#include <Pack/RPSports/RPBoxScene/RPBoxAccAnalyzer.h>
#include <Pack/RPSports/RPBoxScene/RPBoxUtl.h>
#include <Pack/RPUtility/RPUtlDohMath.h>

#include <nw4r/math.h>

extern "C" {

// Both in RPUtl_801C72A0
void RPBoxAccTrackerClear(void* pTracker);
void RPBoxAccTrackerInit(void* pTracker, int arg);
}

//! Rise of the acceleration that counts as a movement or a straight, in g
static const f32 STRAIGHT_ACC = 0.4f;
//! Rise of the acceleration that counts as a hook or an uppercut, in g
static const f32 SWING_ACC = 1.6f;
//! Frames from one punch to the next search
static const u16 PUNCH_WAIT = 20;

/**
 * @brief Values of RPBoxAccAnalyzer::mpFlagBuffer, nothing reads them
 */
enum {
    EMove_None,
    EMove_Punch,
    EMove_Other, //!< Fast movement, also stored for every punch
};

f32 RPBoxAccSampler::sSamples[SAMPLE_MAX];

/**
 * @brief Tests whether two values are in order
 */
static inline bool IsLessEqual(const f32& a, const f32& b) {
    return a <= b;
}

/**
 * @brief Gets the index of the smallest value
 */
static inline int FindMin(const f32* pValues, int num) {
    int idx = 0;
    for (int i = 1; i < num; i++) {
        if (IsLessEqual(pValues[i], pValues[idx])) {
            idx = i;
        }
    }
    return idx;
}

/**
 * @brief Gets the index of the largest value
 */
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

    f32 angle =
        rate * nw4r::math::Atan2Rad(len, nw4r::math::VEC3Dot(pFrom, pTo));
    f32 half = 0.5f * angle;

    f32 s, c;
    nw4r::math::SinCosRad(&s, &c, half);
    f32 scale = s / len;

    pQuat->x = axis.x * scale;
    pQuat->y = axis.y * scale;
    pQuat->z = axis.z * scale;
    pQuat->w = c;
}

/**
 * @brief Gets the axes of a matrix, each output can be NULL
 */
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

/**
 * @brief Follows one axis through the states of a swing
 *
 * @param value Newest acceleration on the axis
 */
void RPBoxAccPeak::Calc(f32 value) {
    f32 move = value - mBase;
    f32 speed = value - mValue;
    mValue = value;

    f32 diff = nw4r::math::FAbs(move);
    f32 sign = move > 0.0f ? 1.0f : -1.0f;

    switch (mState) {
    // A fast change starts the search from the new value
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

    // Has to go on in the same direction, without a stop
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

    // A swing that stays outside for too long is not one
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

    // Has to reach the other side of the base in time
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

/**
 * @brief Goes back to the wait and sets the default ranges
 */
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

/**
 * @brief Goes back to the center and sets the default step
 */
void RPBoxAccSmooth::Reset() {
    mValue.x = mValue.y = 0.0f;
    mStableRange = 0.3f;
    mStep = 0.01f;
    mStableFrame = 0;
    mStableFrameMax = 10;
}

RPBoxAccSampler::~RPBoxAccSampler() {}

/**
 * @brief Copies the samples to the shared buffer, oldest first
 *
 * @param pAnalyzer Owner of the samples
 * @param start Age of the newest sample to take, 0 is the last one
 * @param num Number of samples (up to SAMPLE_MAX)
 * @param type Value to take (see EType)
 * @param sign Factor for an axis, EType_Len ignores it
 */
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
    int n = num;
    for (int i = 0; i < n; i++) {
        const f32& rSample = sSamples[i];
        mSum += rSample;
    }

    mMin = sSamples[FindMin(sSamples, n)];
    mMax = sSamples[FindMax(sSamples, n)];
}

/**
 * @brief Turns the direction of the acceleration into an attitude
 * @details A direction alone does not give the turn around it. Upright, the
 * smallest rotation is used. Upside down, a half turn around X or Z is added,
 * picked by the last direction that was not upside down.
 */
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

        // Rotate the rest direction to the measured one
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

            // Add the half turn, on the axis across the last direction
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
        nw4r::math::VEC3Scale(&mpAttitude->mDown, &y, -1.0f);

        // The two values are the sines of the tilts. The angles are not exact,
        // because 1 - sin^2 is the square of the cosine. The sign makes the
        // angle larger than a quarter turn for the axis that is upside down
        mpAttitude->mAngle.x = mpAttitude->mDown.x;
        mpAttitude->mAngle.z = mpAttitude->mDown.z;
        mpAttitude->mAngle.x =
            nw4r::math::Atan2Rad(mpAttitude->mAngle.x,
                                 signs.x * (1.0f - mpAttitude->mAngle.x *
                                                       mpAttitude->mAngle.x)) /
            NW4R_MATH_PI;
        mpAttitude->mAngle.z =
            nw4r::math::Atan2Rad(mpAttitude->mAngle.z,
                                 signs.z * (1.0f - mpAttitude->mAngle.z *
                                                       mpAttitude->mAngle.z)) /
            NW4R_MATH_PI;
    } else {
        mpAttitude->mDown = RPUtlDohMath::VEC3_ZERO;
    }
}

/**
 * @brief Looks for a punch in the newest samples
 * @details The newest 6 samples are compared with the 80 samples before them.
 * More length is a movement. The Y axis tells a straight (Y rises) from a
 * swing (Y falls), and a swing has to be faster.
 *
 * mOpenFrame and mCloseFrame are only ever set to 0, so the counting opens the
 * search in every second frame. After a reset or a punch, the first frame that
 * counts is closed. The purpose is unknown.
 */
void RPBoxAccAnalyzer::calc() {
    RPUtlAccAnalyzer::calc();

    // The X axis of the Nunchuk is flipped
    int sign = 1;
    if (mSide == 0) {
        sign = -1;
    }

    nw4r::math::VEC2 xy(mAverageAcc.x, mAverageAcc.y);
    nw4r::math::VEC2 xz(mAverageAcc.x, mAverageAcc.z);
    nw4r::math::VEC2 yz(mAverageAcc.y, mAverageAcc.z);

    // Optional parts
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
    u8 result = EMove_None;

    if (mWaitFrame == 0) {
        // Averages of the samples before the newest ones: X, Y, Z, length
        u32 longNum = 80;
        u32 shortNum = 6;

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

        // Change from them to the newest samples
        RPBoxAccStat shortX(this, 0, shortNum, RPBoxAccSampler::EType_X, sign);
        RPBoxAccStat shortY(this, 0, shortNum, RPBoxAccSampler::EType_Y, 1);
        RPBoxAccStat shortZ(this, 0, shortNum, RPBoxAccSampler::EType_Z, 1);
        RPBoxAccStat shortLen(this, 0, shortNum, RPBoxAccSampler::EType_Len, 1);

        f32 diffs[4];
        diffs[0] = shortX.mSum / shortNum - averages[0];
        diffs[1] = shortY.mSum / shortNum - averages[1];
        diffs[2] = shortZ.mSum / shortNum - averages[2];
        diffs[3] = shortLen.mSum / shortNum - averages[3];

        // Open or close the search
        if (mOpenFrame >= 0) {
            mOpenFrame--;
        } else if (mCloseFrame > 0) {
            mCloseFrame--;
        } else {
            mCloseFrame = 0;
            mOpenFrame = 0;
        }

        // A drop of 10 g on Y is not a punch
        if (diffs[1] < -10.0f) {
            mWaitFrame = PUNCH_WAIT;
            result = EMove_Other;
        } else {
            // The part about X and Z is always true
            if (diffs[3] > SWING_ACC && mOpenFrame >= 0 && diffs[1] <= 0.0f &&
                (diffs[0] <= 0.0f || nw4r::math::FAbs(diffs[2]) >= 0.0f)) {
                mPunch = EPunch_Swing;
                result = EMove_Punch;
            }

            if (result == EMove_None && diffs[3] > STRAIGHT_ACC &&
                mOpenFrame >= 0 && diffs[1] >= 0.0f) {
                mPunch = EPunch_Straight;
                result = EMove_Punch;
            }

            if (result == EMove_Punch) {
                mCloseFrame = 0;
                mOpenFrame = 0;
                mWaitFrame = PUNCH_WAIT;

                f32 power = nw4r::math::FAbs(shortLen.mMax - averages[3]);
                mPower = RPBoxGetRatio(power, STRAIGHT_ACC, SWING_ACC);
            }
        }

        // Also true after every punch, because the counters are 0 then
        if (diffs[3] > STRAIGHT_ACC && mOpenFrame == 0 && mCloseFrame == 0) {
            result = EMove_Other;
            mOpenFrame = 0;
            mCloseFrame = 0;
        }
    }

    if (mWaitFrame != 0) {
        mWaitFrame--;
    }

    u8 flag = result;
    mpFlagBuffer->set(&flag, 0);
    mFrame++;
}

/**
 * @brief Resets the optional parts and waits before the first search
 */
void RPBoxAccAnalyzer::onReset() {
    mpSmooths->xy.Reset();
    mpSmooths->xz.Reset();
    mpSmooths->yz.Reset();

    // Only Z is reset, X and Y start with the values that the memory had
    mpPeaks->z.Reset();
    mpPeaks->z.mSwingRange = 0.6f;
    mpPeaks->z.mReturnRange = 0.6f;
    mpPeaks->z.mStartSpeed = 0.2f;
    mpPeaks->z.mReturnFrame = 10;

    nw4r::math::MTX34Identity(&mpAttitude->mMtx);
    mpAttitude->mDown = RPUtlDohMath::VEC3_ZERO;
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
    RPBoxAccTrackerClear(mpTracker);

    unk96 = 0;
    mCloseFrame = 0;
    mOpenFrame = 0;
}

void RPBoxAccAnalyzer::reset() {
    mAverageNum = 1;
    mAccRate = 0.5f;
    RPUtlAccAnalyzer::reset();
    mPunch = EPunch_None;
}

/**
 * @brief Creates the optional parts
 *
 * @param flags Parts to create
 * @param history Number of samples to keep
 * @param side Controller, 0 for the Nunchuk, 1 for the Wii Remote
 */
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
    RPBoxAccTrackerInit(mpTracker, 0);
}

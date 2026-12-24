#include <Pack/RPSports/RPTnsScene/RPTnsAccAnalyzer.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCtrlPlayer.h>
#include <Pack/RPUtility/RPUtlDirMath.h>

#include <egg/core.h>

#include <nw4r/math.h>

#include <cmath>

//! Smallest acceleration along the remote in a swing (1 is gravity)
static const f32 SWING_ACC_MIN = 1.075f;
//! A swing ends after more than this number of slow samples in a row
static const int SLOW_SAMPLE_MAX = 10;

//! Area that the X and Y part of the acceleration covers before the swing has a
//! side
static const f32 TURN_MIN = 1.725f;
//! Factor for the area of the side that is not the expected one
static const f32 TURN_BIAS = 2.217f;

static inline bool IsGreater(f32 a, f32 b) {
    return a > b;
}

/**
 * @brief Gets the angle of a sample around the length of the remote
 *
 * @param[out] pAngle Angle from -pi to pi
 * @param rAcc X and Y part of the sample
 * @return Whether the sample had a non-zero length
 */
static inline BOOL GetAngle(f32* pAngle, const nw4r::math::VEC2& rAcc) {
    nw4r::math::VEC2 dir;
    if (!RPUtlDirMath::Normalize(&dir, rAcc)) {
        return FALSE;
    }

    if (dir.y > 1.0f) {
        dir.y = 1.0f;
    } else if (dir.y < -1.0f) {
        dir.y = -1.0f;
    }

    f32 angle = std::asin(dir.y);
    if (dir.x <= 0.0f) {
        if (dir.y >= 0.0f) {
            angle = NW4R_MATH_PI - angle;
        } else {
            angle = -NW4R_MATH_PI - angle;
        }
    }

    *pAngle = angle;
    return TRUE;
}

/**
 * @brief Destructor
 */
RPTnsAccAnalyzer::~RPTnsAccAnalyzer() {}

/**
 * @brief Constructor
 *
 * @param pCtrl Control that gets the swings
 */
RPTnsAccAnalyzer::RPTnsAccAnalyzer(RPTnsCtrlPlayer* pCtrl) : mpCtrl(pCtrl) {
    mAngleMin = 0.0f;
    mAngleMax = 0.0f;

    f32* pZ = &mHistoryZ[HISTORY_NUM - 1];
    do {
        *pZ = 0.0f;
    } while (--pZ >= &mHistoryZ[0]);
    mpHistoryZ = &mHistoryZ[0];

    Sample* pSample = &mSamples[SAMPLE_NUM - 1];
    do {
        pSample->acc.x = RPUtlDirMath::VEC3_ZERO.x;
        pSample->acc.y = RPUtlDirMath::VEC3_ZERO.y;
        pSample->acc.z = RPUtlDirMath::VEC3_ZERO.z;
        pSample->angle = 0.0f;
    } while (--pSample >= &mSamples[0]);
    mpSample = &mSamples[0];

    mIsSwing = FALSE;
    mSlowNum = 0;
    mTiltZ = 0.0f;
    field_0x441C = 0.0f;
    mTurn = 0.0f;
    mAngle = 0.0f;
    mAngleMin = 0.0f;
    mAngleMax = 0.0f;
    mAngleRange = 0.0f;
    mPower = 0.0f;
    mRatioZ = 0.0f;
    mSide = ESide_None;

    int i = PEAK_NUM - 1;
    do {
        mPeaks[i] = 0.0f;
    } while (--i >= 0);

    mTurnRight = 0.0f;
    mTurnLeft = 0.0f;
    field_0x4460 = 1;
    field_0x4464 = 1;
    mSwingBias = 0;
    mBias = 0;
    mLockFrame = 0;
}

/**
 * @brief Analyzes the new samples of this frame
 *
 * @param chan Wii Remote channel
 * @param bias Side that the swing is expected from. A swing from the other side
 * needs more movement. ESide_None treats both sides the same
 */
void RPTnsAccAnalyzer::Calc(int chan, int bias) {
    if (--mLockFrame < 0) {
        mLockFrame = 0;
    }
    mBias = bias;

    int num = EGG::CoreControllerMgr::instance()
                  ->getNthController(chan)
                  ->getReadLength();
    // The oldest sample is the last one
    while (--num >= 0) {
        nw4r::math::VEC3 acc = EGG::CoreControllerMgr::instance()
                                   ->getNthController(chan)
                                   ->getCoreStatus(num)
                                   ->getAccel();
        AddSample(acc);
    }
}

/**
 * @brief Adds one acceleration sample and finds the start and end of a swing
 */
void RPTnsAccAnalyzer::AddSample(const nw4r::math::VEC3& rAcc) {
    f32 len = nw4r::math::VEC3Len(&rAcc);
    if (len > 0.0f) {
        mRatioZ = rAcc.z / len;
    } else {
        mRatioZ = 0.0f;
    }
    if (mRatioZ > 1.0f) {
        mRatioZ = 1.0f;
    } else if (mRatioZ < -1.0f) {
        mRatioZ = -1.0f;
    }

    *mpHistoryZ = mRatioZ;
    if (++mpHistoryZ > &mHistoryZ[HISTORY_NUM - 1]) {
        mpHistoryZ = &mHistoryZ[0];
    }

    bool isFast = IsGreater(rAcc.z, SWING_ACC_MIN);
    if (mIsSwing) {
        if (isFast) {
            mSlowNum = 0;
            CalcSwing(rAcc);
        } else if (++mSlowNum > SLOW_SAMPLE_MAX) {
            mIsSwing = FALSE;
            mLockFrame = 0;
            mpCtrl->OnSwingEnd();
        } else {
            CalcSwing(rAcc);
        }
    } else if (isFast) {
        mIsSwing = TRUE;
        mSlowNum = 0;
        StartSwing();
        CalcSwing(rAcc);
    }
}

/**
 * @brief Resets the values of the last swing and measures how the remote was
 * tilted before the new one
 */
void RPTnsAccAnalyzer::StartSwing() {
    mpSample = &mSamples[0];
    field_0x441C = 0.0f;
    mTurn = 0.0f;
    mTurnRight = 0.0f;
    mTurnLeft = 0.0f;
    field_0x4460 = 1;
    field_0x4464 = 1;
    mAngle = 0.0f;
    mAngleMin = 0.0f;
    mAngleMax = 0.0f;
    mAngleRange = 0.0f;
    mPower = 0.0f;
    mSide = ESide_None;
    mLockFrame = 0;

    int i = PEAK_NUM - 1;
    do {
        mPeaks[i] = 0.0f;
    } while (--i >= 0);

    // Average of 30 samples. The newest 10 are left out
    f32* pEnd = mpHistoryZ - 10;
    if (pEnd < &mHistoryZ[0]) {
        pEnd += HISTORY_NUM;
    }
    f32* pZ = pEnd - 30;
    if (pZ < &mHistoryZ[0]) {
        pZ += HISTORY_NUM;
    }

    mTiltZ = 0.0f;
    while (pZ != pEnd) {
        mTiltZ += *pZ;
        pZ++;
        if (pZ == &mHistoryZ[HISTORY_NUM]) {
            pZ = &mHistoryZ[0];
        }
    }
    mTiltZ /= 30.0f;

    mSwingBias = mBias;
    mpCtrl->OnSwingStart();
}

/**
 * @brief Adds one sample of a swing and updates the turn, the angle and the
 * power
 */
void RPTnsAccAnalyzer::AddSwingSample(const nw4r::math::VEC3& rAcc) {
    mpSample->acc = rAcc;
    const Sample* pSample = mpSample;

    f32 angle;
    if (GetAngle(&angle, nw4r::math::VEC2(rAcc.x, rAcc.y))) {
        mpSample->angle = angle;
    } else {
        mpSample->angle = 0.0f;
    }

    if (mpSample != &mSamples[0]) {
        const Sample* pPrev = mpSample - 1;

        f32 step = mpSample->angle - pPrev->angle;
        if (step > NW4R_MATH_PI) {
            step -= 2.0f * NW4R_MATH_PI;
        } else if (step < -NW4R_MATH_PI) {
            step += 2.0f * NW4R_MATH_PI;
        }

        f32 len = nw4r::math::FSqrt(pSample->acc.x * pSample->acc.x +
                                    pSample->acc.y * pSample->acc.y);
        f32 prevLen = nw4r::math::FSqrt(pPrev->acc.x * pPrev->acc.x +
                                        pPrev->acc.y * pPrev->acc.y);

        // Area of the triangle between both samples. It is positive when the
        // acceleration turns counterclockwise
        f32 area = 0.5f * (len * prevLen * nw4r::math::SinRad(step));
        if (area >= 0.0f) {
            mTurnRight += area;
        } else {
            mTurnLeft -= area;
        }
        mTurn += __fabsf(area);

        mAngle += step;
        if (mAngle < mAngleMin) {
            mAngleMin = mAngle;
        } else if (mAngle > mAngleMax) {
            mAngleMax = mAngle;
        }
        f32 min = mAngleMin;
        f32 max = mAngleMax;
        mAngleRange = max - min;

        f32 dx = pSample->acc.x - pPrev->acc.x;
        f32 dy = pSample->acc.y - pPrev->acc.y;
        f32 change = nw4r::math::FSqrt(dx * dx + dy * dy);

        // Keep the largest changes, sorted
        int i = PEAK_NUM - 1;
        do {
            if (IsGreater(change, mPeaks[i])) {
                for (int j = 0; j < i; j++) {
                    mPeaks[j] = mPeaks[j + 1];
                }
                mPeaks[i] = change;
                break;
            }
        } while (--i >= 0);

        // The power is the average of the square roots of the peaks
        f32 sum = 0.0f;
        i = PEAK_NUM - 1;
        do {
            sum += nw4r::math::FSqrt(mPeaks[i]);
        } while (--i >= 0);
        mPower = sum / PEAK_NUM;
    }

    // A swing with too many samples overwrites the last one
    if (++mpSample > &mSamples[SAMPLE_NUM - 1]) {
        mpSample = &mSamples[SAMPLE_NUM - 1];
    }
}

/**
 * @brief Adds one sample of a swing and finds the side of the swing
 *
 * @details The swing gets a side as soon as the area for it is large enough. It
 * can change to the other side later, when the area for that one is also at
 * least half of the area for the current side.
 */
void RPTnsAccAnalyzer::CalcSwing(const nw4r::math::VEC3& rAcc) {
    AddSwingSample(rAcc);

    f32 minRight = TURN_MIN;
    f32 minLeft = minRight;
    if (mSwingBias == ESide_Right) {
        minLeft *= TURN_BIAS;
    } else if (mSwingBias == ESide_Left) {
        minRight *= TURN_BIAS;
    }

    switch (mSide) {
    case ESide_None:
        if (mTurnRight >= minRight) {
            mSide = ESide_Right;
            if (mLockFrame == 0) {
                mpCtrl->OnSwingSide(ESide_Right);
            }
            mTurnLeft = 0.0f;
        }
        if (mTurnLeft >= minLeft) {
            mSide = ESide_Left;
            if (mLockFrame == 0) {
                mpCtrl->OnSwingSide(ESide_Left);
            }
            mTurnRight = 0.0f;
        }
        break;

    case ESide_Right:
        if (mTurnLeft >= minLeft && mTurnLeft >= 0.5f * mTurnRight) {
            mSide = ESide_Left;
            if (mLockFrame == 0) {
                mpCtrl->OnSwingSide(ESide_Left);
            }
            mTurnRight = 0.0f;
        }
        break;

    case ESide_Left:
        if (mTurnRight >= minRight && mTurnRight >= 0.5f * mTurnLeft) {
            mSide = ESide_Right;
            if (mLockFrame == 0) {
                mpCtrl->OnSwingSide(ESide_Right);
            }
            mTurnLeft = 0.0f;
        }
        break;
    }
}

/**
 * @brief Stops the reports of the side of the swing for some frames
 *
 * @details The control calls this when a swing is going to hit a ball. The lock
 * ends early with the end of the swing.
 */
void RPTnsAccAnalyzer::Lock() {
    mLockFrame = LOCK_FRAMES;
}

/**
 * @brief Gets the angle of a sample
 */
// MATCH: Nothing calls this function, and the linker removes it. Without it the
// constants of the unit change their order.
BOOL RPTnsAccAnalyzer::CalcAngle(f32* pAngle, const nw4r::math::VEC2& rAcc) {
    return GetAngle(pAngle, rAcc);
}

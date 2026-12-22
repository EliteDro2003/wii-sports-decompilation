#include <Pack/RPSports/RPTnsScene/RPTnsAccAnalyzer.h>
#include <Pack/RPUtility/RPUtlDirMath.h>

#include <egg/core.h>

#include <nw4r/math.h>

#include <cmath>

// TODO: use RPTnsCtrlPlayer.h. The names of these members are guesses.
class RPTnsCtrlPlayer {
public:
    // Ends the swing
    void OnSwingEnd();
    // Moves the player's racket to the side of the swing
    void OnSwingSide(int side);
    // Forgets the spin of the last swing
    void OnSwingStart();
};

static inline bool IsGreater(f32 a, f32 b) {
    return a > b;
}

/**
 * @brief Gets the angle of a sample around the length of the remote
 *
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

    mTurnA = 0.0f;
    mTurnB = 0.0f;
    field_0x4460 = 1;
    field_0x4464 = 1;
    mSwingBias = 0;
    mBias = 0;
    mLockFrame = 0;
}

void RPTnsAccAnalyzer::Calc(int chan, int bias) {
    if (--mLockFrame < 0) {
        mLockFrame = 0;
    }
    mBias = bias;

    int num = EGG::CoreControllerMgr::instance()
                  ->getNthController(chan)
                  ->getReadLength();
    while (--num >= 0) {
        nw4r::math::VEC3 acc = EGG::CoreControllerMgr::instance()
                                   ->getNthController(chan)
                                   ->getCoreStatus(num)
                                   ->getAccel();
        AddSample(acc);
    }
}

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

    bool isFast = IsGreater(rAcc.z, 1.075f);
    if (mIsSwing) {
        if (isFast) {
            mSlowNum = 0;
            CalcSwing(rAcc);
        } else if (++mSlowNum > 10) {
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

void RPTnsAccAnalyzer::StartSwing() {
    mpSample = &mSamples[0];
    field_0x441C = 0.0f;
    mTurn = 0.0f;
    mTurnA = 0.0f;
    mTurnB = 0.0f;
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

    // Average of 30 samples, up to 10 samples before the swing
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

        // Area of the triangle between both samples
        f32 area = 0.5f * (len * prevLen * nw4r::math::SinRad(step));
        if (area >= 0.0f) {
            mTurnA += area;
        } else {
            mTurnB -= area;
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

        f32 sum = 0.0f;
        i = PEAK_NUM - 1;
        do {
            sum += nw4r::math::FSqrt(mPeaks[i]);
        } while (--i >= 0);
        mPower = sum / PEAK_NUM;
    }

    if (++mpSample > &mSamples[SAMPLE_NUM - 1]) {
        mpSample = &mSamples[SAMPLE_NUM - 1];
    }
}

void RPTnsAccAnalyzer::CalcSwing(const nw4r::math::VEC3& rAcc) {
    AddSwingSample(rAcc);

    f32 minA = 1.725f;
    f32 minB = minA;
    if (mSwingBias == ESide_A) {
        minB *= 2.217f;
    } else if (mSwingBias == ESide_B) {
        minA *= 2.217f;
    }

    switch (mSide) {
    case ESide_None:
        if (mTurnA >= minA) {
            mSide = ESide_A;
            if (mLockFrame == 0) {
                mpCtrl->OnSwingSide(ESide_A);
            }
            mTurnB = 0.0f;
        }
        if (mTurnB >= minB) {
            mSide = ESide_B;
            if (mLockFrame == 0) {
                mpCtrl->OnSwingSide(ESide_B);
            }
            mTurnA = 0.0f;
        }
        break;

    case ESide_A:
        if (mTurnB >= minB && mTurnB >= 0.5f * mTurnA) {
            mSide = ESide_B;
            if (mLockFrame == 0) {
                mpCtrl->OnSwingSide(ESide_B);
            }
            mTurnA = 0.0f;
        }
        break;

    case ESide_B:
        if (mTurnA >= minA && mTurnA >= 0.5f * mTurnB) {
            mSide = ESide_A;
            if (mLockFrame == 0) {
                mpCtrl->OnSwingSide(ESide_A);
            }
            mTurnB = 0.0f;
        }
        break;
    }
}

void RPTnsAccAnalyzer::Lock() {
    mLockFrame = LOCK_FRAMES;
}

/**
 * @brief Gets the angle of a sample
 * @note The linker strips this function, because nothing calls it. Its place in
 * the file sets the order of the constants.
 */
BOOL RPTnsAccAnalyzer::CalcAngle(f32* pAngle, const nw4r::math::VEC2& rAcc) {
    return GetAngle(pAngle, rAcc);
}

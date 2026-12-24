#include <Pack/RPSports/RPTnsScene/RPTnsAccAnalyzerServe.h>
#include <Pack/RPUtility/RPUtlDirMath.h>

#include <egg/core.h>

#include <nw4r/math.h>

//! Part of the difference to a new sample that is added to the average
static const f32 AVERAGE_RATE = 0.015f;
//! Part of the sums that is left after each sample
static const f32 SUM_DAMPING = 0.98f;
//! Smallest RPTnsAccAnalyzerServe::mDownSum of a toss
static const f32 TOSS_MIN = 0.15f;

static inline bool IsGreater(f32 a, f32 b) {
    return a > b;
}

/**
 * @brief Destructor
 */
RPTnsAccAnalyzerServe::~RPTnsAccAnalyzerServe() {}

/**
 * @brief Constructor
 */
RPTnsAccAnalyzerServe::RPTnsAccAnalyzerServe() {
    nw4r::math::VEC2* p = &mSamples[SAMPLE_NUM - 1];
    do {
        p->x = 0.0f;
        p->y = 0.0f;
    } while (--p >= &mSamples[0]);
    mpSample = &mSamples[0];

    mAverage.x = RPUtlDirMath::VEC2_ZERO.x;
    mAverage.y = RPUtlDirMath::VEC2_ZERO.y;
    mAverageStep.x = RPUtlDirMath::VEC2_ZERO.x;
    mAverageStep.y = RPUtlDirMath::VEC2_ZERO.y;
    mUpSum = mDownSum = 0.0f;
    mAverageDir.x = RPUtlDirMath::VEC2_ZERO.x;
    mAverageDir.y = RPUtlDirMath::VEC2_ZERO.y;
    mIsTossing = FALSE;
    mIsTossStart = FALSE;

    int i = PEAK_NUM - 1;
    do {
        mPeaks[i] = 0.0f;
    } while (--i >= 0);
    mPower = 0.0f;
}

/**
 * @brief Analyzes the new samples of this frame and measures the power when a
 * toss starts
 *
 * @param chan Wii Remote channel
 */
void RPTnsAccAnalyzerServe::Calc(int chan) {
    BOOL wasTossing = mIsTossing;
    mIsTossing = FALSE;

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

    mIsTossStart = !wasTossing && mIsTossing;

    if (mIsTossStart) {
        int i = PEAK_NUM - 1;
        do {
            mPeaks[i] = 0.0f;
        } while (--i >= 0);

        // Go through the ring from the oldest sample to the newest
        nw4r::math::VEC2* pPrev = mpSample;
        while (true) {
            nw4r::math::VEC2* pNext = pPrev + 1;
            if (pNext > &mSamples[SAMPLE_NUM - 1]) {
                pNext = &mSamples[0];
            }
            if (pNext == mpSample) {
                break;
            }

            f32 dx = pPrev->x - pNext->x;
            f32 dy = pPrev->y - pNext->y;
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

            pPrev = pNext;
        }

        // The power is the average of the square roots of the peaks
        f32 sum = 0.0f;
        i = PEAK_NUM - 1;
        do {
            sum += nw4r::math::FSqrt(mPeaks[i]);
        } while (--i >= 0);
        mPower = sum / PEAK_NUM;
    }
}

/**
 * @brief Adds one acceleration sample and sets mIsTossing when the remote went
 * up and slowed down
 */
void RPTnsAccAnalyzerServe::AddSample(const nw4r::math::VEC3& rAcc) {
    f32 y = rAcc.y;
    f32 x = rAcc.x;
    mpSample->x = x;
    mpSample->y = y;
    if (++mpSample > &mSamples[SAMPLE_NUM - 1]) {
        mpSample = &mSamples[0];
    }

    mAverageStep.x = AVERAGE_RATE * (rAcc.x - mAverage.x);
    mAverageStep.y = AVERAGE_RATE * (rAcc.y - mAverage.y);
    mAverage.x += mAverageStep.x;
    mAverage.y += mAverageStep.y;

    if (!RPUtlDirMath::Normalize(&mAverageDir, mAverage)) {
        mAverageDir.x = 0.0f;
        mAverageDir.y = -1.0f;
    }

    mUpSum *= SUM_DAMPING;
    mDownSum *= SUM_DAMPING;
    // Change of the average along gravity
    f32 step = mAverageStep.x * mAverageDir.x + mAverageStep.y * mAverageDir.y;

    if (step >= 0.0f) {
        mUpSum += step;
    } else {
        mDownSum -= step;
        // A drop counts only as far as the acceleration grew before
        if (mDownSum > mUpSum) {
            mDownSum = mUpSum;
        }
    }

    if (mDownSum > TOSS_MIN) {
        mIsTossing = TRUE;
    }
}

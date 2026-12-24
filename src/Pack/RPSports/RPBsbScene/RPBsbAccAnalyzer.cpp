#include <Pack/RPSports/RPBsbScene/RPBsbAccAnalyzer.h>

#include <egg/core/eggController.h>

//! Size of mpAccYs
static int sAccYNum = 40;
//! Number of the newest samples that GetAverageY leaves out
static int sAccYSkip = 10;

RPBsbAccAnalyzer::RPBsbAccAnalyzer()
    : mpAccs(NULL), mHead(0), mStart(0), mEnd(0), mpAccYs(NULL), mAccYHead(0),
      mStopFunc(NULL) {
    mpAccs = new RPUtlVec3[ACC_NUM];
    mpAccYs = new f32[sAccYNum];
}

RPBsbAccAnalyzer::~RPBsbAccAnalyzer() {}

/**
 * @brief Clears both buffers and ends the recording
 */
void RPBsbAccAnalyzer::Reset() {
    mHead = 0;
    mStart = 0;
    mEnd = 0;
    mStopFunc = NULL;

    for (int i = 0; i < ACC_NUM; i++) {
        RPUtlVec3& rAcc = mpAccs[i];
        rAcc.x = rAcc.y = rAcc.z = 0.0f;
    }

    mAccYHead = 0;
    for (int i = 0; i < sAccYNum; i++) {
        mpAccYs[i] = 0.0f;
    }
}

/**
 * @brief Records until the length of the acceleration is below a limit
 */
void RPBsbAccAnalyzer::StartUntilStop(f32 limit) {
    mStopLimit = limit;
    mStart = mHead;
    mStopFunc = &RPBsbAccAnalyzer::IsStop;
}

/**
 * @brief Gets the average of the Y acceleration, without the newest samples
 */
f32 RPBsbAccAnalyzer::GetAverageY() {
    f32 sum = 0.0f;
    int num = sAccYNum - sAccYSkip;
    // The next index to write holds the oldest sample
    int head = mAccYHead;
    for (int i = 0; i < num; i++) {
        int idx = head + i;
        idx %= sAccYNum;
        sum += mpAccYs[idx];
    }
    return sum / num;
}

/**
 * @brief Records until the Z acceleration falls below a limit
 *
 * @param rLimit Only Z is used
 */
void RPBsbAccAnalyzer::StartUntilBack(const RPUtlVec3& rLimit) {
    mStart = mHead;
    mBackLimit.x = rLimit.x;
    mBackLimit.y = rLimit.y;
    mBackLimit.z = rLimit.z;
    mStopFunc = &RPBsbAccAnalyzer::IsBack;
    mSum.x = mSum.y = mSum.z = 0.0f;
}

/**
 * @brief Gets the power of the recorded motion
 * @details It is the largest change of the acceleration from one frame to the
 * next, in the X and Y directions, times a scale.
 */
f32 RPBsbAccAnalyzer::GetPower() {
    int num = GetNum();
    int idx = mStart;
    f32 max = 0.0f;

    for (int i = 0; i < num - 1; i++) {
        RPUtlVec3& rPrev = mpAccs[idx];
        idx++;
        idx %= ACC_NUM;

        RPUtlVec3 delta = mpAccs[idx] - rPrev;
        delta.z = 0.0f;

        f32 length = PSVECMag(delta);
        if (length > max) {
            max = length;
        }
    }

    static f32 sPowerScale = 0.3f;
    max *= sPowerScale;
    return max;
}

/**
 * @brief Adds the samples that the controller has read in this frame
 *
 * @bug The loop takes the newest sample first and then goes from old to new,
 * but it leaves out the oldest sample. It also copies each one over the newest
 * sample of the controller, so the last pass repeats the sample before it. With
 * three or more samples, getCoreStatus() then returns the second newest one
 * until the controller is read again.
 * @bug mEnd is only set in the first pass. When a later pass ends the
 * recording, GetPower uses the end of an earlier recording, or 0.
 *
 * @param pController Controller
 * @param num Number of samples, 0 uses the last status again
 */
void RPBsbAccAnalyzer::Calc(EGG::CoreController* pController, int num) {
    if (num == 0) {
        num = 1;
    }

    for (int i = 0; i < num; i++) {
        if (i != 0) {
            *pController->getCoreStatus() =
                *pController->getCoreStatus(num - 1 - i);
        }

        EGG::CoreStatus* pStatus = pController->getCoreStatus();
        RPUtlVec3 acc(pStatus->acc.x, pStatus->acc.y, pStatus->acc.z);

        BOOL isStop = FALSE;
        if (mStopFunc != NULL && (this->*mStopFunc)(acc)) {
            isStop = TRUE;
            mStopFunc = NULL;
        }

        // Only the newest sample goes into the long history
        if (i == 0) {
            mpAccs[mHead] = acc;
            if (isStop) {
                mEnd = mHead;
            }
            mHead = (mHead + 1) % ACC_NUM;
        }

        mpAccYs[mAccYHead] = acc.y;
        mAccYHead++;
        mAccYHead %= sAccYNum;

        if (mStopFunc != NULL) {
            mSum.x += acc.x;
            mSum.y += acc.y;
            mSum.z += acc.z;
        }
    }
}

bool RPBsbAccAnalyzer::IsBack(const RPUtlVec3& rAcc) {
    return rAcc.z < mBackLimit.z;
}

bool RPBsbAccAnalyzer::IsStop(const RPUtlVec3& rAcc) {
    return PSVECMag(rAcc) < mStopLimit;
}

#include <Pack/RPSports/RPBoxScene/RPBoxCombination.h>
#include <Pack/RPUtility/RP_DEBUG_STUB_7.h>

void RPBoxCombination::Add(int side) {
    mTotal++;
    mCount++;
    mSide = static_cast<RPBoxSide>(side);

    if (mCount > COUNT_MAX) {
        mCount = COUNT_MAX;
    }

    const u16 timeLimits[COUNT_MAX] = {40, 20, 8, 8, 4, 2};
    mTimeLimit = timeLimits[mCount - 1];
    mTimer = mTimeLimit;
}

void RPBoxCombination::Clear(int side) {
    if (side != mSide) {
        return;
    }

    mCount = 0;
    mTimer = 0.0f;
    mTimeLimit = 0;
    mTimeRatio = 0.0f;
    mTotal = 0;
    mSide = SIDE_NONE;
}

void RPBoxCombination::Calc() {
    mTimer -= RP_DEBUG_STUB_7::GetFrameStep();
    if (mTimer < 0.0f) {
        mTimer = 0.0f;
    }

    if (mTimer > 0.0f) {
        mTimeRatio = mTimer / mTimeLimit;
    } else {
        mTimeRatio = 0.0f;
        mCount = 0;
    }
}

void RPBoxCombination::Reset() {
    mCount = 0;
    mTimer = 0.0f;
    mTimeLimit = 0;
    mTimeRatio = 0.0f;
    mTotal = 0;
    mSide = SIDE_NONE;
}

void RPBoxCombination::LoadResource() {
    Reset();
}

RPBoxCombination::RPBoxCombination() {}

#include <Pack/RPSports/RPBoxScene/RPBoxCombination.h>
#include <Pack/RPUtility/RPUtlDohObjMgrBase.h>

/**
 * @brief Counts a punch and restarts the time limit
 *
 * @param side Arm that punched, see RPBoxSide
 */
void RPBoxCombination::Add(int side) {
    mTotal++;
    mCount++;
    mSide = static_cast<RPBoxSide>(side);

    if (mCount > COUNT_MAX) {
        mCount = COUNT_MAX;
    }

    // Game frames for the next punch, for each count
    const u16 timeLimits[COUNT_MAX] = {40, 20, 8, 8, 4, 2};
    mTimeLimit = timeLimits[mCount - 1];
    mTimer = mTimeLimit;
}

/**
 * @brief Ends the combination when the same arm punches again
 *
 * @param side Arm that starts to punch, see RPBoxSide
 */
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

/**
 * @brief Runs the time limit down and ends the combination after it
 */
void RPBoxCombination::Calc() {
    mTimer -= RPUtlDohObjMgrBase::GetFrameStep();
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

/**
 * @brief Ends the combination
 */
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

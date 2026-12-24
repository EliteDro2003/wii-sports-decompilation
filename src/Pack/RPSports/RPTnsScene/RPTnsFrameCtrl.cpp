#include <Pack/RPSports/RPTnsScene/RPTnsFrameCtrl.h>

RPTnsFrameCtrl::RPTnsFrameCtrl()
    : mFrame(0.0f), mEnd(0.0f), mRate(1.0f), mMode(EMode_Once) {}

/**
 * @brief Starts the counter again with new values
 */
void RPTnsFrameCtrl::Set(f32 frame, f32 end, f32 rate, int mode) {
    mFrame = frame;
    mEnd = end;
    mRate = rate;
    mMode = mode;
}

/**
 * @brief Advances the frame
 */
void RPTnsFrameCtrl::Calc() {
    mFrame += mRate;

    switch (mMode) {
    case EMode_Once: {
        if (mFrame > mEnd) {
            mFrame = mEnd;
        }
        break;
    }

    case EMode_Loop: {
        if (mFrame > mEnd) {
            mFrame -= mEnd;
        }
        break;
    }
    }
}

/**
 * @brief Tests whether an animation that plays once is at its last frame
 * @details This is never true for a loop.
 */
BOOL RPTnsFrameCtrl::IsEnd() const {
    return mMode == EMode_Once && mFrame == mEnd;
}

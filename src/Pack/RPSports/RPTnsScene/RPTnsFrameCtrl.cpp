#include <Pack/RPSports/RPTnsScene/RPTnsFrameCtrl.h>

RPTnsFrameCtrl::RPTnsFrameCtrl()
    : mFrame(0.0f), mEnd(0.0f), mRate(1.0f), mMode(EMode_Once) {}

void RPTnsFrameCtrl::Set(f32 frame, f32 end, f32 rate, int mode) {
    mFrame = frame;
    mEnd = end;
    mRate = rate;
    mMode = mode;
}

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

BOOL RPTnsFrameCtrl::IsEnd() const {
    return mMode == EMode_Once && mFrame == mEnd;
}

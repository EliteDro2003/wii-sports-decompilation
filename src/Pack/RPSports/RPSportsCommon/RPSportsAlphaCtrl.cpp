#include <Pack/RPSports/RPSportsCommon/RPSportsAlphaCtrl.h>

#include <egg/math.h>

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses based on behavior.

void RPSportsAlphaCtrl::Reset() {
    mState = EState_None;
    mCounter = 0;
    mEnableIn = false;
    mEnableOut = false;
    mEnableBlink = false;
}

int RPSportsAlphaCtrl::Calc() {
    if (mState == EState_Blink && mEnableBlink == true) {
        u32 alpha = 255;

        if (mCounter > 0) {
            int half = mBlinkFrame / 2;
            int dist = EGG::Math<f32>::abs(mCounter - half);
            alpha = (s32)(alpha * ((f32)dist / (f32)half));
            mCounter--;
        }

        return alpha;
    }

    if (mState == EState_In && mEnableIn == true) {
        u32 alpha = 255;

        if (mCounter > 0) {
            alpha = (s32)(alpha * ((f32)mCounter / (f32)mInFrame));
            mCounter--;
        } else {
            mState = EState_None;
            mCounter = 0;
        }

        return alpha;
    }

    if (mState == EState_Out && mEnableOut == true) {
        u32 alpha = 255;

        if (mCounter > 0) {
            mCounter--;
            alpha = (s32)(255.0f - alpha * ((f32)mCounter / (f32)mOutFrame));
        } else {
            mState = EState_None;
            mCounter = 0;
        }

        return alpha;
    }

    return 255;
}

void RPSportsAlphaCtrl::SetOutFrame(s32 frame) {
    mOutFrame = frame;
    mEnableOut = true;
}

void RPSportsAlphaCtrl::SetState(int state) {
    if (state == EState_None) {
        mState = EState_None;
        mCounter = 0;
    } else if (state == EState_In) {
        mState = EState_In;
        mCounter = mInFrame;
    } else if (state == EState_Out) {
        mState = EState_Out;
        mCounter = mOutFrame;
    } else if (state == EState_Blink) {
        mState = EState_Blink;
        mCounter = mBlinkFrame;
    }
}

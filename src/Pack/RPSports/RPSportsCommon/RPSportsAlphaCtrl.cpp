#include <Pack/RPSports/RPSportsCommon/RPSportsAlphaCtrl.h>

#include <egg/math.h>

RPSportsAlphaCtrl::RPSportsAlphaCtrl() {
    mState = EState_None;
    mCounter = 0;
    mEnableFadeOut = false;
    mEnableFadeIn = false;
    mEnableBlink = false;
}

/**
 * @brief Advances the state by one step
 *
 * @return Alpha from 0 to 255
 */
int RPSportsAlphaCtrl::Calc() {
    if (mState == EState_Blink && mEnableBlink == true) {
        u32 alpha = 255;

        if (mCounter > 0) {
            // 0 in the middle of the blink, 255 at both ends
            int half = mBlinkFrame / 2;
            int dist = EGG::Math<f32>::abs(mCounter - half);
            alpha = (s32)(alpha * ((f32)dist / (f32)half));
            mCounter--;
        }

        return alpha;
    }

    if (mState == EState_FadeOut && mEnableFadeOut == true) {
        u32 alpha = 255;

        if (mCounter > 0) {
            alpha = (s32)(alpha * ((f32)mCounter / (f32)mFadeOutFrame));
            mCounter--;
        } else {
            mState = EState_None;
            mCounter = 0;
        }

        return alpha;
    }

    if (mState == EState_FadeIn && mEnableFadeIn == true) {
        u32 alpha = 255;

        if (mCounter > 0) {
            mCounter--;
            alpha = (s32)(255.0f - alpha * ((f32)mCounter / (f32)mFadeInFrame));
        } else {
            mState = EState_None;
            mCounter = 0;
        }

        return alpha;
    }

    return 255;
}

/**
 * @brief Sets the length of the fade-in, and with it makes EState_FadeIn work
 *
 * @param frame Length in calls of Calc
 */
void RPSportsAlphaCtrl::SetFadeInFrame(s32 frame) {
    mFadeInFrame = frame;
    mEnableFadeIn = true;
}

/**
 * @brief Starts a state from its beginning
 *
 * @param state New state (see EState)
 */
void RPSportsAlphaCtrl::SetState(int state) {
    if (state == EState_None) {
        mState = EState_None;
        mCounter = 0;
    } else if (state == EState_FadeOut) {
        mState = EState_FadeOut;
        mCounter = mFadeOutFrame;
    } else if (state == EState_FadeIn) {
        mState = EState_FadeIn;
        mCounter = mFadeInFrame;
    } else if (state == EState_Blink) {
        mState = EState_Blink;
        mCounter = mBlinkFrame;
    }
}

#include <Pack/RPSports/RPBoxScene/RPBoxReplay.h>
#include <Pack/RPSports/RPBoxScene/RPBoxScene.h>
#include <Pack/RPSports/RPBoxScene/RPBoxSlowManager.h>
#include <Pack/RPUtility/RP_DEBUG_STUB_7.h>

namespace {

/**
 * @brief Slow motion pattern
 */
struct SlowPreset {
    f32 rate;    // at 0x0
    u16 fadeIn;  // at 0x4
    u16 hold;    // at 0x6
    u16 fadeOut; // at 0x8
};

const SlowPreset sPresets[] = {
    {0.02f, 6, 500, 6}, //
    {0.05f, 3, 25, 8},  //
    {0.5f, 6, 20, 6},   //
    {0.05f, 6, 80, 6},  //
    {0.1f, 0, 30, 1},   //
    {0.1f, 6, 20, 6},
};

} // namespace

void RPBoxSlowManager::Start(f32 rate, u16 fadeIn, u16 hold, u16 fadeOut) {
    mState = EState_FadeIn;
    mFrame = 0;
    mStartRate = mRate;
    mTargetRate = rate;
    mFadeIn = fadeIn;
    mHold = hold;
    mFadeOut = fadeOut;
}

void RPBoxSlowManager::StartPreset(int preset) {
    Start(sPresets[preset].rate, sPresets[preset].fadeIn, sPresets[preset].hold,
          sPresets[preset].fadeOut);
}

void RPBoxSlowManager::Calc() {
    if (RPBoxScene::GetInstance()->GetReplay()->IsPlay()) {
        return;
    }

    f32 ratio = 1.0f;

    switch (mState) {
    case EState_Idle: {
        mStartRate = mTargetRate = 1.0f;
        break;
    }

    case EState_Hold: {
        if (mHold >= 0 && ++mFrame >= mHold) {
            mFrame = 0;
            mState = EState_FadeOut;
        }
        break;
    }

    case EState_FadeIn: {
        if (mFadeIn == 0 || ++mFrame >= mFadeIn) {
            mFrame = 0;
            mState = EState_Hold;
        } else {
            ratio = static_cast<f32>(mFrame) / static_cast<f32>(mFadeIn);
        }
        break;
    }

    case EState_FadeOut: {
        if (mFadeOut == 0 || ++mFrame >= mFadeOut) {
            ratio = 0.0f;
            mFrame = 0;
            mState = EState_Idle;
        } else {
            ratio = 1.0f - static_cast<f32>(mFrame) / static_cast<f32>(mFadeOut);
        }
        break;
    }
    }

    f32 target = mTargetRate;
    f32 start = mStartRate;
    mRate = start * (1.0f - ratio) + target * ratio;
    SetFrameStep(mRate);
}

void RPBoxSlowManager::SetFrameStep(f32 step) {
    RP_DEBUG_STUB_7::SetFrameStep(step);
}

void RPBoxSlowManager::Reset() {
    mRate = 1.0f;
    SetStepNum(8);
    Start(1.0f, 0, 0, 0);
}

void RPBoxSlowManager::SetStepNum(int num) {
    RP_DEBUG_STUB_7::SetStepNum(num);
}

RPBoxSlowManager::RPBoxSlowManager() {}

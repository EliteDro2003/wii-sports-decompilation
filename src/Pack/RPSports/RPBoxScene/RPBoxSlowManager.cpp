#include <Pack/RPSports/RPBoxScene/RPBoxReplay.h>
#include <Pack/RPSports/RPBoxScene/RPBoxScene.h>
#include <Pack/RPSports/RPBoxScene/RPBoxSlowManager.h>
#include <Pack/RPSports/RPBoxScene/RPBoxUtl.h>
#include <Pack/RPUtility/RPUtlDohObjMgrBase.h>

namespace {

//! Physics steps per frame
const int STEP_NUM = 8;

/**
 * @brief Slow motion pattern, see RPBoxSlowManager::Start
 */
struct SlowPreset {
    f32 rate;    // at 0x0
    u16 fadeIn;  // at 0x4
    u16 hold;    // at 0x6
    u16 fadeOut; // at 0x8
};

//! In the order of the ESlow enum in RPBoxDirector.cpp
const SlowPreset sPresets[] = {
    {0.02f, 6, 500, 6}, // ESlow_DodgeCamera
    {0.05f, 3, 25, 8},  // ESlow_Counter
    {0.5f, 6, 20, 6},   // ESlow_HardHit
    {0.05f, 6, 80, 6},  // ESlow_Exhausted
    {0.1f, 0, 30, 1},   // ESlow_Dodge
    {0.1f, 6, 20, 6},   // ESlow_StrongHit
};

} // namespace

/**
 * @brief Changes the game speed for a while
 * @bug Start(1.0f, n, 0, 0) should end a slow motion early. The speed is normal
 * for two frames, but then the fade out sets mStartRate for one frame. When the
 * game was slow at the call, that is the old slow speed again. This happens
 * after a dodge, when the punch of the boxer ends the slow motion
 * (RPBoxDirector::EventDodge), and when a boxer reaches the floor before the
 * slow motion of the hit is over (RPBoxMain::CalcDown). The game nearly stands
 * still for a 60th of a second, which is hard to see.
 *
 * @param rate Game speed to go to
 * @param fadeIn Frames until the speed is reached
 * @param hold Frames to keep the speed, or negative to keep it forever
 * @param fadeOut Frames until the old speed is back
 */
void RPBoxSlowManager::Start(f32 rate, u16 fadeIn, u16 hold, u16 fadeOut) {
    mState = EState_FadeIn;
    mFrame = 0;
    mStartRate = mRate;
    mTargetRate = rate;
    mFadeIn = fadeIn;
    mHold = hold;
    mFadeOut = fadeOut;
}

/**
 * @brief Starts one of the slow motion patterns
 *
 * @param preset ESlow value of RPBoxDirector.cpp
 */
void RPBoxSlowManager::StartPreset(int preset) {
    Start(sPresets[preset].rate, sPresets[preset].fadeIn, sPresets[preset].hold,
          sPresets[preset].fadeOut);
}

/**
 * @brief Updates the game speed, but not during a replay
 */
void RPBoxSlowManager::Calc() {
    if (RPBoxScene::GetInstance()->GetReplay()->IsPlay()) {
        return;
    }

    // 0 is mStartRate, 1 is mTargetRate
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
            ratio =
                1.0f - static_cast<f32>(mFrame) / static_cast<f32>(mFadeOut);
        }
        break;
    }
    }

    mRate = RPBoxLerp(ratio, mStartRate, mTargetRate);
    SetFrameStep(mRate);
}

void RPBoxSlowManager::SetFrameStep(f32 step) {
    RPUtlDohObjMgrBase::SetFrameStep(step);
}

/**
 * @brief Goes back to normal speed at once and stops a slow motion
 */
void RPBoxSlowManager::Reset() {
    mRate = 1.0f;
    SetStepNum(STEP_NUM);
    Start(1.0f, 0, 0, 0);
}

void RPBoxSlowManager::SetStepNum(int num) {
    RPUtlDohObjMgrBase::SetStepNum(num);
}

RPBoxSlowManager::RPBoxSlowManager() {}

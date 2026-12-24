#include <Pack/RPGraphics.h>
#include <Pack/RPSports/RPBsbScene/RPBsbModelAnm.h>

RPBsbModelAnm::RPBsbModelAnm()
    : mpModel(NULL), mpAnm(NULL), mRate(1.0f), mFrame(0.0f), mFrameMax(0.0f) {}

RPBsbModelAnm::~RPBsbModelAnm() {}

void RPBsbModelAnm::SetModel(RPGrpModel* pModel) {
    mpModel = pModel;
    mpAnm = pModel->GetModelAnm();
}

int RPBsbModelAnm::GetJointIndex(const char* pName) {
    return mpModel->GetJointIndex(pName);
}

/**
 * @brief Sets the speed of the animation, and counts the frame
 *
 * @param rate Frames to advance, before mRate
 */
void RPBsbModelAnm::Calc(f32 rate) {
    f32 step = mRate * rate;

    s16 idx = mpAnm->GetPlayIndex(RPGrpModelAnm::Anm_Chr);
    if (idx >= 0) {
        mpAnm->SetUpdateRate(RPGrpModelAnm::Anm_Chr, idx, step);
    }

    mFrame += step;
    if (mFrame > mFrameMax) {
        mFrame = mFrameMax;
    }
}

/**
 * @brief Starts an animation without a blend
 *
 * @param idx Animation index
 * @param frame First frame
 */
void RPBsbModelAnm::Start(u16 idx, f32 frame) {
    mpAnm->Start(RPGrpModelAnm::Anm_Chr, idx, frame);
    mpAnm->RemoveBlendAnm(RPGrpModelAnm::Anm_Chr, 1, 0);
    mFrame = frame;
    mFrameMax = mpAnm->GetNumFrame(RPGrpModelAnm::Anm_Chr, idx);
}

/**
 * @brief Starts an animation and blends it with the current one
 *
 * @param idx Animation index
 * @param blend Length of the blend, in frames of the new animation
 * @param frame First frame
 */
void RPBsbModelAnm::StartBlend(u16 idx, f32 blend, f32 frame) {
    mpAnm->StartBlend(RPGrpModelAnm::Anm_Chr, idx, blend, frame);
    mFrame = frame;
    mFrameMax = mpAnm->GetNumFrame(RPGrpModelAnm::Anm_Chr, idx);
}

/**
 * @brief Starts an animation, with a blend if there is one before it
 *
 * @param idx Animation index
 * @param blend Length of the blend, in frames of the new animation
 * @param frame First frame
 */
void RPBsbModelAnm::StartAuto(u16 idx, f32 blend, f32 frame) {
    if (mpAnm->GetPlayIndex(RPGrpModelAnm::Anm_Chr) < 0) {
        Start(idx, frame);
    } else {
        StartBlend(idx, blend, frame);
    }
}

/**
 * @brief Checks whether the frame has reached the end
 * @details For a looping animation this stays true after the first loop.
 */
bool RPBsbModelAnm::IsFinished() const {
    return mFrame == mFrameMax;
}

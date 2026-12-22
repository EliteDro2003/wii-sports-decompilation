#include <Pack/RPGraphics.h>
#include <Pack/RPSports/RPBsbScene/RPBsbModelAnm.h>

RPBsbModelAnm::RPBsbModelAnm()
    : mpModel(NULL), mpAnm(NULL), mRate(1.0f), mFrame(0.0f), mFrameMax(0.0f) {}

RPBsbModelAnm::~RPBsbModelAnm() {}

void RPBsbModelAnm::SetModel(RPGrpModel* pModel) {
    mpModel = pModel;
    mpAnm = pModel->GetModelAnm();
}

// TODO: Two instructions are swapped (the load of the model and the save of
// LR). Other return types and locals did not help.
int RPBsbModelAnm::GetJointIndex(const char* pName) const {
    return mpModel->GetJointIndex(pName);
}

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

void RPBsbModelAnm::Start(u16 idx, f32 frame) {
    mpAnm->Start(RPGrpModelAnm::Anm_Chr, idx, frame);
    mpAnm->RemoveBlendAnm(RPGrpModelAnm::Anm_Chr, 1, 0);
    mFrame = frame;
    mFrameMax = mpAnm->GetNumFrame(RPGrpModelAnm::Anm_Chr, idx);
}

void RPBsbModelAnm::StartBlend(u16 idx, f32 blend, f32 frame) {
    mpAnm->StartBlend(RPGrpModelAnm::Anm_Chr, idx, blend, frame);
    mFrame = frame;
    mFrameMax = mpAnm->GetNumFrame(RPGrpModelAnm::Anm_Chr, idx);
}

void RPBsbModelAnm::StartAuto(u16 idx, f32 blend, f32 frame) {
    if (mpAnm->GetPlayIndex(RPGrpModelAnm::Anm_Chr) < 0) {
        Start(idx, frame);
    } else {
        StartBlend(idx, blend, frame);
    }
}

bool RPBsbModelAnm::IsFinished() const {
    return mFrame == mFrameMax;
}

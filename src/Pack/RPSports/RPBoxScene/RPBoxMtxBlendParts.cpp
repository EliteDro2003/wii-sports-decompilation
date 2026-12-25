#include <Pack/RPSports/RPBoxScene/RPBoxBodyPart.h>
#include <Pack/RPSports/RPBoxScene/RPBoxMtxBlendParts.h>
#include <Pack/RPSports/RPBoxScene/RPBoxUtl.h>
#include <Pack/RPUtility/RPUtlDohMath.h>
#include <Pack/RPUtility/RPUtlDohObjMgrBase.h>

//! Rotation of a mitt that is not held out (radians), only Y is used
static const Vec sArmRotation = {0.0f, -1.403f, 0.0f};

// MATCH: CalcArm needs the difference and the step in functions of their own,
// and an arm that is not const.
static inline f32 GetDiff(f32 a, f32 b) {
    return a - b;
}

/**
 * @brief Scales a step per game frame to a step per real frame
 */
static inline f32 ScaleStep(f32 step) {
    f32 frame = RPUtlDohObjMgrBase::GetFrameStep();
    step = frame * step;
    return step;
}

/**
 * @brief Moves a value closer to a target
 */
static inline void Approach(f32* pValue, f32 target, f32 step) {
    f32 value = *pValue;
    f32 diff = GetDiff(target, value);

    if (nw4r::math::FAbs(diff) <= step) {
        *pValue = target;
    } else {
        *pValue = value + step * (diff > 0.0f ? 1.0f : -1.0f);
    }
}

/**
 * @brief Turns the mitt away in 5 frames when it is at rest, else turns it back
 */
void RPBoxMtxBlendArm::CalcArm(RPBoxArm* pArm) {
    f32 target = 0.0f;
    if (pArm->GetAction() == RPBoxArm::ACTION_MITT_REST) {
        target = 1.0f;
    }

    Approach(&mRatio, target, ScaleStep(0.2f));

    PSMTXRotRad(mMtx, 'y', sArmRotation.y * gRPBoxSideSigns[pArm->GetSide()]);

    RPBoxMtxLerpRot(&mMtx, mRatio, &RPUtlDohMath::MTX34_IDENT, &mMtx);
}

void RPBoxMtxBlendArm::Reset() {
    RPBoxMtxBlend::Reset();
    PSMTXIdentity(mMtx);
}

void RPBoxMtxBlendArm::LoadResource() {
    RPBoxMtxBlend::LoadResource();
}

RPBoxMtxBlendArm::RPBoxMtxBlendArm() : RPBoxMtxBlend(EMode_Clamp) {}

void RPBoxMtxBlendLoop::CalcLoop(const RPBoxArm* /* pArm */) {
    RPBoxMtxBlend::Calc(0.0f);
}

void RPBoxMtxBlendLoop::Reset() {
    RPBoxMtxBlend::Reset();
    PSMTXIdentity(mMtx);
}

void RPBoxMtxBlendLoop::LoadResource() {
    RPBoxMtxBlend::LoadResource();
}

RPBoxMtxBlendLoop::RPBoxMtxBlendLoop() : RPBoxMtxBlend(EMode_Loop) {}

/**
 * @brief Clears the values, which nothing reads
 */
void RPBoxMtxBlendHit::Reset() {
    RPBoxMtxBlend::Reset();

    unkC = unk18 = unk1C = 0.0f;
    unk20 = 0.0f;
    unk14 = 1.0f;
    unk10 = -1;

    PSMTXIdentity(unk54);
    PSMTXIdentity(unk24);
    PSMTXIdentity(unk84);
}

void RPBoxMtxBlendHit::LoadResource() {
    RPBoxMtxBlend::LoadResource();
}

RPBoxMtxBlendHit::RPBoxMtxBlendHit() : RPBoxMtxBlend(EMode_Clamp) {}

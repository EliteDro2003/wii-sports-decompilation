#include <Pack/RPSports/RPBoxScene/RPBoxBodyPart.h>
#include <Pack/RPSports/RPBoxScene/RPBoxMtxBlendParts.h>
#include <Pack/RPSports/RPBoxScene/RPBoxUtl.h>
#include <Pack/RPUtility/RPUtlDohMath.h>
#include <Pack/RPUtility/RP_DEBUG_STUB_7.h>

//! Rotation when an arm is fully turned
static const Vec sArmRotation = {0.0f, -1.403f, 0.0f};

// NOTE: Only float registers of the RPBoxApproach part differ. Every order of
// its parameters, and forms with and without locals or a return value, gave
// the same or worse. So did 27 forms without the helper: the sign as an if,
// the step before or after the difference, and other orders of its product.
// Getting the target from an inline function with a local is a little closer.
void RPBoxMtxBlendArm::CalcArm(const RPBoxArm* pArm) {
    f32 target = 0.0f;
    if (pArm->GetAction() == RPBoxArm::ACTION_9) {
        target = 1.0f;
    }

    RPBoxApproach(&mRatio, target, RP_DEBUG_STUB_7::GetFrameStep() * 0.2f);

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

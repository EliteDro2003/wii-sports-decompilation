#include <Pack/RPGraphics.h>
#include <Pack/RPUtility.h>
#include <Pack/RPUtility/RPUtlKokeshi.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

f32 RPUtlKokeshi::sBoundingScale = 1.0f;

RPUtlKokeshi::RPUtlKokeshi(const RPSysKokeshiGenInfo* pGenInfo)
    : RPSysKokeshi(pGenInfo) {}

RPUtlKokeshi::~RPUtlKokeshi() {}

void RPUtlKokeshi::Load(const RPSysKokeshiOverloadInfo* pOverloadInfo) {
    RPSysKokeshi::LoadResource(pOverloadInfo);
    ApplyLightTexture(0);
}

void RPUtlKokeshi::CreateBoundingInfo() {
    RPGrpModel* pModel;

    pModel = GetBodyModel();
    pModel->CreateBoundingInfo(TRUE);
    pModel->GetBoundingInfo()->setScale(sBoundingScale);

    pModel = GetNigaoeModel();
    pModel->CreateBoundingInfo(TRUE);
    pModel->GetBoundingInfo()->setScale(sBoundingScale);

    pModel = GetLeftHandModel();
    pModel->CreateBoundingInfo(TRUE);
    pModel->GetBoundingInfo()->setScale(sBoundingScale);

    pModel = GetRightHandModel();
    pModel->CreateBoundingInfo(TRUE);
    pModel->GetBoundingInfo()->setScale(sBoundingScale);
}

RPGrpModel* RPUtlKokeshi::GetLeftHand() {
    return GetLeftHandModel();
}

RPGrpModel* RPUtlKokeshi::GetRightHand() {
    return GetRightHandModel();
}

void RPUtlKokeshi::SetReverseCulling(BOOL reverse) {
    GetBodyModel()->SetReverseCulling(reverse);
}

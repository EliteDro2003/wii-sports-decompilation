#include <Pack/RPGraphics.h>
#include <Pack/RPUtility.h>
#include <Pack/RPUtility/RPUtlKokeshi.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

f32 RPUtlKokeshi::sBoundingScale = 1.0f;

/**
 * @brief Constructor
 *
 * @param pGenInfo Mii generation parameters
 */
RPUtlKokeshi::RPUtlKokeshi(const RPSysKokeshiGenInfo* pGenInfo)
    : RPSysKokeshi(pGenInfo) {}

RPUtlKokeshi::~RPUtlKokeshi() {}

/**
 * @brief Loads the assets of the avatar and applies the lightmap textures of
 * model scene 0
 *
 * @param pOverloadInfo Overload parameters
 */
void RPUtlKokeshi::Load(const RPSysKokeshiOverloadInfo* pOverloadInfo) {
    RPSysKokeshi::LoadResource(pOverloadInfo);
    ApplyLightTexture(0);
}

/**
 * @brief Creates a bounding sphere for the body, the head and both hands
 */
void RPUtlKokeshi::CreateBoundingInfo() {
    RPGrpModel* pModel;

    pModel = GetBodyModel();
    pModel->CreateBoundingInfo(RPGrpModel::BoundOption_Sphere);
    pModel->GetBoundingInfo()->setScale(sBoundingScale);

    pModel = GetHeadModel();
    pModel->CreateBoundingInfo(RPGrpModel::BoundOption_Sphere);
    pModel->GetBoundingInfo()->setScale(sBoundingScale);

    pModel = GetLeftHandModel();
    pModel->CreateBoundingInfo(RPGrpModel::BoundOption_Sphere);
    pModel->GetBoundingInfo()->setScale(sBoundingScale);

    pModel = GetRightHandModel();
    pModel->CreateBoundingInfo(RPGrpModel::BoundOption_Sphere);
    pModel->GetBoundingInfo()->setScale(sBoundingScale);
}

RPGrpModel* RPUtlKokeshi::GetLeftHand() {
    return GetLeftHandModel();
}

RPGrpModel* RPUtlKokeshi::GetRightHand() {
    return GetRightHandModel();
}

/**
 * @brief Sets whether the body model uses reverse culling
 */
void RPUtlKokeshi::SetReverseCulling(BOOL reverse) {
    GetBodyModel()->SetReverseCulling(reverse);
}

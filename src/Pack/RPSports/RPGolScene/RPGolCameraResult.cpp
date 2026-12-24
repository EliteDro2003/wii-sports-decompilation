#include <Pack/RPSports/RPGolScene/RPGolCameraResult.h>

#include <Pack/RPGraphics/RPGrpCamera.h>
#include <Pack/RPSports/RPGolScene/RPGolBall.h>
#include <Pack/RPSports/RPGolScene/RPGolConfig.h>
#include <Pack/RPSports/RPGolScene/RPGolFieldManager.h>

#include <cstring>

RPGolCameraResult::~RPGolCameraResult() {}

RPGolCameraResult::RPGolCameraResult() {
    mType = EType_Result;
    mpCamera->SetCameraType(RPGrpCamera::ECameraType_Orbit);
}

/**
 * @brief Places the camera, and moves the sun, for the last hole of the game
 * @details A game ends at hole 3, 6 or 9. On any other course the camera keeps
 * its place.
 */
void RPGolCameraResult::Start() {
    RPGrpCamera* pCamera = mpCamera;
    const char* pName = RPGolConfig::GetCourseName();
    RPGolFieldManager::GetInstance()->DisableShadow();

    if (std::strcmp(pName, "fc8") == 0) { // Hole 3
        pCamera->SetTarget(655.0f, -27.0f, -2260.0f);
        pCamera->SetRotation(-9.0f, 131.0f, 0.0f);
        pCamera->SetDistance(-1.0f);
        RPGolFieldManager::GetInstance()->fn_80290B4C(
            RPGolVec3(1245.0f, -700.0f, 93.0f));
    } else if (std::strcmp(pName, "fc16") == 0) { // Hole 6
        pCamera->SetTarget(-450.0f, 280.0f, -2460.0f);
        pCamera->SetRotation(-9.0f, -165.0f, 0.0f);
        pCamera->SetDistance(-1.0f);
        RPGolFieldManager::GetInstance()->fn_80290B4C(
            RPGolVec3(517.0f, -1670.0f, 3000.0f));
    } else if (std::strcmp(pName, "fc13") == 0) { // Hole 9
        pCamera->SetTarget(-21.0f, -36.0f, -1980.0f);
        pCamera->SetRotation(18.5f, -167.0f, 0.0f);
        pCamera->SetDistance(-1.0f);
        RPGolFieldManager::GetInstance()->fn_80290B4C(
            RPGolVec3(1915.0f, 3070.0f, 9450.0f));
    }
}

/**
 * @brief Takes the view from the orbit camera
 */
void RPGolCameraResult::Calc() {
    mView.SetMtx(mpCamera->GetWorldMtx());
    RPGolFieldManager::GetInstance()->fn_80292678(this);
}

void RPGolCameraResult::StartFrom(const RPGolCameraBase* /* pCamera */) {
    Start();
}

f32 RPGolCameraResult::GetBallScaleDepth(const RPGolBall* pBall) {
    return GetDepth(pBall->GetPos());
}

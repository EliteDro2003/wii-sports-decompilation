#include <Pack/RPSports/RPGolScene/RPGolCameraChanger.h>

#include <Pack/RPSports/RPGolScene/RPGolBallManager.h>
#include <Pack/RPSports/RPGolScene/RPGolCameraBase.h>
#include <Pack/RPSports/RPGolScene/RPGolCameraPlace.h>

bool RPGolCameraChanger::IsBallFar(const RPGolCameraBase* pCamera) {
    return nw4r::math::VEC3DistSq(
               &pCamera->GetPos(),
               &RPGolBallManager::GetInstance()->GetCurrentBall()->GetPos()) >
           2500.0f;
}

bool RPGolCameraChanger::IsPlaceStart(const RPGolCameraBase* pCamera) {
    return RPGolCameraPlace::IsBallInRange(pCamera);
}

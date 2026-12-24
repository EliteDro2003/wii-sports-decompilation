#include <Pack/RPSports/RPGolScene/RPGolCameraManager.h>

#include <Pack/RPSports/RPGolScene/RPGolBallManager.h>
#include <Pack/RPSports/RPGolScene/RPGolCameraChanger.h>
#include <Pack/RPSports/RPGolScene/RPGolCameraDemo.h>
#include <Pack/RPSports/RPGolScene/RPGolCameraMap.h>
#include <Pack/RPSports/RPGolScene/RPGolCameraPlace.h>
#include <Pack/RPSports/RPGolScene/RPGolCameraPursuit.h>
#include <Pack/RPSports/RPGolScene/RPGolCameraResult.h>
#include <Pack/RPSports/RPGolScene/RPGolCameraShot.h>
#include <Pack/RPSports/RPGolScene/RPGolCameraStatic.h>
#include <Pack/RPSports/RPGolScene/RPGolCameraTilt.h>
#include <Pack/RPSports/RPGolScene/RPGolCameraZoom.h>
#include <Pack/RPSports/RPGolScene/RPGolCup.h>
#include <Pack/RPSports/RPGolScene/RPGolDrawManager.h>
#include <Pack/RPSports/RPGolScene/RPGolFieldManager.h>
#include <Pack/RPSports/RPGolScene/RPGolKColManager.h>
#include <Pack/RPSports/RPGolScene/RPGolPlayerManager.h>

//! A shot that starts closer to the pin than this never shakes the screen
static const f32 SHAKE_SHOT_DIST = 10.0f;
//! Frames that the ball has to stay at the rim of the cup for a shake
static const int SHAKE_RIM_FRAME = 8;

RPGolCameraManager* RPGolCameraManager::spInstance;

void RPGolCameraManager::CreateInstance() {
    spInstance = new RPGolCameraManager();
}

void RPGolCameraManager::DestroyInstance() {
    delete spInstance;
    spInstance = NULL;
}

/**
 * @brief Creates every camera
 */
RPGolCameraManager::RPGolCameraManager() {
    mpChanger = new RPGolCameraChanger();
    mpNext = NULL;
    mpCurrent = NULL;

    mpShot = new RPGolCameraShot();
    mpZoom = new RPGolCameraZoom();
    mpResult = new RPGolCameraResult();
    mpPlace = new RPGolCameraPlace();
    mpPursuit = new RPGolCameraPursuit();
    mpDemo = new RPGolCameraDemo();
    mpMap = new RPGolCameraMap();
    mpStatic = new RPGolCameraStatic();
    mpTilt = new RPGolCameraTilt();
}

RPGolCameraManager::~RPGolCameraManager() {}

static inline f32 DistSqXZ(const RPGolVec3& rA, const RPGolVec3& rB) {
    RPGolVec2 diff(rA.x - rB.x, rA.z - rB.z);
    return diff.LenSq();
}

/**
 * @brief Tests whether two points are within a distance on the ground
 */
static inline bool IsNearXZ(const RPGolVec3& rA, const RPGolVec3& rB,
                            f32 dist) {
    return DistSqXZ(rA, rB) < dist * dist;
}

/**
 * @brief Tests whether two points are more than a distance apart on the ground
 */
static inline bool IsFarXZ(const RPGolVec3& rA, const RPGolVec3& rB,
                           f32 dist) {
    return DistSqXZ(rA, rB) > dist * dist;
}

/**
 * @brief Starts a camera, from the view of the active one if there is one
 * @details mpNext and mpCurrent are always equal here, so the new camera is
 * active at once. The code could also change only mpNext, but that never
 * happens.
 */
inline void RPGolCameraManager::SetCamera(RPGolCameraBase* pCamera) {
    if (mpNext != NULL) {
        pCamera->StartFrom(mpNext);
    } else {
        pCamera->Start();
    }

    if (mpCurrent == mpNext) {
        mpNext = pCamera;
        mpCurrent = pCamera;
        RPGolDrawManager::GetInstance()->SetCamera(pCamera);
    } else {
        mpNext = pCamera;
    }

    RPGolBallManager::GetInstance()->UpdateBalloonSides();
    RPGolCameraBase::ResetShake();
    mShakeTimer = 0;
}

/**
 * @brief Changes the camera during a shot, when the ball gets far away or lands
 */
void RPGolCameraManager::PreCalc() {
    int type = mpNext->GetType();

    switch (type) {
    case RPGolCameraBase::EType_Shot: {
        int check = RPGolCameraPursuit::CheckStart(mpShot);
        if (check == RPGolCameraPursuit::ECheck_Start) {
            SetCamera(mpPursuit);
        } else if (check == RPGolCameraPursuit::ECheck_None) {
            if (mpChanger->IsBallFar(mpShot)) {
                SetCamera(mpZoom);
            }
        }
        break;
    }
    case RPGolCameraBase::EType_Zoom:
        if (mpChanger->IsPlaceStart(mpZoom)) {
            SetCamera(mpPlace);
        }
        break;
    case RPGolCameraBase::EType_Pursuit:
        if (mpPursuit->IsBallAway()) {
            SetCamera(mpPlace);
        }
        break;
    }

    // Do not follow the ball with a view that tilts more than 30 degrees
    if (type == RPGolCameraBase::EType_Shot ||
        type == RPGolCameraBase::EType_Zoom ||
        type == RPGolCameraBase::EType_Pursuit) {
        if (mpNext->GetDir().y.y < 0.87f) {
            SetCamera(mpPlace);
        }
    }
}

/**
 * @brief Updates the active camera and the map, and shakes the screen
 * @details The screen shakes when a shot from more than a meter away ends in
 * the cup after it nearly missed: the ball was very slow near the cup, or it
 * stayed at the rim. The active camera stops from the second half of the shake
 * on.
 */
void RPGolCameraManager::Calc() {
    RPGolBall* pBall = RPGolBallManager::GetInstance()->GetCurrentBall();
    const RPGolVec3& rPos = pBall->GetPos();
    const RPGolVec3& rPinPos = RPGolFieldManager::GetInstance()->GetPinPos();
    const RPGolVec3& rShotPos =
        RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->GetBallPos();

    // The ball nearly stops close to the cup
    if (IsFollowing() && IsFarXZ(rPos, rPinPos, RPGolCup::fn_802B7448()) &&
        IsNearXZ(rPos, rPinPos, 5.0f) &&
        IsFarXZ(rShotPos, rPinPos, SHAKE_SHOT_DIST) && pBall->mSpeed < 0.05f) {
        RPGolCameraBase::EnableShake();
    }

    // The ball falls into the cup, or moves along its rim
    if (pBall->IsPredicted() && pBall->IsEndInCup() && rPos.y < rPinPos.y &&
        IsNearXZ(rPos, rPinPos, RPGolCup::fn_802B7448()) && IsFollowing()) {
        RPGolCameraBase::StartShake(0.18f, 0.2f, 0.4f, 1.5f * NW4R_MATH_PI);
    } else if (pBall->mAttr == RPGolKColManager::EAttribute_CupSide) {
        mShakeTimer++;
        if (mShakeTimer >= SHAKE_RIM_FRAME &&
            IsFarXZ(rShotPos, rPinPos, SHAKE_SHOT_DIST)) {
            RPGolCameraBase::EnableShake();
        }
    } else {
        mShakeTimer--;
        if (mShakeTimer < 0) {
            mShakeTimer = 0;
        }
    }

    if (!RPGolCameraBase::IsShakeSecondHalf()) {
        mpNext->Calc();
    }

    mpCurrent->Apply();
    RPGolDrawManager::GetInstance()->SetFovy(mpCurrent);
    RPGolModel::CalcBillboard(mpCurrent->GetDir());

    mpMap->Calc();
    mpMap->Apply();
    RPGolCameraBase::CalcShake();
}

/**
 * @brief Attaches the cameras to their views, and starts the shot camera
 */
void RPGolCameraManager::Reset() {
    mpShot->Reset();
    mpZoom->Reset();
    mpResult->Reset();
    mpPlace->Reset();
    mpPursuit->Reset();
    mpDemo->Reset();
    RPGolDrawManager::GetInstance()->SetMapCamera(mpMap);
    RPGolDrawManager::GetInstance()->SetBaseCamera(mpStatic);
    mpTilt->Reset();
    RPGolDrawManager::GetInstance()->SetSmallCamera(mpTilt);

    mpNext = NULL;
    mpCurrent = NULL;
    SetCamera(mpShot);
}

/**
 * @brief Starts the shot camera, and prepares the map
 *
 * @param retry Whether the last shot does not count
 */
void RPGolCameraManager::SetupShot(BOOL retry) {
    SetCamera(mpShot);
    mpMap->SetupShot(retry);
}

void RPGolCameraManager::LoadResource() {}

/**
 * @brief Selects the camera animation that introduces the hole
 *
 * @param handle Handle of the resource file
 * @param pName Name of the scene animation
 * @param end Number of frames to play
 */
void RPGolCameraManager::SetDemoAnim(RPGrpHandle handle, const char* pName,
                                     int end) {
    mpDemo->SetAnim(handle, pName, end);
}

void RPGolCameraManager::StartResult() {
    SetCamera(mpResult);
}

void RPGolCameraManager::ToggleShotView() {
    spInstance->mpShot->ToggleView();
}

void RPGolCameraManager::ResetShotView() {
    spInstance->mpShot->ResetView();
}

BOOL RPGolCameraManager::IsShot() {
    return spInstance->mpCurrent->GetType() == RPGolCameraBase::EType_Shot;
}

/**
 * @brief Tests whether the active camera is the shot, zoom or pursuit camera
 */
BOOL RPGolCameraManager::IsFollowing() {
    int type = spInstance->mpCurrent->GetType();
    return RPGolCameraBase::IsShotOrZoom(type) ||
           type == RPGolCameraBase::EType_Pursuit;
}

RPGolCameraMap* RPGolCameraManager::GetMap() {
    return spInstance->mpMap;
}

/**
 * @brief Gets how low the shot camera is (0-1), 0 for every other camera
 */
f32 RPGolCameraManager::GetShotLowRate() {
    if (spInstance->mpCurrent->GetType() != RPGolCameraBase::EType_Shot) {
        return 0.0f;
    }
    return spInstance->mpShot->GetLowRate();
}

/**
 * @brief Tests whether the demo camera still plays its animation
 */
bool RPGolCameraManager::IsDemo() {
    return mpCurrent == mpDemo && mpDemo->IsPlaying();
}

void RPGolCameraManager::StartDemo() {
    SetCamera(mpDemo);
}

/**
 * @brief Starts the shot camera with the view of the player from the front
 */
void RPGolCameraManager::StartPlayerView() {
    RPGolCameraManager* pManager = spInstance;
    pManager->SetCamera(pManager->mpShot);
    pManager->mpShot->SetPlayerView(true);
}

void RPGolCameraManager::StartShot() {
    spInstance->SetCamera(spInstance->mpShot);
}

bool RPGolCameraManager::IsPlayerView() {
    RPGolCameraManager* p = spInstance;
    if (p->mpCurrent != p->mpShot) {
        return false;
    }
    return p->mpShot->IsPlayerView();
}

/**
 * @brief Makes the place camera turn to a point, if it is active
 */
void RPGolCameraManager::SetPlaceTarget(const RPGolVec3* pTarget) {
    if (mpCurrent == mpPlace) {
        mpPlace->SetTarget(pTarget);
    }
}

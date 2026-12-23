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
#include <Pack/RPSports/RPGolScene/RPGolDrawManager.h>
#include <Pack/RPSports/RPGolScene/RPGolFieldManager.h>
#include <Pack/RPSports/RPGolScene/RPGolKColManager.h>
#include <Pack/RPSports/RPGolScene/RPGolPlayerManager.h>

// TODO: from RPGolCup. Name is not known.
extern "C" f32 fn_802B7448(); // radius of the cup

RPGolCameraManager* RPGolCameraManager::spInstance;

void RPGolCameraManager::CreateInstance() {
    spInstance = new RPGolCameraManager();
}

void RPGolCameraManager::DestroyInstance() {
    delete spInstance;
    spInstance = NULL;
}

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

/**
 * @brief Tests whether the place where the ball stops is known
 */
static inline BOOL IsEndKnown(const RPGolBall* pBall) {
    return pBall->mpSwing == NULL && pBall->mEndFrame >= 0;
}

/**
 * @brief Tests whether two points are within a distance on the ground
 */
static inline bool IsNearXZ(const RPGolVec3& rA, const RPGolVec3& rB,
                            f32 dist) {
    RPGolVec2 diff(rA.x - rB.x, rA.z - rB.z);
    return diff.LenSq() < dist * dist;
}

/**
 * @brief Tests whether two points are more than a distance apart on the ground
 */
static inline bool IsFarXZ(const RPGolVec3& rA, const RPGolVec3& rB,
                           f32 dist) {
    RPGolVec2 diff(rA.x - rB.x, rA.z - rB.z);
    return diff.LenSq() > dist * dist;
}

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

    RPGolBallManager::GetInstance()->fn_8029B240();
    RPGolCameraBase::ResetShake();
    mShakeTimer = 0;
}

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

    // The place of the shot can not show a ball right above the camera
    if (type == RPGolCameraBase::EType_Shot ||
        type == RPGolCameraBase::EType_Zoom ||
        type == RPGolCameraBase::EType_Pursuit) {
        if (mpNext->GetDir().y.y < 0.87f) {
            SetCamera(mpPlace);
        }
    }
}

// NOTE: Only registers differ: the ball is in r31 and this in r29, instead of r28
// and r31. Tried: const locals, references or pointers for each local, the order
// of the declarations, the part for the shake as an inline function.
void RPGolCameraManager::Calc() {
    RPGolBall* pBall = RPGolBallManager::GetInstance()->GetCurrentBall();
    const RPGolVec3& rPos = pBall->GetPos();
    const RPGolVec3& rPinPos = RPGolFieldManager::GetInstance()->GetPinPos();
    RPGolPlayer* pPlayer =
        RPGolPlayerManager::GetInstance()->GetCurrentPlayer();

    if (IsFollowing() && IsFarXZ(rPos, rPinPos, fn_802B7448()) &&
        IsNearXZ(rPos, rPinPos, 5.0f) &&
        IsFarXZ(pPlayer->mBallPos, rPinPos, 10.0f) && pBall->mSpeed < 0.05f) {
        RPGolCameraBase::EnableShake();
    }

    if (IsEndKnown(pBall) &&
        pBall->IsEndInCup() && rPos.y < rPinPos.y &&
        IsNearXZ(rPos, rPinPos, fn_802B7448()) && IsFollowing()) {
        RPGolCameraBase::StartShake(0.18f, 0.2f, 0.4f, 1.5f * NW4R_MATH_PI);
    } else if (pBall->mAttr == RPGolKColManager::EAttribute_CupSide) {
        mShakeTimer++;
        if (mShakeTimer >= 8 && IsFarXZ(pPlayer->mBallPos, rPinPos, 10.0f)) {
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

void RPGolCameraManager::SetupShot(int player) {
    SetCamera(mpShot);
    mpMap->SetupShot(player);
}

void RPGolCameraManager::LoadResource() {}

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

BOOL RPGolCameraManager::IsFollowing() {
    int type = spInstance->mpCurrent->GetType();
    return RPGolCameraBase::IsShotOrZoom(type) ||
           type == RPGolCameraBase::EType_Pursuit;
}

RPGolCameraMap* RPGolCameraManager::GetMap() {
    return spInstance->mpMap;
}

f32 RPGolCameraManager::GetShotLowRate() {
    if (spInstance->mpCurrent->GetType() != RPGolCameraBase::EType_Shot) {
        return 0.0f;
    }
    return spInstance->mpShot->GetLowRate();
}

BOOL RPGolCameraManager::IsDemo() {
    return mpCurrent == mpDemo && mpDemo->IsPlaying();
}

void RPGolCameraManager::StartDemo() {
    SetCamera(mpDemo);
}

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

void RPGolCameraManager::SetPlaceTarget(const RPGolVec3* pTarget) {
    if (mpCurrent == mpPlace) {
        mpPlace->SetTarget(pTarget);
    }
}

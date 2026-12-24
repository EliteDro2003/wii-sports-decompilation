#include <Pack/RPSports/RPGolScene/RPGolCameraBase.h>

#include <Pack/RPGraphics.h>
#include <Pack/RPSports/RPGolScene/RPGolBall.h>
#include <Pack/RPSports/RPGolScene/RPGolDrawManager.h>
#include <Pack/RPSports/RPGolScene/RPGolFieldManager.h>
#include <Pack/RPSports/RPGolScene/RPGolMath.h>

#include <nw4r/ut.h>

const f32 RPGolCameraBase::DEFAULT_FOVY = 55.0f;

f32 RPGolCameraBase::sShakePower;
f32 RPGolCameraBase::sShakeSpeedUp;
f32 RPGolCameraBase::sShakeSpeedDown;
f32 RPGolCameraBase::sShakeOffset;
f32 RPGolCameraBase::sShakePhase;
f32 RPGolCameraBase::sShakeEnd;
bool RPGolCameraBase::sShakeEnable;

RPGolCameraBase::RPGolCameraBase() {
    mpDir = &mView.dir;
    mpPos = &mView.pos;
    mType = EType_None;

    mpCamera = new RPGrpCamera();
    mpCamera->SetCameraType(RPGrpCamera::ECameraType_Direct);
}

void RPGolCameraBase::Reset() {
    mView.Reset();
    mpCamera->ClearFlag3();
}

/**
 * @brief Starts the camera from the default view
 */
void RPGolCameraBase::Start() {
    mView.Reset();
    mpCamera->ClearFlag3();

    RPGolDrawManager::GetInstance()->ResetAlpha();
    RPGolFieldManager::GetInstance()->SelectTreeModels(this);
}

/**
 * @brief Starts the camera from the view of another camera
 */
void RPGolCameraBase::StartFrom(const RPGolCameraBase* pCamera) {
    mView = pCamera->mView;
}

/**
 * @brief Moves the drawing camera to this view, and shakes the screen
 */
void RPGolCameraBase::Apply() {
    nw4r::math::MTX34 mtx;
    mtx._00 = mView.dir.x.x;
    mtx._01 = mView.dir.y.x;
    mtx._02 = mView.dir.z.x;
    mtx._03 = mView.pos.x;
    mtx._10 = mView.dir.x.y;
    mtx._11 = mView.dir.y.y;
    mtx._12 = mView.dir.z.y;
    mtx._13 = mView.pos.y;
    mtx._20 = mView.dir.x.z;
    mtx._21 = mView.dir.y.z;
    mtx._22 = mView.dir.z.z;
    mtx._23 = mView.pos.z;

    RPGolDrawManager* pDrawManager = RPGolDrawManager::GetInstance();
    if (pDrawManager != NULL && pDrawManager->GetMainScreen() != NULL) {
        pDrawManager->GetMainScreen()->SetOffsetY(55.0f * sShakeOffset);
    }

    mpCamera->SetDirectWorldMtx(mtx);
    mpCamera->CalcMatrix();
}

/**
 * @brief Gets the squared distance on the ground to a point, as it appears in
 * this view
 * @details A narrower angle brings the point closer. At an angle of 55 degrees
 * this is the real distance.
 */
f32 RPGolCameraBase::GetViewDistSqXZ(const RPGolVec3& rPos) const {
    RPGolVec2 diff(mpPos->x - rPos.x, mpPos->z - rPos.z);
    f32 fovy = mView.fovy;
    f32 scale = (1.0f / 55.0f) * fovy;
    return scale * (scale * diff.LenSq());
}

bool RPGolCameraBase::IsNearXZ(const RPGolVec3& rPos, f32 dist) const {
    RPGolVec2 diff(mpPos->x - rPos.x, mpPos->z - rPos.z);
    return diff.LenSq() < dist * dist;
}

/**
 * @brief Gets the distance of a point in front of the camera, as it appears in
 * this view
 * @details Negative behind the camera. See GetViewDistSqXZ about the angle.
 */
f32 RPGolCameraBase::GetDepth(const RPGolVec3& rPos) const {
    RPGolVec3 diff = *mpPos - rPos;
    f32 fovy = mView.fovy;
    f32 depth = nw4r::math::VEC3Dot(&diff, &mpDir->z);
    return (1.0f / 55.0f) * (depth * fovy);
}

/**
 * @brief Gets the direction on the ground in which the camera looks
 */
void RPGolCameraBase::GetDirXZ(RPGolVec2* pDir) const {
    // The forward vector of the drawing camera points backwards
    RPGolMath::NormalizeXZ(pDir, mpCamera->GetForward());
    pDir->x = -pDir->x;
    pDir->y = -pDir->y;
}

/**
 * @brief Gets the depth at which the ball looks as large as a ball of normal
 * size at RPGolBall::GetScaleDepth
 * @details A greater depth makes the ball larger. This one keeps its real size.
 *
 * @see RPGolBall::CalcModel
 */
f32 RPGolCameraBase::GetBallScaleDepth(const RPGolBall* /* pBall */) {
    return RPGolBall::GetScaleDepth();
}

void RPGolCameraBase::ResetShake() {
    sShakeEnable = false;
    sShakePower = 0.0f;
    sShakeSpeedUp = 0.0f;
    sShakeSpeedDown = 0.0f;
    sShakeOffset = 0.0f;
    sShakePhase = 0.0f;
    sShakeEnd = 0.0f;
}

/**
 * @brief Starts the shake, unless one is active or EnableShake was not called
 *
 * @param power Largest offset of the wave
 * @param speedUp Phase step in each frame in the first half of the wave
 * @param speedDown Phase step in each frame in the second half of the wave
 * @param end Phase at which the wave ends, in radians
 */
void RPGolCameraBase::StartShake(f32 power, f32 speedUp, f32 speedDown,
                                 f32 end) {
    if (sShakeEnable && 0.0f == sShakePower) {
        sShakePower = power;
        sShakeSpeedUp = speedUp;
        sShakeSpeedDown = speedDown;
        sShakeOffset = 0.0f;
        sShakePhase = 0.0f;
        sShakeEnd = end;
    }
}

/**
 * @brief Updates the screen offset of the shake
 * @details The offset swings away from 0 and starts to come back. Once the
 * phase reaches the end, the offset slowly moves on to the other side, until
 * ResetShake.
 */
void RPGolCameraBase::CalcShake() {
    if (0.0f == sShakePower) {
        return;
    }

    if (sShakePhase < sShakeEnd) {
        if (sShakePhase < NW4R_MATH_PI) {
            sShakePhase =
                nw4r::ut::Min<f32>(sShakePhase + sShakeSpeedUp, NW4R_MATH_PI);
        } else {
            sShakePhase = nw4r::ut::Min<f32>(sShakePhase + sShakeSpeedDown,
                                             2.0f * NW4R_MATH_PI);
        }

        sShakeOffset = sShakePower *
                       -(1.0f - nw4r::math::CosRad(sShakePhase)) / 2.0f;
    } else {
        f32 offset = sShakeOffset;
        f32 diff = 0.25f + sShakePower - offset;
        sShakeOffset = offset + 0.03f * diff;
    }
}

void RPGolCameraBase::EnableShake() {
    sShakeEnable = true;
}

/**
 * @brief Tests whether the shake is on its way back
 * @details This stays true until ResetShake. The active camera does not move
 * meanwhile.
 */
bool RPGolCameraBase::IsShakeSecondHalf() {
    return 0.0f != sShakePower && sShakePhase > NW4R_MATH_PI;
}

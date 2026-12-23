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

RPGolCameraBase::~RPGolCameraBase() {}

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

void RPGolCameraBase::Start() {
    mView.Reset();
    mpCamera->ClearFlag3();

    RPGolDrawManager::GetInstance()->ResetAlpha();
    RPGolFieldManager::GetInstance()->fn_80292678(this);
}

void RPGolCameraBase::StartFrom(const RPGolCameraBase* pCamera) {
    mView = pCamera->mView;
}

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

f32 RPGolCameraBase::GetDepth(const RPGolVec3& rPos) const {
    RPGolVec3 diff = *mpPos - rPos;
    f32 fovy = mView.fovy;
    f32 depth = nw4r::math::VEC3Dot(&diff, &mpDir->z);
    return (1.0f / 55.0f) * (depth * fovy);
}

void RPGolCameraBase::GetDirXZ(RPGolVec2* pDir) const {
    RPGolMath::NormalizeXZ(pDir, mpCamera->GetForward());
    pDir->x = -pDir->x;
    pDir->y = -pDir->y;
}

f32 RPGolCameraBase::VF_0xC(const RPGolModel* /* pModel */) {
    return RPGolBall::fn_80297924();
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

bool RPGolCameraBase::IsShakeSecondHalf() {
    return 0.0f != sShakePower && sShakePhase > NW4R_MATH_PI;
}

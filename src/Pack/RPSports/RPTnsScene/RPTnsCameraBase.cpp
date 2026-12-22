#include <Pack/RPSports/RPTnsScene/RPTnsCameraBase.h>

#include <cmath>

// Degrees per radian, defined in RPUtlMath.cpp
// TODO Find the class it belongs to
extern const f32 lbl_804C1A24;

static inline f32 ClampUnit(f32 x) {
    if (x > 1.0f) {
        x = 1.0f;
    } else if (x < -1.0f) {
        x = -1.0f;
    }

    return x;
}

static inline f32 RadToDeg(f32 rad) {
    return rad * lbl_804C1A24;
}

RPTnsCameraBase::RPTnsCameraBase() {
    mPos = RPUtlDirMath::VEC3_ZERO;
    mDir = RPUtlDirMath::DIR_IDENTITY;
    mpTarget = &RPUtlDirMath::VEC3_ZERO;
    mpManager = NULL;
    mFovy = 30.0f;
    mNear = 10.0f;
    unk44 = RPUtlDirMath::VEC3_ZERO;
    unk50 = RPUtlDirMath::VEC3_ZERO;
    unk5C = 0.0f;
}

void RPTnsCameraBase::OnReset() {}

void RPTnsCameraBase::Reset() {
    OnReset();
}

void RPTnsCameraBase::OnCalcView() {}

void RPTnsCameraBase::CalcView() {
    OnCalcView();
}

void RPTnsCameraBase::GetAngles(f32* pPitch, f32* pYaw) {
    f32 x = mDir.z.x;
    f32 z = mDir.z.z;
    f32 len = nw4r::math::FSqrt(x * x + z * z);

    if (0.0f == len) {
        *pYaw = 0.0f;
        *pPitch = 0.0f;
        return;
    }

    z /= len;
    if (z > 1.0f) {
        z = 1.0f;
    } else if (z < -1.0f) {
        z = -1.0f;
    }

    *pYaw = 57.29578f * std::acosf(z);
    if (x <= 0.0f) {
        *pYaw = -*pYaw;
    }

    *pPitch = -(57.29578f * std::asinf(ClampUnit(mDir.z.y)));
}

void RPTnsCameraBase::CalcAngles(const nw4r::math::VEC3& rVec,
                                 const RPUtlDir& rDir, f32* pPitch,
                                 f32* pYaw) {
    f32 height = ClampUnit(rVec.x * rDir.y.x + rVec.y * rDir.y.y +
                           rVec.z * rDir.y.z);

    nw4r::math::VEC3 flat;
    flat.x = rVec.x - rDir.y.x * height;
    flat.y = rVec.y - rDir.y.y * height;
    flat.z = rVec.z - rDir.y.z * height;
    if (!RPUtlDirMath::Normalize(&flat, flat)) {
        flat = RPUtlDirMath::VEC3_Z;
    }

    f32 z = flat.x * rDir.z.x + flat.y * rDir.z.y + flat.z * rDir.z.z;
    f32 x = flat.x * rDir.x.x + flat.y * rDir.x.y + flat.z * rDir.x.z;
    f32 yaw = RadToDeg(std::asinf(ClampUnit(x)));

    if (z < 0.0f) {
        if (yaw >= 0.0f) {
            yaw = 180.0f - yaw;
        } else {
            yaw = -180.0f - yaw;
        }
    }

    *pPitch = -RadToDeg(std::asinf(height));
    *pYaw = yaw;
}

#include <Pack/RPSports/RPTnsScene/RPTnsCameraBase.h>

#include <cmath>

/**
 * @brief Limits a value to the range of asin (-1 to 1)
 */
static inline f32 ClampUnit(f32 x) {
    if (x > 1.0f) {
        x = 1.0f;
    } else if (x < -1.0f) {
        x = -1.0f;
    }

    return x;
}

static inline f32 RadToDeg(f32 rad) {
    return rad * RPUtlDirMath::RAD_TO_DEG;
}

/**
 * @brief Sets a view from the origin along the negative Z axis
 */
RPTnsCameraBase::RPTnsCameraBase() {
    mPos = RPUtlDirMath::VEC3_ZERO;
    mDir = RPUtlDirMath::DIR_IDENTITY;
    mpTarget = &RPUtlDirMath::VEC3_ZERO;
    mpManager = NULL;
    mFovy = 30.0f;
    mNear = 10.0f;
    unk44 = RPUtlDirMath::VEC3_ZERO;
    mLookPos = RPUtlDirMath::VEC3_ZERO;
    mScreenOffsetX = 0.0f;
}

void RPTnsCameraBase::OnReset() {}

void RPTnsCameraBase::Reset() {
    OnReset();
}

void RPTnsCameraBase::OnCalcView() {}

void RPTnsCameraBase::CalcView() {
    OnCalcView();
}

/**
 * @brief Gets the angles of the camera, in degrees
 * @details Both are 0 for a camera that looks straight up or down.
 *
 * @param[out] pPitch Pitch, negative when the camera looks down
 * @param[out] pYaw Yaw, 0 when the camera looks along the negative Z axis
 */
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

/**
 * @brief Gets the angles of a direction inside an orientation, in degrees
 * @details Turning the orientation by the pitch around X and the yaw around Y
 * makes its Z axis point in the direction.
 *
 * @param rVec Direction (unit length)
 * @param rDir Orientation
 * @param[out] pPitch Pitch (-90 to 90)
 * @param[out] pYaw Yaw (-180 to 180)
 */
void RPTnsCameraBase::CalcAngles(const nw4r::math::VEC3& rVec,
                                 const RPUtlDir& rDir, f32* pPitch,
                                 f32* pYaw) {
    f32 height = ClampUnit(rVec.x * rDir.y.x + rVec.y * rDir.y.y +
                           rVec.z * rDir.y.z);

    // Direction without its height above the XZ plane of the orientation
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

    // asin only covers the front half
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

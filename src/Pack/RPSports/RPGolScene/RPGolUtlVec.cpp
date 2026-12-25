#include <Pack/RPSports/RPGolScene/RPGolUtlVec.h>

#include <Pack/RPSports/RPGolScene/RPGolMath.h>

const RPGolVec3 RPGolUtlVec::ZERO(0.0f, 0.0f, 0.0f);
const RPGolVec3 RPGolUtlVec::ONE(1.0f, 1.0f, 1.0f);
const RPGolVec3 RPGolUtlVec::MINUS_ONE(-1.0f, -1.0f, -1.0f);
const RPGolVec3 RPGolUtlVec::X(1.0f, 0.0f, 0.0f);
const RPGolVec3 RPGolUtlVec::Y(0.0f, 1.0f, 0.0f);
const RPGolVec3 RPGolUtlVec::Z(0.0f, 0.0f, 1.0f);
const RPGolVec3 RPGolUtlVec::MINUS_X(-1.0f, 0.0f, 0.0f);
const RPGolVec3 RPGolUtlVec::MINUS_Y(0.0f, -1.0f, 0.0f);
const RPGolVec3 RPGolUtlVec::MINUS_Z(0.0f, 0.0f, -1.0f);

// MATCH: Unused data that the original has here. The type is a guess.
extern "C" u32 lbl_804A8A38[34];
u32 lbl_804A8A38[34];

/**
 * @brief Normalizes a 3D vector
 *
 * @param rVec Vector
 * @param[out] pOut Result. Not set if the vector is too short
 * @return Old length, or zero if the vector was too short to normalize
 */
f32 RPGolUtlVec::Normalize(const RPGolVec3& rVec, RPGolVec3* pOut) {
    f32 len = nw4r::math::VEC3Len(&rVec);
    if (len < NW4R_MATH_FLT_MIN) {
        return 0.0f;
    }

    f32 scale = 1.0f / len;
    nw4r::math::VEC3Scale(pOut, &rVec, scale);
    return len;
}

/**
 * @brief Gives a 3D vector a new length
 *
 * @param rVec Vector
 * @param[out] pOut Result. Not set if the vector is too short
 * @param len New length
 * @return Old length, or zero if the vector was too short
 */
f32 RPGolUtlVec::SetLength(const RPGolVec3& rVec, RPGolVec3* pOut, f32 len) {
    f32 oldLen = nw4r::math::VEC3Len(&rVec);
    if (oldLen < NW4R_MATH_FLT_MIN) {
        return 0.0f;
    }

    f32 scale = len / oldLen;
    nw4r::math::VEC3Scale(pOut, &rVec, scale);
    return oldLen;
}

/**
 * @brief Makes the up vector that is normal to a direction
 */
f32 RPGolUtlVec::MakeUp(const RPGolVec3& rDir, RPGolVec3* pOut) {
    nw4r::math::VEC3Scale(pOut, &rDir, -rDir.y);
    pOut->y += nw4r::math::VEC3LenSq(&rDir);
    return Normalize(*pOut, pOut);
}

/**
 * @brief Moves a point along a direction on the ground that rises by an angle
 *
 * @param rPos Point
 * @param rDir Direction on the ground
 * @param[out] pOut Result
 * @param dist Distance
 * @param rad Angle, in radians
 */
void RPGolUtlVec::Move(const RPGolVec3& rPos, const RPGolVec2& rDir,
                       RPGolVec3* pOut, f32 dist, f32 rad) {
    RPGolVec3 dir;
    RPGolMath::MakeDir(rDir, &dir, rad);
    pOut->x = rPos.x;
    pOut->y = rPos.y;
    pOut->z = rPos.z;
    pOut->x += dir.x * dist;
    pOut->y += dir.y * dist;
    pOut->z += dir.z * dist;
}

//! Moves from a to b with the smooth step curve
static inline f32 SmoothStepValue(f32 a, f32 b, f32 t) {
    return a + (2.0f * t - 3.0f) * (t * (t * (a - b)));
}

/**
 * @brief Interpolates between two points, slowly at both ends
 */
void RPGolUtlVec::SmoothStep(const RPGolVec3& rFrom, const RPGolVec3& rTo,
                             RPGolVec3* pOut, f32 t) {
    f32 x = SmoothStepValue(rFrom.x, rTo.x, t);
    f32 y = SmoothStepValue(rFrom.y, rTo.y, t);
    f32 z = SmoothStepValue(rFrom.z, rTo.z, t);
    pOut->Set(x, y, z);
}

/**
 * @brief Gets the angle between two vectors, signed by an axis, in radians
 */
f32 RPGolUtlVec::GetAngle(const RPGolVec3& rA, const RPGolVec3& rB,
                          const RPGolVec3& rAxis) {
    RPGolVec3 cross;
    nw4r::math::VEC3Cross(&cross, &rA, &rB);

    f32 dot = nw4r::math::VEC3Dot(&rA, &rB);
    f32 angle = nw4r::math::Atan2Rad(nw4r::math::VEC3Len(&cross), dot);
    angle = angle > 0.0f ? angle : -angle;
    return nw4r::math::VEC3Dot(&rAxis, &cross) > 0.0f ? angle : -angle;
}

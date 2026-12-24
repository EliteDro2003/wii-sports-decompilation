#include <Pack/RPSports/RPGolScene/RPGolMath.h>

const RPGolVec2 RPGolMath::VEC2_X(1.0f, 0.0f);
const RPGolVec2 RPGolMath::VEC2_Y(0.0f, 1.0f);

/**
 * @brief Gets the X and Z of a 3D vector
 */
void RPGolMath::GetXZ(RPGolVec2* pOut, const RPGolVec3& rVec) {
    pOut->x = rVec.x;
    pOut->y = rVec.z;
}

/**
 * @brief Gets the vector on the ground from one point to another
 */
void RPGolMath::SubXZ(RPGolVec2* pOut, const RPGolVec3& rFrom,
                      const RPGolVec3& rTo) {
    f32 x = rTo.x - rFrom.x;
    f32 z = rTo.z - rFrom.z;
    pOut->x = x;
    pOut->y = z;
}

void RPGolMath::SubXZ(RPGolVec2* pOut, const RPGolVec3& rFrom,
                      const RPGolVec2& rTo) {
    f32 x = rTo.x - rFrom.x;
    f32 z = rTo.y - rFrom.z;
    pOut->x = x;
    pOut->y = z;
}

void RPGolMath::SubXZ(RPGolVec2* pOut, const RPGolVec2& rFrom,
                      const RPGolVec3& rTo) {
    f32 x = rTo.x - rFrom.x;
    f32 z = rTo.z - rFrom.y;
    pOut->x = x;
    pOut->y = z;
}

/**
 * @brief Normalizes a 2D vector
 * @details A vector with a length of almost 0 stays as it is.
 *
 * @return Old length
 */
f32 RPGolMath::Normalize(RPGolVec2* pVec) {
    f32 len = nw4r::math::VEC2Len(pVec);
    if (!(len < NW4R_MATH_FLT_MIN)) {
        f32 inv = 1.0f / len;
        pVec->x *= inv;
        pVec->y *= inv;
    }
    return len;
}

/**
 * @brief Makes a 2D unit vector from an angle
 *
 * @param rad Angle from +Z towards +X, in radians
 */
void RPGolMath::FromAngle(RPGolVec2* pOut, f32 rad) {
    f32 sin, cos;
    nw4r::math::SinCosRad(&sin, &cos, rad);
    pOut->x = sin;
    pOut->y = cos;
}

/**
 * @brief Gets the angle of a 2D vector from +Z towards +X, in radians
 */
f32 RPGolMath::ToAngle(const RPGolVec2& rVec) {
    return nw4r::math::Atan2Rad(rVec.x, rVec.y);
}

/**
 * @brief Makes a 2D unit vector from the X and Z of a 3D vector
 */
void RPGolMath::NormalizeXZ(RPGolVec2* pOut, const RPGolVec3& rVec) {
    pOut->x = rVec.x;
    pOut->y = rVec.z;
    Normalize(pOut);
}

/**
 * @brief Makes a unit vector that rises by an angle from a direction on the
 * ground
 *
 * @param rDir Direction on the ground, a unit vector
 * @param rad Angle, in radians
 */
void RPGolMath::MakeDir(const RPGolVec2& rDir, RPGolVec3* pOut, f32 rad) {
    f32 sin, cos;
    nw4r::math::SinCosRad(&sin, &cos, rad);
    pOut->x = rDir.x * cos;
    pOut->y = sin;
    pOut->z = rDir.y * cos;
}

/**
 * @brief Rotates a 2D vector
 *
 * @param rad Angle from +X towards +Z, in radians
 */
void RPGolMath::Rotate(const RPGolVec2& rVec, RPGolVec2* pOut, f32 rad) {
    f32 sin, cos;
    nw4r::math::SinCosRad(&sin, &cos, rad);
    pOut->x = rVec.x * cos - rVec.y * sin;
    pOut->y = rVec.x * sin + rVec.y * cos;
}

/**
 * @brief Rotates a 2D vector in place
 *
 * @param rad Angle from +X towards +Z, in radians
 * @param normalize Whether to normalize the result
 */
void RPGolMath::Rotate(RPGolVec2* pVec, f32 rad, BOOL normalize) {
    RPGolVec2 vec;
    vec.x = pVec->x;
    vec.y = pVec->y;
    f32 cos, sin;
    nw4r::math::SinCosRad(&sin, &cos, rad);
    pVec->x = vec.x * cos - vec.y * sin;
    pVec->y = vec.x * sin + vec.y * cos;

    if (normalize) {
        Normalize(pVec);
    }
}

/**
 * @brief Gets the angle by which a 3D vector rises along a direction on the
 * ground, in radians
 */
f32 RPGolMath::GetSlope(const RPGolVec2& rDir, const RPGolVec3& rVec) {
    return nw4r::math::Atan2Rad(rVec.y, rDir.x * rVec.x + rDir.y * rVec.z);
}

/**
 * @brief Gets the angle from one 2D vector to another, in radians
 * @details It is positive from +X towards +Z, so Rotate turns rA to rB by it.
 */
f32 RPGolMath::GetAngle(const RPGolVec2& rA, const RPGolVec2& rB) {
    return nw4r::math::Atan2Rad(rA.x * rB.y - rA.y * rB.x,
                                rA.x * rB.x + rA.y * rB.y);
}

#include <Pack/RPSports/RPGolScene/RPGolMath.h>

const RPGolVec2 RPGolMath::VEC2_X(1.0f, 0.0f);
const RPGolVec2 RPGolMath::VEC2_Y(0.0f, 1.0f);

void RPGolMath::GetXZ(RPGolVec2* pOut, const RPGolVec3& rVec) {
    pOut->x = rVec.x;
    pOut->y = rVec.z;
}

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

// TODO: The inlined copies match, but this one loads the 0.0f of FSqrt too
// early. Tried: local copies, a hand-written square root, inline helpers for the
// length and the scale, and a two-argument helper.
void RPGolMath::Normalize(RPGolVec2* pVec) {
    f32 len = nw4r::math::VEC2Len(pVec);
    if (len < NW4R_MATH_FLT_MIN) {
        return;
    }

    f32 inv = 1.0f / len;
    pVec->x *= inv;
    pVec->y *= inv;
}

void RPGolMath::FromAngle(RPGolVec2* pOut, f32 rad) {
    f32 sin, cos;
    nw4r::math::SinCosRad(&sin, &cos, rad);
    pOut->x = sin;
    pOut->y = cos;
}

f32 RPGolMath::ToAngle(const RPGolVec2& rVec) {
    return nw4r::math::Atan2Rad(rVec.x, rVec.y);
}

void RPGolMath::NormalizeXZ(RPGolVec2* pOut, const RPGolVec3& rVec) {
    pOut->x = rVec.x;
    pOut->y = rVec.z;
    Normalize(pOut);
}

void RPGolMath::MakeDir(const RPGolVec2& rDir, RPGolVec3* pOut, f32 rad) {
    f32 sin, cos;
    nw4r::math::SinCosRad(&sin, &cos, rad);
    pOut->x = rDir.x * cos;
    pOut->y = sin;
    pOut->z = rDir.y * cos;
}

void RPGolMath::Rotate(const RPGolVec2& rVec, RPGolVec2* pOut, f32 rad) {
    f32 sin, cos;
    nw4r::math::SinCosRad(&sin, &cos, rad);
    pOut->x = rVec.x * cos - rVec.y * sin;
    pOut->y = rVec.x * sin + rVec.y * cos;
}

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

f32 RPGolMath::GetSlope(const RPGolVec2& rDir, const RPGolVec3& rVec) {
    return nw4r::math::Atan2Rad(rVec.y, rDir.x * rVec.x + rDir.y * rVec.z);
}

f32 RPGolMath::GetAngle(const RPGolVec2& rA, const RPGolVec2& rB) {
    return nw4r::math::Atan2Rad(rA.x * rB.y - rA.y * rB.x,
                                rA.x * rB.x + rA.y * rB.y);
}

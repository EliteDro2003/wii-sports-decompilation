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

f32 RPGolUtlVec::Normalize(const RPGolVec3& rVec, RPGolVec3* pOut) {
    f32 len = nw4r::math::VEC3Len(&rVec);
    if (len < NW4R_MATH_FLT_MIN) {
        return 0.0f;
    }

    f32 scale = 1.0f / len;
    nw4r::math::VEC3Scale(pOut, &rVec, scale);
    return len;
}

f32 RPGolUtlVec::SetLength(const RPGolVec3& rVec, RPGolVec3* pOut, f32 len) {
    f32 oldLen = nw4r::math::VEC3Len(&rVec);
    if (oldLen < NW4R_MATH_FLT_MIN) {
        return 0.0f;
    }

    f32 scale = len / oldLen;
    nw4r::math::VEC3Scale(pOut, &rVec, scale);
    return oldLen;
}

f32 RPGolUtlVec::MakeUp(const RPGolVec3& rDir, RPGolVec3* pOut) {
    nw4r::math::VEC3Scale(pOut, &rDir, -rDir.y);
    pOut->y += nw4r::math::VEC3LenSq(&rDir);
    return Normalize(*pOut, pOut);
}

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

// TODO: The original loads rTo first and mixes the three axes more. Tried: about
// 60 forms of the same formula, with and without local vectors.
void RPGolUtlVec::SmoothStep(const RPGolVec3& rFrom, const RPGolVec3& rTo,
                             RPGolVec3* pOut, f32 t) {
    f32 dx = rFrom.x - rTo.x;
    f32 dy = rFrom.y - rTo.y;
    f32 dz = rFrom.z - rTo.z;
    f32 scale = 2.0f * t - 3.0f;
    f32 x = rFrom.x + scale * (t * (t * dx));
    f32 y = rFrom.y + scale * (t * (t * dy));
    f32 z = rFrom.z + scale * (t * (t * dz));
    pOut->x = x;
    pOut->y = y;
    pOut->z = z;
}

f32 RPGolUtlVec::GetAngle(const RPGolVec3& rA, const RPGolVec3& rB,
                          const RPGolVec3& rAxis) {
    RPGolVec3 cross;
    nw4r::math::VEC3Cross(&cross, &rA, &rB);

    f32 dot = nw4r::math::VEC3Dot(&rA, &rB);
    f32 angle = nw4r::math::Atan2Rad(nw4r::math::VEC3Len(&cross), dot);
    angle = angle > 0.0f ? angle : -angle;
    return nw4r::math::VEC3Dot(&rAxis, &cross) > 0.0f ? angle : -angle;
}

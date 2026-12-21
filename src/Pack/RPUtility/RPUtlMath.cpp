#include <Pack/RPUtility.h>
#include <Pack/RPUtility/RPUtlMath.h>

#include <cmath>
#include <cstdlib>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

bool RPUtlMath::IsSegmentNear(const nw4r::math::VEC3& rStart,
                              const nw4r::math::VEC3& rEnd,
                              const nw4r::math::VEC3& rPoint, f32* pDist,
                              f32 radius) {
    nw4r::math::VEC3 toPoint = Sub(rPoint, rStart);
    nw4r::math::VEC3 dir = Sub(rEnd, rStart);

    f32 t = 0.0f;
    bool degenerate = dir.LenSq() <= FLT_EPSILON;

    if (!degenerate) {
        f32 s = nw4r::math::VEC3Dot(&toPoint, &dir) /
                nw4r::math::VEC3LenSq(&dir);

        if (s > 1.0f) {
            s = 1.0f;
        } else if (s < t) {
            s = t;
        }

        t = s;
    }

    nw4r::math::VEC3 diff = Sub(Scale(dir, t), toPoint);
    *pDist = PSVECMag(diff);

    if (*pDist > radius) {
        return false;
    } else {
        return true;
    }
}

nw4r::math::VEC3 RPUtlMath::Project(const nw4r::math::VEC3& rVec,
                                    const nw4r::math::VEC3& rAxis) {
    return Scale(rAxis, nw4r::math::VEC3Dot(&rVec, &rAxis) /
                            nw4r::math::VEC3LenSq(&rAxis));
}

f32 RPUtlMath::Project(const nw4r::math::VEC3& rVec,
                       const nw4r::math::VEC3& rAxis,
                       nw4r::math::VEC3* pOut) {
    f32 t = nw4r::math::VEC3Dot(&rVec, &rAxis) / nw4r::math::VEC3LenSq(&rAxis);
    *pOut = Scale(rAxis, t);
    return t;
}

nw4r::math::VEC3 RPUtlMath::Scale(const nw4r::math::VEC3& rVec, f32 scale) {
    return nw4r::math::VEC3(rVec.x * scale, rVec.y * scale, rVec.z * scale);
}

nw4r::math::VEC3 RPUtlMath::Add(const nw4r::math::VEC3& rA,
                                const nw4r::math::VEC3& rB) {
    nw4r::math::VEC3 out;
    nw4r::math::VEC3Add(&out, &rA, &rB);
    return out;
}

bool RPUtlMath::IntersectSegmentPlane(nw4r::math::VEC3* pOut,
                                      const nw4r::math::VEC3& rPoint,
                                      const nw4r::math::VEC3& rNormal,
                                      const nw4r::math::VEC3& rStart,
                                      const nw4r::math::VEC3& rEnd) {
    nw4r::math::VEC3 dir = Sub(rEnd, rStart);

    f32 denom = nw4r::math::VEC3Dot(&dir, &rNormal);
    if (0.0f == denom) {
        return false;
    }

    nw4r::math::VEC3 toPoint = Sub(rPoint, rStart);
    f32 t = nw4r::math::VEC3Dot(&rNormal, &toPoint) / denom;

    if (t < 0.0f || 1.0f < t) {
        return false;
    }

    nw4r::math::VEC3 offset = Scale(dir, t);
    *pOut = Add(rStart, offset);
    return true;
}

nw4r::math::VEC3 RPUtlMath::Sub(const nw4r::math::VEC3& rA,
                                const nw4r::math::VEC3& rB) {
    nw4r::math::VEC3 out;
    nw4r::math::VEC3Sub(&out, &rA, &rB);
    return out;
}

void RPUtlMath::MakeVectorRotation(nw4r::math::QUAT* pOut,
                                   const nw4r::math::VEC3& rFrom,
                                   const nw4r::math::VEC3& rTo) {
    nw4r::math::VEC3 from;
    from.x = rFrom.x;
    from.y = rFrom.y;
    from.z = rFrom.z;
    nw4r::math::VEC3 to;
    to.x = rTo.x;
    to.y = rTo.y;
    to.z = rTo.z;

    PSVECNormalize(from, from);
    PSVECNormalize(to, to);

    nw4r::math::VEC3 axis;
    PSVECCrossProduct(from, to, axis);

    f32 dot = nw4r::math::VEC3Dot(&from, &to);
    if (dot <= -1.0f) {
        axis.x = axis.y = axis.z = 0.0f;
        dot = 1.0f;
    }

    f32 s = nw4r::math::FSqrt(2.0f * (1.0f + dot));
    pOut->w = 0.5f * s;
    f32 inv = 1.0f / s;
    pOut->x = axis.x * inv;
    pOut->y = axis.y * inv;
    pOut->z = axis.z * inv;
}

void RPUtlMath::SlerpMtx(nw4r::math::MTX34* pOut,
                         const nw4r::math::MTX34& rFrom,
                         const nw4r::math::MTX34& rTo, f32 t) {
    nw4r::math::QUAT q;
    nw4r::math::QUAT from;
    nw4r::math::QUAT to;

    C_QUATMtx(from, rFrom);
    C_QUATMtx(to, rTo);
    C_QUATSlerp(from, to, q, t);
    PSMTXQuat(*pOut, q);

    for (int i = 0; i < 3; i++) {
        pOut->m[i][3] = rFrom.m[i][3] + t * (rTo.m[i][3] - rFrom.m[i][3]);
    }
}

static inline void LerpColumn(nw4r::math::VEC3* pOut,
                              const nw4r::math::MTX34& rFrom,
                              const nw4r::math::MTX34& rTo, int col, f32 t) {
    f32* p = reinterpret_cast<f32*>(pOut);
    for (int i = 0; i < 3; i++) {
        p[i] = rFrom.m[i][col] + t * (rTo.m[i][col] - rFrom.m[i][col]);
    }
}

void RPUtlMath::LerpBasis(nw4r::math::MTX34* pOut,
                          const nw4r::math::MTX34& rFrom,
                          const nw4r::math::MTX34& rTo, int axis0, int axis1,
                          int axis2, f32 t) {
    nw4r::math::VEC3 cols[4];
    nw4r::math::VEC3* pAxis0 = &cols[axis0];
    nw4r::math::VEC3* pAxis1 = &cols[axis1];
    nw4r::math::VEC3* pAxis2 = &cols[axis2];

    LerpColumn(&cols[0], rFrom, rTo, 0, t);
    LerpColumn(&cols[1], rFrom, rTo, 1, t);
    LerpColumn(&cols[2], rFrom, rTo, 2, t);
    LerpColumn(&cols[3], rFrom, rTo, 3, t);

    PSVECCrossProduct(*pAxis0, *pAxis1, *pAxis2);
    PSVECCrossProduct(*pAxis1, *pAxis2, *pAxis0);

    PSVECNormalize(*pAxis0, *pAxis0);
    PSVECNormalize(*pAxis1, *pAxis1);
    PSVECNormalize(*pAxis2, *pAxis2);

    pOut->_00 = cols[0].x;
    pOut->_10 = cols[0].y;
    pOut->_20 = cols[0].z;
    pOut->_01 = cols[1].x;
    pOut->_11 = cols[1].y;
    pOut->_21 = cols[1].z;
    pOut->_02 = cols[2].x;
    pOut->_12 = cols[2].y;
    pOut->_22 = cols[2].z;
    pOut->_03 = cols[3].x;
    pOut->_13 = cols[3].y;
    pOut->_23 = cols[3].z;
}

bool RPUtlMath::ClampComponent(nw4r::math::VEC3* pVec, int axis, int sign,
                               f32 limit) {
    f32 vec[3];
    vec[0] = pVec->x;
    vec[1] = pVec->y;
    vec[2] = pVec->z;
    f32 comp = vec[axis];

    bool clamped = false;
    if (sign > 0) {
        if (comp > limit) {
            clamped = true;
        }
    } else {
        if (comp < limit) {
            clamped = true;
        }
    }

    if (clamped) {
        vec[axis] = 0.0f;

        nw4r::math::VEC3 dir(vec[0], vec[1], vec[2]);
        if (0.0f != dir.x || 0.0f != dir.y || 0.0f != dir.z) {
            PSVECNormalize(dir, dir);
        }

        f32 len = nw4r::math::FSqrt(1.0f - limit * limit);
        dir.x *= len;
        dir.y *= len;
        dir.z *= len;

        vec[0] = dir.x;
        vec[1] = dir.y;
        vec[2] = dir.z;

        vec[axis] = limit;
        pVec->x = vec[0];
        pVec->y = vec[1];
        pVec->z = vec[2];
    }

    return clamped;
}

void RPUtlMath::MultVec(nw4r::math::VEC3* pOut, const nw4r::math::MTX34& rMtx,
                        const nw4r::math::VEC3& rVec) {
    PSMTXMultVec(rMtx, rVec, *pOut);
}

void RPUtlMath::GetColumn(nw4r::math::VEC3* pOut,
                          const nw4r::math::MTX34& rMtx, int col) {
    f32 z = rMtx.m[2][col];
    f32 y = rMtx.m[1][col];
    f32 x = rMtx.m[0][col];
    pOut->x = x;
    pOut->y = y;
    pOut->z = z;
}

int RPUtlMath::RandI(int max) {
    u16 rnd = RandU16();
    return (std::rand() * rnd) % max;
}

f32 RPUtlMath::RandF(f32 max) {
    return max * (static_cast<f32>((RandU16() *
         std::rand()) % 32768) / 32767.0f);
}

void RPUtlMath::Identity(nw4r::math::MTX34* pOut) {
    PSMTXIdentity(*pOut);
}

void RPUtlMath::FromQuat(nw4r::math::MTX34* pOut,
                         const nw4r::math::QUAT& rQuat) {
    PSMTXQuat(*pOut, rQuat);
}

void RPUtlMath::RotXYZRad(nw4r::math::MTX34* pOut, f32 rx, f32 ry, f32 rz) {
    nw4r::math::MTX34RotXYZRad(pOut, rx, ry, rz);
}

void RPUtlMath::RotAxisRad(nw4r::math::MTX34* pOut,
                           const nw4r::math::VEC3* pAxis, f32 rad) {
    nw4r::math::MTX34RotAxisRad(pOut, pAxis, rad);
}

bool RPUtlMath::Inverse(nw4r::math::MTX34* pOut,
                        const nw4r::math::MTX34& rMtx) {
    return PSMTXInverse(rMtx, *pOut);
}

RPUtlMath::~RPUtlMath() {}

#include <Pack/RPUtility.h>
#include <Pack/RPUtility/RPUtlMath.h>

#include <cmath>
#include <cstdlib>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

/**
 * @brief Whether a segment comes within a distance of a point
 *
 * @param rStart Start of the segment
 * @param rEnd End of the segment
 * @param rPoint Point
 * @param[out] pDist Distance from the point to the segment
 * @param radius Limit of the distance
 */
bool RPUtlMath::IsSegmentNear(const RPUtlVec3& rStart,
                              const RPUtlVec3& rEnd,
                              const RPUtlVec3& rPoint, f32* pDist,
                              f32 radius) {
    RPUtlVec3 toPoint = rPoint - rStart;
    RPUtlVec3 dir = rEnd - rStart;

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

    RPUtlVec3 diff = dir * t - toPoint;
    *pDist = PSVECMag(diff);

    if (*pDist > radius) {
        return false;
    } else {
        return true;
    }
}

/**
 * @brief Gets the part of a vector along an axis of any length
 */
RPUtlVec3 RPUtlMath::Project(const RPUtlVec3& rVec,
                                    const RPUtlVec3& rAxis) {
    return rAxis * (nw4r::math::VEC3Dot(&rVec, &rAxis) /
                    nw4r::math::VEC3LenSq(&rAxis));
}

/**
 * @brief Gets the part of a vector along an axis of any length
 *
 * @param[out] pOut Part along the axis
 * @return Length of the part, with the length of the axis as the unit
 */
f32 RPUtlMath::Project(const RPUtlVec3& rVec,
                       const RPUtlVec3& rAxis,
                       nw4r::math::VEC3* pOut) {
    f32 t = nw4r::math::VEC3Dot(&rVec, &rAxis) / nw4r::math::VEC3LenSq(&rAxis);
    *pOut = rAxis * t;
    return t;
}

RPUtlVec3 RPUtlVec3::operator*(f32 scale) const {
    return RPUtlVec3(x * scale, y * scale, z * scale);
}

RPUtlVec3 RPUtlVec3::operator+(const nw4r::math::VEC3& rRhs) const {
    RPUtlVec3 out;
    nw4r::math::VEC3Add(&out, this, &rRhs);
    return out;
}

/**
 * @brief Finds the point where a segment meets a plane
 *
 * @param[out] pOut That point, not set if there is none
 * @param rPoint Any point of the plane
 * @param rNormal Normal of the plane, of any length
 * @param rStart Start of the segment
 * @param rEnd End of the segment
 * @return Whether they meet. A segment parallel to the plane never does.
 */
bool RPUtlMath::IntersectSegmentPlane(nw4r::math::VEC3* pOut,
                                      const RPUtlVec3& rPoint,
                                      const RPUtlVec3& rNormal,
                                      const RPUtlVec3& rStart,
                                      const RPUtlVec3& rEnd) {
    RPUtlVec3 dir = rEnd - rStart;

    f32 denom = nw4r::math::VEC3Dot(&dir, &rNormal);
    if (0.0f == denom) {
        return false;
    }

    RPUtlVec3 toPoint = rPoint - rStart;
    f32 t = nw4r::math::VEC3Dot(&rNormal, &toPoint) / denom;

    if (t < 0.0f || 1.0f < t) {
        return false;
    }

    RPUtlVec3 offset = dir * t;
    *pOut = rStart + offset;
    return true;
}

RPUtlVec3 RPUtlVec3::operator-(const nw4r::math::VEC3& rRhs) const {
    RPUtlVec3 out;
    nw4r::math::VEC3Sub(&out, this, &rRhs);
    return out;
}

/**
 * @brief Gets the shortest rotation from one direction to another
 * @details The vectors can have any length. Opposite directions give no
 * rotation at all.
 */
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

/**
 * @brief Blends two places: slerp for the rotation, linear for the position
 *
 * @param[out] pOut Result. It must not be one of the inputs.
 * @param rFrom Place at t = 0. Both must be without a scale, which would change
 * the rotation.
 * @param rTo Place at t = 1
 * @param t Ratio
 */
void RPUtlMath::SlerpMtx(nw4r::math::MTX34* pOut,
                         nw4r::math::MTX34& rFrom,
                         nw4r::math::MTX34& rTo, f32 t) {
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

/**
 * @brief Blends one column of two matrices
 */
static inline void LerpColumn(nw4r::math::VEC3* pOut,
                              nw4r::math::MTX34& rFrom,
                              nw4r::math::MTX34& rTo, int col, f32 t) {
    f32* p = reinterpret_cast<f32*>(pOut);
    for (int i = 0; i < 3; i++) {
        p[i] = rFrom.m[i][col] + t * (rTo.m[i][col] - rFrom.m[i][col]);
    }
}

/**
 * @brief Blends two matrices linearly and makes the axes orthonormal again
 * @details axis1 keeps its blended direction. axis2 comes from the cross
 * product of axis0 and axis1, and then axis0 from that of axis1 and axis2. The
 * indices should be in cyclic order, such as 0, 1, 2.
 *
 * @param[out] pOut Result
 * @param rFrom Matrix at t = 0
 * @param rTo Matrix at t = 1
 * @param axis0 Column that becomes perpendicular to axis1
 * @param axis1 Column that keeps its direction
 * @param axis2 Column to replace
 * @param t Ratio
 */
void RPUtlMath::LerpBasis(nw4r::math::MTX34* pOut,
                          nw4r::math::MTX34& rFrom,
                          nw4r::math::MTX34& rTo, int axis0, int axis1,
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

/**
 * @brief Limits one component of a unit vector
 * @details The other two are scaled so that the length stays 1. Not possible if
 * both are 0.
 *
 * @param pVec Unit vector
 * @param axis Index of the component
 * @param sign Positive for an upper limit, otherwise a lower limit
 * @param limit Limit, from -1 to 1
 * @return Whether the vector changed
 */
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

/**
 * @brief Transforms a point
 */
RPUtlVec3 RPUtlMath::MultVec(const nw4r::math::MTX34& rMtx,
                             const nw4r::math::VEC3& rVec) {
    RPUtlVec3 out;
    PSMTXMultVec(rMtx, rVec, out);
    return out;
}

/**
 * @brief Gets an axis (0 to 2) or the position (3) of a matrix
 */
RPUtlVec3 RPUtlMath::GetColumn(const nw4r::math::MTX34& rMtx, int col) {
    f32 z = rMtx.m[2][col];
    f32 y = rMtx.m[1][col];
    f32 x = rMtx.m[0][col];
    return RPUtlVec3(x, y, z);
}

/**
 * @brief Gets a random integer from 0 to max - 1
 */
int RPUtlMath::RandI(int max) {
    return (std::rand() * RandU16()) % max;
}

/**
 * @brief Gets a random number from 0 to max, both included
 */
f32 RPUtlMath::RandF(f32 max) {
    return max * (static_cast<f32>((std::rand() * RandU16()) % 32768) /
                  32767.0f);
}

// NOTE: The linker stripped this function, only its constants are left in
// .sdata2. The name and the body are guesses.
f32 RPUtlVecStripped(f32 x, int num) {
    x = 2.0f * x - 1.0f;

    if (x < 0.0f) {
        x *= -1.0f;
    }

    return x * static_cast<f32>(num);
}

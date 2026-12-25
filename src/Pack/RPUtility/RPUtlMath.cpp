#include <Pack/RPUtility.h>
#include <Pack/RPUtility/RPUtlRand.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

const f32 RPUtlDirMath::DEG_TO_RAD = NW4R_MATH_PI / 180.0f;
const f32 RPUtlDirMath::RAD_TO_DEG = 180.0f / NW4R_MATH_PI;

const nw4r::math::VEC3 RPUtlDirMath::VEC3_ZERO(0.0f, 0.0f, 0.0f);
const nw4r::math::VEC3 RPUtlDirMath::VEC3_X(1.0f, 0.0f, 0.0f);
const nw4r::math::VEC3 RPUtlDirMath::VEC3_Y(0.0f, 1.0f, 0.0f);
const nw4r::math::VEC3 RPUtlDirMath::VEC3_Z(0.0f, 0.0f, 1.0f);
const nw4r::math::VEC3 RPUtlDirMath::VEC3_ONE(1.0f, 1.0f, 1.0f);
const nw4r::math::VEC2 RPUtlDirMath::VEC2_ZERO(0.0f, 0.0f);
const RPUtlDir RPUtlDirMath::DIR_IDENTITY = {VEC3_X, VEC3_Y, VEC3_Z};
const nw4r::math::MTX34 RPUtlDirMath::MTX34_IDENTITY(1.0f, 0.0f, 0.0f, 0.0f,
                                                     0.0f, 1.0f, 0.0f, 0.0f,
                                                     0.0f, 0.0f, 1.0f, 0.0f);

u32 RPUtlRand::sLcgState;
u32 RPUtlRand::sLfsrState;

/**
 * @brief Normalizes a 3D vector
 *
 * @return False if the length is zero. The output does not change then.
 */
bool RPUtlDirMath::Normalize(nw4r::math::VEC3* pOut,
                             const nw4r::math::VEC3& rVec) {
    f32 len = nw4r::math::VEC3Len(&rVec);
    if (0.0f == len) {
        return false;
    }

    f32 inv = 1.0f / len;
    pOut->x = rVec.x * inv;
    pOut->y = rVec.y * inv;
    pOut->z = rVec.z * inv;
    return true;
}

/**
 * @brief Normalizes a 2D vector
 *
 * @return False if the length is zero. The output does not change then.
 */
bool RPUtlDirMath::Normalize(nw4r::math::VEC2* pOut,
                             const nw4r::math::VEC2& rVec) {
    f32 len = nw4r::math::VEC2Len(&rVec);
    if (0.0f == len) {
        return false;
    }

    f32 inv = 1.0f / len;
    pOut->x = rVec.x * inv;
    pOut->y = rVec.y * inv;
    return true;
}

/**
 * @brief Makes a matrix from a translation and orientation
 */
void RPUtlDirMath::MakeMtx(nw4r::math::MTX34* pOut,
                           const nw4r::math::VEC3& rPos, const RPUtlDir& rDir) {
    pOut->_00 = rDir.x.x;
    pOut->_10 = rDir.x.y;
    pOut->_20 = rDir.x.z;

    pOut->_01 = rDir.y.x;
    pOut->_11 = rDir.y.y;
    pOut->_21 = rDir.y.z;

    pOut->_02 = rDir.z.x;
    pOut->_12 = rDir.z.y;
    pOut->_22 = rDir.z.z;

    pOut->_03 = rPos.x;
    pOut->_13 = rPos.y;
    pOut->_23 = rPos.z;
}

/**
 * @brief Makes a matrix from a translation, orientation and scale
 */
void RPUtlDirMath::MakeMtx(nw4r::math::MTX34* pOut,
                           const nw4r::math::VEC3& rPos, const RPUtlDir& rDir,
                           const nw4r::math::VEC3& rScale) {
    pOut->_00 = rDir.x.x * rScale.x;
    pOut->_10 = rDir.x.y * rScale.x;
    pOut->_20 = rDir.x.z * rScale.x;

    pOut->_01 = rDir.y.x * rScale.y;
    pOut->_11 = rDir.y.y * rScale.y;
    pOut->_21 = rDir.y.z * rScale.y;

    pOut->_02 = rDir.z.x * rScale.z;
    pOut->_12 = rDir.z.y * rScale.z;
    pOut->_22 = rDir.z.z * rScale.z;

    pOut->_03 = rPos.x;
    pOut->_13 = rPos.y;
    pOut->_23 = rPos.z;
}

/**
 * @brief Inverts a matrix that has only a rotation and a translation
 *
 * @param[out] pOut Must not be rMtx itself
 */
void RPUtlDirMath::InverseRigid(nw4r::math::MTX34* pOut,
                                const nw4r::math::MTX34& rMtx) {
    pOut->_00 = rMtx._00;
    pOut->_10 = rMtx._01;
    pOut->_20 = rMtx._02;

    pOut->_01 = rMtx._10;
    pOut->_11 = rMtx._11;
    pOut->_21 = rMtx._12;

    pOut->_02 = rMtx._20;
    pOut->_12 = rMtx._21;
    pOut->_22 = rMtx._22;

    pOut->_03 = -(rMtx._03 * rMtx._00 + rMtx._13 * rMtx._10 +
                  rMtx._23 * rMtx._20);
    pOut->_13 = -(rMtx._03 * rMtx._01 + rMtx._13 * rMtx._11 +
                  rMtx._23 * rMtx._21);
    pOut->_23 = -(rMtx._03 * rMtx._02 + rMtx._13 * rMtx._12 +
                  rMtx._23 * rMtx._22);
}

/**
 * @brief Rotates an orientation around its own axes (rDir * rMtx)
 */
void RPUtlDirMath::MultLocal(RPUtlDir* pOut, const RPUtlDir& rDir,
                             const nw4r::math::MTX34& rMtx) {
    RPUtlDir dir;

    dir.x.x = rDir.x.x * rMtx._00 + rDir.y.x * rMtx._10 + rDir.z.x * rMtx._20;
    dir.y.x = rDir.x.x * rMtx._01 + rDir.y.x * rMtx._11 + rDir.z.x * rMtx._21;
    dir.z.x = rDir.x.x * rMtx._02 + rDir.y.x * rMtx._12 + rDir.z.x * rMtx._22;

    dir.x.y = rDir.x.y * rMtx._00 + rDir.y.y * rMtx._10 + rDir.z.y * rMtx._20;
    dir.y.y = rDir.x.y * rMtx._01 + rDir.y.y * rMtx._11 + rDir.z.y * rMtx._21;
    dir.z.y = rDir.x.y * rMtx._02 + rDir.y.y * rMtx._12 + rDir.z.y * rMtx._22;

    dir.x.z = rDir.x.z * rMtx._00 + rDir.y.z * rMtx._10 + rDir.z.z * rMtx._20;
    dir.y.z = rDir.x.z * rMtx._01 + rDir.y.z * rMtx._11 + rDir.z.z * rMtx._21;
    dir.z.z = rDir.x.z * rMtx._02 + rDir.y.z * rMtx._12 + rDir.z.z * rMtx._22;

    *pOut = dir;
}

/**
 * @brief Rotates an orientation around the world axes (rMtx * rDir)
 */
void RPUtlDirMath::Mult(RPUtlDir* pOut, const RPUtlDir& rDir,
                        const nw4r::math::MTX34& rMtx) {
    RPUtlDir dir;

    dir.x.x = rDir.x.x * rMtx._00 + rDir.x.y * rMtx._01 + rDir.x.z * rMtx._02;
    dir.y.x = rDir.y.x * rMtx._00 + rDir.y.y * rMtx._01 + rDir.y.z * rMtx._02;
    dir.z.x = rDir.z.x * rMtx._00 + rDir.z.y * rMtx._01 + rDir.z.z * rMtx._02;

    dir.x.y = rDir.x.x * rMtx._10 + rDir.x.y * rMtx._11 + rDir.x.z * rMtx._12;
    dir.y.y = rDir.y.x * rMtx._10 + rDir.y.y * rMtx._11 + rDir.y.z * rMtx._12;
    dir.z.y = rDir.z.x * rMtx._10 + rDir.z.y * rMtx._11 + rDir.z.z * rMtx._12;

    dir.x.z = rDir.x.x * rMtx._20 + rDir.x.y * rMtx._21 + rDir.x.z * rMtx._22;
    dir.y.z = rDir.y.x * rMtx._20 + rDir.y.y * rMtx._21 + rDir.y.z * rMtx._22;
    dir.z.z = rDir.z.x * rMtx._20 + rDir.z.y * rMtx._21 + rDir.z.z * rMtx._22;

    *pOut = dir;
}

/**
 * @brief Interpolates between two orientations
 * @details It blends the X and Y axes and makes the Z axis from them. The Y
 * axis keeps its direction. If the blended axes are zero or parallel, the
 * result is meant to be the identity.
 *
 * @param t 0 for rFrom to 1 for rTo
 * @bug The identity lacks its last value: z.z stays 0 or as it was before.
 */
void RPUtlDirMath::Lerp(RPUtlDir* pOut, const RPUtlDir& rFrom,
                        const RPUtlDir& rTo, f32 t) {
    f32 s = 1.0f - t;

    pOut->x.x = rFrom.x.x * s + rTo.x.x * t;
    pOut->x.y = rFrom.x.y * s + rTo.x.y * t;
    pOut->x.z = rFrom.x.z * s + rTo.x.z * t;

    pOut->y.x = rFrom.y.x * s + rTo.y.x * t;
    pOut->y.y = rFrom.y.y * s + rTo.y.y * t;
    pOut->y.z = rFrom.y.z * s + rTo.y.z * t;

    if (Normalize(&pOut->x, pOut->x) && Normalize(&pOut->y, pOut->y)) {
        nw4r::math::VEC3Cross(&pOut->z, &pOut->x, &pOut->y);

        if (Normalize(&pOut->z, pOut->z)) {
            nw4r::math::VEC3Cross(&pOut->x, &pOut->y, &pOut->z);
            return;
        }
    }

    // Identity, without z.z
    f32 zero = 0.0f;
    f32 one = 1.0f;
    pOut->x.z = zero;
    pOut->y.y = one;
    pOut->x.x = one;
    pOut->x.y = zero;
    pOut->y.z = zero;
    pOut->y.x = zero;
    pOut->z.y = zero;
    pOut->z.x = zero;
}

/**
 * @brief Turns a vector from the space of the orientation to world space
 */
void RPUtlDirMath::LocalToWorld(nw4r::math::VEC3* pOut, const RPUtlDir& rDir,
                                const nw4r::math::VEC3& rVec) {
    pOut->x = rDir.x.x * rVec.x + rDir.y.x * rVec.y + rDir.z.x * rVec.z;
    pOut->y = rDir.x.y * rVec.x + rDir.y.y * rVec.y + rDir.z.y * rVec.z;
    pOut->z = rDir.x.z * rVec.x + rDir.y.z * rVec.y + rDir.z.z * rVec.z;
}

/**
 * @brief Turns a vector from world space to the space of the orientation
 */
void RPUtlDirMath::WorldToLocal(nw4r::math::VEC3* pOut, const RPUtlDir& rDir,
                                const nw4r::math::VEC3& rVec) {
    pOut->x = rDir.x.x * rVec.x + rDir.x.y * rVec.y + rDir.x.z * rVec.z;
    pOut->y = rDir.y.x * rVec.x + rDir.y.y * rVec.y + rDir.y.z * rVec.z;
    pOut->z = rDir.z.x * rVec.x + rDir.z.y * rVec.y + rDir.z.z * rVec.z;
}

/**
 * @brief Makes the axes perpendicular and of length 1
 * @details The X axis keeps its direction. The Z axis of rDir is not used.
 */
void RPUtlDirMath::Orthonormalize(RPUtlDir* pOut, const RPUtlDir& rDir) {
    nw4r::math::VEC3Normalize(&pOut->x, &rDir.x);
    nw4r::math::VEC3Cross(&pOut->z, &pOut->x, &rDir.y);
    nw4r::math::VEC3Normalize(&pOut->z, &pOut->z);
    nw4r::math::VEC3Cross(&pOut->y, &pOut->z, &pOut->x);
}

/**
 * @brief Splits a matrix into its translation and orientation
 */
void RPUtlDirMath::FromMtx(nw4r::math::VEC3* pPos, RPUtlDir* pDir,
                           const nw4r::math::MTX34& rMtx) {
    pPos->x = rMtx._03;
    pPos->y = rMtx._13;
    pPos->z = rMtx._23;

    pDir->x.x = rMtx._00;
    pDir->x.y = rMtx._10;
    pDir->x.z = rMtx._20;

    pDir->y.x = rMtx._01;
    pDir->y.y = rMtx._11;
    pDir->y.z = rMtx._21;

    pDir->z.x = rMtx._02;
    pDir->z.y = rMtx._12;
    pDir->z.z = rMtx._22;
}

/**
 * @brief Gets a point on a cubic Hermite curve
 *
 * @param[out] pOut Point on the curve
 * @param rP0 Start point
 * @param rP1 End point
 * @param rT0 Start tangent
 * @param rT1 End tangent
 * @param t 0 at the start to 1 at the end
 */
void RPUtlDirMath::Hermite(nw4r::math::VEC3* pOut,
                           const nw4r::math::VEC3& rP0,
                           const nw4r::math::VEC3& rP1,
                           const nw4r::math::VEC3& rT0,
                           const nw4r::math::VEC3& rT1, f32 t) {
    f32 t2 = t * t;
    f32 s = 1.0f - t;
    f32 twoT = 2.0f * t;
    f32 s2 = s * s;

    f32 h00 = (1.0f + twoT) * s2;
    f32 h10 = t * s2;
    f32 h11 = -t2 * s;
    f32 h01 = t2 * (3.0f - twoT);

    pOut->x = rP0.x * h00 + rT0.x * h10 + rT1.x * h11 + rP1.x * h01;
    pOut->y = rP0.y * h00 + rT0.y * h10 + rT1.y * h11 + rP1.y * h01;
    pOut->z = rP0.z * h00 + rT0.z * h10 + rT1.z * h11 + rP1.z * h01;
}

// Not in the final game (stripped by the linker), but needed to order the
// constants. Hermite also only matches when a function with floats follows it.
// The name and the contents are guesses.
f32 RPUtlDirMathStripped(f32 t) {
    return 1.0f - t * t * (3.0f - 2.0f * t);
}

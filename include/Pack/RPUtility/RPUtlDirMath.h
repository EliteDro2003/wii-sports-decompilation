#ifndef RP_UTILITY_DIR_MATH_H
#define RP_UTILITY_DIR_MATH_H
#include <Pack/types_pack.h>

#include <nw4r/math.h>

//! @addtogroup rp_utility
//! @{

// NOTE: No official symbols exist for this file. Names are guesses.

/**
 * @brief Orientation stored as three axis vectors (the columns of a rotation
 * matrix)
 */
struct RPUtlDir {
    nw4r::math::VEC3 x; // at 0x0
    nw4r::math::VEC3 y; // at 0xC
    nw4r::math::VEC3 z; // at 0x18

    RPUtlDir() {}
    RPUtlDir(const nw4r::math::VEC3& rX, const nw4r::math::VEC3& rY,
             const nw4r::math::VEC3& rZ)
        : x(rX), y(rY), z(rZ) {}
};

/**
 * @brief Vector, orientation and matrix helpers
 */
class RPUtlDirMath {
public:
    static const nw4r::math::VEC3 VEC3_ZERO;
    static const nw4r::math::VEC3 VEC3_X;
    static const nw4r::math::VEC3 VEC3_Y;
    static const nw4r::math::VEC3 VEC3_Z;
    static const nw4r::math::VEC3 VEC3_ONE;
    static const RPUtlDir DIR_IDENTITY;
    static const nw4r::math::MTX34 MTX34_IDENTITY;
    static const nw4r::math::VEC2 VEC2_ZERO;
    static const f32 DEG_TO_RAD;
    static const f32 RAD_TO_DEG;

public:
    /**
     * @brief Evaluates a cubic Hermite curve
     *
     * @param[out] pOut Point on the curve
     * @param rP0 Start point
     * @param rP1 End point
     * @param rT0 Start tangent
     * @param rT1 End tangent
     * @param t Curve parameter (0-1)
     */
    static void Hermite(nw4r::math::VEC3* pOut, const nw4r::math::VEC3& rP0,
                        const nw4r::math::VEC3& rP1,
                        const nw4r::math::VEC3& rT0,
                        const nw4r::math::VEC3& rT1, f32 t);

    /**
     * @brief Splits a matrix into its translation and orientation
     */
    static void FromMtx(nw4r::math::VEC3* pPos, RPUtlDir* pDir,
                        const nw4r::math::MTX34& rMtx);

    /**
     * @brief Makes an orthonormal orientation, keeping the X axis direction
     */
    static void Orthonormalize(RPUtlDir* pOut, const RPUtlDir& rDir);

    /**
     * @brief Transforms a world vector into the orientation's local space
     */
    static void WorldToLocal(nw4r::math::VEC3* pOut, const RPUtlDir& rDir,
                             const nw4r::math::VEC3& rVec);

    /**
     * @brief Transforms a local vector into world space
     */
    static void LocalToWorld(nw4r::math::VEC3* pOut, const RPUtlDir& rDir,
                             const nw4r::math::VEC3& rVec);

    /**
     * @brief Interpolates between two orientations
     */
    static void Lerp(RPUtlDir* pOut, const RPUtlDir& rFrom,
                     const RPUtlDir& rTo, f32 t);

    /**
     * @brief Rotates an orientation by a matrix (matrix applied last)
     */
    static void Mult(RPUtlDir* pOut, const RPUtlDir& rDir,
                     const nw4r::math::MTX34& rMtx);

    /**
     * @brief Rotates an orientation by a matrix in its own local space
     * (orientation applied first)
     */
    static void MultLocal(RPUtlDir* pOut, const RPUtlDir& rDir,
                              const nw4r::math::MTX34& rMtx);

    /**
     * @brief Inverts a rigid (rotation and translation) matrix
     */
    static void InverseRigid(nw4r::math::MTX34* pOut,
                             const nw4r::math::MTX34& rMtx);

    /**
     * @brief Makes a matrix from a translation, orientation and scale
     */
    static void MakeMtx(nw4r::math::MTX34* pOut, const nw4r::math::VEC3& rPos,
                        const RPUtlDir& rDir, const nw4r::math::VEC3& rScale);

    /**
     * @brief Makes a matrix from a translation and orientation
     */
    static void MakeMtx(nw4r::math::MTX34* pOut, const nw4r::math::VEC3& rPos,
                        const RPUtlDir& rDir);

    /**
     * @brief Normalizes a 2D vector
     * @return Whether the vector had a non-zero length
     */
    static bool Normalize(nw4r::math::VEC2* pOut, const nw4r::math::VEC2& rVec);

    /**
     * @brief Normalizes a 3D vector
     * @return Whether the vector had a non-zero length
     */
    static bool Normalize(nw4r::math::VEC3* pOut, const nw4r::math::VEC3& rVec);
};

//! @}

#endif

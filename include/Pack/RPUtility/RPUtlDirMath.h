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
    static void Hermite(nw4r::math::VEC3* pOut, const nw4r::math::VEC3& rP0,
                        const nw4r::math::VEC3& rP1,
                        const nw4r::math::VEC3& rT0,
                        const nw4r::math::VEC3& rT1, f32 t);

    static void FromMtx(nw4r::math::VEC3* pPos, RPUtlDir* pDir,
                        const nw4r::math::MTX34& rMtx);

    static void Orthonormalize(RPUtlDir* pOut, const RPUtlDir& rDir);

    static void WorldToLocal(nw4r::math::VEC3* pOut, const RPUtlDir& rDir,
                             const nw4r::math::VEC3& rVec);

    static void LocalToWorld(nw4r::math::VEC3* pOut, const RPUtlDir& rDir,
                             const nw4r::math::VEC3& rVec);

    static void Lerp(RPUtlDir* pOut, const RPUtlDir& rFrom,
                     const RPUtlDir& rTo, f32 t);

    static void Mult(RPUtlDir* pOut, const RPUtlDir& rDir,
                     const nw4r::math::MTX34& rMtx);

    static void MultLocal(RPUtlDir* pOut, const RPUtlDir& rDir,
                          const nw4r::math::MTX34& rMtx);

    static void InverseRigid(nw4r::math::MTX34* pOut,
                             const nw4r::math::MTX34& rMtx);

    static void MakeMtx(nw4r::math::MTX34* pOut, const nw4r::math::VEC3& rPos,
                        const RPUtlDir& rDir, const nw4r::math::VEC3& rScale);

    static void MakeMtx(nw4r::math::MTX34* pOut, const nw4r::math::VEC3& rPos,
                        const RPUtlDir& rDir);

    static bool Normalize(nw4r::math::VEC2* pOut, const nw4r::math::VEC2& rVec);

    static bool Normalize(nw4r::math::VEC3* pOut, const nw4r::math::VEC3& rVec);
};

//! @}

#endif

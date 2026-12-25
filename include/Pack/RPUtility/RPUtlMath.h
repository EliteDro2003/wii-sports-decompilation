#ifndef RP_UTILITY_MATH_H
#define RP_UTILITY_MATH_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlRandom.h>
#include <Pack/RPUtility/RPUtlVec.h>

#include <nw4r/math.h>

//! @addtogroup rp_utility
//! @{

// NOTE: No official symbols exist for this class. Names are guesses.

/**
 * @brief Vector, matrix and random number helpers (RPUtlMath.cpp and
 * RPUtlVec.cpp)
 */
class RPUtlMath {
public:
    static bool Inverse(nw4r::math::MTX34* pOut,
                        const nw4r::math::MTX34& rMtx);
    static void RotAxisRad(nw4r::math::MTX34* pOut,
                           const nw4r::math::VEC3* pAxis, f32 rad);
    static void RotXYZRad(nw4r::math::MTX34* pOut, f32 rx, f32 ry, f32 rz);
    static void FromQuat(nw4r::math::MTX34* pOut,
                         const nw4r::math::QUAT& rQuat);
    static void Identity(nw4r::math::MTX34* pOut);

    static f32 RandF(f32 max);

    static int RandI(int max);

    static RPUtlVec3 GetColumn(const nw4r::math::MTX34& rMtx, int col);
    static RPUtlVec3 MultVec(const nw4r::math::MTX34& rMtx,
                             const nw4r::math::VEC3& rVec);

    static bool ClampComponent(nw4r::math::VEC3* pVec, int axis, int sign,
                               f32 limit);

    static void LerpBasis(nw4r::math::MTX34* pOut,
                          nw4r::math::MTX34& rFrom,
                          nw4r::math::MTX34& rTo, int axis0, int axis1,
                          int axis2, f32 t);

    static void SlerpMtx(nw4r::math::MTX34* pOut,
                         nw4r::math::MTX34& rFrom,
                         nw4r::math::MTX34& rTo, f32 t);

    static void MakeVectorRotation(nw4r::math::QUAT* pOut,
                                   const nw4r::math::VEC3& rFrom,
                                   const nw4r::math::VEC3& rTo);

    static bool IntersectSegmentPlane(nw4r::math::VEC3* pOut,
                                      const RPUtlVec3& rPoint,
                                      const RPUtlVec3& rNormal,
                                      const RPUtlVec3& rStart,
                                      const RPUtlVec3& rEnd);

    static f32 Project(const RPUtlVec3& rVec,
                       const RPUtlVec3& rAxis,
                       nw4r::math::VEC3* pOut);

    static RPUtlVec3 Project(const RPUtlVec3& rVec,
                                    const RPUtlVec3& rAxis);

    static bool IsSegmentNear(const RPUtlVec3& rStart,
                              const RPUtlVec3& rEnd,
                              const RPUtlVec3& rPoint, f32* pDist,
                              f32 radius);

private:
    /**
     * @brief Gets a random integer in [0, RANDF_MAX]
     */
    static u16 RandU16() {
        u16 rnd = static_cast<u16>(RPUtlRandom::RANDF_MAX &
                                   (RPUtlRandom::getU32() >>
                                    RPUtlRandom::RANDF_SHIFT));
        return rnd;
    }
};

//! @}

#endif

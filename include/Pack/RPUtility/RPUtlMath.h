#ifndef RP_UTILITY_MATH_H
#define RP_UTILITY_MATH_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlRandom.h>

#include <nw4r/math.h>

//! @addtogroup rp_utility
//! @{

// NOTE: No official symbols exist for this class. Names are guesses.

/**
 * @brief Vector, matrix and random number helpers
 */
class RPUtlMath {
public:
    ~RPUtlMath();

    static bool Inverse(nw4r::math::MTX34* pOut,
                        const nw4r::math::MTX34& rMtx);
    static void RotAxisRad(nw4r::math::MTX34* pOut,
                           const nw4r::math::VEC3* pAxis, f32 rad);
    static void RotXYZRad(nw4r::math::MTX34* pOut, f32 rx, f32 ry, f32 rz);
    static void FromQuat(nw4r::math::MTX34* pOut,
                         const nw4r::math::QUAT& rQuat);
    static void Identity(nw4r::math::MTX34* pOut);

    /**
     * @brief Random float in [0, max]
     */
    static f32 RandF(f32 max);

    /**
     * @brief Random integer in [0, max)
     */
    static int RandI(int max);

    static void GetColumn(nw4r::math::VEC3* pOut,
                          const nw4r::math::MTX34& rMtx, int col);
    static void MultVec(nw4r::math::VEC3* pOut, const nw4r::math::MTX34& rMtx,
                        const nw4r::math::VEC3& rVec);

    /**
     * @brief Limits one component of a unit vector, keeping it unit length
     *
     * @param pVec Vector to clamp
     * @param axis Component index
     * @param sign Positive to limit from above, otherwise from below
     * @param limit Component limit
     * @return Whether the vector was clamped
     */
    static bool ClampComponent(nw4r::math::VEC3* pVec, int axis, int sign,
                               f32 limit);

    /**
     * @brief Interpolates two matrices and rebuilds an orthonormal basis
     *
     * @param pOut Output matrix
     * @param rFrom Start matrix
     * @param rTo End matrix
     * @param axis0 First axis to rebuild
     * @param axis1 Second axis to rebuild
     * @param axis2 Axis to keep
     * @param t Interpolation factor
     */
    static void LerpBasis(nw4r::math::MTX34* pOut,
                          const nw4r::math::MTX34& rFrom,
                          const nw4r::math::MTX34& rTo, int axis0, int axis1,
                          int axis2, f32 t);

    /**
     * @brief Spherically interpolates rotation and linearly interpolates
     * translation
     */
    static void SlerpMtx(nw4r::math::MTX34* pOut,
                         const nw4r::math::MTX34& rFrom,
                         const nw4r::math::MTX34& rTo, f32 t);

    /**
     * @brief Builds the shortest rotation from one direction to another
     */
    static void MakeVectorRotation(nw4r::math::QUAT* pOut,
                                   const nw4r::math::VEC3& rFrom,
                                   const nw4r::math::VEC3& rTo);

    /**
     * @brief Intersects a segment with a plane
     *
     * @param pOut Intersection point
     * @param rPoint Point on the plane
     * @param rNormal Plane normal
     * @param rStart Segment start
     * @param rEnd Segment end
     * @return Whether the segment crosses the plane
     */
    static bool IntersectSegmentPlane(nw4r::math::VEC3* pOut,
                                      const nw4r::math::VEC3& rPoint,
                                      const nw4r::math::VEC3& rNormal,
                                      const nw4r::math::VEC3& rStart,
                                      const nw4r::math::VEC3& rEnd);

    /**
     * @brief Projects a vector onto an axis
     * @return Projection factor along the axis
     */
    static f32 Project(const nw4r::math::VEC3& rVec,
                       const nw4r::math::VEC3& rAxis,
                       nw4r::math::VEC3* pOut);

    /**
     * @brief Projects a vector onto an axis
     */
    static nw4r::math::VEC3 Project(const nw4r::math::VEC3& rVec,
                                    const nw4r::math::VEC3& rAxis);

    /**
     * @brief Tests whether a segment comes within a distance of a point
     *
     * @param rStart Segment start
     * @param rEnd Segment end
     * @param rPoint Point to test
     * @param pDist Distance from the point to the segment
     * @param radius Distance limit
     */
    static nw4r::math::VEC3 Sub(const nw4r::math::VEC3& rA,
                                const nw4r::math::VEC3& rB) DECOMP_DONT_INLINE;
    static nw4r::math::VEC3 Add(const nw4r::math::VEC3& rA,
                                const nw4r::math::VEC3& rB) DECOMP_DONT_INLINE;
    static nw4r::math::VEC3 Scale(const nw4r::math::VEC3& rVec, f32 scale)
        DECOMP_DONT_INLINE;

    static bool IsSegmentNear(const nw4r::math::VEC3& rStart,
                              const nw4r::math::VEC3& rEnd,
                              const nw4r::math::VEC3& rPoint, f32* pDist,
                              f32 radius);

private:
    static u16 RandU16() {
        u16 rnd = static_cast<u16>(RPUtlRandom::RANDF_MAX &
                                   (RPUtlRandom::getU32() >>
                                    RPUtlRandom::RANDF_SHIFT));
        return rnd;
    }
};

//! @}

#endif

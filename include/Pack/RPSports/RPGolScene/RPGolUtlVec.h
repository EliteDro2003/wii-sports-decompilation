#ifndef RP_SPORTS_GOL_UTL_VEC_H
#define RP_SPORTS_GOL_UTL_VEC_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolTypes.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief 3D vector helpers of golf
 */
class RPGolUtlVec {
public:
    static const RPGolVec3 ZERO;
    static const RPGolVec3 ONE;
    static const RPGolVec3 MINUS_ONE;
    static const RPGolVec3 X;
    static const RPGolVec3 Y;
    static const RPGolVec3 Z;
    static const RPGolVec3 MINUS_X;
    static const RPGolVec3 MINUS_Y;
    static const RPGolVec3 MINUS_Z;

public:
    /**
     * @brief Dot product of two 3D vectors
     */
    static f32 Dot(const RPGolVec3& rA, const RPGolVec3& rB) {
        return nw4r::math::VEC3Dot(&rA, &rB);
    }

    /**
     * @brief Normalizes a 3D vector
     *
     * @return Old length, or zero if the vector was too short to normalize
     */
    static f32 Normalize(const RPGolVec3& rVec, RPGolVec3* pOut);
    /**
     * @brief Gives a 3D vector a new length
     *
     * @return Old length, or zero if the vector was too short
     */
    static f32 SetLength(const RPGolVec3& rVec, RPGolVec3* pOut, f32 len);
    /**
     * @brief Makes the up vector that is normal to a direction
     */
    static f32 MakeUp(const RPGolVec3& rDir, RPGolVec3* pOut);
    /**
     * @brief Moves a point along a direction on the ground that rises by an
     * angle
     *
     * @param rad Angle, in radians
     */
    static void Move(const RPGolVec3& rPos, const RPGolVec2& rDir,
                     RPGolVec3* pOut, f32 dist, f32 rad);
    /**
     * @brief Interpolates between two points, slowly at both ends
     */
    static void SmoothStep(const RPGolVec3& rFrom, const RPGolVec3& rTo,
                           RPGolVec3* pOut, f32 t);
    /**
     * @brief Gets the angle between two vectors, signed by an axis, in radians
     */
    static f32 GetAngle(const RPGolVec3& rA, const RPGolVec3& rB,
                        const RPGolVec3& rAxis);
};

//! @}

#endif

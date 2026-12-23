#ifndef RP_SPORTS_GOL_MATH_H
#define RP_SPORTS_GOL_MATH_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolTypes.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Angle and 2D vector helpers of golf
 */
class RPGolMath {
public:
    static const RPGolVec2 VEC2_X;
    static const RPGolVec2 VEC2_Y;

public:
    /**
     * @brief Gets the X and Z of a 3D vector
     */
    static void GetXZ(RPGolVec2* pOut, const RPGolVec3& rVec);

    /**
     * @brief Subtracts two points on the ground (rTo - rFrom)
     */
    static void SubXZ(RPGolVec2* pOut, const RPGolVec3& rFrom,
                      const RPGolVec3& rTo);
    static void SubXZ(RPGolVec2* pOut, const RPGolVec3& rFrom,
                      const RPGolVec2& rTo);
    static void SubXZ(RPGolVec2* pOut, const RPGolVec2& rFrom,
                      const RPGolVec3& rTo);

    /**
     * @brief Normalizes a 2D vector
     *
     * @return Old length
     */
    static f32 Normalize(RPGolVec2* pVec);

    /**
     * @brief Makes a 2D unit vector from an angle, in radians
     */
    static void FromAngle(RPGolVec2* pOut, f32 rad);
    /**
     * @brief Gets the angle of a 2D vector, in radians
     */
    static f32 ToAngle(const RPGolVec2& rVec);

    /**
     * @brief Makes a 2D unit vector from the X and Z of a 3D vector
     */
    static void NormalizeXZ(RPGolVec2* pOut, const RPGolVec3& rVec);

    /**
     * @brief Makes a unit vector that rises by an angle from a direction on the
     * ground
     *
     * @param rad Angle, in radians
     */
    static void MakeDir(const RPGolVec2& rDir, RPGolVec3* pOut, f32 rad);

    /**
     * @brief Rotates a 2D vector
     *
     * @param rad Angle, in radians
     */
    static void Rotate(const RPGolVec2& rVec, RPGolVec2* pOut, f32 rad);
    /**
     * @brief Rotates a 2D vector in place
     *
     * @param rad Angle, in radians
     * @param normalize Whether to normalize the result
     */
    static void Rotate(RPGolVec2* pVec, f32 rad, BOOL normalize);

    /**
     * @brief Gets the angle by which a 3D vector rises along a direction on the
     * ground, in radians
     */
    static f32 GetSlope(const RPGolVec2& rDir, const RPGolVec3& rVec);
    /**
     * @brief Gets the signed angle between two 2D vectors, in radians
     */
    static f32 GetAngle(const RPGolVec2& rA, const RPGolVec2& rB);
};

//! @}

#endif

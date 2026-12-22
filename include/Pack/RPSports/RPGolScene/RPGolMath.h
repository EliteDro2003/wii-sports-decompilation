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
    /**
     * @brief Makes a 2D unit vector from the X and Z of a 3D vector
     */
    static void NormalizeXZ(RPGolVec2* pOut, const RPGolVec3& rVec);
    /**
     * @brief Gets the X and Z of a 3D vector
     */
    static void GetXZ(RPGolVec2* pOut, const RPGolVec3& rVec);
    /**
     * @brief Normalizes a 2D vector
     */
    static void Normalize(RPGolVec2* pVec);
    /**
     * @brief Makes a unit vector that rises by an angle from a direction on the
     * ground
     *
     * @param deg Angle, in degrees
     */
    static void MakeDir(const RPGolVec2& rDir, RPGolVec3* pOut, f32 deg);
};

//! @}

#endif

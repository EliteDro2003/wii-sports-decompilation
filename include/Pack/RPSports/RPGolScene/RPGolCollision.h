#ifndef RP_SPORTS_GOL_COLLISION_H
#define RP_SPORTS_GOL_COLLISION_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolTypes.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Collision tests between simple shapes
 */
class RPGolCollision {
public:
    /**
     * @brief Tests an object against the rounded edge of an upright cylinder
     *
     * @param rPos Position of the object
     * @param rCenter Center of the cylinder
     * @param radius Radius of the object
     * @param cylRadius Radius of the cylinder
     * @param height Half height of the cylinder
     * @param[out] pNormal Direction out of the cylinder (optional)
     * @param[out] pDepth Depth of the hit (optional)
     */
    static BOOL TestCylinder(const RPGolVec3& rPos, const RPGolVec3& rCenter,
                             f32 radius, f32 cylRadius, f32 height,
                             RPGolVec3* pNormal, f32* pDepth);
    /**
     * @brief Tests two spheres
     *
     * @param rPos Position of the object
     * @param rCenter Center of the other sphere
     * @param radius Radius of the object
     * @param otherRadius Radius of the other sphere
     * @param[out] pNormal Direction out of the other sphere (optional)
     * @param[out] pDepth Depth of the hit (optional)
     */
    static BOOL TestSphere(const RPGolVec3& rPos, const RPGolVec3& rCenter,
                           f32 radius, f32 otherRadius, RPGolVec3* pNormal,
                           f32* pDepth);
};

//! @}

#endif

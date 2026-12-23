#ifndef RP_SPORTS_GOL_COLLISION_CONE_H
#define RP_SPORTS_GOL_COLLISION_CONE_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolTypes.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Collision test with an upright cone
 */
class RPGolCollisionCone {
public:
    /**
     * @brief Tests whether a point is inside a cone
     *
     * @param rPos Point
     * @param rBase Center of the base
     * @param radius Radius of the base
     * @param height Height of the tip above the base
     */
    static BOOL Test(const RPGolVec3& rPos, const RPGolVec3& rBase, f32 radius,
                     f32 height);
};

//! @}

#endif

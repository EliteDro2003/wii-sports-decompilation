#ifndef RP_SPORTS_GOL_COLLISION_H
#define RP_SPORTS_GOL_COLLISION_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolTypes.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Collision tests of a sphere (the ball) with simple shapes
 * @details The trees and the pin use them.
 */
class RPGolCollision {
public:
    static BOOL TestCylinder(const RPGolVec3& rPos, const RPGolVec3& rCenter,
                             f32 radius, f32 cylRadius, f32 height,
                             RPGolVec3* pNormal, f32* pDepth);
    static BOOL TestSphere(const RPGolVec3& rPos, const RPGolVec3& rCenter,
                           f32 radius, f32 otherRadius, RPGolVec3* pNormal,
                           f32* pDepth);
};

//! @}

#endif

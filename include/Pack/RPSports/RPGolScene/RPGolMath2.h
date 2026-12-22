#ifndef RP_SPORTS_GOL_MATH2_H
#define RP_SPORTS_GOL_MATH2_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlDirMath.h>
#include <nw4r/math.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Constant vectors and matrices of golf
 */
class RPGolMath2 {
public:
    static const nw4r::math::VEC3 VEC3_ZERO;
    static const nw4r::math::VEC3 VEC3_X;
    static const nw4r::math::VEC3 VEC3_Y;
    static const nw4r::math::VEC3 VEC3_Z;
    static const nw4r::math::VEC3 VEC3_ONE;
    static const RPUtlDir DIR_IDENTITY;
    static const nw4r::math::MTX34 MTX34_IDENTITY;
    static const nw4r::math::VEC2 VEC2_ZERO;
};

//! @}

#endif

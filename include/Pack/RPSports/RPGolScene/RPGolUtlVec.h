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
    /**
     * @brief Normalizes a 3D vector
     */
    static void Normalize(RPGolVec3* pOut, const RPGolVec3& rVec);
};

//! @}

#endif

#ifndef RP_SPORTS_GOL_UTL_MTX_H
#define RP_SPORTS_GOL_UTL_MTX_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolTypes.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Orientation helpers of golf
 */
class RPGolUtlMtx {
public:
    /**
     * @brief Makes an upright orientation that faces a direction on the ground
     */
    static void FromDirXZ(RPGolDir* pOut, const RPGolVec2& rDir);
};

//! @}

#endif

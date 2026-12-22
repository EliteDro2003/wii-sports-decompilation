#ifndef RP_SPORTS_TNS_VEC_RANGE_H
#define RP_SPORTS_TNS_VEC_RANGE_H
#include <Pack/types_pack.h>

#include <nw4r/math.h>

//! @addtogroup rp_tns
//! @{

// NOTE: No official symbols exist for this class. Names are guesses.

/**
 * @brief Smallest and largest value of each axis
 *
 * @details Like RPTnsBall::Range, but the constructor clears it in another
 * order.
 */
struct RPTnsVecRange {
    nw4r::math::VEC3 min; // at 0x0
    nw4r::math::VEC3 max; // at 0xC

    RPTnsVecRange() {
        min.x = min.y = min.z = 0.0f;
        max.x = max.y = max.z = 0.0f;
    }

    void Add(const nw4r::math::VEC3& rVec) {
        if (rVec.x < min.x) {
            min.x = rVec.x;
        } else if (rVec.x > max.x) {
            max.x = rVec.x;
        }

        if (rVec.y < min.y) {
            min.y = rVec.y;
        } else if (rVec.y > max.y) {
            max.y = rVec.y;
        }

        if (rVec.z < min.z) {
            min.z = rVec.z;
        } else if (rVec.z > max.z) {
            max.z = rVec.z;
        }
    }
};

//! @}

#endif

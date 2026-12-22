#ifndef RP_SPORTS_GOL_UTL_MTX2_H
#define RP_SPORTS_GOL_UTL_MTX2_H
#include <Pack/types_pack.h>

#include <nw4r/math.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Matrix helpers of golf
 */
class RPGolUtlMtx2 {
public:
    /**
     * @brief Makes a matrix at a position that faces against a direction on the
     * ground
     *
     * @param rPos Position
     * @param[out] pMtx Matrix
     * @param sin Scale of the Y axis
     * @param cos Scale of the X and Z axes
     */
    static void MakeFlipMtx(const nw4r::math::VEC3& rPos,
                            nw4r::math::MTX34* pMtx, f32 sin, f32 cos);

    /**
     * @brief Applies a rotation to a matrix, but keeps its translation
     */
    static void Rotate(const nw4r::math::MTX34& rRot, nw4r::math::MTX34* pMtx);
};

//! @}

#endif

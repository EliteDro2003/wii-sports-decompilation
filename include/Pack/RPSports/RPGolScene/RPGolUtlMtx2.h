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
    static void MakeFlipMtx(const nw4r::math::VEC3& rPos,
                            nw4r::math::MTX34* pMtx, f32 scaleY,
                            f32 scaleXZ);

    static void Rotate(const nw4r::math::MTX34& rRot, nw4r::math::MTX34* pMtx);
};

//! @}

#endif

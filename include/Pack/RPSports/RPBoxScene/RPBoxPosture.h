#ifndef RP_SPORTS_BOX_POSTURE_H
#define RP_SPORTS_BOX_POSTURE_H
#include <Pack/types_pack.h>

#include <nw4r/math.h>

//! @addtogroup rp_box
//! @{

// NOTE: Only the class name is official (from the unit name). Only the
// functions that RPBoxCameraNormal calls are declared so far.

class RPBoxPosture;

extern "C" {

/**
 * @brief Gets the matrix of the head (guess)
 */
void fn_80302A34(const RPBoxPosture* pPosture, nw4r::math::MTX34* pMtx);
/**
 * @brief Gets the height of the head, always the same (guess)
 */
f32 fn_80302A2C(const RPBoxPosture* pPosture);

}

//! @}

#endif

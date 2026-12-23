#ifndef RP_SPORTS_BOX_UTL_H
#define RP_SPORTS_BOX_UTL_H
#include <Pack/types_pack.h>

//! @addtogroup rp_box
//! @{

// NOTE: No official symbols exist for this function. Every use was inlined.

/**
 * @brief Blends two values
 *
 * @param from Value at zero
 * @param to Value at one
 * @param ratio Blend ratio
 */
inline f32 RPBoxLerp(f32 from, f32 to, f32 ratio) {
    return from * (1.0f - ratio) + to * ratio;
}

//! @}

#endif

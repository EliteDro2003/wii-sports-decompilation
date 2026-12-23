#ifndef RP_SPORTS_BOX_UTL_H
#define RP_SPORTS_BOX_UTL_H
#include <Pack/types_pack.h>

//! @addtogroup rp_box
//! @{

// NOTE: No official symbols exist for this function. Every use was inlined.

/**
 * @brief Blends two values
 *
 * @param ratio Blend ratio
 * @param from Value at zero
 * @param to Value at one
 */
inline f32 RPBoxLerp(f32 ratio, f32 from, f32 to) {
    return from * (1.0f - ratio) + to * ratio;
}

//! @}

#endif

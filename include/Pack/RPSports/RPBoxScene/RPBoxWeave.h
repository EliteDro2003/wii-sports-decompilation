#ifndef RP_SPORTS_BOX_WEAVE_H
#define RP_SPORTS_BOX_WEAVE_H
#include <Pack/types_pack.h>

#include <nw4r/math.h>

//! @addtogroup rp_box
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses. This header has what RPBoxBoxer needs.

/**
 * @brief Moves of the upper body away from the punches
 */
class RPBoxWeave {
public:
    RPBoxWeave();

    /**
     * @brief Sets how one hand is tilted
     *
     * @param side Hand
     * @param pTilt Tilt after the correction
     * @param pRawTilt Tilt from the controller
     * @param rate Strength (guess)
     */
    void SetTilt(u8 side, const nw4r::math::VEC3* pTilt,
                 const nw4r::math::VEC3* pRawTilt, f32 rate);

public:
    char unk0[0x38];
    f32 unk38;              // at 0x38, how far the boxer leans to the side (guess)
    f32 unk3C;              // at 0x3C
    f32 unk40;              // at 0x40, how far the boxer leans forwards (guess)
    nw4r::math::VEC3 unk44; // at 0x44
    char unk50[0x80 - 0x50];
    nw4r::math::VEC3 mMove; // at 0x80, recent change of the lean, -1 to 1
    char unk8C[0x160 - 0x8C];
};

//! @}

#endif

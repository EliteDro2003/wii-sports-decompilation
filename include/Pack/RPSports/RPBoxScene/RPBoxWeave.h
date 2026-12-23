#ifndef RP_SPORTS_BOX_WEAVE_H
#define RP_SPORTS_BOX_WEAVE_H
#include <Pack/types_pack.h>

//! @addtogroup rp_box
//! @{

// NOTE: Only the class name is official (from the unit name). Only the members
// that RPBoxCameraNormal reads are declared so far.

/**
 * @brief Weaving of a boxer
 */
class RPBoxWeave {
public:
    char unk0[0x38];
    f32 unk38; // at 0x38, how far the boxer leans to the side (guess)
    char unk3C[0x40 - 0x3C];
    f32 unk40; // at 0x40, how far the boxer leans forwards (guess)
};

//! @}

#endif

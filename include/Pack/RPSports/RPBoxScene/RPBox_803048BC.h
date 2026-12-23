#ifndef RP_SPORTS_BOX_803048BC_H
#define RP_SPORTS_BOX_803048BC_H
#include <Pack/types_pack.h>

#include <nw4r/math.h>

//! @addtogroup rp_box
//! @{

// Forward declarations
class RPBoxBoxer;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Holds one matrix of a boxer
 */
class RPBox_803048BC {
public:
    nw4r::math::MTX34 mMtx; // at 0x0

public:
    RPBox_803048BC();
    virtual ~RPBox_803048BC() {} // at 0x8

    void Reset();
    void Calc(const RPBoxBoxer* pBoxer);
};

//! @}

#endif

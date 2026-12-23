#ifndef RP_SPORTS_BOX_MII_MANAGER_H
#define RP_SPORTS_BOX_MII_MANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RP_DEBUG_STUB_6.h>

//! @addtogroup rp_box
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Owns the Mii characters of the scene
 */
class RPBoxMiiManager : public RP_DEBUG_STUB_6 {
public:
    RPBoxMiiManager();
    // Implicit destructor, at 0x8

    virtual void VF_0xC();  // at 0xC
    virtual void VF_0x10(); // at 0x10
    virtual void VF_0x14(); // at 0x14

public:
    int unk10[(0x88 - 0x10) / 4];
};

//! @}

#endif

#ifndef RP_SPORTS_BSB_CTRL_H
#define RP_SPORTS_BSB_CTRL_H
#include <Pack/types_pack.h>

//! @addtogroup rp_bsb
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.


/**
 * @brief Base class of the controllers (player and CPU)
 */
class RPBsbCtrl {
public:
    virtual ~RPBsbCtrl() {}   // at 0x8
    virtual void Reset() = 0; // at 0xC

    // TODO: The virtual functions from 0x10 on are not named yet.
};

//! @}

#endif

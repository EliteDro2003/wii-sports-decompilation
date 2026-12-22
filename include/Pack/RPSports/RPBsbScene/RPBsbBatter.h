#ifndef RP_SPORTS_BSB_BATTER_H
#define RP_SPORTS_BSB_BATTER_H
#include <Pack/types_pack.h>

#include <Pack/RPGraphics/IRPGrpModelCallback.h>
#include <Pack/RPSports/RPBsbScene/RPBsbAvatar.h>

//! @addtogroup rp_bsb
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.


/**
 * @brief Batter
 */
class RPBsbBatter : public RPBsbAvatar, public IRPGrpModelCallback {
public:
    RPBsbBatter();

    // TODO: The overrides, states and members are not known yet.

private:
    char UNK_0x15C[0x4F0 - 0x15C];
};

//! @}

#endif

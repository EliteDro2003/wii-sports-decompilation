#ifndef RP_SPORTS_BSB_SEQUENCE_VS_H
#define RP_SPORTS_BSB_SEQUENCE_VS_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBsbScene/RPBsbSequenceBase.h>

//! @addtogroup rp_bsb
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.


/**
 * @brief Match against another team
 */
class RPBsbSequenceVs : public RPBsbSequenceBase {
public:
    RPBsbSequenceVs();

    // TODO: The overrides, states and members are not known yet.

private:
    char UNK_0x144[0x2C0 - 0x144];
};

//! @}

#endif

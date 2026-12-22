#ifndef RP_SPORTS_BSB_SEQUENCE_HOMERUN_H
#define RP_SPORTS_BSB_SEQUENCE_HOMERUN_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBsbScene/RPBsbSequenceBase.h>

//! @addtogroup rp_bsb
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.


/**
 * @brief Hitting home runs (training)
 */
class RPBsbSequenceHomerun : public RPBsbSequenceBase {
public:
    RPBsbSequenceHomerun();

    // TODO: The overrides, states and members are not known yet.

private:
    char UNK_0x144[0x238 - 0x144];
};

//! @}

#endif

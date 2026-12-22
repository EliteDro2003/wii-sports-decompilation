#ifndef RP_SPORTS_BSB_SEQUENCE_UCHIWAKE_H
#define RP_SPORTS_BSB_SEQUENCE_UCHIWAKE_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBsbScene/RPBsbSequenceBase.h>

//! @addtogroup rp_bsb
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.


/**
 * @brief Batting practice (training)
 */
class RPBsbSequenceUchiwake : public RPBsbSequenceBase {
public:
    RPBsbSequenceUchiwake();

    // TODO: The overrides, states and members are not known yet.

private:
    char UNK_0x144[0x290 - 0x144];
};

//! @}

#endif

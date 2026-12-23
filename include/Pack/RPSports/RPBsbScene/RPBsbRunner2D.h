#ifndef RP_SPORTS_BSB_RUNNER_2D_H
#define RP_SPORTS_BSB_RUNNER_2D_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlObject.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPBsbLytVsGame;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Shows which bases are taken
 */
class RPBsbRunner2D : public RPUtlObject {
public:
    RPBsbRunner2D();
    virtual ~RPBsbRunner2D(); // at 0x8

    // TODO: The overrides and other members are not known yet.

public:
    char UNK_0x14[0x7C - 0x14];
    RPBsbLytVsGame* mpLyt; // at 0x7C
};

//! @}

#endif

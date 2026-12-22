#ifndef RP_SPORTS_BSB_JUDGE_H
#define RP_SPORTS_BSB_JUDGE_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlBaseSequence.h>

//! @addtogroup rp_bsb
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.


/**
 * @brief Umpire: counts strikes, balls and outs
 */
class RPBsbJudge : public RPUtlBaseSequence {
public:
    RPBsbJudge();

    void Init();

    // TODO: The states and members are not known yet.

private:
    char UNK_0x2C[0x18C - 0x2C];
};

//! @}

#endif

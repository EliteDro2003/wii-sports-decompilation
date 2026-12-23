#ifndef RP_SPORTS_BSB_JUDGE_SEQUENCE_H
#define RP_SPORTS_BSB_JUDGE_SEQUENCE_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlBaseSequence.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPBsbSequenceVs;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Plays of a match, from the first pitch to the last out
 */
class RPBsbJudgeSequence : public RPUtlBaseSequence {
public:
    RPBsbJudgeSequence();
    virtual ~RPBsbJudgeSequence(); // at 0x8

    virtual void Configure(RPBsbSequenceVs* pSequence); // at 0x18

    BOOL IsEnd() const;

    // TODO: The states and other members are not known yet.

public:
    char UNK_0x2C[0x1DC - 0x2C];
    f32 mFrameStep; // at 0x1DC
    char UNK_0x1E0[0x1F4 - 0x1E0];
};

//! @}

#endif

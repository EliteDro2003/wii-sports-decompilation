#ifndef RP_SPORTS_COMMON_PAD_COMMAND_H
#define RP_SPORTS_COMMON_PAD_COMMAND_H
#include <Pack/types_pack.h>

//! @addtogroup rp_sports
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses based on behavior.

/**
 * @brief Watches one controller for a button sequence (a cheat code)
 * (RPSportsPadCommand.cpp)
 */
class RPSportsPadCommand {
public:
    RPSportsPadCommand(s32 channel, const u16* pSequence);

    void Calc();
    bool IsComplete() const;

private:
    s32 mChannel;            // at 0x0
    const u16* mpSequence;   // at 0x4
    s32 mStep;               // at 0x8
};

//! @}

#endif

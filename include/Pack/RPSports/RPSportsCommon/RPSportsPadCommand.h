#ifndef RP_SPORTS_COMMON_PAD_COMMAND_H
#define RP_SPORTS_COMMON_PAD_COMMAND_H
#include <Pack/types_pack.h>

//! @addtogroup rp_sports
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses based on behavior.

/**
 * @brief Watches one controller for a sequence of button presses (a cheat code)
 * @details RPSportsBuildTimeViewer is the only user. It shows the build time on
 * the title screen after the sequence.
 */
class RPSportsPadCommand {
public:
    RPSportsPadCommand(s32 controllerNo, const u16* pSequence);

    void Calc();
    bool IsComplete() const;

private:
    //! Index of the controller in EGG::CoreControllerMgr
    s32 mControllerNo; // at 0x0
    //! Buttons to press, one after the other. A zero ends the sequence
    const u16* mpSequence; // at 0x4
    //! Index of the next button, or of the zero once the sequence is complete
    s32 mStep; // at 0x8
};

//! @}

#endif

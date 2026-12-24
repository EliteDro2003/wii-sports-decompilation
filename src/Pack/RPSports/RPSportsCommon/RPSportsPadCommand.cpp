#include <Pack/RPSports/RPSportsCommon/RPSportsPadCommand.h>

#include <egg/core.h>

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses based on behavior.

/**
 * @brief Constructor
 *
 * @param controllerNo Index of the controller
 * @param pSequence Buttons to press, with a zero at the end
 */
RPSportsPadCommand::RPSportsPadCommand(s32 controllerNo, const u16* pSequence)
    : mControllerNo(controllerNo), mpSequence(pSequence), mStep(0) {}

/**
 * @brief Compares the buttons pressed in this frame with the next one
 * @details A wrong button starts the sequence again. It does not count as the
 * first button of the new try. A completed sequence stays completed.
 */
void RPSportsPadCommand::Calc() {
    if (mpSequence[mStep] == 0) {
        return;
    }

    u32 trig = EGG_GET_INSTANCE(EGG::CoreControllerMgr)
                   ->getNthController(mControllerNo)
                   ->getCoreStatus()
                   ->getTrigger();

    if (trig == 0) {
        return;
    }

    if (trig & mpSequence[mStep]) {
        mStep++;
    } else {
        mStep = 0;
    }
}

bool RPSportsPadCommand::IsComplete() const {
    return mpSequence[mStep] == 0;
}

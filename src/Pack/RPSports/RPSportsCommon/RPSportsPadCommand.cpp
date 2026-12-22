#include <Pack/RPSports/RPSportsCommon/RPSportsPadCommand.h>

#include <egg/core.h>

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses based on behavior.

RPSportsPadCommand::RPSportsPadCommand(s32 channel, const u16* pSequence)
    : mChannel(channel), mpSequence(pSequence), mStep(0) {}

void RPSportsPadCommand::Calc() {
    if (mpSequence[mStep] == 0) {
        return;
    }

    u32 trig = EGG_GET_INSTANCE(EGG::CoreControllerMgr)
                   ->getNthController(mChannel)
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

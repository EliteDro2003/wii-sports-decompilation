#include <Pack/RPSports/RPSportsCommon/RPSportsBuildTimeViewer.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPadCommand.h>

#include <revolution/WPAD.h>

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses based on behavior.



//! Button sequence that shows the build time
static const u16 scCommand[] = {
    WPAD_BUTTON_A,    WPAD_BUTTON_UP,   WPAD_BUTTON_2,     WPAD_BUTTON_DOWN,
    WPAD_BUTTON_B,    WPAD_BUTTON_1,    WPAD_BUTTON_1,     WPAD_BUTTON_B,
    WPAD_BUTTON_LEFT, WPAD_BUTTON_A,    WPAD_BUTTON_RIGHT, 0,
};



RPSportsBuildTimeViewer::RPSportsBuildTimeViewer() {
    mpCommand = new RPSportsPadCommand(0, scCommand);
}

RPSportsBuildTimeViewer::~RPSportsBuildTimeViewer() {}

bool RPSportsBuildTimeViewer::IsVisible() const {
    return mpCommand->IsComplete();
}

void RPSportsBuildTimeViewer::Calc() {
    mpCommand->Calc();
}

#include <Pack/RPSports/RPBsbScene/RPBsbAccAnalyzer.h>
#include <Pack/RPSports/RPBsbScene/RPBsbRemote.h>

#include <egg/core/eggController.h>

RPBsbRemote::RPBsbRemote() : mChannel(0), mpAccAnalyzer(NULL), mReadLength(0) {
    mpAccAnalyzer = new RPBsbAccAnalyzer();
}

RPBsbRemote::~RPBsbRemote() {}

void RPBsbRemote::Reset() {
    mpAccAnalyzer->Reset();
    mReadLength = 0;
}

/**
 * @brief Gives the samples of this frame to the analyzer
 */
void RPBsbRemote::Calc() {
    EGG::CoreController* pController =
        EGG::CoreControllerMgr::instance()->getNthController(mChannel);
    mReadLength = pController->getReadLength();

    if (mpAccAnalyzer != NULL) {
        mpAccAnalyzer->Calc(pController, mReadLength);
    }
}

u32 RPBsbRemote::GetHold() {
    return EGG::CoreControllerMgr::instance()
        ->getNthController(mChannel)
        ->getCoreStatus()
        ->getHold();
}

u32 RPBsbRemote::GetTrigger() {
    return EGG::CoreControllerMgr::instance()
        ->getNthController(mChannel)
        ->getCoreStatus()
        ->getTrigger();
}

/**
 * @brief Gets the acceleration of a sample of this frame
 *
 * @param age How many samples ago, 0 for the newest. Any other value must be
 * less than mReadLength.
 */
RPUtlVec3 RPBsbRemote::GetAcc(int age) {
    if (age == 0) {
        EGG::CoreStatus* pStatus = EGG::CoreControllerMgr::instance()
                                       ->getNthController(mChannel)
                                       ->getCoreStatus();
        return RPUtlVec3(pStatus->acc.x, pStatus->acc.y, pStatus->acc.z);
    }

    EGG::CoreStatus* pStatus = EGG::CoreControllerMgr::instance()
                                   ->getNthController(mChannel)
                                   ->getCoreStatus(age);
    return RPUtlVec3(pStatus->acc.x, pStatus->acc.y, pStatus->acc.z);
}

/**
 * @brief Rumbles at full power
 *
 * @param frame Length in frames
 */
void RPBsbRemote::StartRumble(int frame) {
    EGG::CoreControllerMgr::instance()
        ->getNthController(mChannel)
        ->startPowerFrameRumble(1.0f, frame);
}

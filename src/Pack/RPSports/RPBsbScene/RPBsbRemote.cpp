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

void RPBsbRemote::StartRumble(int frame) {
    EGG::CoreControllerMgr::instance()
        ->getNthController(mChannel)
        ->startPowerFrameRumble(1.0f, frame);
}

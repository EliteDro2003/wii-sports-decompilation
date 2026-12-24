#include <Pack/RPSports/RPBsbScene/RPBsbLytResult.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSystem.h>

// NOTE: Name unknown. Mounts a file of the archive in the accessor.
extern "C" void RPUtlLayoutSimpleBaseMountArchive(
    EGG::Archive* pArchive, const char* pName, RPSysLytResAccessor* pAccessor);

// Every pane of the layout
static const char* const sPaneNames[] = {
    "T_results_00",
    "T_results_01",
    "T_bblResu_00",
    "T_fDe_00",
    "T_fNu_00",
    "T_bblResu_01",
    "T_nR1_00",
    "T_uR1_00",
};

RPBsbLytResult::RPBsbLytResult() : mIsPlaying(FALSE) {}

RPBsbLytResult::~RPBsbLytResult() {}

bool RPBsbLytResult::IsFinished() const {
    if (mpAnmMc->isFinished() && mpAnmPa->isFinished() &&
        mpAnmVi->isFinished() && mpAnm->isFinished()) {
        return true;
    }

    return false;
}

void RPBsbLytResult::Load(EGG::Archive* pArchive) {
    RPUtlLayoutSimpleBaseMountArchive(pArchive, "results.arc", mpAccessor);

    mpLytWin = RPSysLayout::create(NULL, mpAccessor, "resultsW_00.brlyt");
    mpAnmMc = mpLytWin->createAnmObj(NULL, mpAccessor, "resultsW_00.brlmc");
    mpAnmPa = mpLytWin->createAnmObj(NULL, mpAccessor, "resultsW_00.brlpa");
    mpAnmVi = mpLytWin->createAnmObj(NULL, mpAccessor, "resultsW_00.brlvi");
    mpAnmMc->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);
    mpAnmPa->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);
    mpAnmVi->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);
    mpLytWin->bindAnmObj(mpAnmMc);
    mpLytWin->bindAnmObj(mpAnmPa);
    mpLytWin->bindAnmObj(mpAnmVi);

    mpLyt = RPSysLayout::create(NULL, mpAccessor, "results_00.brlyt");
    mpAnm = mpLyt->createAnmObj(NULL, mpAccessor, "results_00.brlmc");
    mpAnm->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);
    mpLyt->bindAnmObj(mpAnm);
}

void RPBsbLytResult::Reset() {
    mIsPlaying = FALSE;
    Stop();

    mpAnmMc->setFrame(0.0f);
    mpAnmPa->setFrame(0.0f);
    mpAnmVi->setFrame(0.0f);
    mpAnm->setFrame(0.0f);

    mpLytWin->calc();
    mpLyt->calc();

    mpAnmMc->setFrame(0.0f);
    mpAnmPa->setFrame(0.0f);
    mpAnmVi->setFrame(0.0f);
    mpAnm->setFrame(0.0f);
    mpAnmMc->setRate(1.0f);
    mpAnmPa->setRate(1.0f);
    mpAnmVi->setRate(1.0f);
    mpAnm->setRate(1.0f);
}

void RPBsbLytResult::Calc() {
    int rate = RPSysSystem::GetInstance()->getFrameRate();
    mpAnmMc->setRate(rate);
    mpAnmPa->setRate(rate);
    mpAnmVi->setRate(rate);
    mpAnm->setRate(rate);

    mpLytWin->calc();
    mpLyt->calc();
}

void RPBsbLytResult::Draw() {
    if (mIsPlaying) {
        mpLytWin->draw();
        mpLyt->draw();
    }
}

void RPBsbLytResult::Play() {
    if (!mIsPlaying) {
        Reset();
        mpAnmMc->play();
        mpAnmPa->play();
        mpAnmVi->play();
        mpAnm->play();
        mIsPlaying = TRUE;
    }
}

void RPBsbLytResult::Stop() {
    mpAnmMc->stop();
    mpAnmPa->stop();
    mpAnmVi->stop();
    mpAnm->stop();
    mIsPlaying = FALSE;
}

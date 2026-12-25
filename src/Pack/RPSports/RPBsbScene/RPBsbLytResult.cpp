#include <Pack/RPSports/RPBsbScene/RPBsbLytResult.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSystem.h>

// NOTE: Name unknown. Mounts a file of the archive in the accessor.
extern "C" void RPUtlLayoutSimpleBaseMountArchive(
    EGG::Archive* pArchive, const char* pName, RPSysLytResAccessor* pAccessor);

// Text boxes of the two layouts. Nothing uses the list.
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

/**
 * @brief Checks whether all animations are at their end
 */
bool RPBsbLytResult::IsFinished() const {
    if (mpAnmMc->isFinished() && mpAnmPa->isFinished() &&
        mpAnmVi->isFinished() && mpAnm->isFinished()) {
        return true;
    }

    return false;
}

/**
 * @brief Loads the two layouts and their animations
 *
 * @param pArchive Archive that has results.arc in it
 */
void RPBsbLytResult::Load(EGG::Archive* pArchive) {
    RPUtlLayoutSimpleBaseMountArchive(pArchive, "results.arc", mpAccessor);

    mpLytWindow = RPSysLayout::create(NULL, mpAccessor, "resultsW_00.brlyt");
    mpAnmMc = mpLytWindow->createAnmObj(NULL, mpAccessor, "resultsW_00.brlmc");
    mpAnmPa = mpLytWindow->createAnmObj(NULL, mpAccessor, "resultsW_00.brlpa");
    mpAnmVi = mpLytWindow->createAnmObj(NULL, mpAccessor, "resultsW_00.brlvi");
    mpAnmMc->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);
    mpAnmPa->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);
    mpAnmVi->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);
    mpLytWindow->bindAnmObj(mpAnmMc);
    mpLytWindow->bindAnmObj(mpAnmPa);
    mpLytWindow->bindAnmObj(mpAnmVi);

    mpLyt = RPSysLayout::create(NULL, mpAccessor, "results_00.brlyt");
    mpAnm = mpLyt->createAnmObj(NULL, mpAccessor, "results_00.brlmc");
    mpAnm->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);
    mpLyt->bindAnmObj(mpAnm);
}

/**
 * @brief Hides the layouts and puts the animations on their first frame
 */
void RPBsbLytResult::Reset() {
    mIsPlaying = FALSE;
    Stop();

    mpAnmMc->setFrame(0.0f);
    mpAnmPa->setFrame(0.0f);
    mpAnmVi->setFrame(0.0f);
    mpAnm->setFrame(0.0f);

    mpLytWindow->calc();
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

/**
 * @brief Updates the animations and the layouts
 */
void RPBsbLytResult::Calc() {
    int rate = RPSysSystem::GetInstance()->getFrameRate();
    mpAnmMc->setRate(rate);
    mpAnmPa->setRate(rate);
    mpAnmVi->setRate(rate);
    mpAnm->setRate(rate);

    mpLytWindow->calc();
    mpLyt->calc();
}

/**
 * @brief Draws the layouts, from Play until Stop
 */
void RPBsbLytResult::Draw() {
    if (mIsPlaying) {
        mpLytWindow->draw();
        mpLyt->draw();
    }
}

/**
 * @brief Shows the layouts and plays the animations from the start
 */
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

/**
 * @brief Hides the layouts and stops the animations
 */
void RPBsbLytResult::Stop() {
    mpAnmMc->stop();
    mpAnmPa->stop();
    mpAnmVi->stop();
    mpAnm->stop();
    mIsPlaying = FALSE;
}

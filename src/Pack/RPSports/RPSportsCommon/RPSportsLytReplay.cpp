#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytReplay.h>
#include <Pack/RPSystem/RPSysResourceManager.h>

// MWCC emits this file's functions in reverse source order, so the
// definitions run from the highest address down.

/**
 * @brief Constructor
 */
RPSportsLytReplay::RPSportsLytReplay() : mpLayout(NULL) {}

/**
 * @brief Loads the layout from replay.arc
 *
 * @param pArchive Archive holding replay.arc
 * @param pMessage Message data for the caption
 */
void RPSportsLytReplay::Init(EGG::Archive* pArchive, RPSysMessage* pMessage) {
    RPSysLytResAccessor* pAccessor = RPSysLytResAccessor::create(NULL);
    pAccessor->mountArchive(RPSysResourceManager::GetFileFromArchive(
        pArchive, "replay.arc", NULL));

    mpLayout = RPSysLayout::create(NULL, pAccessor, "replay_00.brlyt");
    mpBlinkAnm =
        mpLayout->createAnmObj(NULL, pAccessor, "replay_00_blink_00.brlan");

    mpLayout->findTextBox("T_replay_00")->setMessage(pMessage, 26060, 0);
}

/**
 * @brief Hides the caption and restarts its animation
 */
void RPSportsLytReplay::Reset() {
    mpLayout->reset();
    mpLayout->unbindAllAnmObj();
    mpLayout->bindAnmObj(mpBlinkAnm);
    mpBlinkAnm->play();

    mIsVisible = false;
}

/**
 * @brief Updates the animation if the caption is shown
 */
void RPSportsLytReplay::Calc() {
    if (mIsVisible) {
        mpLayout->calc();
    }
}

/**
 * @brief Draws the caption if it is shown
 */
void RPSportsLytReplay::Draw() {
    if (mIsVisible) {
        mpLayout->draw();
    }
}

/**
 * @brief Shows the caption
 */
void RPSportsLytReplay::Show() {
    mIsVisible = true;
}

/**
 * @brief Hides the caption
 */
void RPSportsLytReplay::Hide() {
    mIsVisible = false;
}

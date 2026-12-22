#include <Pack/RPAudio.h>
#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytGameStart.h>
#include <Pack/RPSystem/RPSysResourceManager.h>

#include <egg/core.h>
#include <nw4r/lyt.h>

// MWCC emits this file's functions in reverse source order, so the
// definitions run from the highest address down.

/**
 * @brief Constructor
 */
RPSportsLytGameStart::RPSportsLytGameStart() {}

/**
 * @brief Loads the layout from spGameStart.arc
 *
 * @param pArchive Archive holding spGameStart.arc
 * @param pMessage Message data for the caption
 */
void RPSportsLytGameStart::Init(EGG::Archive* pArchive,
                                RPSysMessage* pMessage) {
    mpMessage = pMessage;

    RPSysLytResAccessor* pAccessor = RPSysLytResAccessor::create(NULL);
    pAccessor->mountArchive(RPSysResourceManager::GetFileFromArchive(
        pArchive, "spGameStart.arc", NULL));

    mpLayout = RPSysLayout::create(NULL, pAccessor, "spGameStart_00.brlyt");
    mpAnm = mpLayout->createAnmObj(NULL, pAccessor,
                                   "spGameStart_00_inoutText_00.brlan");
    mpTextPane = mpLayout->findPane("N_tex_00");

    const char* names[TEXT_MAX] = {"T_game_00", "T_game_01", "T_game_02",
                                   "T_game_03"};

    for (int i = TEXT_MAX - 1; i >= 0; i--) {
        mpTextBoxes[i] = mpLayout->findTextBox(names[i]);
    }
}

/**
 * @brief Hides the caption
 */
void RPSportsLytGameStart::Reset() {
    mpLayout->unbindAllAnmObj();
    mIsPlaying = false;
    mBgmTimer = 0;
}

/**
 * @brief Updates the animation and starts the delayed music
 */
void RPSportsLytGameStart::Calc() {
    if (mIsPlaying) {
        mpLayout->calc();

        if (mpAnm->isFinished()) {
            mIsPlaying = false;
        }

        if (mBgmTimer > 0) {
            mBgmTimer--;

            if (mBgmTimer == 0) {
                RP_GET_INSTANCE(RPSndAudioMgr)->startStreamOnce(mBgmID);
            }
        }
    }
}

/**
 * @brief Draws the caption if it is shown
 */
void RPSportsLytGameStart::Draw() {
    if (mIsPlaying) {
        mpLayout->draw();
    }
}

/**
 * @brief Sets the caption's text and starts its animation
 *
 * @param idx Message index
 */
inline void RPSportsLytGameStart::Play(u32 idx) {
    mpTextBoxes[0]->setMessage(mpMessage, 29010, idx);
    mpTextBoxes[1]->setMessage(mpMessage, 29010, idx);
    mpTextBoxes[2]->setMessage(mpMessage, 29010, idx);
    mpTextBoxes[3]->setMessage(mpMessage, 29010, idx);

    mpLayout->unbindAllAnmObj();
    RPSysLayout::bindAnmObjToPane(mpAnm, mpTextPane);
    mpAnm->play();

    mIsPlaying = true;
}

/**
 * @brief Plays the start caption
 */
void RPSportsLytGameStart::Start() {
    Play(EMessage_Start);
    RP_GET_INSTANCE(RPSndAudioMgr)
        ->startSystemSe("SE_TR_Common_Sports_Game_Start");
}

/**
 * @brief Plays the start caption and starts music after a delay
 *
 * @param bgmID Sound ID of the music
 */
void RPSportsLytGameStart::Start(u32 bgmID) {
    mBgmID = bgmID;
    mBgmTimer = 90;

    Play(EMessage_Start);
    RP_GET_INSTANCE(RPSndAudioMgr)
        ->startSystemSe("SE_TR_Common_Sports_Game_Start");
}

/**
 * @brief Plays the finish caption
 */
void RPSportsLytGameStart::End() {
    Play(EMessage_End);
    RP_GET_INSTANCE(RPSndAudioMgr)
        ->startSystemSe("SE_TR_Common_Sports_Game_End");
}

/**
 * @brief Tests whether a caption is shown
 */
int RPSportsLytGameStart::IsPlaying() const {
    return mIsPlaying;
}

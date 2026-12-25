#include <Pack/RPSports/RPTnsScene/RPTnsLytText.h>

#include <Pack/RPAudio/archive/rp_Tns_sound.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPSystem.h>
#include <Pack/RPUtility/RPUtlGameResourceMgr.h>

//! Message group with the captions
static const u32 MESSAGE_GROUP = 0x5295;

RPTnsLytText::~RPTnsLytText() {}

RPTnsLytText::RPTnsLytText() : mFlags(0) {}

/**
 * @brief Creates the layout and finds its animations and panes
 */
void RPTnsLytText::OnLoadResource() {
    RPSysLytResAccessor* pAccessor = RPSysLytResAccessor::create(NULL);
    pAccessor->mountArchive(RPSysResourceManager::GetFileFromArchive(
        RPUtlGameResourceMgr::instance()->GetArchive(
            RPUtlGameResourceMgr::EArchive_GameLocal),
        "tennis.arc"));

    mpLayout = RPSysLayout::create(NULL, pAccessor, "tennisText_00.brlyt");

    const char* const anmNames[EAnm_Max] = {"tennisText_00_in_00.brlan",
                                            "tennisText_00_out_00.brlan"};
    int i = EAnm_Max - 1;
    do {
        mpAnms[i] = mpLayout->createAnmObj(NULL, pAccessor, anmNames[i]);
    } while (--i >= 0);

    const char* const paneNames[EPane_Max] = {"N_textRoot_00", "N_textOnly_00",
                                              "N_textIcon_00"};
    i = EPane_Max - 1;
    do {
        mpPanes[i] = mpLayout->findPane(paneNames[i]);
    } while (--i >= 0);

    const char* const textNames[TEXT_BOX_MAX] = {"T_text_00", "T_text_01"};
    i = TEXT_BOX_MAX - 1;
    do {
        mpTexts[i] = mpLayout->findTextBox(textNames[i]);
    } while (--i >= 0);
}

/**
 * @brief Hides the layout and rewinds the in animation
 */
void RPTnsLytText::OnReset() {
    mFlags = EFlag_Finished;
    mTimer = SHOW_FRAMES;

    StartAnm(EAnm_In, EPane_Root);
    mpAnms[EAnm_In]->stop();
}

/**
 * @brief Updates the in/out animation, and hides the caption after a while
 * @details The timer runs only after the in animation has finished.
 */
void RPTnsLytText::OnUpdate() {
    if (mFlags & EFlag_Show) {
        if (!(mFlags & EFlag_Open)) {
            mFlags |= EFlag_Open;
            mFlags &= ~EFlag_Finished;
            mTimer = SHOW_FRAMES;
            StartAnm(EAnm_In, EPane_Root);
        } else if (mpAnms[EAnm_In]->isFinished()) {
            mFlags |= EFlag_Finished;

            if (--mTimer < 0) {
                Hide();
            }
        } else {
            mFlags &= ~EFlag_Finished;
        }
    } else {
        if (IsClosed()) {
            return;
        }

        if (mFlags & EFlag_Open) {
            mFlags &= ~(EFlag_Open | EFlag_Finished);
            StartAnm(EAnm_Out, EPane_Root);
        } else if (mpAnms[EAnm_Out]->isFinished()) {
            mFlags |= EFlag_Finished;
        } else {
            mFlags &= ~EFlag_Finished;
        }
    }

    mpLayout->calc();
}

/**
 * @brief Draws the caption, unless it is fully hidden
 */
void RPTnsLytText::OnDraw() {
    if (!IsClosed()) {
        mpLayout->draw();
    }
}

/**
 * @brief Shows a caption, and announces it with a voice
 * @details A deuce has no voice here. If a caption is still open, only its text
 * changes and its timer goes on.
 */
void RPTnsLytText::Show(EText text) {
    u32 group;
    u32 index;

    switch (text) {
    case EText_Deuce: {
        group = MESSAGE_GROUP;
        index = 0;
        break;
    }

    case EText_GamePoint: {
        group = MESSAGE_GROUP;
        index = 1;
        RPSndAudioMgr::GetInstance()->startSystemSe(VOICE_TR_GamePoint);
        break;
    }

    case EText_BreakPoint: {
        group = MESSAGE_GROUP;
        index = 2;
        RPSndAudioMgr::GetInstance()->startSystemSe(VOICE_TR_BreakPoint);
        break;
    }

    case EText_MatchPoint: {
        group = MESSAGE_GROUP;
        index = 3;
        RPSndAudioMgr::GetInstance()->startSystemSe(VOICE_TR_MatchPoint);
        break;
    }
    }

    RPSysMessage* pMessage = RPTnsMain::GetInstance()->GetMessage();
    mpTexts[0]->setMessage(pMessage, group, index);
    mpTexts[1]->setMessage(pMessage, group, index);

    mpPanes[EPane_TextOnly]->SetVisible(true);
    mpPanes[EPane_TextIcon]->SetVisible(false);

    mFlags |= EFlag_Show;
}

/**
 * @brief Makes the next update start the out animation
 */
void RPTnsLytText::Hide() {
    mFlags &= ~EFlag_Show;
}

/**
 * @brief Tests whether the caption is fully hidden
 */
bool RPTnsLytText::IsClosed() {
    return !(mFlags & EFlag_Open) && (mFlags & EFlag_Finished);
}

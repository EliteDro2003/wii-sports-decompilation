#include <Pack/RPSports/RPTnsScene/RPTnsLytText.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPSystem.h>
#include <Pack/RPUtility/RPUtlGameResourceMgr.h>

// TODO: use RPTnsMain.h
struct RPTnsMainView {
    u8 unk0[0x34];
    RPSysMessage* mpMessage; // at 0x34

    RPSysMessage* GetMessage() const {
        return mpMessage;
    }
};
extern "C" RPTnsMainView* lbl_804BF768;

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

void RPTnsLytText::OnDraw() {
    if (!IsClosed()) {
        mpLayout->draw();
    }
}

void RPTnsLytText::Show(EText text) {
    u32 group;
    u32 index;

    switch (text) {
    case EText_0: {
        group = 0x5295;
        index = 0;
        break;
    }

    case EText_1: {
        group = 0x5295;
        index = 1;
        RPSndAudioMgr::GetInstance()->startSystemSe(0x61);
        break;
    }

    case EText_2: {
        group = 0x5295;
        index = 2;
        RPSndAudioMgr::GetInstance()->startSystemSe(0x60);
        break;
    }

    case EText_3: {
        group = 0x5295;
        index = 3;
        RPSndAudioMgr::GetInstance()->startSystemSe(0x62);
        break;
    }
    }

    RPSysMessage* pMessage = lbl_804BF768->GetMessage();
    mpTexts[0]->setMessage(pMessage, group, index);
    mpTexts[1]->setMessage(pMessage, group, index);

    mpPanes[EPane_TextOnly]->SetVisible(true);
    mpPanes[EPane_TextIcon]->SetVisible(false);

    mFlags |= EFlag_Show;
}

void RPTnsLytText::Hide() {
    mFlags &= ~EFlag_Show;
}

bool RPTnsLytText::IsClosed() {
    return !(mFlags & EFlag_Open) && (mFlags & EFlag_Finished);
}

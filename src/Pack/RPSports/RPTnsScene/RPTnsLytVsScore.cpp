#include <Pack/RPSports/RPTnsScene/RPTnsLytVsScore.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPGraphics/RPGrpRenderer.h>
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

RPTnsLytVsScore::~RPTnsLytVsScore() {}

RPTnsLytVsScore::RPTnsLytVsScore() : mFlags(0) {
    int i = PLAYER_MAX - 1;
    do {
        mpIcons[i] = NULL;
    } while (--i >= 0);
}

/**
 * @brief Creates the layout and finds its animations and panes
 */
void RPTnsLytVsScore::OnLoadResource() {
    RPSysLytResAccessor* pAccessor = RPSysLytResAccessor::create(NULL);
    pAccessor->mountArchive(RPSysResourceManager::GetFileFromArchive(
        RPUtlGameResourceMgr::instance()->GetArchive(
            RPUtlGameResourceMgr::EArchive_GameLocal),
        "vsScoreServer.arc"));

    mpLayout = RPSysLayout::create(NULL, pAccessor, "vsScoreServer_00.brlyt");

    const char* const anmNames[EAnm_Max] = {"vsScoreServer_00_blink_00.brlan",
                                            "vsScoreServer_00_blink_01.brlan"};
    int i = EAnm_Max - 1;
    do {
        mpAnms[i] = mpLayout->createAnmObj(NULL, pAccessor, anmNames[i]);
    } while (--i >= 0);

    const char* const paneNames[EPane_Max] = {
        "W_vsWindow_00",    "N_playerIconL_01", "N_playerIconR_01",
        "N_playerIconL_00", "N_playerIconR_00", "T_scoreL_00",
        "T_scoreR_00",      "T_scoreVsBar_00",  "T_scoreLR_00"};
    i = EPane_Max - 1;
    do {
        mpPanes[i] = mpLayout->findPane(paneNames[i]);
    } while (--i >= 0);

    const char* const textNames[EText_Max] = {
        "T_scoreL_00", "T_scoreR_00", "T_scoreVsBar_00", "T_scoreLR_00"};
    i = EText_Max - 1;
    do {
        mpTexts[i] = mpLayout->findTextBox(textNames[i]);
    } while (--i >= 0);
}

/**
 * @brief Hides the layout and clears the score
 */
void RPTnsLytVsScore::OnReset() {
    mFlags = EFlag_Finished;
    mpLayout->startDynAnmOut(0);

    mScores[ESide_Left] = EScore_0;
    mScores[ESide_Right] = EScore_0;
    mLastScores[ESide_Left] = EScore_None;
    mLastScores[ESide_Right] = EScore_None;

    mpLayout->unbindAllAnmObj();
    UpdateScore();

    BindAnm(EAnm_ScoreIn, EPane_ScoreBar);
    BindAnm(EAnm_ScoreIn, EPane_ScoreL);
    BindAnm(EAnm_ScoreIn, EPane_ScoreR);
    mpAnms[EAnm_ScoreIn]->playFromEnd();
}

/**
 * @brief Updates the in/out animation and the change of the score
 */
void RPTnsLytVsScore::OnUpdate() {
    if (mFlags & EFlag_Show) {
        if (!(mFlags & EFlag_Open)) {
            mFlags |= EFlag_Open;
            mFlags &= ~EFlag_Finished;
            mpLayout->startDynAnmIn(0);
        } else if (mpLayout->isFinishedDynAnmIn()) {
            mFlags |= EFlag_Finished;
        } else {
            mFlags &= ~EFlag_Finished;
        }
    } else {
        if (IsClosed()) {
            return;
        }

        if (mFlags & EFlag_Open) {
            mFlags &= ~(EFlag_Open | EFlag_Finished);
            mpLayout->startDynAnmOut(0);
        } else if (mpLayout->isFinishedDynAnmOut()) {
            mFlags |= EFlag_Finished;
        } else {
            mFlags &= ~EFlag_Finished;
        }
    }

    if ((mFlags & EFlag_ScoreOut) && mpAnms[EAnm_ScoreOut]->isFinished()) {
        UpdateScore();
        mFlags &= ~EFlag_ScoreOut;
        RPSndAudioMgr::GetInstance()->startSystemSe(0x27);
    }

    if ((mFlags & EFlag_ScoreIn) && mpAnms[EAnm_ScoreIn]->isFinished()) {
        mFlags |= EFlag_ScoreEnd;
        mFlags &= ~EFlag_ScoreIn;
    }

    mpLayout->calc();
}

void RPTnsLytVsScore::UpdateScore() {
    struct Message {
        u32 group;
        u32 index;
    };

    RPSysMessage* pMessage = lbl_804BF768->GetMessage();

    const Message messages[] = {
        {0x528A, 0}, // EScore_0
        {0x528A, 1}, // EScore_15
        {0x528A, 2}, // EScore_30
        {0x528A, 3}, // EScore_40
        {0x528A, 4}, // EScore_Game
        {0x528B, 0}, // Bar between the scores
        {0x528C, 0}, // Both sides at 40
        {0x528C, 1}, // Advantage
    };

    BOOL isBoth = FALSE;

    if (mScores[ESide_Left] == EScore_40 && mScores[ESide_Right] == EScore_40) {
        isBoth = TRUE;
        mpTexts[EText_ScoreBoth]->setMessage(pMessage, messages[6].group,
                                             messages[6].index);
        BindAnm(EAnm_ScoreIn, EPane_ScoreBoth);
    } else if ((mScores[ESide_Left] == EScore_Advantage) |
               (mScores[ESide_Right] == EScore_Advantage)) {
        isBoth = TRUE;
        mpTexts[EText_ScoreBoth]->setMessage(pMessage, messages[7].group,
                                             messages[7].index);
        BindAnm(EAnm_ScoreIn, EPane_ScoreBoth);
    } else {
        const Message& rLeft = messages[mScores[ESide_Left]];
        mpTexts[EText_ScoreL]->setMessage(pMessage, rLeft.group, rLeft.index);
        const Message& rRight = messages[mScores[ESide_Right]];
        mpTexts[EText_ScoreR]->setMessage(pMessage, rRight.group, rRight.index);
        mpTexts[EText_ScoreBar]->setMessage(pMessage, messages[5].group,
                                            messages[5].index);

        if (mScores[ESide_Left] != mLastScores[ESide_Left] &&
            mScores[ESide_Left] != EScore_0) {
            BindAnm(EAnm_ScoreIn, EPane_ScoreL);
        }

        if (mScores[ESide_Right] != mLastScores[ESide_Right] &&
            mScores[ESide_Right] != EScore_0) {
            BindAnm(EAnm_ScoreIn, EPane_ScoreR);
        }
    }

    BOOL isSplit = !isBoth;
    mpPanes[EPane_ScoreL]->SetVisible(isSplit);
    mpPanes[EPane_ScoreR]->SetVisible(isSplit);
    mpPanes[EPane_ScoreBar]->SetVisible(isSplit);
    mpPanes[EPane_ScoreBoth]->SetVisible(isBoth);

    mLastScores[ESide_Left] = mScores[ESide_Left];
    mLastScores[ESide_Right] = mScores[ESide_Right];

    mpAnms[EAnm_ScoreIn]->play();
    mFlags |= EFlag_ScoreIn;
}

/**
 * @brief Draws the layout and the icons of the players
 */
void RPTnsLytVsScore::OnDraw() {
    if (IsClosed()) {
        return;
    }

    mpLayout->draw();

    int i = PLAYER_MAX - 1;
    do {
        RPSysLayout::drawKokeshiIcon(RPGrpRenderer::GetCurrentScreen(),
                                     mpPanes[EPane_Icon0 + i], mpIcons[i]);
    } while (--i >= 0);

    RPGrpRenderer::BeginDraw2D();
}

void RPTnsLytVsScore::Show() {
    mFlags |= EFlag_Show;
}

void RPTnsLytVsScore::Hide() {
    mFlags &= ~EFlag_Show;
}

void RPTnsLytVsScore::SetScore(int side, s32 score) {
    mScores[side] = score;
}

void RPTnsLytVsScore::StartChange() {
    mpAnms[EAnm_ScoreOut]->play();

    mFlags |= EFlag_ScoreOut;
    mFlags &= ~(EFlag_ScoreIn | EFlag_ScoreEnd);

    mpLayout->unbindAllAnmObj();

    if (mScores[ESide_Left] == EScore_40 && mScores[ESide_Right] == EScore_40) {
        BindAnm(EAnm_ScoreOut, EPane_ScoreL);
        BindAnm(EAnm_ScoreOut, EPane_ScoreR);
        BindAnm(EAnm_ScoreOut, EPane_ScoreBar);
    } else if ((mScores[ESide_Left] == EScore_Advantage) |
               (mScores[ESide_Right] == EScore_Advantage)) {
        BindAnm(EAnm_ScoreOut, EPane_ScoreL);
        BindAnm(EAnm_ScoreOut, EPane_ScoreR);
        BindAnm(EAnm_ScoreOut, EPane_ScoreBar);
    } else if (mLastScores[ESide_Left] == EScore_40 &&
               mLastScores[ESide_Right] == EScore_40) {
        BindAnm(EAnm_ScoreOut, EPane_ScoreBoth);
    } else if (mLastScores[ESide_Left] != mScores[ESide_Left]) {
        BindAnm(EAnm_ScoreOut, EPane_ScoreL);
    } else {
        BindAnm(EAnm_ScoreOut, EPane_ScoreR);
    }
}

void RPTnsLytVsScore::ClearScore() {
    mScores[ESide_Left] = EScore_0;
    mScores[ESide_Right] = EScore_0;
    UpdateScore();
}

void RPTnsLytVsScore::SetIcon(int player, RPSysKokeshiIcon* pIcon) {
    mpIcons[player] = pIcon;
}

#include <Pack/RPSports/RPTnsScene/RPTnsLytVsScore.h>

#include <Pack/RPAudio/archive/rp_Tns_sound.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPGraphics/RPGrpRenderer.h>
#include <Pack/RPSystem.h>
#include <Pack/RPUtility/RPUtlGameResourceMgr.h>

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
 * @details The change of the score waits while the layout is fully hidden.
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

    // The old score has stopped blinking: write the new one
    if ((mFlags & EFlag_ScoreBlink) && mpAnms[EAnm_ScoreBlink]->isFinished()) {
        UpdateScore();
        mFlags &= ~EFlag_ScoreBlink;
        RPSndAudioMgr::GetInstance()->startSystemSe(SE_TR_ScoreDispChange);
    }

    if ((mFlags & EFlag_ScoreIn) && mpAnms[EAnm_ScoreIn]->isFinished()) {
        mFlags |= EFlag_ScoreEnd;
        mFlags &= ~EFlag_ScoreIn;
    }

    mpLayout->calc();
}

/**
 * @brief Writes the current score, and starts the animation of the new text
 * @details A deuce and the end of a game show one text for both sides.
 * Otherwise only a side whose score has changed is animated, but not when it is
 * 0.
 */
void RPTnsLytVsScore::UpdateScore() {
    struct Message {
        u32 group;
        u32 index;
    };

    // Index in the messages. The first ones are the values of EScore
    enum { EMessage_Bar = EScore_Game, EMessage_Deuce, EMessage_Game };

    RPSysMessage* pMessage = RPTnsMain::GetInstance()->GetMessage();

    const Message messages[] = {
        {0x528A, 0}, // EScore_0
        {0x528A, 1}, // EScore_15
        {0x528A, 2}, // EScore_30
        {0x528A, 3}, // EScore_40
        {0x528A, 4}, // EScore_Advantage
        {0x528B, 0}, // EMessage_Bar
        {0x528C, 0}, // EMessage_Deuce
        {0x528C, 1}, // EMessage_Game
    };

    BOOL isBoth = FALSE;

    if (mScores[ESide_Left] == EScore_40 && mScores[ESide_Right] == EScore_40) {
        isBoth = TRUE;
        mpTexts[EText_ScoreBoth]->setMessage(pMessage,
                                             messages[EMessage_Deuce].group,
                                             messages[EMessage_Deuce].index);
        BindAnm(EAnm_ScoreIn, EPane_ScoreBoth);
    } else if ((mScores[ESide_Left] == EScore_Game) |
               (mScores[ESide_Right] == EScore_Game)) {
        isBoth = TRUE;
        mpTexts[EText_ScoreBoth]->setMessage(pMessage,
                                             messages[EMessage_Game].group,
                                             messages[EMessage_Game].index);
        BindAnm(EAnm_ScoreIn, EPane_ScoreBoth);
    } else {
        const Message& rLeft = messages[mScores[ESide_Left]];
        mpTexts[EText_ScoreL]->setMessage(pMessage, rLeft.group, rLeft.index);
        const Message& rRight = messages[mScores[ESide_Right]];
        mpTexts[EText_ScoreR]->setMessage(pMessage, rRight.group, rRight.index);
        mpTexts[EText_ScoreBar]->setMessage(pMessage,
                                            messages[EMessage_Bar].group,
                                            messages[EMessage_Bar].index);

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

/**
 * @brief Makes the next update start the in animation
 */
void RPTnsLytVsScore::Show() {
    mFlags |= EFlag_Show;
}

/**
 * @brief Makes the next update start the out animation
 */
void RPTnsLytVsScore::Hide() {
    mFlags &= ~EFlag_Show;
}

/**
 * @brief Sets the score of one side. The text changes at the next UpdateScore
 *
 * @param side Side, see ESide
 * @param score Score, see EScore
 */
void RPTnsLytVsScore::SetScore(int side, s32 score) {
    mScores[side] = score;
}

/**
 * @brief Starts the change from the old score to the one of SetScore
 * @details The part of the old text that will change blinks: all of it before a
 * deuce, after a deuce and at the end of a game, otherwise the score of the
 * team that got the point. After a fault no score has changed, and the right
 * one blinks, or in a deuce only panes that are not visible.
 */
void RPTnsLytVsScore::StartChange() {
    mpAnms[EAnm_ScoreBlink]->play();

    mFlags |= EFlag_ScoreBlink;
    mFlags &= ~(EFlag_ScoreIn | EFlag_ScoreEnd);

    mpLayout->unbindAllAnmObj();

    if (mScores[ESide_Left] == EScore_40 && mScores[ESide_Right] == EScore_40) {
        BindAnm(EAnm_ScoreBlink, EPane_ScoreL);
        BindAnm(EAnm_ScoreBlink, EPane_ScoreR);
        BindAnm(EAnm_ScoreBlink, EPane_ScoreBar);
    } else if ((mScores[ESide_Left] == EScore_Game) |
               (mScores[ESide_Right] == EScore_Game)) {
        BindAnm(EAnm_ScoreBlink, EPane_ScoreL);
        BindAnm(EAnm_ScoreBlink, EPane_ScoreR);
        BindAnm(EAnm_ScoreBlink, EPane_ScoreBar);
    } else if (mLastScores[ESide_Left] == EScore_40 &&
               mLastScores[ESide_Right] == EScore_40) {
        BindAnm(EAnm_ScoreBlink, EPane_ScoreBoth);
    } else if (mLastScores[ESide_Left] != mScores[ESide_Left]) {
        BindAnm(EAnm_ScoreBlink, EPane_ScoreL);
    } else {
        BindAnm(EAnm_ScoreBlink, EPane_ScoreR);
    }
}

/**
 * @brief Sets the score to 0 - 0, for a new game
 */
void RPTnsLytVsScore::ClearScore() {
    mScores[ESide_Left] = EScore_0;
    mScores[ESide_Right] = EScore_0;
    UpdateScore();
}

void RPTnsLytVsScore::SetIcon(int player, RPSysKokeshiIcon* pIcon) {
    mpIcons[player] = pIcon;
}

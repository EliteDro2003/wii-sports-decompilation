#include <Pack/RPKernel.h>
#include <Pack/RPGraphics.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytBwgGlfScorecard.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsSkipAButton.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsStaticMem.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsBaseScene.h>
#include <RPSports/RPSportsCommon/RPSportsPlayer.h>
#include <RPSports/RPSportsCommon/RPSportsPlayerMgr.h>

#include <egg/gfxe.h>
#include <nw4r/lyt.h>

#include <cstdio>

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

//! Sport of the shared layouts: 0 for Bowling, 1 for Golf. The layout managers
//! set it (RPSportsLytPlayerChange.cpp).
extern "C" s32 gLayoutSport;

extern "C" RPGrpScreen*
RPSportsLytBwgGlfScorecardGetScreen() DECOMP_DONT_INLINE;

// Message groups in sports_message.bmg
static const int MSG_TITLE = 26020;  //!< "Scorecard"
static const int MSG_RECORD = 26021; //!< "Record!"

//! Best total in Golf of a player who has not finished a game on the course yet
static const int GOLF_NO_BEST = 99;

// MATCH: The functions are written in reverse address order (-inline deferred).

RPSportsLytBwgGlfScorecard::~RPSportsLytBwgGlfScorecard() {}

//! X position of mpPlayerRoot by TV mode and number of players - 1
static f32 sPlayerRootX[EGG::Screen::TV_MODE_MAX]
                       [RPSportsLytBwgGlfScorecard::PLAYER_MAX] = {
    {200.0f, 130.0f, 60.0f, 0.0f},
    {143.0f, 96.0f, 49.0f, 0.0f},
};

/**
 * @brief Creates the players' Mii icons
 */
void RPSportsLytBwgGlfScorecard::Configure() {
    for (int i = 0; i < PLAYER_MAX; i++) {
        RPSysKokeshiGenInfo info;
        GXColor color = {0, 0, 0, 0};

        info.SetGenType(RPSysKokeshiManager::cGenType_Player);
        info.SetPlayerNo(i);
        info.SetWidth(80);
        info.SetHeight(80);
        info.SetIconBGType(RFLIconBG_Direct);
        info.SetIconBGColor(color);
        info.SetOverSampling(true);

        mpIcons[i] = new RPSysKokeshiIcon(&info);
    }
}

/**
 * @brief Builds the layout
 *
 * @param pAccessor Layout resource accessor
 * @param pMessage Message resource
 */
void RPSportsLytBwgGlfScorecard::Init(RPSysLytResAccessor* pAccessor,
                                      RPSysMessage* pMessage) {
    mpLayout = RPSysLayout::create(NULL, pAccessor, "BwgGlfScorecard_00.brlyt");
    mpPlayerRoot = mpLayout->findPane("N_playerRoot_00");
    RPSysLytTextBox* pRecordText[2]; // The text and its drop shadow

    for (int i = 0; i < PLAYER_MAX; i++) {
        char name[64];
        Row& row = mRows[i];

        std::sprintf(name, "N_scorecard_%02d", i);
        row.pScorecard = mpLayout->findPane(name);
        std::sprintf(name, "W_playerColor_%02d", i);
        row.pPlayerColor = mpLayout->findWindow(name);
        std::sprintf(name, "N_face_%02d", i);
        row.pFace = mpLayout->findPane(name);
        std::sprintf(name, "T_score_%02d", i);
        row.pScore = mpLayout->findTextBox(name);
        std::sprintf(name, "T_scoreSD_%02d", i);
        row.pScoreSD = mpLayout->findTextBox(name);
        std::sprintf(name, "N_record_%02d", i);
        row.pRecord = mpLayout->findPane(name);

        std::sprintf(name, "T_record_%02d", i);
        pRecordText[0] = mpLayout->findTextBox(name);
        std::sprintf(name, "T_recordSD_%02d", i);
        pRecordText[1] = mpLayout->findTextBox(name);
        pRecordText[0]->setMessage(pMessage, MSG_RECORD, 0, 0);
        pRecordText[1]->setMessage(pMessage, MSG_RECORD, 0, 0);

        std::sprintf(name, "T_ranking_%02d", i);
        row.pRankingText = mpLayout->findTextBox(name);
        std::sprintf(name, "T_rankingSD_%02d", i);
        row.pRankingTextSD = mpLayout->findTextBox(name);
        std::sprintf(name, "N_ranking_%02d", i);
        row.pRanking = mpLayout->findPane(name);
        row.pJumpAnm = mpLayout->createAnmObj(
            NULL, pAccessor, "BwgGlfScorecard_00_jump_00.brlan");

        mpIcons[i]->LoadResource();

        const char* effectNames[PLAYER_MAX] = {
            "Scm_bestscore_blue",
            "Scm_bestscore_red",
            "Scm_bestscore_green",
            "Scm_bestscore_yellow",
        };
        row.pEffect = new RPSysEffect(effectNames[i], mEffectScene, 0);

        std::sprintf(name, "N_rank_%02d", i);
        row.pRank = mpLayout->findPane(name);
        row.pBlinkAnm = mpLayout->createAnmObj(
            NULL, pAccessor, "BwgGlfScorecard_00_blinkIcon_00.brlan");
    }

    mpLayout->findTextBox("T_title_00")->setMessage(pMessage, MSG_TITLE, 0, 0);

    for (int i = 0; i < ROOT_MAX; i++) {
        mpInAnm[i] = mpLayout->createAnmObj(NULL, pAccessor,
                                            "BwgGlfScorecard_00_in_00.brlan");
        mpOutAnm[i] = mpLayout->createAnmObj(NULL, pAccessor,
                                             "BwgGlfScorecard_00_out_00.brlan");
    }

    mpRootPanes[0] = mpLayout->findPane("N_ABuPoAd_00");
    mpRootPanes[1] = mpLayout->findPane("N_titleRoot_00");
    mpRootPanes[2] = mpLayout->findPane("N_playerRoot_00");
}

/**
 * @brief Hides the layout
 */
void RPSportsLytBwgGlfScorecard::Reset() {
    mpLayout->reset();
    mpLayout->unbindAllAnmObj();
    RPSportsBaseScene::GetInstance()->GetSkipAButton()->Reset();
    mState = EState_Closed;
}

static inline s32 GetPlayerNum(const RPSportsLayoutArg* pArg) {
    return pArg->playerNum;
}

/**
 * @brief Updates the state, sorts the players and fills in the rows
 *
 * @param pArg State of the game
 */
void RPSportsLytBwgGlfScorecard::Calc(const RPSportsLayoutArg* pArg) {
    // Bowling skips the start of the in and out animations
    u16 frame = gLayoutSport == 0 ? 8 : 0;
    bool opened = false;

    // Open the scorecard and the A button prompt
    if (mState == EState_Closed && mIsOpen) {
        mState = EState_In;
        mpLayout->unbindAllAnmObj();

        for (int i = 0; i < PLAYER_MAX; i++) {
            Row& row = mRows[i];
            RPSysLayout::bindAnmObjToPane(row.pJumpAnm, row.pRecord, true);
            row.pJumpAnm->play();

            RPSysLayout::bindAnmObjToPane(row.pBlinkAnm, row.pRank, true);
            row.pBlinkAnm->play();
        }

        for (int i = 0; i < ROOT_MAX; i++) {
            RPSysLayout::bindAnmObjToPane(mpInAnm[i], mpRootPanes[i], true);
            mpInAnm[i]->play(frame);
        }

        RPSportsSkipAButton* pButton =
            RPSportsBaseScene::GetInstance()->GetSkipAButton();
        pButton->Open(mpLayout->findPane("N_AButton_00"), true, 0.0f, 0.0f);
    }

    if (mState == EState_In && mpInAnm[0]->isFinished()) {
        mState = EState_Wait;
        opened = true;
    }

    // Close when the player presses the A button
    if (mState == EState_Wait) {
        RPSportsBaseScene::GetInstance()->GetSkipAButton()->ClearPlayers();
        RPSportsBaseScene::GetInstance()->GetSkipAButton()->AddPlayer(
            pArg->player);

        if (RPSportsBaseScene::GetInstance()->GetSkipAButton()->IsPressed()) {
            for (int i = 0; i < ROOT_MAX; i++) {
                mpLayout->unbindAnmObj(mpInAnm[i]);
                RPSysLayout::bindAnmObjToPane(mpOutAnm[i], mpRootPanes[i],
                                              true);
                mpOutAnm[i]->play(frame);
            }

            Row* pRows = mRows;
            for (int i = 0; i < PLAYER_MAX; i++) {
                pRows[i].pEffect->fade();
            }

            mState = EState_Out;
        }
    }

    // Bowling does not wait for the end of the out animation
    if (mState == EState_Out &&
        RPSportsBaseScene::GetInstance()->GetSkipAButton()->IsClosed()) {
        if (gLayoutSport == 0 || mpOutAnm[0]->isFinished()) {
            mState = EState_Closed;
        }
    }

    // MATCH: Each loop below binds its own `Row& row = mRows[i]`. One pointer
    // for all loops, or a binding in another place, changes the registers.

    // Show one row per player, and the ranks unless there is only one
    s32 num = GetPlayerNum(pArg);

    for (int i = 0; i < PLAYER_MAX; i++) {
        Row& row = mRows[i];
        if (i < num) {
            row.pScorecard->SetVisible(true);
        } else {
            row.pScorecard->SetVisible(false);
        }
    }

    bool showRanking = num != 1;
    mRows[0].pRanking->SetVisible(showRanking);
    mRows[1].pRanking->SetVisible(showRanking);
    mRows[2].pRanking->SetVisible(showRanking);
    mRows[3].pRanking->SetVisible(showRanking);

    // Sort the players from best to worst. The lower total wins in Golf, the
    // higher one in Bowling
    int order[PLAYER_MAX] = {0, 1, 2, 3};

    for (int pass = 0; pass < 256; pass++) {
        bool swapped = false;

        for (int j = 0; j < num - 1; j++) {
            if ((gLayoutSport == 1 &&
                 pArg->totals[order[j]] > pArg->totals[order[j + 1]]) ||
                (gLayoutSport == 0 &&
                 pArg->totals[order[j]] < pArg->totals[order[j + 1]])) {
                int tmp = order[j];
                order[j] = order[j + 1];
                order[j + 1] = tmp;
                swapped = true;
            }
        }

        if (!swapped) {
            break;
        }
    }

    // Fill in the rows. The rank counts from 0 here
    bool showRecord[PLAYER_MAX];
    int rank = 0;

    for (int i = 0; i < num; i++) {
        int player = order[i];
        wchar_t buf[32];
        Row& row = mRows[i];

        RPSysStringUtility::GetStringHalfSizeNumber(
            pArg->totals[player], buf, 32, gLayoutSport == 1);
        row.pScore->setText(buf, 0);
        row.pScoreSD->setText(buf, 0);

        RPSysStringUtility::GetStringHalfSizeNumber(rank + 1, buf, 32, false);
        row.pRankingText->setText(buf, 0);
        row.pRankingTextSD->setText(buf, 0);

        if (num != 1 && rank == 0) {
            row.pRank->SetVisible(true);
        } else {
            row.pRank->SetVisible(false);
        }

        // Players with the same total share a rank
        if (i < num - 1 &&
            pArg->totals[order[i]] != pArg->totals[order[i + 1]]) {
            rank = i + 1;
        }

        // The first result of a player is no record
        showRecord[i] = pArg->isNewBest[player];
        if (showRecord[i]) {
            RPSportsPlayer* pPlayer =
                RPSportsPlayerMgr::GetInstance()->GetPlayer(player);

            if (gLayoutSport == 0 && pPlayer->GetStandardPlayCount() == 0) {
                showRecord[i] = false;
            }

            if (gLayoutSport == 1 &&
                pPlayer->GetInitGolStandardBest(
                    static_cast<RPSportsPlayerData::ECourse>(
                        RPSportsStaticMem::instance()->GetGolCourse())) ==
                    GOLF_NO_BEST) {
                showRecord[i] = false;
            }
        }

        row.pRecord->SetVisible(showRecord[i]);
        row.pPlayerColor->applyPlayerColor(player, true);
        row.pIcon = mpIcons[player];
    }

    // Place the rows for their number
    int idx = num - 1;
    f32 x =
        sPlayerRootX[EGG::Screen::GetTVMode() != EGG::Screen::TV_MODE_STD]
                    [idx];
    nw4r::math::VEC2 pos(x, mpPlayerRoot->GetTranslate().y);
    mpPlayerRoot->SetTranslate(pos);

    mpLayout->calc();

    // Start the effects of new records when the in animation ends
    for (int i = 0; i < num; i++) {
        if (showRecord[i]) {
            Row& row = mRows[i];
            int player = order[i];

            if (opened) {
                mRows[player].pEffect->forceKill();
                mRows[player].pEffect->create();

                nw4r::math::MTX34 mtx = row.pPlayerColor->GetGlobalMtx();
                nw4r::math::VEC3 effPos(mtx._03, mtx._13, mtx._23);
                mRows[player].pEffect->setPos(effPos);
            }

            mRows[player].pEffect->update();
        }
    }

    mPlayerNum = num;
}

/**
 * @brief Gets the current screen of the renderer
 * @details The name is a guess. Bowling and Boxing layouts use it too.
 */
extern "C" RPGrpScreen* RPSportsLytBwgGlfScorecardGetScreen() {
    return RPGrpRenderer::GetCurrentScreen();
}

/**
 * @brief Draws the layout without the scores, ranks and record marks, and then
 * the Mii icons
 */
void RPSportsLytBwgGlfScorecard::Draw() {
    for (int i = 0; i < mPlayerNum; i++) {
        mRankVisible[i] = mRows[i].pRank->IsVisible();
        mRows[i].pRank->SetVisible(false);
        mRows[i].pScore->SetVisible(false);
        mRows[i].pScoreSD->SetVisible(false);
        mRecordVisible[i] = mRows[i].pRecord->IsVisible();
        mRows[i].pRecord->SetVisible(false);
        mRankingVisible[i] = mRows[i].pRanking->IsVisible();
        mRows[i].pRanking->SetVisible(false);
    }

    mpLayout->draw();

    for (int i = 0; i < mPlayerNum; i++) {
        Row& row = mRows[i];
        GXColor color = {255, 255, 255, row.pFace->GetGlbAlpha()};
        RPSysLayout::drawKokeshiIcon(RPSportsLytBwgGlfScorecardGetScreen(),
                                     row.pFace, row.pIcon, color);
    }
}

/**
 * @brief Draws the panes that Draw hid, over the icons
 */
void RPSportsLytBwgGlfScorecard::DrawFrontView() {
    for (int i = 0; i < mPlayerNum; i++) {
        mRows[i].pRank->SetVisible(mRankVisible[i]);
        mRows[i].pRank->Draw(*mpLayout->getDrawInfo());

        mRows[i].pScore->SetVisible(true);
        mRows[i].pScoreSD->SetVisible(true);
        mRows[i].pScoreSD->Draw(*mpLayout->getDrawInfo());
        mRows[i].pScore->Draw(*mpLayout->getDrawInfo());

        mRows[i].pRecord->SetVisible(mRecordVisible[i]);
        mRows[i].pRecord->Draw(*mpLayout->getDrawInfo());

        mRows[i].pRanking->SetVisible(mRankingVisible[i]);
        mRows[i].pRanking->Draw(*mpLayout->getDrawInfo());
    }
}

/**
 * @brief Tests whether the layout is closed
 */
bool RPSportsLytBwgGlfScorecard::IsClosed() {
    return mState == EState_Closed;
}

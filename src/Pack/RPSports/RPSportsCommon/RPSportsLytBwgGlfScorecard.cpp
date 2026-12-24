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

extern "C" s32 lbl_804BF6E8;

// Out-of-line copy of RPGrpRenderer::GetCurrentScreen (Bowling calls it)
extern "C" RPGrpScreen* fn_801CEFC4() DECOMP_DONT_INLINE;

// Defining the destructor first puts it last in .text, as in the game. The
// constructor is inlined into the Bowling and Golf layout managers.
RPSportsLytBwgGlfScorecard::~RPSportsLytBwgGlfScorecard() {}

//! Horizontal position of the player root by TV mode and player count
f32 lbl_803C1CB0[EGG::Screen::TV_MODE_MAX][4] = {
    {200.0f, 130.0f, 60.0f, 0.0f},
    {143.0f, 96.0f, 49.0f, 0.0f},
};

/**
 * @brief Creates the players' Mii icons
 */
void RPSportsLytBwgGlfScorecard::VF_0x08() {
    for (int i = 0; i < 4; i++) {
        RPSysKokeshiGenInfo info;
        GXColor color = {0, 0, 0, 0};

        info.SetGenType(RPSysKokeshiManager::cGenType_Player);
        info.SetPlayerNo(i);
        info.SetWidth(80);
        info.SetHeight(80);
        info.SetIconBGType((RFLIconBGType)1);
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

    for (int i = 0; i < 4; i++) {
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
        pRecordText[0]->setMessage(pMessage, 0x65A5, 0, 0);
        pRecordText[1]->setMessage(pMessage, 0x65A5, 0, 0);

        std::sprintf(name, "T_ranking_%02d", i);
        row.pRankingText = mpLayout->findTextBox(name);
        std::sprintf(name, "T_rankingSD_%02d", i);
        row.pRankingTextSD = mpLayout->findTextBox(name);
        std::sprintf(name, "N_ranking_%02d", i);
        row.pRanking = mpLayout->findPane(name);
        row.pJumpAnm = mpLayout->createAnmObj(
            NULL, pAccessor, "BwgGlfScorecard_00_jump_00.brlan");

        mpIcons[i]->LoadResource();

        const char* effectNames[4] = {
            "Scm_bestscore_blue",
            "Scm_bestscore_red",
            "Scm_bestscore_green",
            "Scm_bestscore_yellow",
        };
        row.pEffect = new RPSysEffect(effectNames[i], mUnk8, 0);

        std::sprintf(name, "N_rank_%02d", i);
        row.pRank = mpLayout->findPane(name);
        row.pBlinkAnm = mpLayout->createAnmObj(
            NULL, pAccessor, "BwgGlfScorecard_00_blinkIcon_00.brlan");
    }

    mpLayout->findTextBox("T_title_00")->setMessage(pMessage, 0x65A4, 0, 0);

    for (int i = 0; i < 3; i++) {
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

// TODO: One saved-register swap is left. The original keeps pRows in r24
// and the player * 4 temporary (and &mRows[player] in the last loop) in
// r23; this code swaps them. Declaring pRows after opened moves pRows to r22
// and swaps opened with the first loop counter instead.
// On 2026-12-23: the original has, from the top, num r28, the walkers of order,
// pRows[i] and showRecord in r27 to r25, pRows r24, player * 4 r23. An inline getter
// that returns a named local (Row* pRows = mRows; return pRows;) for the second
// pRows moves it to r27, above the three walkers (68 lines); one for the first
// pRows does nothing. No gain either from such getters for &mRows[player],
// mpIcons[player], the total, the player number or order[i], alone or together
// (about 70 forms), or from a search (1,482 single changes, then memory ran short).
/**
 * @brief Sorts the players by score and plays the animations
 */
void RPSportsLytBwgGlfScorecard::Calc(const RPSportsLayoutArg* pArg) {
    u16 frame = lbl_804BF6E8 == 0 ? 8 : 0;
    Row* pRows;
    s32 num;
    bool opened = false;

    if (mState == EState_Closed && mIsOpen) {
        mState = EState_In;
        mpLayout->unbindAllAnmObj();

        for (int i = 0; i < 4; i++) {
            Row& row = mRows[i];
            RPSysLayout::bindAnmObjToPane(row.pJumpAnm, row.pRecord, true);
            row.pJumpAnm->play();

            RPSysLayout::bindAnmObjToPane(row.pBlinkAnm, row.pRank, true);
            row.pBlinkAnm->play();
        }

        for (int i = 0; i < 3; i++) {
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

    if (mState == EState_Wait) {
        RPSportsBaseScene::GetInstance()->GetSkipAButton()->ClearPlayers();
        RPSportsBaseScene::GetInstance()->GetSkipAButton()->AddPlayer(
            pArg->player);

        if (RPSportsBaseScene::GetInstance()->GetSkipAButton()->IsPressed()) {
            for (int i = 0; i < 3; i++) {
                mpLayout->unbindAnmObj(mpInAnm[i]);
                RPSysLayout::bindAnmObjToPane(mpOutAnm[i], mpRootPanes[i],
                                              true);
                mpOutAnm[i]->play(frame);
            }

            pRows = mRows;
            for (int i = 0; i < 4; i++) {
                pRows[i].pEffect->fade();
            }

            mState = EState_Out;
        }
    }

    if (mState == EState_Out &&
        RPSportsBaseScene::GetInstance()->GetSkipAButton()->IsClosed()) {
        if (lbl_804BF6E8 == 0 || mpOutAnm[0]->isFinished()) {
            mState = EState_Closed;
        }
    }

    num = GetPlayerNum(pArg);
    pRows = mRows;

    for (int i = 0; i < 4; i++) {
        if (i < num) {
            pRows[i].pScorecard->SetVisible(true);
        } else {
            pRows[i].pScorecard->SetVisible(false);
        }
    }

    bool showRanking = num != 1;
    mRows[0].pRanking->SetVisible(showRanking);
    mRows[1].pRanking->SetVisible(showRanking);
    mRows[2].pRanking->SetVisible(showRanking);
    mRows[3].pRanking->SetVisible(showRanking);

    int order[4] = {0, 1, 2, 3};

    for (int pass = 0; pass < 256; pass++) {
        bool swapped = false;

        for (int j = 0; j < num - 1; j++) {
            if ((lbl_804BF6E8 == 1 &&
                 pArg->totals[order[j]] > pArg->totals[order[j + 1]]) ||
                (lbl_804BF6E8 == 0 &&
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

    bool showRecord[4];
    int rank = 0;

    for (int i = 0; i < num; i++) {
        int player = order[i];
        wchar_t buf[32];

        RPSysStringUtility::GetStringHalfSizeNumber(
            pArg->totals[player], buf, 32, lbl_804BF6E8 == 1);
        pRows[i].pScore->setText(buf, 0);
        pRows[i].pScoreSD->setText(buf, 0);

        RPSysStringUtility::GetStringHalfSizeNumber(rank + 1, buf, 32, false);
        pRows[i].pRankingText->setText(buf, 0);
        pRows[i].pRankingTextSD->setText(buf, 0);

        if (num != 1 && rank == 0) {
            pRows[i].pRank->SetVisible(true);
        } else {
            pRows[i].pRank->SetVisible(false);
        }

        if (i < num - 1 &&
            pArg->totals[order[i]] != pArg->totals[order[i + 1]]) {
            rank = i + 1;
        }

        showRecord[i] = pArg->flags[player];
        if (showRecord[i]) {
            RPSportsPlayer* pRecord = RPSportsPlayerMgr::GetInstance()->GetPlayer(player);

            if (lbl_804BF6E8 == 0 && pRecord->GetStandardPlayCount() == 0) {
                showRecord[i] = false;
            }

            if (lbl_804BF6E8 == 1 &&
                pRecord->GetInitGolStandardBest(static_cast<RPSportsPlayerData::ECourse>(RPSportsStaticMem::instance()->GetUnkAC())) == 99) {
                showRecord[i] = false;
            }
        }

        pRows[i].pRecord->SetVisible(showRecord[i]);
        pRows[i].pPlayerColor->applyPlayerColor(player, true);
        pRows[i].pIcon = mpIcons[player];
    }

    int idx = num - 1;
    f32 x =
        lbl_803C1CB0[EGG::Screen::GetTVMode() != EGG::Screen::TV_MODE_STD]
                    [idx];
    nw4r::math::VEC2 pos(x, mpPlayerRoot->GetTranslate().y);
    mpPlayerRoot->SetTranslate(pos);

    mpLayout->calc();

    for (int i = 0; i < num; i++) {
        if (showRecord[i]) {
            Row& row = pRows[i];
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

extern "C" RPGrpScreen* fn_801CEFC4() {
    return RPGrpRenderer::GetCurrentScreen();
}

/**
 * @brief Draws the layout without the score and record panes, then the icons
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
        RPSysLayout::drawKokeshiIcon(fn_801CEFC4(), row.pFace, row.pIcon,
                                     color);
    }
}

/**
 * @brief Draws the panes that Draw hid, over the icons
 */
void RPSportsLytBwgGlfScorecard::VF_0x20() {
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

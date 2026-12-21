#include <Pack/RPKernel.h>
#include <Pack/RPGraphics.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytBwgGlfScorecard.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsStaticMem.h>

#include <egg/gfxe.h>
#include <nw4r/lyt.h>

#include <cstdio>

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

struct UnkSceneObj {
    u8 _00[0x7C];
    void* pButtonA; // at 0x7C
};

extern "C" s32 lbl_804BF6E8;
extern "C" UnkSceneObj* lbl_804BF730;
extern "C" void* lbl_804BF740;

extern "C" void fn_801FF9D0(void* pButton, nw4r::lyt::Pane* pPane, bool b,
                            f32 x, f32 y);
extern "C" void fn_801FF988(void* pButton);
extern "C" void fn_801FF958(void* pButton, s32 player);
extern "C" bool fn_801FF9B0(void* pButton);
extern "C" bool fn_801FF9A0(void* pButton);
extern "C" void fn_801FFC74(void* pButton);
extern "C" void* fn_801F9390(void* pMgr, s32 player);
extern "C" u16 fn_801F8118(void* pRecord);
extern "C" s8 fn_801F7AB0(void* pRecord, u32 x);

// Out-of-line copy of RPGrpRenderer::GetCurrentScreen (Bowling calls it)
extern "C" RPGrpScreen* fn_801CEFC4() DECOMP_DONT_INLINE;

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

        info.SetGenType(RPSysKokeshiManager::GenType_Player);
        info.SetPlayerNo(i);
        info.SetIconWidth(80);
        info.SetIconHeight(80);
        info.SetIconBGType((RFLIconBGType)1);
        info.SetIconBGColor(color);
        info.SetIconMipMap(true);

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
    fn_801FFC74(lbl_804BF730->pButtonA);
    mState = EState_Closed;
}

/**
 * @brief Sorts the players by score and plays the animations
 */
void RPSportsLytBwgGlfScorecard::Calc(const RPSportsLayoutArg* pArg) {
    s32 num;
    Row* pRows;
    bool opened = false;
    int frame = lbl_804BF6E8 == 0 ? 8 : 0;

    if (mState == EState_Closed && mIsOpen) {
        mState = EState_In;
        mpLayout->unbindAllAnmObj();

        for (int i = 0; i < 4; i++) {
            Row& row = mRows[i];
            RPSysLayout::bindAnmObjToPane(row.pJumpAnm, row.pRecord, true);
            RPSysLytAnmObj* pAnm = row.pJumpAnm;
            pAnm->setFrame(pAnm->getStartFrame());
            pAnm->setFlags(0);
            pAnm->setEnabled(1);

            RPSysLayout::bindAnmObjToPane(row.pBlinkAnm, row.pRank, true);
            pAnm = row.pBlinkAnm;
            pAnm->setFrame(pAnm->getStartFrame());
            pAnm->setFlags(0);
            pAnm->setEnabled(1);
        }

        for (int i = 0; i < 3; i++) {
            RPSysLayout::bindAnmObjToPane(mpInAnm[i], mpRootPanes[i], true);
            mpInAnm[i]->play(frame);
        }

        void* pButton = lbl_804BF730->pButtonA;
        fn_801FF9D0(pButton, mpLayout->findPane("N_AButton_00"), true, 0.0f,
                    0.0f);
    }

    if (mState == EState_In && mpInAnm[0]->isFinished()) {
        mState = EState_Wait;
        opened = true;
    }

    if (mState == EState_Wait) {
        fn_801FF988(lbl_804BF730->pButtonA);
        fn_801FF958(lbl_804BF730->pButtonA, pArg->player);

        if (fn_801FF9B0(lbl_804BF730->pButtonA)) {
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

    if (mState == EState_Out && fn_801FF9A0(lbl_804BF730->pButtonA)) {
        if (lbl_804BF6E8 == 0 || mpOutAnm[0]->isFinished()) {
            mState = EState_Closed;
        }
    }

    num = pArg->playerNum;
    pRows = mRows;

    for (int i = 0; i < 4; i++) {
        if (i < num) {
            pRows[i].pScorecard->SetVisible(true);
        } else {
            pRows[i].pScorecard->SetVisible(false);
        }
    }

    bool showRanking = num != 1;
    for (int i = 0; i < 4; i++) {
        mRows[i].pRanking->SetVisible(showRanking);
    }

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
            void* pRecord = fn_801F9390(lbl_804BF740, player);

            if (lbl_804BF6E8 == 0 && fn_801F8118(pRecord) == 0) {
                showRecord[i] = false;
            }

            if (lbl_804BF6E8 == 1 &&
                fn_801F7AB0(pRecord,
                            RPSportsStaticMem::instance()->GetUnkAC()) == 99) {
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
            int player = order[i];

            if (opened) {
                mRows[player].pEffect->forceKill();
                mRows[player].pEffect->create();

                nw4r::math::MTX34 mtx =
                    pRows[i].pPlayerColor->GetGlobalMtx();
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

// TODO: The destructor below matches, but it was its own unit
// (RPSportsKokeshiLytDebug.cpp) before upstream's split, and two problems
// kept that unit from linking:
// - Nothing references the vtable (the constructor was stripped from the
//   game), so the linker strips the vtable, the destructor and its thunk.
// - The original vtable is 0x18 bytes: one (0, 0) header, the thunk, the two
//   socket virtuals and the destructor. MWCC gives this class a 0x20-byte
//   vtable with a second, empty header in front.
// Both suggest it is really an implicit destructor and vtable emitted by this
// unit. Upstream's split agrees: this code is part of
// RPSportsLytBwgGlfScorecard.cpp. Check both points again once Calc matches.

/**
 * @brief Unknown data base class
 * @details The class below keeps a host I/O socket after 0xC bytes of
 * non-polymorphic data.
 */
struct RPSportsKokeshiLytDebugData {
    u32 unk0;
    u32 unk4;
    u32 unk8;
};

/**
 * @brief Debug socket left over from a stripped class
 */
class RPSportsKokeshiLytDebug : public RPSportsKokeshiLytDebugData,
                                public IRPSysHostIOSocket {
public:
    virtual ~RPSportsKokeshiLytDebug();
};

RPSportsKokeshiLytDebug::~RPSportsKokeshiLytDebug() {}

#include <Pack/RPGraphics/RPGrpRenderer.h>
#include <Pack/RPGraphics/RPGrpScreen.h>
#include <Pack/RPKernel/RPSysCursorDrawMgr.h>
#include <Pack/RPKernel/RPSysEffectBase.h>
#include <Pack/RPKernel/RPSysLayout.h>
#include <Pack/RPKernel/RPSysLytAnmObj.h>
#include <Pack/RPKernel/RPSysLytPicture.h>
#include <Pack/RPKernel/RPSysLytResAccessor.h>
#include <Pack/RPKernel/RPSysLytTextBox.h>
#include <Pack/RPKernel/RPSysLytWindow.h>
#include <Pack/RPKernel/RPSysMessage.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytButton.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytTrainingRanking.h>
#include <Pack/RPSystem/RPSysResourceManager.h>

#include <egg/gfxe/eggScreen.h>
#include <egg/math.h>
#include <nw4r/lyt.h>
#include <nw4r/math.h>

// The functions are written in reverse address order (-inline deferred).

/**
 * @brief Current sports scene (RPSportsBaseScene.cpp)
 * @details Only the fields this unit reads are known.
 */
struct UnkSceneObj {
    u8 _00[0x48];
    s32 game;  // at 0x48
    u8 _4C[0x54 - 0x4C];
    s32 sport; // at 0x54
};
extern "C" UnkSceneObj* lbl_804BF730;

// Player manager and players (RPSportsPlayerMgr.cpp, RPSportsPlayer.cpp)
class RPSportsPlayer;
class RPSportsPlayerMgr;
extern "C" RPSportsPlayerMgr* lbl_804BF740;
extern "C" RPSportsScore fn_801F90E0(RPSportsPlayerMgr* pMgr, int player);
extern "C" RPSportsPlayer* fn_801F9390(RPSportsPlayerMgr* pMgr, int player);
extern "C" s32 fn_801F9410(RPSportsPlayerMgr* pMgr);
extern "C" RPSysKokeshiIcon* fn_801F84B8(RPSportsPlayer* pPlayer);
extern "C" const wchar_t* fn_801F84C0(RPSportsPlayer* pPlayer);
extern "C" const wchar_t* fn_801F8534(RPSportsPlayer* pPlayer);

extern "C" void fn_801AF40C();

namespace {

/**
 * @brief Sport IDs used by the scene
 */
enum ESport {
    ESport_Bsb,
    ESport_Tns,
    ESport_Gol,
    ESport_Box,
    ESport_Bow,
};

} // namespace

// Always inlined, so the linker strips this copy. It is not marked inline because
// that would put its string outside the unit's string pool.
RPSportsLytTrainingRanking::Item::Item(
    RPSportsLytTrainingRanking* pOwner, int idx) {
    mpOwner = pOwner;
    mIndex = idx;
    mpEffect = new RPSysEffect("Scm_vs_result", 0, 0);
}

RPSportsLytTrainingRanking::RPSportsLytTrainingRanking() : mFlags(0) {
    int i = PLAYER_MAX - 1;
    do {
        mpItems[i] = new Item(this, i);
    } while (--i >= 0);
}

void RPSportsLytTrainingRanking::Load(EGG::Archive* pArchive,
                                      RPSysMessage* pMessage) {
    mpMessage = pMessage;

    RPSysLytResAccessor* pAccessor = RPSysLytResAccessor::create(NULL);
    pAccessor->mountArchive(
        RPSysResourceManager::GetFileFromArchive(pArchive,
                                                 "trainingResult.arc", NULL),
        NULL);
    mpLayout = RPSysLayout::create(NULL, pAccessor, "trainingResult_01.brlyt");

    const char* anmNames[Anm_Max] = {
        "trainingResult_01_inoutScene_00.brlan",
        "trainingResult_01_inButton_00.brlan",
        "trainingResult_01_2play_00.brlan",
        "trainingResult_01_3play_00.brlan",
        "trainingResult_01_4play_00.brlan",
    };
    int i = Anm_Max - 1;
    do {
        mpAnms[i] = mpLayout->createAnmObj(NULL, pAccessor, anmNames[i]);
    } while (--i >= 0);

    const char* paneNames[Pane_Max] = {
        "N_scene_00",  "N_button_00", "N_button_01", "N_button_02",
        "N_player_00", "N_1p_00",     "N_2p_00",     "N_3p_00",
        "N_4p_00",
    };
    i = Pane_Max - 1;
    do {
        mpPanes[i] = mpLayout->findPane(paneNames[i]);
    } while (--i >= 0);

    const char* textNames[Text_Max] = {
        "T_gameTitle_00",
        "T_button_00",
        "T_button_01",
    };
    i = Text_Max - 1;
    do {
        mpTexts[i] = mpLayout->findTextBox(textNames[i]);
    } while (--i >= 0);

    u32 title = 0x74A4;
    // TODO: The original keeps the sport in r4 and the game in r0; this gives
    // r0 and r3. Everything else matches.
    s32 sport = lbl_804BF730->sport;
    s32 game = lbl_804BF730->game;
    switch (sport) {
    case ESport_Tns:
        switch (game) {
        case 0:
            title = 0x74A4;
            break;
        case 1:
            title = 0x74A5;
            break;
        case 2:
            title = 0x74A6;
            break;
        }
        break;
    case ESport_Bsb:
        switch (game) {
        case 0:
            title = 0x74A7;
            break;
        case 1:
            title = 0x74A9;
            break;
        case 2:
            title = 0x74A8;
            break;
        }
        break;
    case ESport_Bow:
        switch (game) {
        case 0:
            title = 0x74AA;
            break;
        case 1:
            title = 0x74AC;
            break;
        case 2:
            title = 0x74AB;
            break;
        }
        break;
    case ESport_Gol:
        switch (game) {
        case 0:
            title = 0x74AD;
            break;
        case 1:
            title = 0x74AE;
            break;
        case 2:
            title = 0x74AF;
            break;
        }
        break;
    case ESport_Box:
        switch (game) {
        case 0:
            title = 0x74B2;
            break;
        case 1:
            title = 0x74B1;
            break;
        case 2:
            title = 0x74B0;
            break;
        }
        break;
    }
    mpTexts[Text_GameTitle]->setMessage(pMessage, title, 0);
    mpTexts[Text_Button0]->setMessage(pMessage, 0x74B8, 0);
    mpTexts[Text_Button1]->setMessage(pMessage, 0x74B9, 0);

    i = PLAYER_MAX - 1;
    do {
        mpItems[i]->Load(pAccessor, mpMessage);
    } while (--i >= 0);

    RPSportsLytButton::Arg arg;
    arg.id = 0;
    arg.pLayout = mpLayout;
    arg.pAccessor = pAccessor;
    arg.pPaneName = "P_button_00";
    arg.pBoundingName = "B_button_00";
    arg.pOnAnmName = "trainingResult_01_activeButton_00.brlan";
    arg.pDecideAnmName = "trainingResult_01_pushButton_00.brlan";
    RPSportsLytButton* pButton0 = new RPSportsLytButton(arg);

    arg.id = 1;
    arg.pPaneName = "P_button_01";
    arg.pBoundingName = "B_button_01";
    RPSportsLytButton* pButton1 = new RPSportsLytButton(arg);

    pButton0->SetNeighbor(RPSportsLytButton::EDirection_Right, pButton1);
    pButton1->SetNeighbor(RPSportsLytButton::EDirection_Left, pButton0);

    AddButton(pButton1);
    AddButton(pButton0);

    RPSportsLayoutCursorBase::Load(pArchive);
}

void RPSportsLytTrainingRanking::Item::Load(RPSysLytResAccessor* pAccessor,
                                            RPSysMessage*) {
    mpLayout = RPSysLayout::create(NULL, pAccessor, "trainingResult_02.brlyt");

    const char* anmNames[Anm_Max] = {"trainingResult_02_blinkIcon_00.brlan"};
    int i = Anm_Max - 1;
    do {
        mpAnms[i] = mpLayout->createAnmObj(NULL, pAccessor, anmNames[i]);
    } while (--i >= 0);

    const char* paneNames[Pane_Max] = {"N_player_00", "N_rank_00", "N_2d_00"};
    i = Pane_Max - 1;
    do {
        mpPanes[i] = mpLayout->findPane(paneNames[i]);
    } while (--i >= 0);

    const char* pictureNames[Picture_Max] = {"P_pBg_00", "P_Line_00"};
    i = Picture_Max - 1;
    do {
        mpPictures[i] = mpLayout->findPicture(pictureNames[i]);
    } while (--i >= 0);

    const char* windowNames[Window_Max] = {"W_faceBg_00"};
    i = Window_Max - 1;
    do {
        mpWindows[i] = mpLayout->findWindow(windowNames[i]);
    } while (--i >= 0);

    const char* textNames[Text_Max] = {"T_rank_01", "T_rank_00", "T_name_00",
                                       "T_score_00", "T_scoreSub_00"};
    i = Text_Max - 1;
    do {
        mpTexts[i] = mpLayout->findTextBox(textNames[i]);
    } while (--i >= 0);
}

inline void RPSportsLytTrainingRanking::Item::Reset() {
    mpLayout->unbindAllAnmObj();

    if (mIndex == 0) {
        if (mpOwner->mPlayerNum == 2) {
            mpPictures[Picture_Line]->SetVisible(true);
        } else {
            mpPictures[Picture_Line]->SetVisible(false);
        }
    } else {
        mpPictures[Picture_Line]->SetVisible(true);
    }
}

void RPSportsLytTrainingRanking::Reset() {
    mFlags = EFlag_Finished;

    int i = PLAYER_MAX - 1;
    do {
        mpItems[i]->Reset();
    } while (--i >= 0);

    mPlayerNum = fn_801F9410(lbl_804BF740);
    if (mPlayerNum < 2) {
        mPlayerNum = 2;
    }

    mpLayout->unbindAllAnmObj();
    RPSysLayout::bindAnmObjToPane(mpAnms[Anm_InOutScene], mpPanes[Pane_Scene]);

    mpAnms[Anm_InOutScene]->play(0);
    mpAnms[Anm_InOutScene]->stop();
    mpAnms[Anm_InButton]->play(0);
    mpAnms[Anm_InButton]->stop();

    RPSportsLayoutCursorBase::Reset();
    SetEnable(false);
    mTimer = 60;
}

inline void RPSportsLytTrainingRanking::Item::CalcEffect() {
    if (mScore.mRank == 0) {
        nw4r::math::VEC3 pos(
            0.0f, 50.0f + mpPanes[Pane_Player]->GetGlobalMtx()._13, 0.0f);
        mpEffect->create();
        mpEffect->setPos(pos);
        mpEffect->update();
    } else {
        mpEffect->forceKill();
    }
}

static inline nw4r::math::VEC3 GetPanePos(const nw4r::lyt::Pane* pPane) {
    const nw4r::math::MTX34& rMtx = pPane->GetGlobalMtx();
    return nw4r::math::VEC3(rMtx._03, rMtx._13, rMtx._23);
}

inline void RPSportsLytTrainingRanking::Item::Calc(const nw4r::math::VEC3& rPos,
                                                   u8 alpha) {
    nw4r::math::VEC3 pos = rPos;
    if (EGG::Screen::GetTVMode() == EGG::Screen::TV_MODE_WIDE) {
        pos.x *= static_cast<f32>(
                     EGG::Screen::GetSizeXMax(EGG::Screen::TV_MODE_STD)) /
                 EGG::Screen::GetSizeXMax(EGG::Screen::TV_MODE_WIDE);
    }
    mpPanes[Pane_Player]->SetTranslate(pos);
    mpPanes[Pane_Player]->SetAlpha(alpha);
    mpLayout->calc();
}

void RPSportsLytTrainingRanking::Calc() {
    if (mFlags & EFlag_Open) {
        if (!(mFlags & EFlag_Started)) {
            mFlags |= EFlag_Started;
            mFlags &= ~EFlag_Finished;
            mFlags &= ~EFlag_ShowButton;

            UpdateScores();

            mpAnms[Anm_InOutScene]->play();
            mpAnms[Anm_InOutScene]->setPlayMode(
                RPSysFrameCtrl::cPlayMode_OneTime);
            mpAnms[Anm_InOutScene]->setRate(1.0f);
        } else if (mpAnms[Anm_InOutScene]->isFinished()) {
            if (!(mFlags & EFlag_Finished)) {
                int i = mPlayerNum - 1;
                do {
                    mpItems[i]->CalcEffect();
                } while (--i >= 0);
            }
            mFlags |= EFlag_Finished;

            if (mFlags & EFlag_ShowButton) {
                if (mpAnms[Anm_InButton]->isFinished()) {
                    SetEnable(true);
                }
            } else if (--mTimer < 0) {
                mTimer = 0;
                mFlags |= EFlag_ShowButton;
                mpAnms[Anm_InButton]->play();
                mpAnms[Anm_InButton]->setPlayMode(
                    RPSysFrameCtrl::cPlayMode_OneTime);
            }
        } else {
            mFlags &= ~EFlag_Finished;
        }
    } else {
        bool closed = !(mFlags & EFlag_Started) && (mFlags & EFlag_Finished);
        if (closed) {
            return;
        }

        if (mFlags & EFlag_Started) {
            mFlags &= ~EFlag_Started;
            mFlags &= ~EFlag_Finished;

            mpAnms[Anm_InOutScene]->playFromEnd();
            mpAnms[Anm_InOutScene]->setPlayMode(
                RPSysFrameCtrl::cPlayMode_Rewind);
            mpAnms[Anm_InOutScene]->setRate(-1.0f);
        } else if (mpAnms[Anm_InOutScene]->isFinished()) {
            if (!(mFlags & EFlag_Finished)) {
                int i = mPlayerNum - 1;
                do {
                    mpItems[i]->mpEffect->forceKill();
                } while (--i >= 0);
            }
            mFlags |= EFlag_Finished;
        } else {
            mFlags &= ~EFlag_Finished;
        }
    }

    mpLayout->unbindAllAnmObj();
    RPSysLayout::bindAnmObjToPane(mpAnms[Anm_InOutScene], mpPanes[Pane_Scene]);
    RPSysLayout::bindAnmObjToPane(mpAnms[Anm_InButton], mpPanes[Pane_Button]);
    RPSysLayout::bindAnmObjToPane(mpAnms[mPlayerNum], mpPanes[Pane_Player]);
    mpAnms[mPlayerNum]->play();

    RPSportsLayoutCursorBase::Calc(
        RP_GET_INSTANCE(RPSysCursorDrawMgr)->getActiveCursorPos(), true);

    mpLayout->calc();

    int i = mPlayerNum - 1;
    u8 alpha = mpPanes[Pane_Scene]->GetGlbAlpha();
    do {
        Item* pItem = mpItems[i];
        nw4r::math::VEC3 pos = GetPanePos(mpPanes[Pane_1P + i]);
        pItem->Calc(pos, alpha);
    } while (--i >= 0);
}

void RPSportsLytTrainingRanking::Item::SetScore(RPSportsScore score) {
    mScore = score;
}

/**
 * @brief Sorts the players by score and updates their rows
 */
void RPSportsLytTrainingRanking::UpdateScores() {
    RPSportsScore scores[PLAYER_MAX];

    int i = mPlayerNum - 1;
    do {
        scores[i] = fn_801F90E0(lbl_804BF740, i);
        scores[i].mUnk20 = i;
    } while (--i >= 0);

    RPSportsScore::Sort(scores, scores, mPlayerNum);

    i = mPlayerNum - 1;
    do {
        Item* pItem = mpItems[i];
        pItem->SetScore(scores[i]);
        pItem->Update();
    } while (--i >= 0);
}

void RPSportsLytTrainingRanking::Item::Update() {
    RPSportsPlayer* pPlayer = fn_801F9390(lbl_804BF740, mScore.mUnk20);
    RPSysMessage* pMessage = mpOwner->mpMessage;

    mpTexts[Text_Rank]->setMessage(pMessage, 0x7469 + mScore.mRank, 0);
    mpTexts[Text_RankShadow]->setMessage(pMessage, 0x7469 + mScore.mRank, 0);

    CalcEffect();

    RPSysLayout::unbindAnmObjToPane(mpAnms[Anm_BlinkIcon], mpPanes[Pane_Rank]);
    if (mScore.mRank == 0) {
        RPSysLayout::bindAnmObjToPane(mpAnms[Anm_BlinkIcon],
                                      mpPanes[Pane_Rank]);
        mpAnms[Anm_BlinkIcon]->play();
    }

    mpTexts[Text_Name]->setMessage(pMessage, 0x746D, 0, 2, fn_801F8534(pPlayer),
                                   fn_801F84C0(pPlayer));

    mpWindows[Window_Face]->applyPlayerColor(mScore.mUnk20, true);
    mpPictures[Picture_Bg]->applyPlayerColor(mScore.mUnk20);

    int type = 0;
    int half = 0;
    u32 id = 0x7472;
    // TODO: Same register difference as in Load (r6 and r0, not r0 and r3)
    s32 sport = lbl_804BF730->sport;
    s32 game = lbl_804BF730->game;
    switch (sport) {
    case ESport_Tns:
        switch (game) {
        case 0:
            id = 0x7472;
            break;
        case 1:
            id = 0x7473;
            break;
        case 2:
            id = 0x7474;
            break;
        }
        break;
    case ESport_Bsb:
        switch (game) {
        case 0:
            id = 0x747C;
            type = 1;
            break;
        case 1:
            id = 0x747D;
            break;
        case 2:
            id = 0x747E;
            break;
        }
        break;
    case ESport_Bow:
        switch (game) {
        case 0:
            id = 0x749A;
            break;
        case 1:
            id = 0x749C;
            break;
        case 2:
            id = 0x749B;
            break;
        }
        break;
    case ESport_Gol:
        switch (game) {
        case 0:
            id = 0x7486;
            break;
        case 1:
            id = 0x7487;
            half = 1;
            break;
        case 2:
            id = 0x7488;
            break;
        }
        break;
    case ESport_Box:
        switch (game) {
        case 0:
            id = 0x7492;
            break;
        case 1:
            id = 0x7491;
            break;
        case 2:
            id = 0x7490;
            break;
        }
        break;
    }

    switch (type) {
    case 0: {
        bool singular = mScore.GetString(0, mBuffers[0], BUFFER_LEN, half);
        u32 idx = singular ? 0 : 1;
        mpTexts[Text_Score]->setMessage(pMessage, id, idx, 1, mBuffers[0]);
        mpTexts[Text_Score]->SetVisible(true);
        mpTexts[Text_ScoreSub]->SetVisible(false);
        break;
    }
    case 1: {
        bool singular = mScore.GetString(0, mBuffers[0], BUFFER_LEN, half);
        u32 idx = singular ? 0 : 1;
        mScore.GetString(1, mBuffers[1], BUFFER_LEN, half);
        mpTexts[Text_ScoreSub]->setMessage(pMessage, id, idx, 2, mBuffers[0],
                                           mBuffers[1]);
        mpTexts[Text_Score]->SetVisible(false);
        mpTexts[Text_ScoreSub]->SetVisible(true);
        break;
    }
    }
}

inline void RPSportsLytTrainingRanking::Item::Draw(u8 alpha) {
    mpLayout->draw();

    RPSportsPlayer* pPlayer = fn_801F9390(lbl_804BF740, mScore.mUnk20);
    GXColor color = {255, 255, 255, alpha};
    RPSysLayout::drawKokeshiIcon(RPGrpRenderer::GetCurrentScreen(),
                                 mpPanes[Pane_Icon], fn_801F84B8(pPlayer),
                                 color);
}

void RPSportsLytTrainingRanking::Draw() {
    if (IsClosed()) {
        return;
    }

    mpLayout->draw();

    int i = mPlayerNum - 1;
    u8 alpha = mpPanes[Pane_Scene]->GetGlbAlpha();
    do {
        mpItems[i]->Draw(alpha);
    } while (--i >= 0);

    fn_801AF40C();
    RPSportsLayoutCursorBase::Draw();
}

void RPSportsLytTrainingRanking::Open() {
    mFlags |= EFlag_Open;
    SetEnable(false);
    mTimer = 60;
}

void RPSportsLytTrainingRanking::OnDecide(RPSportsLytButton*) {}

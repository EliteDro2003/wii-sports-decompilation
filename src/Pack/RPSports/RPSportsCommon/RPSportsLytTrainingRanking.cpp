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
#include <Pack/RPSports/RPSportsCommon/RPSportsBaseScene.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytButton.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytTrainingRanking.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayer.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayerMgr.h>
#include <Pack/RPSystem/RPSysResourceManager.h>

#include <egg/gfxe/eggScreen.h>
#include <egg/math.h>
#include <nw4r/lyt.h>
#include <nw4r/math.h>

// The functions are written in reverse address order (-inline deferred).

// MATCH: Always inlined, so the linker strips this copy. It is not marked
// inline because that would put its string outside the unit's string pool.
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

/**
 * @brief Loads the layouts, writes the title and creates the buttons
 *
 * @param pArchive Archive that holds trainingResult.arc and the cursor
 * @param pMessage Sports message resource
 */
void RPSportsLytTrainingRanking::Load(EGG::Archive* pArchive,
                                      RPSysMessage* pMessage) {
    mpMessage = pMessage;

    RPSysLytResAccessor* pAccessor = RPSysLytResAccessor::create(NULL);
    pAccessor->mountArchive(
        RPSysResourceManager::GetFileFromArchive(pArchive,
                                                 "trainingResult.arc", NULL),
        NULL);
    mpLayout = RPSysLayout::create(NULL, pAccessor, "trainingResult_01.brlyt");

    // Animations, panes and texts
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

    // Name of the training game
    u32 title = 0x74A4;
    RPSportsBaseScene::ESport sport =
        RPSportsBaseScene::GetInstance()->GetSport();
    s32 game = RPSportsBaseScene::GetInstance()->GetLevel();
    switch (sport) {
    case RPSportsBaseScene::ESport_Tns:
        switch (game) {
        case 0:
            title = 0x74A4; // Returning Balls
            break;
        case 1:
            title = 0x74A5; // Timing Your Swing
            break;
        case 2:
            title = 0x74A6; // Target Practice
            break;
        }
        break;
    case RPSportsBaseScene::ESport_Bsb:
        switch (game) {
        case 0:
            title = 0x74A7; // Hitting Home Runs
            break;
        case 1:
            title = 0x74A9; // Swing Control
            break;
        case 2:
            title = 0x74A8; // Batting Practice
            break;
        }
        break;
    case RPSportsBaseScene::ESport_Bow:
        switch (game) {
        case 0:
            title = 0x74AA; // Picking Up Spares
            break;
        case 1:
            title = 0x74AC; // Power Throws
            break;
        case 2:
            title = 0x74AB; // Spin Control
            break;
        }
        break;
    case RPSportsBaseScene::ESport_Gol:
        switch (game) {
        case 0:
            title = 0x74AD; // Putting
            break;
        case 1:
            title = 0x74AE; // Hitting the Green
            break;
        case 2:
            title = 0x74AF; // Target Practice
            break;
        }
        break;
    case RPSportsBaseScene::ESport_Box:
        switch (game) {
        case 0:
            title = 0x74B2; // Working the Bag
            break;
        case 1:
            title = 0x74B1; // Dodging
            break;
        case 2:
            title = 0x74B0; // Throwing Punches
            break;
        }
        break;
    }
    mpTexts[Text_GameTitle]->setMessage(pMessage, title, 0);
    mpTexts[Text_Button0]->setMessage(pMessage, 0x74B8, 0); // Again
    mpTexts[Text_Button1]->setMessage(pMessage, 0x74B9, 0); // Quit

    // Rows
    i = PLAYER_MAX - 1;
    do {
        mpItems[i]->Load(pAccessor, mpMessage);
    } while (--i >= 0);

    // Buttons, see RPSportsResultSequence::SequenceRanking for their IDs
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

/**
 * @brief Creates the layout of the row
 */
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

/**
 * @brief Shows or hides the line of the row
 * @details The first row has a line only with two players.
 */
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

/**
 * @brief Hides the ranking
 * @details The rows read mPlayerNum before it is set below, so the first call
 * gives them the wrong number. This does no harm: the scene is reset again for
 * each later player, and the ranking comes after the last one.
 */
void RPSportsLytTrainingRanking::Reset() {
    mFlags = EFlag_Finished;

    int i = PLAYER_MAX - 1;
    do {
        mpItems[i]->Reset();
    } while (--i >= 0);

    mPlayerNum = RP_GET_INSTANCE(RPSportsPlayerMgr)->GetPlayerNum();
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

/**
 * @brief Shows the winner's effect if the row has the best rank
 */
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

/**
 * @brief Runs the opening of the ranking, and updates the buttons and the rows
 */
void RPSportsLytTrainingRanking::Calc() {
    if (mFlags & EFlag_Open) {
        if (!(mFlags & EFlag_Started)) {
            // Start the in animation
            mFlags |= EFlag_Started;
            mFlags &= ~EFlag_Finished;
            mFlags &= ~EFlag_ShowButton;

            UpdateScores();

            mpAnms[Anm_InOutScene]->play();
            mpAnms[Anm_InOutScene]->setPlayMode(
                RPSysFrameCtrl::cPlayMode_OneTime);
            mpAnms[Anm_InOutScene]->setRate(1.0f);
        } else if (mpAnms[Anm_InOutScene]->isFinished()) {
            // The fade-in is over: place the winner's effect again. The rows
            // had no position yet when UpdateScores created it
            if (!(mFlags & EFlag_Finished)) {
                int i = mPlayerNum - 1;
                do {
                    mpItems[i]->CalcEffect();
                } while (--i >= 0);
            }
            mFlags |= EFlag_Finished;

            // Show the buttons after a delay, then accept input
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

        // Close the ranking. This never runs: nothing clears EFlag_Open while
        // the ranking is shown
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

    // Anm_2Play to Anm_4Play place the rows
    mpLayout->unbindAllAnmObj();
    RPSysLayout::bindAnmObjToPane(mpAnms[Anm_InOutScene], mpPanes[Pane_Scene]);
    RPSysLayout::bindAnmObjToPane(mpAnms[Anm_InButton], mpPanes[Pane_Button]);
    RPSysLayout::bindAnmObjToPane(mpAnms[mPlayerNum], mpPanes[Pane_Player]);
    mpAnms[mPlayerNum]->play();

    RPSportsLayoutCursorBase::Calc(
        RP_GET_INSTANCE(RPSysCursorDrawMgr)->getActiveCursorPos(), true);

    mpLayout->calc();

    // Each row is its own layout and follows a pane of this one
    int i = mPlayerNum - 1;
    u8 alpha = mpPanes[Pane_Scene]->GetGlbAlpha();
    do {
        Item* pItem = mpItems[i];
        nw4r::math::VEC3 pos = GetPanePos(mpPanes[Pane_1P + i]);
        pItem->Calc(pos, alpha);
    } while (--i >= 0);
}

/**
 * @brief Places the row and updates its layout
 *
 * MATCH: Always inlined, so the linker strips this copy. It still places its
 * int-to-float constant in .sdata2, so it is not marked inline.
 *
 * @param rPos Position of the row's pane in the main layout
 * @param alpha Row alpha
 */
void RPSportsLytTrainingRanking::Item::Calc(const nw4r::math::VEC3& rPos,
                                            u8 alpha) {
    nw4r::math::VEC3 pos = rPos;
    // On a wide screen both layouts stretch their panes sideways. Take the
    // stretch out of the position, because the row's layout applies it again
    if (EGG::Screen::GetTVMode() == EGG::Screen::TV_MODE_WIDE) {
        pos.x *= static_cast<f32>(
                     EGG::Screen::GetSizeXMax(EGG::Screen::TV_MODE_STD)) /
                 EGG::Screen::GetSizeXMax(EGG::Screen::TV_MODE_WIDE);
    }
    mpPanes[Pane_Player]->SetTranslate(pos);
    mpPanes[Pane_Player]->SetAlpha(alpha);
    mpLayout->calc();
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
        scores[i] = RP_GET_INSTANCE(RPSportsPlayerMgr)->GetBestScore(i);
        scores[i].mPlayerNo = i; // Survives the sort
    } while (--i >= 0);

    RPSportsScore::Sort(scores, scores, mPlayerNum);

    i = mPlayerNum - 1;
    do {
        Item* pItem = mpItems[i];
        pItem->SetScore(scores[i]);
        pItem->Update();
    } while (--i >= 0);
}

/**
 * @brief Shows the rank, the name and the score of the row's player
 */
void RPSportsLytTrainingRanking::Item::Update() {
    RPSportsPlayer* pPlayer =
        RP_GET_INSTANCE(RPSportsPlayerMgr)->GetPlayer(mScore.mPlayerNo);
    RPSysMessage* pMessage = mpOwner->mpMessage;

    mpTexts[Text_Rank]->setMessage(pMessage, 0x7469 + mScore.mRank, 0);
    mpTexts[Text_RankShadow]->setMessage(pMessage, 0x7469 + mScore.mRank, 0);

    CalcEffect();

    // The best rank gets an icon. Players with equal scores share a rank
    RPSysLayout::unbindAnmObjToPane(mpAnms[Anm_BlinkIcon], mpPanes[Pane_Rank]);
    if (mScore.mRank == 0) {
        RPSysLayout::bindAnmObjToPane(mpAnms[Anm_BlinkIcon],
                                      mpPanes[Pane_Rank]);
        mpAnms[Anm_BlinkIcon]->play();
    }

    // Name and player color. The message (sports_message.bmg) only shows the
    // name, not the mark of a professional
    mpTexts[Text_Name]->setMessage(pMessage, 0x746D, 0, 2, pPlayer->GetName(),
                                   pPlayer->GetProString());

    mpWindows[Window_Face]->applyPlayerColor(mScore.mPlayerNo, true);
    mpPictures[Picture_Bg]->applyPlayerColor(mScore.mPlayerNo);

    // Message for the score of the game
    enum {
        EType_OneValue,
        EType_TwoValues, // Number of home runs and total distance
    };
    int type = EType_OneValue;
    int half = 0;
    u32 id = 0x7472;
    RPSportsBaseScene::ESport sport =
        RPSportsBaseScene::GetInstance()->GetSport();
    s32 game = RPSportsBaseScene::GetInstance()->GetLevel();
    switch (sport) {
    case RPSportsBaseScene::ESport_Tns:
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
    case RPSportsBaseScene::ESport_Bsb:
        switch (game) {
        case 0:
            id = 0x747C;
            type = EType_TwoValues;
            break;
        case 1:
            id = 0x747D;
            break;
        case 2:
            id = 0x747E;
            break;
        }
        break;
    case RPSportsBaseScene::ESport_Bow:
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
    case RPSportsBaseScene::ESport_Gol:
        switch (game) {
        case 0:
            id = 0x7486;
            break;
        case 1:
            id = 0x7487;
            // No effect: GetString ignores it for this game
            half = 1;
            break;
        case 2:
            id = 0x7488;
            break;
        }
        break;
    case RPSportsBaseScene::ESport_Box:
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

    // Each message has a form for a singular and one for a plural value
    switch (type) {
    case EType_OneValue: {
        bool singular = mScore.GetString(0, mBuffers[0], BUFFER_LEN, half);
        u32 idx = singular ? 0 : 1;
        mpTexts[Text_Score]->setMessage(pMessage, id, idx, 1, mBuffers[0]);
        mpTexts[Text_Score]->SetVisible(true);
        mpTexts[Text_ScoreSub]->SetVisible(false);
        break;
    }
    case EType_TwoValues: {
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

/**
 * @brief Draws the row and the player's Mii icon
 */
inline void RPSportsLytTrainingRanking::Item::Draw(u8 alpha) {
    mpLayout->draw();

    RPSportsPlayer* pPlayer =
        RP_GET_INSTANCE(RPSportsPlayerMgr)->GetPlayer(mScore.mPlayerNo);
    GXColor color = {255, 255, 255, alpha};
    RPSysLayout::drawKokeshiIcon(RPGrpRenderer::GetCurrentScreen(),
                                 mpPanes[Pane_Icon], pPlayer->GetIcon(),
                                 color);
}

/**
 * @brief Draws the ranking, its rows and the cursor
 */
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

    RPGrpRenderer::BeginDraw2D();
    RPSportsLayoutCursorBase::Draw();
}

/**
 * @brief Starts showing the ranking
 */
void RPSportsLytTrainingRanking::Open() {
    mFlags |= EFlag_Open;
    SetEnable(false);
    mTimer = 60;
}

void RPSportsLytTrainingRanking::OnDecide(RPSportsLytButton*) {}

#include <Pack/RPSports/RPBsbScene/RPBsbLytGameResult.h>

#include <Pack/RPGraphics/RPGrpRenderer.h>
#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBsbScene/RPBsbJudge.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsBaseScene.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayerMgr.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsSkipAButton.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsWipeText3D.h>

static const char* ARC_NAME = "baseball.arc";
static const char* LYT_NAME = "bblGameResult_00.brlyt";
static const char* ANM_INOUT = "bblGameResult_00_inoutScene_00.brlan";
static const char* ANM_COLD_GAME = "bblGameResult_00_coldGame_00.brlan";

//! Frames until the button works
static f32 SKIP_DELAY = 30.0f;
//! Position of the 3D score
static f32 SCORE_POS_Y = 100.0f;

enum { EAnm_InOut, EAnm_ColdGame, EAnm_Max };

enum {
    EPane_Scene,
    EPane_Icon0,
    EPane_Icon1,
    EPane_Cold0, // Mark when the second team does not need its last turn
    EPane_Cold1, // Mark when the second team wins in its last turn
    EPane_Max
};

RPBsbLytGameResult::RPBsbLytGameResult() : mTimer(0.0f), mStep(0) {}

RPBsbLytGameResult::~RPBsbLytGameResult() {}

/**
 * @brief Creates the tables of the animations and the panes
 */
void RPBsbLytGameResult::OnConfigure() {
    InitTables(EAnm_Max, EPane_Max);
}

/**
 * @brief Loads the layout and creates its animations
 */
void RPBsbLytGameResult::OnLoadResource() {
    Load(ARC_NAME, LYT_NAME);

    CreateAnm(EAnm_InOut, ANM_INOUT, -1);
    CreateAnm(EAnm_ColdGame, ANM_COLD_GAME, -1);

    FindPanes();
}

/**
 * @brief Sets one number of the table
 *
 * @param team Row
 * @param idx Column, 0 to 2 for the innings and 3 for the total
 * @param num Runs
 * @param visible Whether the number shows
 */
inline void RPBsbLytGameResult::SetNumber(int team, int idx, int num,
                                          bool visible) {
    wchar_t text[32];
    RPSysStringUtility::GetStringHalfSizeNumber(num, text, 32);

    const char* const names[2][4] = {
        {"T_score_00", "T_score_01", "T_score_02", "T_score_03"},
        {"T_score_04", "T_score_05", "T_score_06", "T_score_07"},
    };

    RPSysLytTextBox* pTextBox = mpLayout->findTextBox(names[team][idx]);
    pTextBox->SetVisible(visible);
    pTextBox->setText(text);
}

/**
 * @brief Clears the table
 */
void RPBsbLytGameResult::OnReset() {
    mStep = EStep_OpenButton;

    mpLayout->unbindAllAnmObj();
    GetAnm(EAnm_InOut)->Bind("N_scene_00");
    GetAnm(EAnm_ColdGame)->Bind("P_cold_01");

    GetPane(EPane_Cold0)->SetVisible(false);
    GetPane(EPane_Cold1)->SetVisible(false);

    for (int i = 0; i < 2; i++) {
        for (int j = 0; j < 4; j++) {
            SetNumber(i, j, 0, false);
        }
    }

    mpLayout->findTextBox("T_total_00")
        ->setMessage(RPSportsBaseScene::GetInstance()->GetMessage(), 0x56E0, 0);

    RPUtlLyt::OnCalculate();
}

/**
 * @brief Shows the A Button for the current player
 */
void RPBsbLytGameResult::OpenButton() {
    RPSportsSkipAButton* pButton =
        RPSportsBaseScene::GetInstance()->GetSkipAButton();
    s32 player = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();

    pButton->Reset();
    pButton->ClearPlayers();
    pButton->AddPlayer(player);
    pButton->Open(mpLayout->findPane("N_AButton_00"),
                  RPSportsSkipAButton::EMode_All, 0.0f, 0.0f);
}

/**
 * @brief Waits for the button, then closes the table
 */
BOOL RPBsbLytGameResult::OnCalculate() {
    switch (mStep) {
    case EStep_OpenButton: {
        OpenButton();

        mTimer = 0.0f;
        mStep++;
        break;
    }

    case EStep_WaitButton: {
        if (mTimer > SKIP_DELAY &&
            RPSportsBaseScene::GetInstance()->GetSkipAButton()->IsPressed()) {
            GetAnm(EAnm_InOut)->PlayReverse();
            RPSportsBaseScene::GetInstance()->GetWipeText3D()->EndScoreWait();
            mStep++;
        }
        break;
    }

    case EStep_Close: {
        if (GetAnm(EAnm_InOut)->mpAnmObj->isFinished()) {
            Remove();
            mStep++;
        }
        break;
    }

    case EStep_End: {
        break;
    }
    }

    mTimer += 1.0f;
    return RPUtlLyt::OnCalculate();
}

/**
 * @brief Draws the faces of both teams, which fade together with the table
 */
inline void RPBsbLytGameResult::DrawIcons() {
    u8 alpha = GetPane(EPane_Scene)->GetGlbAlpha();
    GXColor color = {255, 255, 255, alpha};
    RPSysLayout::drawKokeshiIcon(RPGrpRenderer::GetCurrentScreen(),
                                 GetPane(EPane_Icon0), mpIcons[0], color);
    RPSysLayout::drawKokeshiIcon(RPGrpRenderer::GetCurrentScreen(),
                                 GetPane(EPane_Icon1), mpIcons[1], color);
}

/**
 * @brief Draws the table and the faces
 */
BOOL RPBsbLytGameResult::OnUserDraw() {
    if (GetConfig().layoutView == RPGrpRenderer::GetCurrentViewID() &&
        RPGrpRenderer::GetDrawPass() == RPGrpRenderer::RENDERPASS_DRAW2D &&
        mpLayout != NULL) {
        mpLayout->draw();

        // The results are not used
        RPSportsPlayerMgr* pPlayerMgr = RPSportsPlayerMgr::GetInstance();
        pPlayerMgr->GetPlayer(0);
        pPlayerMgr->GetPlayer(1);

        DrawIcons();
        RPGrpRenderer::BeginDraw2D();
    }

    return FALSE;
}

/**
 * @brief Stops the updates and the drawing
 */
void RPBsbLytGameResult::OnExit() {
    Remove();
}

/**
 * @brief Opens the table. mpIcons must be set before.
 *
 * @param pJudge Judge of the match
 */
void RPBsbLytGameResult::Open(RPBsbJudge* pJudge) {
    OnReset();

    if (!IsRegistered()) {
        mStep = EStep_OpenButton;
        mTimer = 0.0f;

        RPBsbScore* pScore = pJudge->mpScore;
        int newScore[2];
        int oldScore[2];
        oldScore[0] = pScore->GetTotal(0);
        oldScore[1] = pScore->GetTotal(1);
        newScore[0] = pScore->GetTotal(0);
        newScore[1] = pScore->GetTotal(1);

        RPSportsBaseScene::GetInstance()->GetWipeText3D()->StartScore(
            4, newScore, oldScore, -1, 0.0f, SCORE_POS_Y);

        SetScores(pJudge);
        GetAnm(EAnm_InOut)->Play();
        Insert(0x4000, NULL);
    }
}

BOOL RPBsbLytGameResult::IsEnd() const {
    return mStep == EStep_End;
}

/**
 * @brief Fills in the table
 * @details Innings without a turn stay empty.
 *
 * @param pJudge Judge of the match
 */
void RPBsbLytGameResult::SetScores(RPBsbJudge* pJudge) {
    RPBsbScore* pScore = pJudge->GetScore();
    u32 flags = pJudge->GetFlags();
    int inning = pScore->GetInning();
    int inningNum = pScore->GetInningNum();

    SetNumber(0, 0, pScore->GetScore(0, 1), true);
    SetNumber(1, 0, pScore->GetScore(1, 1), true);

    if (inning >= 2) {
        SetNumber(0, 1, pScore->GetScore(0, 2), true);
        SetNumber(1, 1, pScore->GetScore(1, 2), true);
    }

    if (inning >= 3) {
        SetNumber(0, 2, pScore->GetScore(0, 3), true);

        if (!(flags & RPBsbJudge::cFlag_NoLastHalf)) {
            SetNumber(1, 2, pScore->GetScore(1, 3), true);
        }
    }

    SetNumber(0, inningNum, pScore->GetTotal(0), true);
    SetNumber(1, inningNum, pScore->GetTotal(1), true);

    if (inning >= 3) {
        if (flags & RPBsbJudge::cFlag_NoLastHalf) {
            GetPane(EPane_Cold0)->SetVisible(true);
        } else if (flags & RPBsbJudge::cFlag_WalkOff) {
            GetPane(EPane_Cold1)->SetVisible(true);

            // The mark moves when the runs of this inning have two digits
            if (pScore->GetScore(1, inningNum) > 9) {
                GetAnm(EAnm_ColdGame)->JumpToEnd();
            } else {
                GetAnm(EAnm_ColdGame)->Reset();
            }
        }
    }
}

/**
 * @brief Finds the panes
 */
void RPBsbLytGameResult::FindPanes() {
    SetPane(EPane_Scene, mpLayout->findPane("N_scene_00"));
    SetPane(EPane_Icon0, mpLayout->findPane("N_face_00"));
    SetPane(EPane_Icon1, mpLayout->findPane("N_face_01"));
    SetPane(EPane_Cold0, mpLayout->findPane("P_cold_00"));
    SetPane(EPane_Cold1, mpLayout->findPane("P_cold_01"));
}

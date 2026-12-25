#include <Pack/RPSports/RPBsbScene/RPBsbLytVsGame.h>

#include <Pack/RPGraphics/RPGrpRenderer.h>
#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBsbScene/RPBsbGameText2D.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsBaseScene.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsCpuData.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayerMgr.h>
#include <Pack/RPSystem.h>
#include <Pack/RPUtility/RPUtlVec.h>

#include <egg/gfxe.h>

// Not used. Files of the older layout in vsBaseball.arc.
static const char* ANM_VS_MC = "vsBaseball_00.brlmc";
static const char* ANM_VS_PA = "vsBaseball_00.brlpa";

static const char* ARC_NAME = "baseball.arc";
static const char* LYT_NAME = "bblVsGame_00.brlyt";
static const char* ANM_UNUSED = "bblVsGame_00.brlan";
static const char* ANM_ON_RUNNER = "bblVsGame_00_onRunner_00.brlan";
static const char* ANM_CHANGE_SCORE = "bblVsGame_00_changeScore_00.brlan";
static const char* ANM_OFF_ON_LAMP = "bblVsGame_00_offOnLamp_00.brlan";
static const char* ANM_POS_SBO = "bblVsGame_00_posSBO_00.brlan";
static const char* ANM_ON_LAMP = "bblVsGame_00_onLamp_00.brlan";

// Nothing uses this list. A part of the panes is only in the older layout
// vsBaseball_00.
static const char* const sPaneNames[] = {
    "N_score_00",
    "N_bso_00",
    "P_ballOn_00",
    "P_ballOn_01",
    "P_ballOn_02",
    "P_ballOn_03",
    "P_ballOn_04",
    "P_ballOn_05",
    "P_ballOn_06",
    "P_strikeOn_00",
    "P_strikeOn_01",
    "P_outOn_00",
    "P_outOn_01",
    "P_runnerOn_01",
    "P_runnerOn_02",
    "P_runnerOn_03",
    "T_playerL_00",
    "T_playerR_00",
    "T_scoreL_00",
    "T_scoreR_00",
    "P_arrow_00",
    "P_arrow_01",
    "N_3DL_00",
    "N_3DR_00",
    "T_L_00",
    "T_R_00",
    "T_game_00",
    "T_sbo_00",
    "T_sbo_01",
    "T_sbo_02",
};

/**
 * @brief Index of an animation, or of the first one of a group
 */
enum {
    EAnm_Runner = 0,
    EAnm_Ball = 3,
    EAnm_Strike = 6,
    EAnm_Out = 8,
    EAnm_TeamL = 10,
    EAnm_TeamR = 11,
    EAnm_ScoreL = 12,
    EAnm_ScoreR = 13,
    EAnm_PosSBO = 15, //!< Order of the balls and strikes
    EAnm_Max = 16
};

/**
 * @brief Index of a pane, or of the first one of a group. The lamps have the
 * same order as their animations.
 */
enum {
    EPane_Ball = 0,
    EPane_Strike = 3,
    EPane_Out = 5,
    EPane_Runner = 7,
    EPane_IconL = 10,
    EPane_IconR = 11,
    EPane_TextScoreL = 12,
    EPane_TextScoreR = 13,
    EPane_ScoreL = 14, //!< Same pane as EPane_IconL
    EPane_ScoreR = 15, //!< Same pane as EPane_IconR
    EPane_ArrowL = 16,
    EPane_ArrowR = 17,
    EPane_Inning = 18,
    EPane_Max = 21
};

static const int LAMP_NUM = 7; // 3 balls, 2 strikes and 2 outs
static const int MESSAGE_INNING = 0x5690;

// Not used. Possibly the positions of the icons.
static RPUtlVec3 sIconPosL(-290.0f, 150.0f, 0.0f);
static RPUtlVec3 sIconPosR(130.0f, 147.0f, 0.0f);

// Debug settings for the order of the strike, ball and out lamps. Nothing sets
// them.
static bool sIsForceSBO;
static bool sIsForceStart;
static bool sIsClearRate;
static bool sIsStop;
static bool sIsForceFrame;

RPBsbLytVsGame::RPBsbLytVsGame() : unk2C(0.0f) {
    mStrikeNum = 0;
    mBallNum = 0;
    mOutNum = 0;
    mCpuIndex[0] = 0;
    mIsCpu[0] = FALSE;
    mCpuIndex[1] = 0;
    mIsCpu[1] = FALSE;
}

RPBsbLytVsGame::~RPBsbLytVsGame() {}

/**
 * @brief Creates the tables and the icons. The CPU teams must be set before.
 */
void RPBsbLytVsGame::OnConfigure() {
    InitTables(EAnm_Max, EPane_Max);
    CreateIcons();
}

/**
 * @brief Loads the layout, the animations and the icons
 */
void RPBsbLytVsGame::OnLoadResource() {
    Load(ARC_NAME, LYT_NAME);

    CreateAnm(EAnm_Runner + 0, ANM_ON_RUNNER, -1);
    CreateAnm(EAnm_Runner + 1, ANM_ON_RUNNER, -1);
    CreateAnm(EAnm_Runner + 2, ANM_ON_RUNNER, -1);

    for (int i = 0; i < LAMP_NUM; i++) {
        CreateAnm(i + EAnm_Ball, ANM_ON_LAMP, -1);
    }

    CreateAnm(EAnm_ScoreL, ANM_CHANGE_SCORE, -1);
    CreateAnm(EAnm_ScoreR, ANM_CHANGE_SCORE, -1);
    CreateAnm(EAnm_TeamL, ANM_OFF_ON_LAMP, -1);
    CreateAnm(EAnm_TeamR, ANM_OFF_ON_LAMP, -1);
    CreateAnm(EAnm_PosSBO, ANM_POS_SBO, -1);

    FindPanes();

    for (int i = 0; i < cTeamNum; i++) {
        mpIcons[i]->LoadResource(NULL);
    }
}

/**
 * @brief Goes back to the start of a match
 */
void RPBsbLytVsGame::OnReset() {
    mStrikeNum = 0;
    mBallNum = 0;
    mOutNum = 0;

    mpLayout->unbindAllAnmObj();

    GetAnm(EAnm_Runner + 0)->ForceBind(GetPane(EPane_Runner + 0));
    GetAnm(EAnm_Runner + 1)->ForceBind(GetPane(EPane_Runner + 1));
    GetAnm(EAnm_Runner + 2)->ForceBind(GetPane(EPane_Runner + 2));

    GetAnm(EAnm_PosSBO)->ForceBind("N_b_00");
    GetAnm(EAnm_PosSBO)->ForceBind("N_S_00");

    // The Japanese version has the strikes above the balls
    if (sIsForceSBO) {
        if (sIsForceStart) {
            GetAnm(EAnm_PosSBO)->Reset();
        } else {
            GetAnm(EAnm_PosSBO)->JumpToEnd();
        }
    } else if (RPSysProjectLocal::GetInstance()->getRegion() ==
               RPSysProjectLocal::ERegion_NTSC_J) {
        GetAnm(EAnm_PosSBO)->JumpToEnd();
    } else {
        GetAnm(EAnm_PosSBO)->Reset();
    }

    if (sIsClearRate) {
        RPUtlLytAnm* pAnm = GetAnm(EAnm_PosSBO);
        pAnm->mpAnmObj->setRate(0.0f);
    }

    if (sIsStop) {
        GetAnm(EAnm_PosSBO)->mpAnmObj->stop();
    }

    if (sIsForceFrame) {
        RPUtlLytAnm* pAnm = GetAnm(EAnm_PosSBO);
        pAnm->mpAnmObj->setFrame(20.0f);
    }

    // Lamps, arrows and scores
    for (int i = 0; i < LAMP_NUM; i++) {
        GetAnm(i + EAnm_Ball)->ForceBind(GetPane(i));
    }

    GetAnm(EAnm_TeamL)->ForceBind(GetPane(EPane_ArrowL));
    GetAnm(EAnm_TeamR)->ForceBind(GetPane(EPane_ArrowR));
    GetAnm(EAnm_ScoreL)->ForceBind(GetPane(EPane_ScoreL));
    GetAnm(EAnm_ScoreR)->ForceBind(GetPane(EPane_ScoreR));
    GetAnm(EAnm_ScoreL)->ForceBind(GetPane(EPane_TextScoreL));
    GetAnm(EAnm_ScoreR)->ForceBind(GetPane(EPane_TextScoreR));

    for (int i = 0; i < LAMP_NUM; i++) {
        SetPaneVisible(i, false);
    }

    SetScore(0, 0);
    SetScore(1, 0);
    SetInning(1);

    // Letters for ball, strike and out
    RPSysMessage* pMessage = RPBsbGameText2D::GetInstance()->GetMessage();
    static_cast<RPSysLytTextBox*>(mpLayout->findTextBox("T_sbo_00"))
        ->setMessage(pMessage, 0x56B0, 0);
    static_cast<RPSysLytTextBox*>(mpLayout->findTextBox("T_sbo_01"))
        ->setMessage(pMessage, 0x56B0, 1);
    static_cast<RPSysLytTextBox*>(mpLayout->findTextBox("T_sbo_02"))
        ->setMessage(pMessage, 0x56B1, 2);

    mIsRunnerOn[0] = false;
    mIsRunnerOn[1] = false;
    mIsRunnerOn[2] = false;

    RPUtlLyt::OnCalculate();
}

/**
 * @brief Updates the layout
 */
BOOL RPBsbLytVsGame::OnCalculate() {
    RPUtlLyt::OnCalculate();
    return FALSE;
}

inline void RPBsbLytVsGame::DrawIcons() {
    GXColor color = {255, 255, 255, 255};
    RPSysLayout::drawKokeshiIcon(RPGrpRenderer::GetCurrentScreen(),
                                 GetPane(EPane_IconL), mpIcons[0], color);
    RPSysLayout::drawKokeshiIcon(RPGrpRenderer::GetCurrentScreen(),
                                 GetPane(EPane_IconR), mpIcons[1], color);
}

/**
 * @brief Draws the layout, and the icons on top of it
 */
BOOL RPBsbLytVsGame::OnUserDraw() {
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
 * @brief Takes the layout out of the list
 */
void RPBsbLytVsGame::OnExit() {
    Remove();
}

void RPBsbLytVsGame::SetCpuIndex(int team, int cpu) {
    mCpuIndex[team] = cpu;
}

void RPBsbLytVsGame::SetIsCpu(int team, BOOL isCpu) {
    mIsCpu[team] = isCpu;
}

void RPBsbLytVsGame::StartIn() {
    mpLayout->startDynAnmIn(0);
}

void RPBsbLytVsGame::StartOut() {
    mpLayout->startDynAnmOut(0);
}

/**
 * @brief Starts the animation of a score that changes
 * @details The icon of the team grows twice and the score blinks. The number
 * stays the same until SetScore.
 */
void RPBsbLytVsGame::PlayScore(int team) {
    GetAnm(team + EAnm_ScoreL)->Play();
}

bool RPBsbLytVsGame::IsScoreFinished(int team) {
    return IsAnmFinished(team + EAnm_ScoreL);
}

/**
 * @brief Shows which inning is played
 *
 * @param inning Inning, from 1. The text for 3 is also used for higher numbers.
 */
void RPBsbLytVsGame::SetInning(int inning) {
    RPSysMessage* pMessage = RPBsbGameText2D::GetInstance()->GetMessage();
    RPSysLytTextBox* pTextBox =
        static_cast<RPSysLytTextBox*>(GetPane(EPane_Inning));

    switch (inning) {
    case 1: {
        pTextBox->setMessage(pMessage, MESSAGE_INNING, 0);
        break;
    }

    case 2: {
        pTextBox->setMessage(pMessage, MESSAGE_INNING, 1);
        break;
    }

    case 3: {
        pTextBox->setMessage(pMessage, MESSAGE_INNING, 2);
        break;
    }

    default: {
        pTextBox->setMessage(pMessage, MESSAGE_INNING, 2);
        break;
    }
    }
}

/**
 * @brief Sets the number of a score
 */
void RPBsbLytVsGame::SetScore(int team, int score) {
    wchar_t text[32];

    // The result is not used
    RPBsbGameText2D::GetInstance()->GetMessage();
    RPSysStringUtility::GetStringHalfSizeNumber(score, text, 32);

    RPSysLytTextBox* pTextBox;
    if (team == 0) {
        pTextBox = static_cast<RPSysLytTextBox*>(GetPane(EPane_TextScoreL));
    } else {
        pTextBox = static_cast<RPSysLytTextBox*>(GetPane(EPane_TextScoreR));
    }

    pTextBox->setText(text);
}

/**
 * @brief Marks the team at bat with an arrow
 */
void RPBsbLytVsGame::SetTeam(int team) {
    if (team == 0) {
        GetAnm(EAnm_TeamL)->JumpToEnd();
        GetAnm(EAnm_TeamR)->Reset();
    } else {
        GetAnm(EAnm_TeamR)->JumpToEnd();
        GetAnm(EAnm_TeamL)->Reset();
    }
}

/**
 * @brief Shows the number of strikes. The lamp of a new one plays an animation.
 */
void RPBsbLytVsGame::SetStrikeNum(int num) {
    if (num > 0 && num < 3 && mStrikeNum < num) {
        GetAnm(num - 1 + EAnm_Strike)->Play();
    }

    for (int i = 0; i < 2; i++) {
        if (i < num) {
            SetPaneVisible(i + EPane_Strike, true);
        } else {
            SetPaneVisible(i + EPane_Strike, false);
        }
    }

    mStrikeNum = num;
}

/**
 * @brief Shows the number of balls. The lamp of a new one plays an animation.
 */
void RPBsbLytVsGame::SetBallNum(int num) {
    if (num > 0 && num < 4 && mBallNum < num) {
        GetAnm(num - 1 + EAnm_Ball)->Play();
    }

    for (int i = 0; i < 3; i++) {
        if (i < num) {
            SetPaneVisible(i + EPane_Ball, true);
        } else {
            SetPaneVisible(i + EPane_Ball, false);
        }
    }

    mBallNum = num;
}

/**
 * @brief Shows the number of outs. The lamp of a new one plays an animation.
 */
void RPBsbLytVsGame::SetOutNum(int num) {
    if (num > 0 && num < 3 && mOutNum < num) {
        GetAnm(num - 1 + EAnm_Out)->Play();
    }

    for (int i = 0; i < 2; i++) {
        if (i < num) {
            SetPaneVisible(i + EPane_Out, true);
        } else {
            SetPaneVisible(i + EPane_Out, false);
        }
    }

    mOutNum = num;
}

/**
 * @brief Shows a runner on a base
 *
 * @param base Base, 0 for first base
 */
void RPBsbLytVsGame::SetRunnerOn(int base) {
    if (!mIsRunnerOn[base]) {
        GetAnm(base)->Play();
        mIsRunnerOn[base] = true;
    }
}

/**
 * @brief Hides the runner on a base
 * @details The mark is invisible on the first frame of the animation.
 *
 * @param base Base, 0 for first base
 */
void RPBsbLytVsGame::SetRunnerOff(int base) {
    GetAnm(base)->mpAnmObj->play();
    GetAnm(base)->mpAnmObj->stop();
    mIsRunnerOn[base] = false;
}

/**
 * @brief Does nothing. The purpose is unknown.
 */
void RPBsbLytVsGame::VF_0x2C() {}

/**
 * @brief Creates the Mii icons of the two teams
 */
void RPBsbLytVsGame::CreateIcons() {
    RPSysMiddleDB* pMiddleDB =
        RPSportsBaseScene::GetInstance()->GetCpuData()->GetMiddleDB();

    RPSysKokeshiGenInfo info;

    info.SetWidth(128);
    info.SetHeight(128);
    info.SetOverSampling(true);
    info.SetIconBGType(RFLIconBG_Direct);
    info.SetIconBGColor(EGG::DrawGX::BLACK);
    info.SetEdgeWidth(3);
    info.SetIconView(RPSysKokeshiManager::cIconView_Front);
    info.SetEdge(true);

    for (int i = 0; i < cTeamNum; i++) {
        if (!mIsCpu[i]) {
            info.SetPlayerNo(i);
            info.SetGenType(RPSysKokeshiManager::cGenType_Player);
            info.SetEdgeColor(EGG::DrawGX::BLACK);
        } else {
            pMiddleDB->SetCurrentIndex(mCpuIndex[i]);

            RPSysKokeshiLocation location;
            location.SetDataSource(RFLDataSource_Middle);
            location.SetMiddleDB(pMiddleDB);

            info.SetGenType(RPSysKokeshiManager::cGenType_Friend);
            info.SetLocation(location);
            info.SetEdgeColor(EGG::DrawGX::BLACK);
        }

        mpIcons[i] = new RPSysKokeshiIcon(&info);
    }
}

/**
 * @brief Finds the panes and the text boxes
 */
void RPBsbLytVsGame::FindPanes() {
    SetPane(EPane_Runner + 0, mpLayout->findPane("P_runnerOn_01"));
    SetPane(EPane_Runner + 1, mpLayout->findPane("P_runnerOn_02"));
    SetPane(EPane_Runner + 2, mpLayout->findPane("P_runnerOn_03"));
    SetPane(EPane_Ball + 0, mpLayout->findPane("P_ballOn_00"));
    SetPane(EPane_Ball + 1, mpLayout->findPane("P_ballOn_01"));
    SetPane(EPane_Ball + 2, mpLayout->findPane("P_ballOn_02"));
    SetPane(EPane_Strike + 0, mpLayout->findPane("P_ballOn_03"));
    SetPane(EPane_Strike + 1, mpLayout->findPane("P_ballOn_04"));
    SetPane(EPane_Out + 0, mpLayout->findPane("P_ballOn_05"));
    SetPane(EPane_Out + 1, mpLayout->findPane("P_ballOn_06"));
    SetPane(EPane_ArrowL, mpLayout->findPane("P_arrow_00"));
    SetPane(EPane_ArrowR, mpLayout->findPane("P_arrow_01"));
    SetPane(EPane_IconL, mpLayout->findPane("N_3DL_00"));
    SetPane(EPane_IconR, mpLayout->findPane("N_3DR_00"));
    SetPane(EPane_TextScoreL, mpLayout->findTextBox("T_L_00"));
    SetPane(EPane_TextScoreR, mpLayout->findTextBox("T_R_00"));
    SetPane(EPane_ScoreL, mpLayout->findPane("N_3DL_00"));
    SetPane(EPane_ScoreR, mpLayout->findPane("N_3DR_00"));
    SetPane(EPane_Inning, mpLayout->findTextBox("T_game_00"));
}

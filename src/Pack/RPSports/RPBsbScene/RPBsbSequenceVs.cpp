#include <Pack/RPSports/RPBsbScene/RPBsbSequenceVs.h>

#include <Pack/RPAudio/archive/rp_Bsb_sound.h>
#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBsbScene/RPBsbBall.h>
#include <Pack/RPSports/RPBsbScene/RPBsbBatter.h>
#include <Pack/RPSports/RPBsbScene/RPBsbBatterManager.h>
#include <Pack/RPSports/RPBsbScene/RPBsbCamera.h>
#include <Pack/RPSports/RPBsbScene/RPBsbCameraData.h>
#include <Pack/RPSports/RPBsbScene/RPBsbConfig.h>
#include <Pack/RPSports/RPBsbScene/RPBsbCtrl.h>
#include <Pack/RPSports/RPBsbScene/RPBsbDrawManager.h>
#include <Pack/RPSports/RPBsbScene/RPBsbField.h>
#include <Pack/RPSports/RPBsbScene/RPBsbFielder.h>
#include <Pack/RPSports/RPBsbScene/RPBsbFielderManager.h>
#include <Pack/RPSports/RPBsbScene/RPBsbGameText2D.h>
#include <Pack/RPSports/RPBsbScene/RPBsbJudge.h>
#include <Pack/RPSports/RPBsbScene/RPBsbJudgeSequence.h>
#include <Pack/RPSports/RPBsbScene/RPBsbLytCommon.h>
#include <Pack/RPSports/RPBsbScene/RPBsbLytGameResult.h>
#include <Pack/RPSports/RPBsbScene/RPBsbLytPlayerInfo.h>
#include <Pack/RPSports/RPBsbScene/RPBsbLytVsGame.h>
#include <Pack/RPSports/RPBsbScene/RPBsbPitcher.h>
#include <Pack/RPSports/RPBsbScene/RPBsbRunner2D.h>
#include <Pack/RPSports/RPBsbScene/RPBsbRunnerManager.h>
#include <Pack/RPSports/RPBsbScene/RPBsbSpeed2D.h>
#include <Pack/RPSports/RPBsbScene/RPBsbVsScore2D.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsBaseScene.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsCpuData.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytSkillGraph.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytVsPlayer.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayer.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayerMgr.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsWipeText3D.h>
#include <Pack/RPSystem.h>
#include <Pack/RPUtility/RPUtlKokeshi.h>
#include <Pack/RPUtility/RPUtlMath.h>

//! Views of RPBsbDrawManager
enum { EView_Sub = 0, EView_Main = 2, EView_Text = 4, EView_Layout2 = 5 };

// NOTE: The names of the static variables are guesses. Times are in frames.

//! Until the fanfare of the "VS" screen
static f32 sVsFanfareDelay = 20.0f;
//! How long the screen stays blank after the "VS" screen
static f32 sVsFadeDelay = 20.0f;
//! Until the text for a called game
static f32 sGameSetDelay = 60.0f;
//! Until "Game set!"
static f32 sGameSetLength = 120.0f;
//! From "Game set!" to the text for the result
static f32 sWinnerDelay = 180.0f;
//! From the music to the fade
static f32 sWinnerFadeDelay = 60.0f;
//! From the fade to the table with the runs
static f32 sTableDelay = 20.0f;
//! From the guide to the line-up
static f32 sReadyLength = 30.0f;
//! Until "Play ball!", and from there to the game
static f32 sPlayBallDelay = 120.0f;
static f32 sPlayBallLength = 120.0f;
//! From the text for the result to the music
static f32 sWinnerLength = 200.0f;
//! For ChangeDemo: until the first fade, and how long the batter is shown
static f32 sChangeFadeDelay = 40.0f;
static f32 sChangeInfoLength = 100.0f;
//! For the two waits of ChangeDemo that have no effect
static f32 sChangeTextDelay = 10.0f;
static f32 sChangeWaitMin = 60.0f;
static f32 sChangeWaitRand = 25.0f;
//! From one player in the line to the next, along X and Z
static f32 sLineUpSpace = 5.0f;
static f32 sLineUpLength = 320.0f;
static f32 sLineUpAngle = NW4R_MATH_DEG_TO_RAD(-45.0f);

static f32 sVsTextY = 0.0f;
//! Debug setting that keeps the line-up on the screen. Nothing sets it.
static bool sIsLineUpHold = false;

//! First player of the first team. The second team has X and Z swapped.
static RPUtlVec3 sLineUpPos(5.0f, 0.0f, -5.0f);

static inline f32 Clamp(f32 x, f32 min, f32 max) {
    if (x > max) {
        x = max;
    } else if (x < min) {
        x = min;
    }

    return x;
}

inline RPBsbBatter* RPBsbSequenceVs::GetBatter(int team, int no) {
    if (team == 0) {
        return &mpBatters0[no];
    }

    return &mpBatters1[no];
}

inline RPBsbFielder* RPBsbSequenceVs::GetFielder(int team, int no) {
    if (team == 0) {
        return &mpFielders0[no];
    }

    return &mpFielders1[no];
}

/**
 * @brief Constructor. Connects the states with their functions.
 */
RPBsbSequenceVs::RPBsbSequenceVs()
    : mBatTeam(0),
      mScoreTeam(0),
      mIsChampion(false),
      mpSpeed(NULL),
      mpScore2D(NULL),
      mpRunner2D(NULL),
      mpLytCommon(NULL),
      mpLytVsGame(NULL),
      mpLytGameResult(NULL),
      mpLytPlayerInfo(NULL),
      mpBatters0(NULL),
      mpBatters1(NULL),
      mpFielders0(NULL),
      mpFielders1(NULL),
      mpFielderManager(NULL),
      mpRunnerManager(NULL),
      mpBatterManager(NULL),
      mpChangeDemo(NULL) {
    for (int i = 0; i < cTeamNum; i++) {
        mpPitchers[i] = NULL;
    }

    mVsIntroState.Set(this, &RPBsbSequenceVs::EnterVsIntro,
                      &RPBsbSequenceVs::CalcVsIntro);
    mLineUpState.Set(this, &RPBsbSequenceVs::EnterLineUp,
                     &RPBsbSequenceVs::CalcLineUp);
    mPlayBallState.Set(this, &RPBsbSequenceVs::EnterPlayBall,
                       &RPBsbSequenceVs::CalcPlayBall);
    mGameState.Set(this, &RPBsbSequenceVs::EnterGame,
                   &RPBsbSequenceVs::CalcGame);
    mGameSetState.Set(this, &RPBsbSequenceVs::EnterGameSet,
                      &RPBsbSequenceVs::CalcGameSet);
    mResultState.Set(this, &RPBsbSequenceVs::EnterResult,
                     &RPBsbSequenceVs::CalcResult);
    mVsEndState.Set(this, &RPBsbSequenceVs::EnterEnd,
                    &RPBsbSequenceVs::CalcEnd);
}

RPBsbSequenceVs::~RPBsbSequenceVs() {}

/**
 * @brief Creates the judge, the controllers, both teams, the ball and the
 * layouts
 */
void RPBsbSequenceVs::Configure(RPBsbConfig* pConfig) {
    RPBsbSequenceBase::Configure(pConfig);

    RPBsbField* pField = pConfig->mpField;
    RPUtlVec3 homePos = pField->GetHomePos();

    mpJudge = new RPBsbJudge();
    mpJudge->SetHomePos(homePos);
    mpJudge->mpSequence = this;

    RPSportsPlayerMgr* pPlayerMgr = RPSportsPlayerMgr::GetInstance();
    RPSportsPlayer* pPlayer0 = pPlayerMgr->GetPlayer(0);
    RPSportsPlayer* pPlayer1 = pPlayerMgr->GetPlayer(1);

    // Controllers
    if (IsNoCpu()) {
        mpCtrls[0] = new RPBsbPlayerCtrl(mpRemotes[0]);
        static_cast<RPBsbPlayerCtrl*>(mpCtrls[0])->mIsPro = pPlayer0->IsPro();
        mpCtrls[1] = new RPBsbPlayerCtrl(mpRemotes[1]);
        static_cast<RPBsbPlayerCtrl*>(mpCtrls[1])->mIsPro = pPlayer1->IsPro();
    } else {
        RPBsbConfig::Team* pTeams = pConfig->mTeams;

        for (int i = 0; i < cTeamNum; i++) {
            if (pTeams[i].isCpu) {
                RPBsbCpuCtrl* pCtrl = new RPBsbCpuCtrl();
                mpCtrls[i] = pCtrl;
                pCtrl->mpJudge = mpJudge;
            } else {
                mpCtrls[i] = new RPBsbPlayerCtrl(mpRemotes[0]);
                static_cast<RPBsbPlayerCtrl*>(mpCtrls[i])->mIsPro =
                    pPlayer0->IsPro();
            }
        }
    }

    mpCtrls[0]->mpConfig = pConfig;
    mpCtrls[0]->mTeam = 0;
    mpCtrls[1]->mpConfig = pConfig;
    mpCtrls[1]->mTeam = 1;

    // Managers and players
    mpFielderManager = new RPBsbFielderManager();
    mpFielderManager->Configure(pField);
    mpFielderManager->mpJudge = mpJudge;

    mpRunnerManager = new RPBsbRunnerManager();
    mpRunnerManager->mpSequence = this;
    mpRunnerManager->SetField(pField);

    mpBatterManager = new RPBsbBatterManager();
    mpBatterManager->SetField(pField);

    SetupCpu(pConfig);
    CreateBatters(pConfig);
    CreatePitchers(pConfig);

    mpCtrls[0]->SetPitcher(mpPitchers[0]);
    mpCtrls[0]->mpRival = mpPitchers[1];
    mpCtrls[1]->SetPitcher(mpPitchers[1]);
    mpCtrls[1]->mpRival = mpPitchers[0];

    CreateFielders(pConfig);

    mpBall = new RPBsbBall();
    mpBall->Create();

    RPBsbBall* pBall = mpBall;
    pBall->mScale.x = 1.0f;
    pBall->mScale.y = 1.0f;
    pBall->mScale.z = 1.0f;

    mpJudgeSequence = new RPBsbJudgeSequence();
    mpJudgeSequence->Configure(this);

    // With two players, the board shows the view of the other camera
    if (IsNoCpu()) {
        RPBsbDrawManager::GetInstance()->SetupSubView();
        pField->SetBoardType(RPBsbField::EBoard_Screen);
    } else {
        pField->SetBoardType(RPBsbField::EBoard_Score);
    }

    // Layouts
    mpLytCommon = new RPBsbLytCommon();
    mpLytCommon->OnConfigure();

    mpSpeed = new RPBsbSpeed2D();
    mpSpeed->OnConfigure();
    mpSpeed->mpLyt = mpLytCommon;

    mpLytVsGame = new RPBsbLytVsGame();
    mpLytVsGame->SetCpuIndex(0, mpBatters0->mCpuIndex);
    mpLytVsGame->SetCpuIndex(1, mpBatters1->mCpuIndex);
    mpLytVsGame->SetIsCpu(0, mpBatters0->mIsCpu);
    mpLytVsGame->SetIsCpu(1, mpBatters1->mIsCpu);
    mpLytVsGame->OnConfigure();

    mpRunner2D = new RPBsbRunner2D();
    mpRunner2D->OnConfigure();
    mpRunner2D->mpLyt = mpLytVsGame;

    mpScore2D = new RPBsbVsScore2D(mpJudge->mpScore);
    mpScore2D->OnConfigure();
    mpScore2D->SetLyt(mpLytVsGame);

    mpLytPlayerInfo = new RPBsbLytPlayerInfo();
    mpLytPlayerInfo->OnConfigure();

    mpLytGameResult = new RPBsbLytGameResult();
    mpLytGameResult->OnConfigure();

    pField->SetBoardCpuIndex(0, mpBatters0->mCpuIndex);
    pField->SetBoardCpuIndex(1, mpBatters1->mCpuIndex);
    pField->SetBoardCpu(0, mpBatters0->mIsCpu);
    pField->SetBoardCpu(1, mpBatters1->mIsCpu);
    pField->CreateIcons();

    mpChangeDemo = new ChangeDemo();
    mpChangeDemo->mpSequence = this;
    mpChangeDemo->mpCamera = mpCameras[0];
}

/**
 * @brief Changes the color of the clothes of a player
 */
static inline void SetClothColor(RPSysKokeshiManager* const pManager,
                                 RPUtlKokeshi* pKokeshi,
                                 const GXColor& rColor) {
    GXColor skin = pKokeshi->GetSkinColor();

    if (pKokeshi->GetBodyModel() != NULL) {
        pManager->SetMatColor(pKokeshi->GetBodyModel(), rColor, skin);
    }

    if (pKokeshi->GetLeftHand() != NULL) {
        pManager->SetMatColor(pKokeshi->GetLeftHand(), rColor, skin);
    }

    if (pKokeshi->GetRightHand() != NULL) {
        pManager->SetMatColor(pKokeshi->GetRightHand(), rColor, skin);
    }
}

/**
 * @brief Loads the ball, the players and the layouts
 */
void RPBsbSequenceVs::LoadResource() {
    RPBsbBatter* pBatter;
    RPBsbFielder* pFielder;

    RPBsbSequenceBase::LoadResource();

    mpBall->LoadResource();

    for (int i = 0; i < cTeamNum; i++) {
        pBatter = GetBatter(i, 0);

        for (int j = 0; j < cPlayerNum; j++, pBatter++) {
            pBatter->Create();
        }
    }

    for (int i = 0; i < cTeamNum; i++) {
        mpPitchers[i]->Create();
    }

    mpScore2D->OnLoadResource();
    mpRunner2D->OnLoadResource();
    mpSpeed->OnLoadResource();

    // The gear of the fielders has the color of the first batter
    int colors[cTeamNum];
    colors[0] = mpBatters0->mpKokeshi->GetAdditionalInfo().color;
    colors[1] = mpBatters1->mpKokeshi->GetAdditionalInfo().color;

    for (int i = 0; i < cTeamNum; i++) {
        pFielder = GetFielder(i, 0);

        for (int j = 0; j < cPlayerNum; j++, pFielder++) {
            pFielder->mTeamColor = colors[i];
            pFielder->Create();
        }
    }

    // All players of a team wear the clothes of the first batter
    GXColor clothColors[cTeamNum];
    clothColors[0] = mpBatters0->mpKokeshi->GetFavoriteColor();
    clothColors[1] = mpBatters1->mpKokeshi->GetFavoriteColor();

    for (int i = 0; i < cPlayerNum; i++) {
        SetClothColor(RP_GET_INSTANCE(RPSysKokeshiManager),
                      mpFielders0[i].mpKokeshi, clothColors[0]);
    }

    for (int i = 0; i < cPlayerNum; i++) {
        SetClothColor(RP_GET_INSTANCE(RPSysKokeshiManager),
                      mpFielders1[i].mpKokeshi, clothColors[1]);
    }

    for (int i = 0; i < cPlayerNum; i++) {
        SetClothColor(RP_GET_INSTANCE(RPSysKokeshiManager),
                      mpBatters0[i].mpKokeshi, clothColors[0]);
    }

    for (int i = 0; i < cPlayerNum; i++) {
        SetClothColor(RP_GET_INSTANCE(RPSysKokeshiManager),
                      mpBatters1[i].mpKokeshi, clothColors[1]);
    }

    SetClothColor(RP_GET_INSTANCE(RPSysKokeshiManager),
                  mpPitchers[0]->mpKokeshi, clothColors[0]);
    SetClothColor(RP_GET_INSTANCE(RPSysKokeshiManager),
                  mpPitchers[1]->mpKokeshi, clothColors[1]);

    mpLytCommon->OnLoadResource();
    mpLytVsGame->OnLoadResource();
    mpLytPlayerInfo->OnLoadResource();
    mpLytGameResult->OnLoadResource();

    if (IsNoCpu()) {
        mpConfig->mpField->SetBoardCapture();
    }
}

/**
 * @brief Resets the players, the managers and the layouts
 */
void RPBsbSequenceVs::Reset() {
    // MATCH: The order of these declarations
    int position;
    RPBsbBatter* pBatter;
    int team;

    RPBsbSequenceBase::Reset();

    mpBall->Reset();

    for (int i = 0; i < cTeamNum; i++) {
        pBatter = GetBatter(i, 0);

        for (int j = 0; j < cPlayerNum; j++, pBatter++) {
            pBatter->Reset();
        }
    }

    for (int i = 0; i < cTeamNum; i++) {
        mpPitchers[i]->Reset();
    }

    mpScore2D->OnReset();
    mpRunner2D->OnReset();
    mpSpeed->OnReset();
    mpLytGameResult->OnReset();
    mpLytCommon->OnReset();
    mpLytVsGame->OnReset();
    mpLytPlayerInfo->OnReset();
    mpChangeDemo->OnReset();

    for (team = 0; team < cTeamNum; team++) {
        RPBsbFielder* pFielder = GetFielder(team, 0);

        for (position = 0; position < cPlayerNum; position++, pFielder++) {
            pFielder->Reset();
        }
    }

    mpFielderManager->Reset();
    mpRunnerManager->Reset();
    mpBatterManager->Reset();
}

/**
 * @brief Updates the controllers and runs the current state
 *
 * @return FALSE. The end state is never used.
 */
BOOL RPBsbSequenceVs::Update(f32 step) {
    mFrameStep = step;
    CalcCtrls(step);
    Calc();
    CalcTime(step);

    return IsCurrentState(&mVsEndState);
}

/**
 * @brief Draws the players and the ball
 */
void RPBsbSequenceVs::CalcView() {
    RPBsbSequenceBase::CalcView();

    if (mpBatter != NULL) {
        mpBatter->CalcFace();
    }

    mpJudge->CalcView();
    mpBall->CalcView();

    if (mpPitcher != NULL) {
        mpPitcher->CalcFace();
    }

    RPBsbFielderManager* pManager = mpFielderManager;
    RPUtlVec3 cameraPos;
    cameraPos = mpConfig->mpCameraData0->mPos;
    pManager->mCameraPos = cameraPos;
    mpFielderManager->CalcView();
    mpRunnerManager->CalcView();
    mpBatterManager->CalcView();
}

/**
 * @brief Cleans up the layouts
 */
void RPBsbSequenceVs::Exit() {
    RPBsbSequenceBase::Exit();

    mpScore2D->OnExit();
    mpRunner2D->OnExit();
    mpSpeed->OnExit();
    mpLytGameResult->OnExit();
    mpLytCommon->OnExit();
    mpLytVsGame->OnExit();
    mpLytPlayerInfo->OnExit();
    mpChangeDemo->OnExit();
}

/**
 * @brief Chooses the CPU players of both teams
 * @details An ID is the rank of the CPU player, 0 is the strongest. The CPU
 * team starts with the player who fits its skill. The others are weaker and
 * weaker, and stronger ones follow when there are no weaker ones. The other
 * team starts at a random ID and gets the next IDs that are left. With two
 * players, both teams together get 18 IDs in a row from a random one on.
 */
void RPBsbSequenceVs::SetupCpu(RPBsbConfig* pConfig) {
    int used[100];
    int num = RPSportsBaseScene::GetInstance()->GetCpuData()->GetNum();
    int next = RPUtlMath::RandI(num);

    for (int i = 0; i < num; i++) {
        used[i] = FALSE;
    }

    mIsChampion = false;

    // The skill is random for a player with a skill level of 1300 or more
    f32 skill = pConfig->mSkill;
    if (RPSportsPlayerMgr::GetInstance()->GetPlayer(-1)->GetSkillLevel(0) >=
        1300.0f) {
        skill = Clamp(RPUtlMath::RandF(1.1f), 0.0f, 1.0f);
    }

    if (pConfig->mTeams[1].isCpu) {
        int best = static_cast<int>((1.0f - skill) * (num - 1));
        int cpu = best;

        if (best == 0) {
            mIsChampion = true;
        }

        for (int i = 0; i < cPlayerNum; i++) {
            mCpuID[1][i] = cpu;
            used[cpu] = TRUE;

            cpu = cpu >= best ? cpu + 1 : cpu - 1;
            if (cpu >= num) {
                cpu = best - 1;
            }
        }

        // Team of the player
        for (int i = 0; i < cPlayerNum; i++) {
            for (int j = 0; j < num; j++) {
                if (!used[next]) {
                    break;
                }

                next++;
                next %= num;
            }

            mCpuID[0][i] = next;
            used[next] = TRUE;
            next++;
            next %= num;
        }
    } else {
        for (int i = 0; i < cTeamNum; i++) {
            for (int j = 0; j < cPlayerNum; j++) {
                mCpuID[i][j] = next;
                used[next] = TRUE;
                next++;
                next %= num;
            }
        }
    }
}

/**
 * @brief Gets the remote channel of a team, or -1 for the CPU
 */
static inline int GetChannel(const RPBsbConfig::Team* pTeam, int team) {
    if (pTeam->isCpu) {
        return -1;
    }

    return RPSportsPlayerMgr::GetInstance()->GetChannel(team);
}

/**
 * @brief Creates the batters of both teams
 * @details The first batter of a player's team is the player.
 */
void RPBsbSequenceVs::CreateBatters(RPBsbConfig* pConfig) {
    RPUtlVec3 homePos = pConfig->mpField->GetHomePos();

    mpBatters0 = new RPBsbBatter[cPlayerNum];
    mpBatters1 = new RPBsbBatter[cPlayerNum];

    int number = 0;

    for (int i = 0; i < cPlayerNum; i++) {
        for (int j = 0; j < cTeamNum; j++) {
            RPBsbConfig::Team* pTeam = &pConfig->mTeams[j];
            int channel = GetChannel(pTeam, j);

            RPBsbBatter* pBatter = GetBatter(j, i);

            if (pTeam->isCpu) {
                pBatter->mIsCpu = TRUE;
                pBatter->mIsCpuTeam = true;
            } else {
                pBatter->mIsCpu = i != 0;
                pBatter->mIsCpuTeam = false;
            }

            // The team comes from the Mii Channel if the Mii of the player does
            RPBsbBatter* pFirst = GetBatter(j, 0);
            if (i > 0) {
                pBatter->mIsOfficial = pFirst->IsOfficial();
            }

            pBatter->mCpuID = mCpuID[j][i];
            pBatter->SetTeam(j, channel);
            pBatter->mPlayerNo = number++;
            pBatter->mPosition = 0; // Not a fielder
            pBatter->mBattingNo = i + 1;
            pBatter->LoadResource();
            pBatter->mHomePlatePos = homePos;

            if (!pFirst->mIsCpu) {
                pBatter->mIsLeftHanded = pTeam->handSecondary;
            } else {
                pBatter->InitCpuBatHand();
            }

            pBatter->SetCtrl(mpCtrls[j]);
            pBatter->mIsBuntEnabled = false;
        }
    }
}

/**
 * @brief Creates the pitcher of both teams, with the Mii of the first batter
 */
void RPBsbSequenceVs::CreatePitchers(RPBsbConfig* pConfig) {
    RPUtlVec3 homePos = pConfig->mpField->GetHomePos();

    // Numbers after those of the batters
    int numbers[cTeamNum];
    numbers[0] = 18;
    numbers[1] = 19;

    for (int i = 0; i < cTeamNum; i++) {
        mpPitchers[i] = new RPBsbPitcher();

        RPBsbConfig::Team* pTeam = &pConfig->mTeams[i];
        int channel = GetChannel(pTeam, i);

        if (pTeam->isCpu) {
            mpPitchers[i]->mIsCpu = TRUE;
            mpPitchers[i]->mIsCpuTeam = true;
        } else {
            mpPitchers[i]->mIsCpu = FALSE;
            mpPitchers[i]->mIsCpuTeam = false;
        }

        mpPitchers[i]->mCpuID = mCpuID[i][0];
        mpPitchers[i]->SetTeam(i, channel);
        mpPitchers[i]->mPlayerNo = numbers[i];
        mpPitchers[i]->mPosition = RPBsbFielder::EPosition_Pitcher;

        if (!mpPitchers[i]->mIsCpu) {
            mpPitchers[i]->mIsLeftHanded = pTeam->handPrimary;
        } else {
            mpPitchers[i]->InitCpuHand();
        }

        mpPitchers[i]->LoadResource();
        mpPitchers[i]->mpManager = mpFielderManager;
        mpPitchers[i]->mHomePlatePos = homePos;
        mpPitchers[i]->mStartFrame = 30.0f;
        mpPitchers[i]->SetCtrl(mpCtrls[i]);
    }
}

/**
 * @brief Creates the fielders of both teams, with the Miis of the batters
 * @details A fielder has the same number as his batter, and the first batter is
 * the pitcher.
 */
void RPBsbSequenceVs::CreateFielders(RPBsbConfig* pConfig) {
    RPBsbField* pField = pConfig->mpField;
    RPUtlVec3 homePos = pField->GetHomePos();

    mpFielders0 = new RPBsbFielder[cPlayerNum];
    mpFielders1 = new RPBsbFielder[cPlayerNum];

    RPSysKokeshiGenInfo info;
    int number = 0;

    for (int i = 0; i < cPlayerNum; i++) {
        for (int j = 0; j < cTeamNum; j++) {
            RPBsbConfig::Team* pTeam = &pConfig->mTeams[j];
            int channel = GetChannel(pTeam, j);

            RPBsbFielder* pFielder = GetFielder(j, i);
            RPBsbBatter* pBatter = GetBatter(j, i);

            // The batters play in the field too
            info = pBatter->mpKokeshi->GetGenInfo();

            if (pTeam->isCpu) {
                pFielder->mIsCpu = TRUE;
                pFielder->mIsCpuTeam = true;
            } else {
                pFielder->mIsCpu = i != 0;
                pFielder->mIsCpuTeam = false;
            }

            // mIsOfficial has no effect, because the Mii is already chosen
            if (i > 0) {
                pFielder->mIsOfficial = mpFielders0->IsOfficial();
            } else {
                pFielder->mIsLeftHanded = mpPitchers[j]->mIsLeftHanded;
            }

            pFielder->mCpuID = mCpuID[j][i];
            pFielder->SetTeam(j, channel);

            int position = i + 1;
            if (position > 9) {
                position = 10;
            }

            pFielder->mPlayerNo = number++;
            pFielder->mPosition = position;
            pFielder->mpManager = mpFielderManager;
            pFielder->SetCtrl(mpCtrls[j]);
            pFielder->mpField = pField;
            pFielder->CreateKokeshi(info);
            pFielder->mHomePlatePos = homePos;
        }
    }
}

/**
 * @brief Puts the layouts into the list, then starts the "VS" screen
 */
void RPBsbSequenceVs::CalcInit() {
    StartPlay();
    mBatTeam = 0;

    mpLytCommon->OnReset();
    mpLytCommon->Insert(0x3FFE, NULL);
    mpScore2D->Insert(0x4000, NULL);
    mpRunner2D->Insert(0x4000, NULL);
    mpLytVsGame->Insert(0x3FFE, NULL);
    mpChangeDemo->Insert(0x4000, NULL);
    mpScore2D->OnReset();
    mpRunner2D->OnReset();
    mpLytVsGame->OnReset();

    RPBsbDrawManager::GetInstance()->SetScreenEnable(false, false);
    SetNextState(&mVsIntroState);
}

/**
 * @brief Moves the pitcher, the fielders and the runners
 *
 * @param step Time in frames
 */
inline void RPBsbSequenceVs::CalcPlayers(f32 step) {
    RPBsbBall* pBall = mpBall;

    mpPitcher->mpBall = pBall;
    mpPitcher->Move(step);

    mpFielderManager->mpBall = pBall;
    mpFielderManager->Calc(step);
    mpConfig->mpField->CollideFielders(mpFielderManager);

    mpRunnerManager->Calc(step);
    mpBatterManager->Calc(step);
}

/**
 * @brief Sets the teams up and shows a player of each team with its own camera
 */
void RPBsbSequenceVs::EnterVsIntro() {
    ChangeSide(TRUE);

    bool isNoCpu = IsNoCpu();

    mpCameras[0]->mpAvatar = mpBatter;
    mpCameras[0]->mpSequence = this;
    mpCameras[0]->mpFielderManager = mpFielderManager;
    mpCameras[0]->SetMode(RPBsbCamera::EMode_VsBatter);
    mpCameras[0]->mIsNoCpu = isNoCpu;
    mpCameras[1]->SetMode(RPBsbCamera::EMode_VsPitcher);
    mpCameras[1]->mIsNoCpu = isNoCpu;

    RPBsbDrawManager::GetInstance()->SetEffectEnable(false);

    mStep = 0;
    mTimer = 0.0f;
}

/**
 * @brief Shows the "VS" screen until a player presses the A button
 */
void RPBsbSequenceVs::CalcVsIntro() {
    CalcBatter(mFrameStep);
    CalcPlayers(mFrameStep);

    mTimer += mFrameStep;

    switch (mStep) {
    // Open the screen
    case 0: {
        if (mTimer > 1.0f) {
            RPSportsBaseScene::GetInstance()->GetWipeText3D()->StartSlide(
                EView_Text, EView_Main, EView_Sub);
            RPSportsBaseScene::GetInstance()->GetWipeText3D()->StartText(
                EView_Text, RPSportsText3D::EType_Vs, false, 0.0f, sVsTextY);

            for (int i = 0; i < cTeamNum; i++) {
                RPBsbBatter* pBatter = GetBatter(i, 0);

                if (mpConfig->mTeams[i].isCpu) {
                    RPSportsBaseScene::GetInstance()->GetLytVsPlayer()->SetCpu(
                        pBatter->mCpuIndex);
                }
            }

            RPSportsBaseScene::GetInstance()->GetLytVsPlayer()->SetEndTime(
                30.0f);
            RPSportsBaseScene::GetInstance()->GetLytVsPlayer()->Open();

            mTimer = 0.0f;
            mStep++;
        }
        break;
    }

    case 1: {
        if (mTimer > sVsFanfareDelay) {
            StartFanfare(FANFARE_VS);
            mStep++;
        }
        break;
    }

    // Wait for the button, then fade out
    case 2: {
        if (RPSportsBaseScene::GetInstance()->GetLytVsPlayer()->IsEnd()) {
            static_cast<RPSysScene*>(mpOwner)->setSceneFadeColor(
                nw4r::ut::Color());
            static_cast<RPSysScene*>(mpOwner)->startFadeOut();

            if (!IsNoCpu()) {
                RPBsbDrawManager::GetInstance()->SetScreenEnable(true, false);
            }

            mStep++;
        }
        break;
    }

    // Close the screen while nobody sees it
    case 3: {
        if (static_cast<RPSysScene*>(mpOwner)->isSceneBlank()) {
            RPSportsBaseScene::GetInstance()->GetWipeText3D()->EndSlide();
            RPSportsBaseScene::GetInstance()->GetWipeText3D()->StopText(
                RPSportsText3D::EType_Vs);
            RPBsbDrawManager::GetInstance()->SetEffectEnable(true);

            mTimer = 0.0f;
            mStep++;
        }
        break;
    }

    // Fade in to the guide or to the line-up
    case 4: {
        if (mTimer > sVsFadeDelay) {
            static_cast<RPSysScene*>(mpOwner)->startFadeIn();

            if (IsNeedGuide()) {
                mpCameras[0]->SetMode(RPBsbCamera::EMode_Pitch);
                SetNextState(&mGuideState);
            } else {
                SetNextState(&mLineUpState);
            }
        }
        break;
    }
    }
}

void RPBsbSequenceVs::EnterReady() {
    mStep = 0;
    mTimer = 0.0f;
}

/**
 * @brief Waits a moment after the guide, then fades to the line-up
 */
void RPBsbSequenceVs::CalcReady() {
    f32 step = mFrameStep;
    RPSportsWipeText3D* pWipe =
        RPSportsBaseScene::GetInstance()->GetWipeText3D();

    RPBsbSequenceBase::CalcPlay(step);
    mTimer += step;

    switch (mStep) {
    case 0: {
        if (mTimer > sReadyLength) {
            pWipe->StartFade(EView_Layout2, 1);
            SetNextState(&mLineUpState);
        }
        break;
    }
    }
}

/**
 * @brief Shows both teams on the field, without the pitcher
 */
void RPBsbSequenceVs::EnterLineUp() {
    RPBsbBatter* pBatter;

    mStep = 0;
    mTimer = 0.0f;

    mpBall->Reset();
    mpCtrls[mBatTeam]->SetRole(FALSE);
    mpCtrls[mBatTeam ^ 1]->SetRole(TRUE);

    mpCameras[0]->SetMode(RPBsbCamera::EMode_LineUp);
    mpCameras[0]->SetFocusEnable(true);

    RPBsbDrawManager::GetInstance()->SetEffectEnable(false);
    RPBsbDrawManager::GetInstance()->SetScreenEnable(true, false);
    mpConfig->mpField->SetBoardType(RPBsbField::EBoard_Score);

    for (int i = 0; i < cTeamNum; i++) {
        pBatter = GetBatter(i, 0);

        for (int j = 0; j < cPlayerNum; j++, pBatter++) {
            pBatter->Reset();
            pBatter->StartStandby();
        }
    }

    ShowPitcher(FALSE, FALSE);

    StartSystemSe(SE_TR_KanseiPlayBall);
    StartFanfare(FANFARE_Form_A_Line);
}

/**
 * @brief Lets both teams stand in two lines for a while, then fades out
 * @details The batter objects are the players in the lines.
 */
void RPBsbSequenceVs::CalcLineUp() {
    RPBsbBatter* pBatter;
    RPUtlVec3 cameraPos;

    f32 step = mFrameStep;
    RPSportsWipeText3D* pWipe =
        RPSportsBaseScene::GetInstance()->GetWipeText3D();
    cameraPos = mpConfig->mpCameraData0->mPos;

    RPUtlVec3 space(1.0f, 0.0f, 1.0f);
    space *= sLineUpSpace;

    for (int i = 0; i < cTeamNum; i++) {
        RPUtlVec3 pos;
        pos = static_cast<const nw4r::math::VEC3&>(sLineUpPos);

        EGG::Matrix34f mtx;
        RPUtlMath::Identity(&mtx);

        if (i == 0) {
            pBatter = mpBatters0;
            RPUtlMath::RotXYZRad(&mtx, 0.0f, sLineUpAngle, 0.0f);
        } else {
            pBatter = mpBatters1;
            RPUtlMath::RotXYZRad(&mtx, 0.0f, NW4R_MATH_PI + sLineUpAngle, 0.0f);

            f32 x = pos.x;
            pos.x = pos.z;
            pos.z = x;
        }

        for (int j = 0; j < cPlayerNum; j++, pBatter++) {
            mtx(0, 3) = pos.x;
            mtx(1, 3) = pos.y;
            mtx(2, 3) = pos.z;

            pBatter->mCameraPos = cameraPos;
            pBatter->SetMtx(mtx);
            pBatter->CalcSwing(false, 1.0f, 0.0f);

            if (pBatter != mpBatter) {
                pBatter->CalcFace();
            }

            pos += space;
        }
    }

    mTimer += step;

    switch (mStep) {
    case 0: {
        if (mTimer > sLineUpLength && !sIsLineUpHold) {
            pWipe->StartFade(EView_Layout2, 1);
            SetNextState(&mPlayBallState);
        }
        break;
    }
    }
}

/**
 * @brief Puts the batter in his place and sends the fielders to theirs
 */
void RPBsbSequenceVs::EnterPlayBall() {
    mpBall->Reset();
    mpBatter->Reset();
    SetBatterPos(mpBatter);

    if (IsNoCpu()) {
        RPBsbDrawManager::GetInstance()->SetScreenEnable(true, true);
        mpConfig->mpField->SetBoardType(RPBsbField::EBoard_Screen);
    }

    mpCameras[0]->SetFocusEnable(false);
    RPBsbDrawManager::GetInstance()->SetEffectEnable(true);

    SetupCameras();
    mpCameras[0]->SetMode(RPBsbCamera::EMode_PlayBall);
    mpCameras[1]->SetMode(RPBsbCamera::EMode_Pitch);

    ShowPitcher(FALSE, TRUE);
    PlaceFielders();

    mStep = 0;
    mTimer = 0.0f;
}

/**
 * @brief Says "Play ball!", then starts the game
 */
void RPBsbSequenceVs::CalcPlayBall() {
    CalcBatter(mFrameStep);
    CalcPlayers(mFrameStep);

    mTimer += mFrameStep;

    switch (mStep) {
    case 0: {
        if (mTimer > sPlayBallDelay) {
            StartSound(VOICE_TR_PlayBall);
            StartTextPlayBall();
            mpScore2D->Show();

            mTimer = 0.0f;
            mStep++;
        }
        break;
    }

    case 1: {
        if (mTimer > sPlayBallLength) {
            SetNextState(&mGameState);
        }
        break;
    }
    }
}

/**
 * @brief Starts mpJudgeSequence, which runs the plays
 */
void RPBsbSequenceVs::EnterGame() {
    mTimer = 0.0f;
    mpJudgeSequence->RPUtlBaseSequence::Reset();
}

/**
 * @brief Moves the ball and the players, judges the play and runs
 * mpJudgeSequence
 */
void RPBsbSequenceVs::CalcGame() {
    f32 step = mFrameStep;

    CalcBall(mpBall, step);
    CalcPlayers(step);

    SetJudgeInput(mpJudge->mpInput);
    mpJudge->Update();

    mpJudgeSequence->mFrameStep = step;
    mpJudgeSequence->Calc();

    if (mpJudgeSequence->IsEnd()) {
        SetNextState(&mGameSetState);
    }
}

/**
 * @brief Lets the judge decide who has won
 */
void RPBsbSequenceVs::EnterGameSet() {
    mStep = 0;
    mTimer = 0.0f;
    mpJudge->FinishGame();
}

/**
 * @brief Says "Game set!", shows the winner and then the table with the runs
 */
void RPBsbSequenceVs::CalcGameSet() {
    RPBsbGameText2D* pGameText = mpGameText;
    RPSportsWipeText3D* const pWipe =
        RPSportsBaseScene::GetInstance()->GetWipeText3D();
    u32 flags;
    RPSportsPlayer* pPlayer;

    pPlayer = RPSportsPlayerMgr::GetInstance()->GetPlayer(-1);
    flags = mpJudge->mFlags;

    mTimer += mFrameStep;

    switch (mStep) {
    // Tell why the game ends early
    case 0: {
        CalcBatter(mFrameStep);
        CalcPlayers(mFrameStep);

        if (flags & RPBsbJudge::cFlag_Called) {
            if (mTimer > sGameSetDelay) {
                pGameText->Show(RPBsbGameText2D::EText_Called, false);
                mTimer = 0.0f;
                mStep++;
            }
        } else {
            mStep++;
        }
        break;
    }

    // "Game set!"
    case 1: {
        CalcBatter(mFrameStep);
        CalcPlayers(mFrameStep);

        if (mTimer > sGameSetLength) {
            StartTextGameSet();
            StartSound(VOICE_TR_GameSet);
            StartSystemSe(SE_TR_KanseiGameSet);

            mTimer = 0.0f;
            mStep++;
        }
        break;
    }

    // Show who has won
    case 2: {
        CalcBatter(mFrameStep);
        CalcPlayers(mFrameStep);

        if (mTimer > sWinnerDelay) {
            if (IsNoCpu()) {
                if (flags & RPBsbJudge::cFlag_Tie) {
                    StartTextResult(EView_Text, 0, true);
                } else {
                    mpBall->Reset();
                    StartTextResult(EView_Text, 1, true);

                    // Show the pitcher of the first team. For the second team
                    // show the pitcher if it was not at bat last, else its
                    // first batter.
                    if (flags & RPBsbJudge::cFlag_Win0) {
                        mpCameras[0]->SetMode(RPBsbCamera::EMode_PitcherWin);
                    } else if (mScoreTeam == 0) {
                        mpCameras[0]->SetMode(RPBsbCamera::EMode_PitcherWin);
                    } else {
                        NextBatter(FALSE, TRUE);
                        mpBatter->mIsLooking = false;
                        mpBatter->mIsVisible = true;
                        mpCameras[0]->SetMode(RPBsbCamera::EMode_BatterWin);
                    }
                }
            } else if (flags & RPBsbJudge::cFlag_Tie) {
                StartTextResult(EView_Text, 0, true);
            } else if (flags & RPBsbJudge::cFlag_Win0) {
                StartTextResult(EView_Text, 1, true);

                if (mIsChampion) {
                    pPlayer->SetDefeatChampion();
                }
            } else {
                StartTextResult(EView_Text, -1, true);
            }

            mTimer = 0.0f;
            mStep++;
        }
        break;
    }

    // Start the music
    case 3: {
        CalcBatter(mFrameStep);
        CalcPlayers(mFrameStep);

        if (mTimer > sWinnerLength) {
            StartStream(0); // Music of a match
            mTimer = 0.0f;
            mStep++;
        }
        break;
    }

    // Fade to the last view
    case 4: {
        CalcBatter(mFrameStep);
        CalcPlayers(mFrameStep);

        if (mTimer > sWinnerFadeDelay) {
            pWipe->StartFade(EView_Layout2, 1);
            mStep++;
        }
        break;
    }

    case 5: {
        mpCameras[0]->SetMode(RPBsbCamera::EMode_Result);
        mTimer = 0.0f;
        mStep++;
        break;
    }

    // Open the table and wait until it closes
    case 6: {
        if (mTimer > sTableDelay) {
            RPSportsBaseScene::GetInstance()->SetPauseEnable(FALSE);

            mpLytGameResult->mpIcons[0] = mpLytVsGame->mpIcons[0];
            mpLytGameResult->mpIcons[1] = mpLytVsGame->mpIcons[1];
            mpLytGameResult->Open(mpJudge);
            mpConfig->mpField->mIsCheerOn = false;

            mTimer = 0.0f;
            mStep++;
        }
        break;
    }

    case 7: {
        if (mpLytGameResult->IsEnd()) {
            SetNextState(&mResultState);
        }
        break;
    }
    }
}

/**
 * @brief Computes the new skill level and starts the result sequence of the
 * scene
 * @details new = 0.91 * old + 150 * skill of the CPU + bonus. The bonus grows
 * with the lead in hit points (RPBsbJudge::GetHitPoints), up to about 153. A
 * match between two players does not change the level.
 */
void RPBsbSequenceVs::EnterResult() {
    if (!IsNoCpu()) {
        RPSportsPlayerMgr::GetInstance()->GetPlayer(-1)->AddStandardPlayCount(
            1);
    }

    RPSportsLytSkillGraph* pSkillGraph =
        RPSportsBaseScene::GetInstance()->GetLytSkillGraph();
    RPBsbScore* pScore = mpJudge->mpScore;

    int score0 = pScore->GetTotal(0);
    int score1 = pScore->GetTotal(1);
    int hit0 = mpJudge->GetHitPoints(0);
    int hit1 = mpJudge->GetHitPoints(1);

    int scoreDiff;
    int hitDiff;
    if (mpCtrls[0]->IsCpu()) {
        scoreDiff = score1 - score0;
        hitDiff = hit1 - hit0;
    } else {
        scoreDiff = score0 - score1;
        hitDiff = hit0 - hit1;
    }

    // The result is not used, so the runs do not change the level
    Clamp(120.0f * (scoreDiff / 3.0f), -120.0f, 120.0f);

    f32 bonus = 0.1f * hitDiff;
    bonus = 0.65f * nw4r::math::AtanRad(bonus);
    bonus *= 150.0f;
    f32 level = 0.91f * pSkillGraph->GetSkillLevel(0) + bonus +
                150.0f * mpConfig->mSkill;
    level = Clamp(level, 0.0f, 10000.0f);

    if (!IsNoCpu()) {
        pSkillGraph->SetSkillLevel(0, level);
    }

    RPSportsBaseScene::GetInstance()->StartNormalResult();
}

void RPBsbSequenceVs::CalcResult() {}

void RPBsbSequenceVs::EnterEnd() {}

void RPBsbSequenceVs::CalcEnd() {}

/**
 * @brief Brings the next batter in
 *
 * @param keepTrail Whether to keep the trail of the last batter's bat. TRUE at
 * the start of the match, when there is no last batter.
 * @param isFirst Whether to use the first batter of the team instead
 */
void RPBsbSequenceVs::NextBatter(BOOL keepTrail, BOOL isFirst) {
    if (!keepTrail) {
        mpBatter->mpBat->SetTrail(false);
    }

    mpBatterManager->Next();

    if (isFirst) {
        mpBatter = mpBatterManager->GetFirst();
    } else {
        mpBatter = mpBatterManager->GetCurrent();
    }

    mpBatter->mpPitcher = mpPitchers[mBatTeam ^ 1];
    mpBatter->Reset();
    SetBatterPos(mpBatter);
    mpBatter->mpBat->SetTrail(true);
    mpConfig->mpField->SetBatterShadow(mpBatter);
    mpCameras[0]->mpAvatar = mpBatter;

    mpBatter->CalcSwing(true, 1.0f, 0.0f);
    mpBatter->CalcSwing(true, 1.0f, 0.0f);

    mpCtrls[mBatTeam]->mpBatter = mpBatter;
}

/**
 * @brief Shows the runs of the current inning on the scoreboard
 */
void RPBsbSequenceVs::ShowInningScore() {
    RPBsbScore* pScore = mpJudge->mpScore;
    int inning = pScore->mInning;
    int score = pScore->GetScore(mScoreTeam, inning);

    mpConfig->mpField->SetBoardScore(TRUE, mScoreTeam, inning, score);
}

/**
 * @brief Changes the team at bat and gives the players to the managers
 *
 * @param isStart Whether the match starts. Then the first team is at bat.
 */
void RPBsbSequenceVs::ChangeSide(BOOL isStart) {
    // MATCH: The order of these declarations
    int side;
    int batter;
    int position;
    int runTeam;
    int batTeam;
    int fieldTeam;
    int runner;
    RPBsbFielder* pRunner;
    RPBsbBatter* pBatter;
    RPBsbFielder* pFielder;

    if (mpPitcher != NULL) {
        mpPitcher->ResetSweat();
    }

    if (isStart) {
        mBatTeam = 0;
        mScoreTeam = 0;
    } else {
        mBatTeam ^= 1;
        mScoreTeam ^= 1;
        mpJudge->ChangeSide();
    }

    // Runners
    runTeam = mBatTeam;
    pRunner = GetFielder(runTeam, 0);
    mpRunnerManager->mTeam = runTeam;

    for (runner = 0; runner < cPlayerNum; runner++, pRunner++) {
        mpRunnerManager->SetRunner(runTeam, runner, pRunner);
    }

    mpRunnerManager->ResetRunners();
    mpRunnerManager->ResetPosition();

    // Batters
    batTeam = mBatTeam;
    pBatter = GetBatter(batTeam, 0);
    mpBatterManager->mTeam = batTeam;

    for (batter = 0; batter < cPlayerNum; batter++, pBatter++) {
        mpBatterManager->SetBatter(batTeam, batter, pBatter);
    }

    mpBatterManager->ResetPosition();

    NextBatter(isStart, FALSE);

    // Pitcher and fielders
    fieldTeam = mBatTeam ^ 1;
    mpPitcher = mpPitchers[fieldTeam];
    pFielder = GetFielder(fieldTeam, 0);
    mpFielderManager->mTeam = fieldTeam;

    for (position = 0; position < cPlayerNum; position++, pFielder++) {
        mpFielderManager->SetFielder(fieldTeam, position, pFielder);
    }

    mpFielderManager->ResetFielders();
    mpFielderManager->ResetPosition();
    mpFielderManager->SetHomePos();

    SetPitcherPos(mpPitcher);
    mpPitcher->StartWait();
    mpConfig->mpField->SetPitcherShadow(mpPitcher);
    mpLytVsGame->SetTeam(mScoreTeam);

    mpCtrls[mBatTeam]->SetRole(FALSE);
    mpCtrls[mBatTeam ^ 1]->SetRole(TRUE);

    mpCameras[1]->mpAvatar = mpPitcher;

    // Nothing reads the side
    if (IsNoCpu()) {
        side = 2;
        if (mBatTeam == 0) {
            side = 1;
        }

        mpBall->SetSide(side);
        mpBatterManager->SetSide(side);
        mpFielderManager->SetSide(side);
    }
}

void RPBsbSequenceVs::PlaceFielders() {
    mpFielderManager->PlaceFielders();
}

/**
 * @brief Chooses the views for a pitch
 * @details The main view follows the first player: from behind the batter, or
 * from behind the pitcher while the CPU bats. With two players the main view is
 * always behind the batter, and the sub view shows the pitcher's side.
 */
void RPBsbSequenceVs::SetupCameras() {
    if (IsNoCpu()) {
        mpCameras[0]->SetBatterView(1, TRUE);
        mpCameras[1]->SetPitcherView(2, TRUE);
        mpCameras[1]->SetMode(RPBsbCamera::EMode_Pitch);
    } else {
        if (mpConfig->mTeams[mBatTeam].isCpu) {
            mpCameras[0]->SetPitcherView(3, TRUE);
        } else {
            mpCameras[0]->SetBatterView(0, TRUE);
        }

        mpCameras[1]->SetPitcherView(2, TRUE);
    }
}

/**
 * @brief Shows the pitcher in place of the fielder when the main camera goes to
 * its view for a pitch
 */
void RPBsbSequenceVs::ShowPitcherForPitch() {
    ShowPitcher(TRUE, FALSE);
}

/**
 * @brief Shows the pitcher in place of the fielder when the main camera goes to
 * a view that zooms in
 */
void RPBsbSequenceVs::ShowPitcherForZoom() {
    ShowPitcher(TRUE, FALSE);
}

void RPBsbSequenceVs::StartRunCamera() {
    mpCameras[0]->SetMode(RPBsbCamera::EMode_Run);
}

/**
 * @brief Ends a play in which somebody has run
 * @details The runner manager calls it. NextBatter has already been called.
 */
void RPBsbSequenceVs::EndPlay() {
    mpBall->Hide(true);
    mpFielderManager->ResetToHome();

    if (!(mpJudge->mFlags & RPBsbJudge::cFlag_GameOver)) {
        mpChangeDemo->Start(false);
    }
}

/**
 * @brief Adds a run for the team at bat and shows the new score
 */
void RPBsbSequenceVs::OnRunScored() {
    RPBsbScore* pScore = mpJudge->GetScore();
    int team = mScoreTeam;

    int oldScore[cTeamNum];
    oldScore[0] = pScore->GetTotal(0);
    oldScore[1] = pScore->GetTotal(1);

    mpJudge->AddRun(team);

    int newScore[cTeamNum];
    newScore[0] = pScore->GetTotal(0);
    newScore[1] = pScore->GetTotal(1);

    mpScore2D->StartScore(team, pScore->GetTotal(team));

    RPSportsBaseScene::GetInstance()->GetWipeText3D()->StartScore(
        EView_Text, newScore, oldScore, 0, 0.0f, GetScoreTextY());

    int inning = pScore->GetInning();
    mpConfig->mpField->SetBoardScore(TRUE, team, inning,
                                     pScore->GetScore(team, inning));
    // Column 4 has the total
    mpConfig->mpField->SetBoardScore(TRUE, team, 4, pScore->GetTotal(team));

    StartSystemSe(SE_TR_ScoreDispChange);
}

/**
 * @brief Chooses who stands on the mound
 * @details The pitcher object throws the ball. The fielder at the position of
 * the pitcher has the same Mii and does everything else in the field.
 *
 * @param pitcher Whether to show the pitcher
 * @param fielder Whether to show the fielder
 */
void RPBsbSequenceVs::ShowPitcher(BOOL pitcher, BOOL fielder) {
    RPBsbFielder* pFielder =
        mpFielderManager->FindFielder(RPBsbFielder::EPosition_Pitcher);
    RPBsbField* pField = mpConfig->mpField;

    if (pitcher) {
        mpPitcher->mIsVisible = true;
        pField->SetPitcherShadow(mpPitcher);
    } else {
        mpPitcher->mIsVisible = false;
        pField->HideShadow(1); // Pitcher
    }

    if (fielder) {
        pFielder->mIsVisible = true;
    } else {
        pFielder->mIsVisible = false;
    }
}

/**
 * @brief Tells the judge which objects are in play
 */
void RPBsbSequenceVs::SetJudgeInput(RPBsbJudge::Input* pInput) {
    pInput->pPitcher = mpPitcher;
    pInput->pBatter = mpBatter;
    pInput->pBall = mpBall;
    pInput->pFielderManager = mpFielderManager;
    pInput->pRunnerManager = mpRunnerManager;
    pInput->pScore2D = mpScore2D;
    pInput->batTeam = mBatTeam;
    pInput->scoreTeam = mScoreTeam;
    pInput->catcher = 0;
}

/**
 * @brief Shows the guide for the pitch to new players
 */
void RPBsbSequenceVs::ShowPitchGuide() {
    if (IsNeedGuide()) {
        mpPitchGuide->Show();
    }
}

void RPBsbSequenceVs::HidePitchGuide() {
    mpPitchGuide->Hide();
}

/**
 * @brief Hides the fielders of both teams who are outside of the view
 */
void RPBsbSequenceVs::DrawBefore() {
    RPBsbFielder* pFielder = mpFielders0;
    for (int i = 0; i < cPlayerNum; i++, pFielder++) {
        pFielder->CalcView();
    }

    pFielder = mpFielders1;
    for (int i = 0; i < cPlayerNum; i++, pFielder++) {
        pFielder->CalcView();
    }
}

/**
 * @brief Draws the shadows of the ball and of the team in the field
 */
void RPBsbSequenceVs::DrawShadow() {
    mpBall->DrawShadow();

    for (int i = 0; i < cPlayerNum; i++) {
        RPBsbFielder* pFielder = mpFielderManager->GetFielder(i);

        if (pFielder != NULL) {
            pFielder->DrawShadow();
        }
    }
}

void RPBsbSequenceVs::Draw2D() {}

void RPBsbSequenceVs::DrawSubView() {}

RPBsbSequenceVs::ChangeDemo::~ChangeDemo() {}

/**
 * @brief Goes back to the start
 */
void RPBsbSequenceVs::ChangeDemo::OnReset() {
    mStep = cStep_None;
    mTimer = 0.0f;
}

/**
 * @brief Runs the steps of the introduction
 */
BOOL RPBsbSequenceVs::ChangeDemo::OnCalculate() {
    RPBsbSequenceVs* pSequence = mpSequence;
    RPBsbCamera* pCamera = pSequence->mpCameras[0];
    RPSportsWipeText3D* pWipe =
        RPSportsBaseScene::GetInstance()->GetWipeText3D();
    RPBsbField* pField = pSequence->mpConfig->mpField;

    switch (mStep) {
    case cStep_None: {
        break;
    }

    case cStep_FadeOut: {
        if (mTimer > sChangeFadeDelay) {
            pWipe->StartFade(EView_Layout2, 1);
            mStep++;
        }
        break;
    }

    case cStep_Setup: {
        // Cut to the batter while the old picture fades out
        pCamera->SetMode(RPBsbCamera::EMode_BatterIntro);

        if (mIsNext) {
            pSequence->NextBatter(FALSE, FALSE);
        }

        // Name and results of the batter
        f32 length = sChangeInfoLength;
        pSequence->mpLytPlayerInfo->Show(pSequence->mpBatter, length);
        pSequence->mpBatter->mIsVisible = true;
        pSequence->mpBatter->mIsLooking = false;
        pSequence->mpBall->Hide(false);
        pField->SetBatterShadow(pSequence->mpBatter);

        mTextDelay = sChangeWaitMin + RPUtlMath::RandF(sChangeWaitRand);
        mTimer = 0.0f;
        mStep++;
        break;
    }

    case cStep_WaitText: {
        if (mTimer > sChangeTextDelay) {
            mStep++;
        }
        break;
    }

    case cStep_WaitText2: {
        if (mTimer > sChangeTextDelay + mTextDelay) {
            mStep++;
        }
        break;
    }

    case cStep_WaitEnd: {
        if (mTimer >= sChangeInfoLength) {
            mStep = cStep_FadeOut2;
        }
        break;
    }

    case cStep_FadeOut2: {
        pWipe->StartFade(EView_Layout2, 1);
        mStep++;
        break;
    }

    case cStep_ResetCamera: {
        pCamera->SetMode(RPBsbCamera::EMode_Pitch);
        mStep = cStep_End;
        break;
    }

    case cStep_End: {
        break;
    }
    }

    mTimer += 1.0f;

    return FALSE;
}

/**
 * @brief Starts the introduction
 *
 * @param isNext Whether the next batter comes in. Else the batter is already
 * set.
 */
void RPBsbSequenceVs::ChangeDemo::Start(bool isNext) {
    mStep = cStep_FadeOut;
    mIsNext = isNext;
    mTimer = 0.0f;
}

bool RPBsbSequenceVs::ChangeDemo::IsEnd() const {
    return mStep == cStep_End;
}

bool RPBsbSequenceVs::ChangeDemo::IsPlaying() const {
    if (mStep == cStep_None || mStep == cStep_End) {
        return false;
    }

    return true;
}

#include <Pack/RPSports/RPBsbScene/RPBsbSequenceVs.h>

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

// NOTE: The names of the static variables are guesses.

static f32 sVsFanfareDelay = 20.0f;
static f32 sVsFadeDelay = 20.0f;
static f32 sGameSetDelay = 60.0f;
static f32 sGameSetLength = 120.0f;
static f32 sWinnerDelay = 180.0f;
static f32 sWinnerFadeDelay = 60.0f;
static f32 sTableDelay = 20.0f;
static f32 sReadyLength = 30.0f;
static f32 sPlayBallDelay = 120.0f;
static f32 sPlayBallLength = 120.0f;
static f32 sWinnerLength = 200.0f;
static f32 sChangeFadeDelay = 40.0f;
static f32 sChangeInfoLength = 100.0f;
static f32 sChangeTextDelay = 10.0f;
static f32 sChangeWaitMin = 60.0f;
static f32 sChangeWaitRand = 25.0f;
static f32 sLineUpSpace = 5.0f;
static f32 sLineUpLength = 320.0f;
static f32 sLineUpAngle = NW4R_MATH_DEG_TO_RAD(-45.0f);

static f32 sVsTextY = 0.0f;
static bool sIsLineUpHold = false;

static RPUtlVec3 sLineUpPos(5.0f, 0.0f, -5.0f);

static inline GXColor GetWhite() {
    return (GXColor){255, 255, 255, 255};
}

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

    if (IsNoCpu()) {
        RPBsbDrawManager::GetInstance()->SetSplitView();
        pField->SetBoardType(0);
    } else {
        pField->SetBoardType(1);
    }

    mpLytCommon = new RPBsbLytCommon();
    mpLytCommon->VF_0xC();

    mpSpeed = new RPBsbSpeed2D();
    mpSpeed->VF_0xC();
    mpSpeed->mpLyt = mpLytCommon;

    mpLytVsGame = new RPBsbLytVsGame();
    mpLytVsGame->SetCpuIndex(0, mpBatters0->mCpuIndex);
    mpLytVsGame->SetCpuIndex(1, mpBatters1->mCpuIndex);
    mpLytVsGame->SetIsCpu(0, mpBatters0->mIsCpu);
    mpLytVsGame->SetIsCpu(1, mpBatters1->mIsCpu);
    mpLytVsGame->VF_0xC();

    mpRunner2D = new RPBsbRunner2D();
    mpRunner2D->VF_0xC();
    mpRunner2D->mpLyt = mpLytVsGame;

    mpScore2D = new RPBsbVsScore2D(mpJudge->mpScore);
    mpScore2D->VF_0xC();
    mpScore2D->SetLyt(mpLytVsGame);

    mpLytPlayerInfo = new RPBsbLytPlayerInfo();
    mpLytPlayerInfo->VF_0xC();

    mpLytGameResult = new RPBsbLytGameResult();
    mpLytGameResult->VF_0xC();

    pField->SetBoardCpuIndex(0, mpBatters0->mCpuIndex);
    pField->SetBoardCpuIndex(1, mpBatters1->mCpuIndex);
    pField->SetBoardCpu(0, mpBatters0->mIsCpu);
    pField->SetBoardCpu(1, mpBatters1->mIsCpu);
    pField->CreateBoard();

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

    mpScore2D->VF_0x10();
    mpRunner2D->VF_0x10();
    mpSpeed->VF_0x10();

    // The fielders wear the color of the first batter
    int colors[cTeamNum];
    colors[0] = mpBatters0->mpKokeshi->GetAdditionalInfo().color;
    colors[1] = mpBatters1->mpKokeshi->GetAdditionalInfo().color;

    for (int i = 0; i < cTeamNum; i++) {
        pFielder = GetFielder(i, 0);

        for (int j = 0; j < cPlayerNum; j++, pFielder++) {
            pFielder->unk110 = colors[i];
            pFielder->Create();
        }
    }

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

    mpLytCommon->VF_0x10();
    mpLytVsGame->VF_0x10();
    mpLytPlayerInfo->VF_0x10();
    mpLytGameResult->VF_0x10();

    if (IsNoCpu()) {
        mpConfig->mpField->SetBoardCapture();
    }
}

void RPBsbSequenceVs::Reset() {
    // NOTE: The order of these gives the original registers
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

    mpScore2D->VF_0x14();
    mpRunner2D->VF_0x14();
    mpSpeed->VF_0x14();
    mpLytGameResult->VF_0x14();
    mpLytCommon->VF_0x14();
    mpLytVsGame->VF_0x14();
    mpLytPlayerInfo->VF_0x14();
    mpChangeDemo->VF_0x14();

    for (team = 0; team < cTeamNum; team++) {
        RPBsbFielder* pFielder = GetFielder(team, 0);

        for (position = 0; position < cPlayerNum;
             position++, pFielder++) {
            pFielder->Reset();
        }
    }

    mpFielderManager->Reset();
    mpRunnerManager->Reset();
    mpBatterManager->Reset();
}

BOOL RPBsbSequenceVs::Update(f32 step) {
    mFrameStep = step;
    CalcCtrls(step);
    Calc();
    CalcTime(step);

    return IsCurrentState(&mVsEndState);
}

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

void RPBsbSequenceVs::Exit() {
    RPBsbSequenceBase::Exit();

    mpScore2D->VF_0x24();
    mpRunner2D->VF_0x24();
    mpSpeed->VF_0x24();
    mpLytGameResult->VF_0x24();
    mpLytCommon->VF_0x24();
    mpLytVsGame->VF_0x24();
    mpLytPlayerInfo->VF_0x24();
    mpChangeDemo->VF_0x24();
}

void RPBsbSequenceVs::SetupCpu(RPBsbConfig* pConfig) {
    int used[100];
    int num = RPSportsBaseScene::GetInstance()->GetCpuData()->GetNum();
    int next = RPUtlMath::RandI(num);

    for (int i = 0; i < num; i++) {
        used[i] = FALSE;
    }

    mIsChampion = false;

    f32 skill = pConfig->mSkill;
    if (RPSportsPlayerMgr::GetInstance()->GetPlayer(-1)->GetSkillLevel(0) >=
        1300.0f) {
        skill = Clamp(RPUtlMath::RandF(1.1f), 0.0f, 1.0f);
    }

    if (pConfig->mTeams[1].isCpu) {
        // The CPU team gets the players around the skill level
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

static inline int GetChannel(const RPBsbConfig::Team* pTeam, int team) {
    if (pTeam->isCpu) {
        return -1;
    }

    return RPSportsPlayerMgr::GetInstance()->GetChannel(team);
}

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
                pBatter->unkF6 = true;
            } else {
                pBatter->mIsCpu = i != 0;
                pBatter->unkF6 = false;
            }

            RPBsbBatter* pFirst = GetBatter(j, 0);
            if (i > 0) {
                pBatter->mIsOfficial = pFirst->IsOfficial();
            }

            pBatter->mCpuID = mCpuID[j][i];
            pBatter->SetTeam(j, channel);
            pBatter->unk10C = number++;
            pBatter->unk114 = 0;
            pBatter->unk4DC = i + 1;
            pBatter->LoadResource();
            pBatter->unkDC = homePos;

            if (!pFirst->mIsCpu) {
                pBatter->mIsLeftHanded = pTeam->handSecondary;
            } else {
                pBatter->InitCpuBatHand();
            }

            pBatter->SetCtrl(mpCtrls[j]);
            pBatter->unk284 = false;
        }
    }
}

void RPBsbSequenceVs::CreatePitchers(RPBsbConfig* pConfig) {
    RPUtlVec3 homePos = pConfig->mpField->GetHomePos();

    int numbers[cTeamNum];
    numbers[0] = 18;
    numbers[1] = 19;

    for (int i = 0; i < cTeamNum; i++) {
        mpPitchers[i] = new RPBsbPitcher();

        RPBsbConfig::Team* pTeam = &pConfig->mTeams[i];
        int channel = GetChannel(pTeam, i);

        if (pTeam->isCpu) {
            mpPitchers[i]->mIsCpu = TRUE;
            mpPitchers[i]->unkF6 = true;
        } else {
            mpPitchers[i]->mIsCpu = FALSE;
            mpPitchers[i]->unkF6 = false;
        }

        mpPitchers[i]->mCpuID = mCpuID[i][0];
        mpPitchers[i]->SetTeam(i, channel);
        mpPitchers[i]->unk10C = numbers[i];
        mpPitchers[i]->unk114 = 1;

        if (!mpPitchers[i]->mIsCpu) {
            mpPitchers[i]->mIsLeftHanded = pTeam->handPrimary;
        } else {
            mpPitchers[i]->InitCpuHand();
        }

        mpPitchers[i]->LoadResource();
        mpPitchers[i]->mpManager = mpFielderManager;
        mpPitchers[i]->unkDC = homePos;
        mpPitchers[i]->mStartFrame = 30.0f;
        mpPitchers[i]->SetCtrl(mpCtrls[i]);
    }
}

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
                pFielder->unkF6 = true;
            } else {
                pFielder->mIsCpu = i != 0;
                pFielder->unkF6 = false;
            }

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

            pFielder->unk10C = number++;
            pFielder->unk114 = position;
            pFielder->mpManager = mpFielderManager;
            pFielder->SetCtrl(mpCtrls[j]);
            pFielder->unk58 = pField;
            pFielder->CreateKokeshi(info);
            pFielder->unkDC = homePos;
        }
    }
}

void RPBsbSequenceVs::CalcInit() {
    StartPlay();
    mBatTeam = 0;

    mpLytCommon->VF_0x14();
    mpLytCommon->Insert(0x3FFE, NULL);
    mpScore2D->Insert(0x4000, NULL);
    mpRunner2D->Insert(0x4000, NULL);
    mpLytVsGame->Insert(0x3FFE, NULL);
    mpChangeDemo->Insert(0x4000, NULL);
    mpScore2D->VF_0x14();
    mpRunner2D->VF_0x14();
    mpLytVsGame->VF_0x14();

    RPBsbDrawManager::GetInstance()->SetScreenEnable(false, false);
    SetNextState(&mVsIntroState);
}

inline void RPBsbSequenceVs::CalcPlayers(f32 step) {
    RPBsbBall* pBall = mpBall;

    mpPitcher->mpBall = pBall;
    mpPitcher->Move(step);

    mpFielderManager->mpBall = pBall;
    mpFielderManager->Calc(step);
    mpConfig->mpField->SetFielderShadows(mpFielderManager);

    mpRunnerManager->Calc(step);
    mpBatterManager->Calc(step);
}

void RPBsbSequenceVs::EnterVsIntro() {
    ChangeSide(TRUE);

    bool isNoCpu = IsNoCpu();

    mpCameras[0]->mpBatter = mpBatter;
    mpCameras[0]->mpSequence = this;
    mpCameras[0]->mpFielderManager = mpFielderManager;
    mpCameras[0]->SetMode(2);
    mpCameras[0]->mIsNoCpu = isNoCpu;
    mpCameras[1]->SetMode(1);
    mpCameras[1]->mIsNoCpu = isNoCpu;

    RPBsbDrawManager::GetInstance()->SetUnkAC(false);

    mStep = 0;
    mTimer = 0.0f;
}

void RPBsbSequenceVs::CalcVsIntro() {
    CalcBatter(mFrameStep);
    CalcPlayers(mFrameStep);

    mTimer += mFrameStep;

    switch (mStep) {
    case 0: {
        if (mTimer > 1.0f) {
            RPSportsBaseScene::GetInstance()->GetWipeText3D()->StartSlide(4, 2,
                                                                          0);
            RPSportsBaseScene::GetInstance()->GetWipeText3D()->StartText(
                4, RPSportsText3D::EType_Vs, false, 0.0f, sVsTextY);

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
            StartFanfare(76);
            mStep++;
        }
        break;
    }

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

    case 3: {
        if (static_cast<RPSysScene*>(mpOwner)->isSceneBlank()) {
            RPSportsBaseScene::GetInstance()->GetWipeText3D()->EndSlide();
            RPSportsBaseScene::GetInstance()->GetWipeText3D()->StopText(
                RPSportsText3D::EType_Vs);
            RPBsbDrawManager::GetInstance()->SetUnkAC(true);

            mTimer = 0.0f;
            mStep++;
        }
        break;
    }

    case 4: {
        if (mTimer > sVsFadeDelay) {
            static_cast<RPSysScene*>(mpOwner)->startFadeIn();

            if (IsNeedGuide()) {
                mpCameras[0]->SetMode(3);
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

void RPBsbSequenceVs::CalcReady() {
    f32 step = mFrameStep;
    RPSportsWipeText3D* pWipe =
        RPSportsBaseScene::GetInstance()->GetWipeText3D();

    RPBsbSequenceBase::CalcPlay(step);
    mTimer += step;

    switch (mStep) {
    case 0: {
        if (mTimer > sReadyLength) {
            pWipe->StartFade(5, 1, GetWhite());
            SetNextState(&mLineUpState);
        }
        break;
    }
    }
}

void RPBsbSequenceVs::EnterLineUp() {
    RPBsbBatter* pBatter;

    mStep = 0;
    mTimer = 0.0f;

    mpBall->Reset();
    mpCtrls[mBatTeam]->SetRole(FALSE);
    mpCtrls[mBatTeam ^ 1]->SetRole(TRUE);

    mpCameras[0]->SetMode(21);
    mpCameras[0]->SetShadowEnable(true);

    RPBsbDrawManager::GetInstance()->SetUnkAC(false);
    RPBsbDrawManager::GetInstance()->SetScreenEnable(true, false);
    mpConfig->mpField->SetBoardType(1);

    for (int i = 0; i < cTeamNum; i++) {
        pBatter = GetBatter(i, 0);

        for (int j = 0; j < cPlayerNum; j++, pBatter++) {
            pBatter->Reset();
            pBatter->StartStandby();
        }
    }

    ShowPitcher(FALSE, FALSE);

    StartSystemSe(56);
    StartFanfare(77);
}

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

            pBatter->unkE8 = cameraPos;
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
            pWipe->StartFade(5, 1, GetWhite());
            SetNextState(&mPlayBallState);
        }
        break;
    }
    }
}

void RPBsbSequenceVs::EnterPlayBall() {
    mpBall->Reset();
    mpBatter->Reset();
    SetBatterPos(mpBatter);

    if (IsNoCpu()) {
        RPBsbDrawManager::GetInstance()->SetScreenEnable(true, true);
        mpConfig->mpField->SetBoardType(0);
    }

    mpCameras[0]->SetShadowEnable(false);
    RPBsbDrawManager::GetInstance()->SetUnkAC(true);

    SetupCameras();
    mpCameras[0]->SetMode(14);
    mpCameras[1]->SetMode(3);

    ShowPitcher(FALSE, TRUE);
    PlaceFielders();

    mStep = 0;
    mTimer = 0.0f;
}

void RPBsbSequenceVs::CalcPlayBall() {
    CalcBatter(mFrameStep);
    CalcPlayers(mFrameStep);

    mTimer += mFrameStep;

    switch (mStep) {
    case 0: {
        if (mTimer > sPlayBallDelay) {
            StartSound(78);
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

void RPBsbSequenceVs::EnterGame() {
    mTimer = 0.0f;
    mpJudgeSequence->RPUtlBaseSequence::Reset();
}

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

void RPBsbSequenceVs::EnterGameSet() {
    mStep = 0;
    mTimer = 0.0f;
    mpJudge->FinishGame();
}

// NOTE: 4 instructions differ. r28 and r29 (pGameText and pWipe) are swapped.
// Tried: all orders of the four declarations and assignments, const.
void RPBsbSequenceVs::CalcGameSet() {
    RPBsbGameText2D* pGameText;
    RPSportsWipeText3D* pWipe;
    u32 flags;
    RPSportsPlayer* pPlayer;

    pGameText = mpGameText;
    pWipe = RPSportsBaseScene::GetInstance()->GetWipeText3D();
    pPlayer = RPSportsPlayerMgr::GetInstance()->GetPlayer(-1);
    flags = mpJudge->mFlags;

    mTimer += mFrameStep;

    switch (mStep) {
    case 0: {
        CalcBatter(mFrameStep);
        CalcPlayers(mFrameStep);

        if (flags & RPBsbJudge::cFlag_NoFinishDelay) {
            if (mTimer > sGameSetDelay) {
                pGameText->Show(21, false);
                mTimer = 0.0f;
                mStep++;
            }
        } else {
            mStep++;
        }
        break;
    }

    case 1: {
        CalcBatter(mFrameStep);
        CalcPlayers(mFrameStep);

        if (mTimer > sGameSetLength) {
            StartTextGameSet();
            StartSound(80);
            StartSystemSe(58);

            mTimer = 0.0f;
            mStep++;
        }
        break;
    }

    case 2: {
        CalcBatter(mFrameStep);
        CalcPlayers(mFrameStep);

        if (mTimer > sWinnerDelay) {
            if (IsNoCpu()) {
                if (flags & RPBsbJudge::cFlag_Tie) {
                    StartTextResult(4, 0, true);
                } else {
                    mpBall->Reset();
                    StartTextResult(4, 1, true);

                    if (flags & RPBsbJudge::cFlag_Win0) {
                        mpCameras[0]->SetMode(15);
                    } else if (mScoreTeam == 0) {
                        mpCameras[0]->SetMode(15);
                    } else {
                        NextBatter(FALSE, TRUE);
                        mpBatter->mIsLooking = false;
                        mpBatter->unkF4 = true;
                        mpCameras[0]->SetMode(17);
                    }
                }
            } else if (flags & RPBsbJudge::cFlag_Tie) {
                StartTextResult(4, 0, true);
            } else if (flags & RPBsbJudge::cFlag_Win0) {
                StartTextResult(4, 1, true);

                if (mIsChampion) {
                    pPlayer->SetDefeatChampion();
                }
            } else {
                StartTextResult(4, -1, true);
            }

            mTimer = 0.0f;
            mStep++;
        }
        break;
    }

    case 3: {
        CalcBatter(mFrameStep);
        CalcPlayers(mFrameStep);

        if (mTimer > sWinnerLength) {
            StartStream(0);
            mTimer = 0.0f;
            mStep++;
        }
        break;
    }

    case 4: {
        CalcBatter(mFrameStep);
        CalcPlayers(mFrameStep);

        if (mTimer > sWinnerFadeDelay) {
            pWipe->StartFade(5, 1, GetWhite());
            mStep++;
        }
        break;
    }

    case 5: {
        mpCameras[0]->SetMode(20);
        mTimer = 0.0f;
        mStep++;
        break;
    }

    case 6: {
        if (mTimer > sTableDelay) {
            RPSportsBaseScene::GetInstance()->SetPauseEnable(FALSE);

            mpLytGameResult->unk34 = mpLytVsGame->unk50;
            mpLytGameResult->unk38 = mpLytVsGame->unk54;
            mpLytGameResult->Open(mpJudge);
            mpConfig->mpField->unk5C = false;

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
    int hit0 = mpJudge->GetHitNum(0);
    int hit1 = mpJudge->GetHitNum(1);

    int scoreDiff;
    int hitDiff;
    if (mpCtrls[0]->VF_0x1C()) {
        scoreDiff = score1 - score0;
        hitDiff = hit1 - hit0;
    } else {
        scoreDiff = score0 - score1;
        hitDiff = hit0 - hit1;
    }

    // NOTE: The result of this line is not used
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

void RPBsbSequenceVs::NextBatter(BOOL keepBat, BOOL isFirst) {
    if (!keepBat) {
        mpBatter->mpBat->SetVisible(false);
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
    mpBatter->mpBat->SetVisible(true);
    mpConfig->mpField->SetBatterShadow(mpBatter);
    mpCameras[0]->mpBatter = mpBatter;

    mpBatter->CalcSwing(true, 1.0f, 0.0f);
    mpBatter->CalcSwing(true, 1.0f, 0.0f);

    mpCtrls[mBatTeam]->mpBatter = mpBatter;
}

void RPBsbSequenceVs::ShowInningScore() {
    RPBsbScore* pScore = mpJudge->mpScore;
    int inning = pScore->mInning;
    int score = pScore->GetScore(mScoreTeam, inning);

    mpConfig->mpField->SetBoardScore(TRUE, mScoreTeam, inning, score);
}

void RPBsbSequenceVs::ChangeSide(BOOL isStart) {
    // NOTE: The order of these gives the original registers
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

    runTeam = mBatTeam;
    pRunner = GetFielder(runTeam, 0);
    mpRunnerManager->mTeam = runTeam;

    for (runner = 0; runner < cPlayerNum; runner++, pRunner++) {
        mpRunnerManager->SetRunner(runTeam, runner, pRunner);
    }

    mpRunnerManager->ResetRunners();
    mpRunnerManager->ResetPosition();

    batTeam = mBatTeam;
    pBatter = GetBatter(batTeam, 0);
    mpBatterManager->mTeam = batTeam;

    for (batter = 0; batter < cPlayerNum; batter++, pBatter++) {
        mpBatterManager->SetBatter(batTeam, batter, pBatter);
    }

    mpBatterManager->ResetPosition();

    NextBatter(isStart, FALSE);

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

    mpCameras[1]->mpBatter = reinterpret_cast<RPBsbBatter*>(mpPitcher);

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

void RPBsbSequenceVs::SetupCameras() {
    if (IsNoCpu()) {
        mpCameras[0]->SetPath0(1, TRUE);
        mpCameras[1]->SetPath1(2, TRUE);
        mpCameras[1]->SetMode(3);
    } else {
        if (mpConfig->mTeams[mBatTeam].isCpu) {
            mpCameras[0]->SetPath1(3, TRUE);
        } else {
            mpCameras[0]->SetPath0(0, TRUE);
        }

        mpCameras[1]->SetPath1(2, TRUE);
    }
}

void RPBsbSequenceVs::HidePitcherFielder0() {
    ShowPitcher(TRUE, FALSE);
}

void RPBsbSequenceVs::HidePitcherFielder1() {
    ShowPitcher(TRUE, FALSE);
}

void RPBsbSequenceVs::StartRunCamera() {
    mpCameras[0]->SetMode(11);
}

void RPBsbSequenceVs::EndPlay() {
    mpBall->Hide(true);
    mpFielderManager->HideFielders();

    if (!(mpJudge->mFlags & RPBsbJudge::cFlag_NoChangeDemo)) {
        mpChangeDemo->Start(false);
    }
}

// NOTE: 13 instructions differ, all registers: pScore should be in r31 and the
// text pointer and the inning in r30. Tried: the order of all the locals, a
// local for the text pointer, inline helpers for the totals.
void RPBsbSequenceVs::VF_0x54() {
    RPBsbScore* pScore = mpJudge->mpScore;
    int team = mScoreTeam;

    int oldScore[cTeamNum];
    oldScore[0] = pScore->GetTotal(0);
    oldScore[1] = pScore->GetTotal(1);

    mpJudge->FinishInning(team);

    int newScore[cTeamNum];
    newScore[0] = pScore->GetTotal(0);
    newScore[1] = pScore->GetTotal(1);

    mpScore2D->StartScore(team, pScore->GetTotal(team));

    RPSportsBaseScene::GetInstance()->GetWipeText3D()->StartScore(
        4, newScore, oldScore, 0, 0.0f, GetReadyTime());

    int inning = pScore->mInning;
    mpConfig->mpField->SetBoardScore(TRUE, team, inning,
                                     pScore->GetScore(team, inning));
    mpConfig->mpField->SetBoardScore(TRUE, team, 4, pScore->GetTotal(team));

    StartSystemSe(1);
}

void RPBsbSequenceVs::ShowPitcher(BOOL pitcher, BOOL fielder) {
    RPBsbFielder* pFielder = mpFielderManager->FindFielder(1);
    RPBsbField* pField = mpConfig->mpField;

    if (pitcher) {
        mpPitcher->unkF4 = true;
        pField->SetPitcherShadow(mpPitcher);
    } else {
        mpPitcher->unkF4 = false;
        pField->HideShadow(1);
    }

    if (fielder) {
        pFielder->unkF4 = true;
    } else {
        pFielder->unkF4 = false;
    }
}

void RPBsbSequenceVs::SetJudgeInput(RPBsbJudge::Input* pInput) {
    pInput->pPitcher = mpPitcher;
    pInput->pBatter = mpBatter;
    pInput->pBall = mpBall;
    pInput->pFielderManager = mpFielderManager;
    pInput->pRunnerManager = mpRunnerManager;
    pInput->pScore2D = mpScore2D;
    pInput->batTeam = mBatTeam;
    pInput->scoreTeam = mScoreTeam;
    pInput->unk20 = 0;
}

void RPBsbSequenceVs::ShowPitchGuide() {
    if (IsNeedGuide()) {
        mpPitchGuide->Show();
    }
}

void RPBsbSequenceVs::HidePitchGuide() {
    mpPitchGuide->Hide();
}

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

void RPBsbSequenceVs::DrawShadow() {
    mpBall->DrawShadow();

    for (int i = 0; i < cPlayerNum; i++) {
        RPBsbFielder* pFielder = mpFielderManager->GetFielder(i);

        if (pFielder != NULL) {
            pFielder->VF_0x48();
        }
    }
}

void RPBsbSequenceVs::Draw2D() {}

void RPBsbSequenceVs::DrawSubView() {}

RPBsbSequenceVs::ChangeDemo::~ChangeDemo() {}

void RPBsbSequenceVs::ChangeDemo::VF_0x14() {
    mStep = cStep_None;
    mTimer = 0.0f;
}

// NOTE: 5 instructions differ. The colors of both fades share a stack slot in
// the original. Tried: literals, one or two locals, inline helpers.
BOOL RPBsbSequenceVs::ChangeDemo::VF_0x18() {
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
            pWipe->StartFade(5, 1, GetWhite());
            mStep++;
        }
        break;
    }

    case cStep_Setup: {
        pCamera->SetMode(13);

        if (mIsNext) {
            pSequence->NextBatter(FALSE, FALSE);
        }

        f32 length = sChangeInfoLength;
        pSequence->mpLytPlayerInfo->Show(pSequence->mpBatter, length);
        pSequence->mpBatter->unkF4 = true;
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
        pWipe->StartFade(5, 1, GetWhite());
        mStep++;
        break;
    }

    case cStep_ResetCamera: {
        pCamera->SetMode(3);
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

#include <Pack/RPSports/RPBsbScene/RPBsbSequenceBase.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPAudio/archive/rp_Bsb_sound.h>
#include <Pack/RPGraphics/RPGrpRenderer.h>
#include <Pack/RPSports/RPBsbScene/RPBsbBall.h>
#include <Pack/RPSports/RPBsbScene/RPBsbBatter.h>
#include <Pack/RPSports/RPBsbScene/RPBsbCamera.h>
#include <Pack/RPSports/RPBsbScene/RPBsbConfig.h>
#include <Pack/RPSports/RPBsbScene/RPBsbCtrl.h>
#include <Pack/RPSports/RPBsbScene/RPBsbFeet2D.h>
#include <Pack/RPSports/RPBsbScene/RPBsbField.h>
#include <Pack/RPSports/RPBsbScene/RPBsbGameText2D.h>
#include <Pack/RPSports/RPBsbScene/RPBsbJudge.h>
// MATCH: Declared before the layouts, whose vtables come first
#include <Pack/RPSports/RPBsbScene/RPBsbSoundActor.h>

#include <Pack/RPSports/RPBsbScene/RPBsbLytGuide.h>
#include <Pack/RPSports/RPBsbScene/RPBsbLytPitchGuide.h>
#include <Pack/RPSports/RPBsbScene/RPBsbPitcher.h>
#include <Pack/RPSports/RPBsbScene/RPBsbRemote.h>
#include <Pack/RPSports/RPBsbScene/RPBsbSpeed2D.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsBaseScene.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsCpuData.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytGameStart.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytPlayerIntro.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayer.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayerMgr.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsStaticMem.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsWipeText3D.h>
#include <Pack/RPUtility/RPUtlMath.h>

#include <egg/math.h>

//! Views of RPBsbDrawManager
enum { EView_Text = 4, EView_Layout2 = 5 };

// NOTE: The names of the static variables are guesses. Times are in frames if
// nothing else is said.

//! Until the umpire says "Play ball!"
static f32 sIntroDelay = 40.0f;
//! Until the start caption
static f32 sReadyDelay = 80.0f;
//! From the start caption to the first ball
static f32 sReadyLength = 150.0f;
static f32 sHomerunTextY = 25.0f;
static f32 sBigHomerunTextY = 25.0f;

//! Swing time at which the advice checks where the ball is
static f32 sAdviceSwingTime = 8.0f;
//! A hit after this swing time can be early
static f32 sAdviceEarlyTime = 8.75f;
//! A hit before this swing time can be late
static f32 sAdviceLateTime = 7.4f;

//! From the start of a pitch until the next one can start in the guide
static f32 sGuidePitchInterval = 200.0f;
static f32 sGuideEndDelay = 40.0f;
static int sGuidePageLength = 20; // In seconds
static f32 sGuideBgmDelay = 80.0f;
//! The music fades out this long before the end of the last page
static f32 sGuideBgmEnd = 60.0f;
static f32 sGuideBgmFade = 60.0f;

static f32 sBallTimeMax = 100000.0f;
// For a right-handed player. Both stand sideways to the way of the pitch.
static f32 sPitcherAngle = NW4R_MATH_PI * 0.75f;
static f32 sBatterAngle = -NW4R_MATH_PI * 0.25f;

// Parts of a frame, so that a fast ball does not pass through anything
static int sPitchBallStepNum = 20;
static int sHitBallStepNum = 10;
//! A ball below this height has fallen through the ground
static f32 sGroundLimit = -10.0f;

static f32 sPlayBallTextY = 0.0f;
static f32 sGameSetTextY = 0.0f;
static f32 sScoreTextY = 0.0f;
static f32 sResultTextY = 0.0f;

//! A pitch that is closer to the home base than this shows its speed
static RPUtlVec3 sSpeedPos(80.0f, 0.0f, 80.0f);

RPBsbConfig::RPBsbConfig()
    : mpField(NULL), mpRemotes(NULL), mGameType(0), mCpuTeam(0), mSkill(0.0f) {
    mpCameraData1 = NULL;
    mpCameraData0 = NULL;
}

/**
 * @brief Sets the CPU skill from the skill level of the first player
 */
void RPBsbConfig::InitSkill() {
    RPSportsStaticMem* pStaticMem = RPSportsStaticMem::instance();
    if (pStaticMem == NULL) {
        return;
    }

    switch (pStaticMem->mMode) {
    case RPSportsBaseScene::EMode_Normal: {
        RPSportsPlayer* pPlayer =
            RPSportsPlayerMgr::GetInstance()->GetPlayer(0);
        f32 random = 0.0f;
        f32 skill = pPlayer->GetSkillLevel(0);

        if (skill > 0.0f && skill < 1200.0f) {
            random = RPUtlMath::RandF(100.0f) - 50.0f;
        }

        f32 ratio = (skill + random) / 1200.0f;
        if (ratio > 1.0f) {
            ratio = 1.0f;
        } else if (ratio < 0.0f) {
            ratio = 0.0f;
        }

        mSkill = ratio;
        break;
    }
    }
}

/**
 * @brief Constructor. Connects the states with their functions.
 */
RPBsbSequenceBase::RPBsbSequenceBase()
    : mpAdvice(NULL),
      mFrameStep(1.0f),
      mBallTime(0.0f),
      mTimer(0.0f),
      mStep(0),
      mpConfig(NULL),
      mpGameText(NULL),
      mpJudge(NULL),
      mpPitcher(NULL),
      mpBatter(NULL),
      mpBatters(NULL),
      mpBall(NULL),
      mpSound(NULL),
      mpGuide(NULL),
      mpPitchGuide(NULL),
      mpOwner(NULL) {
    for (int i = 0; i < cTeamNum; i++) {
        mpCtrls[i] = NULL;
        mpRemotes[i] = NULL;
    }

    for (int i = 0; i < cViewNum; i++) {
        mpCameras[i] = NULL;
    }

    mIntroState.Set(this, &RPBsbSequenceBase::EnterIntro,
                    &RPBsbSequenceBase::CalcIntro);
    mGuideState.Set(this, &RPBsbSequenceBase::EnterGuide,
                    &RPBsbSequenceBase::CalcGuide);
    mReadyState.Set(this, &RPBsbSequenceBase::EnterReady,
                    &RPBsbSequenceBase::CalcReady);
    mMainState.Set(this, &RPBsbSequenceBase::EnterMain,
                   &RPBsbSequenceBase::CalcMain);
    mFinishState.Set(this, &RPBsbSequenceBase::EnterFinish,
                     &RPBsbSequenceBase::CalcFinish);
    mEndState.Set(this, &RPBsbSequenceBase::EnterEnd,
                  &RPBsbSequenceBase::CalcEnd);
}

RPBsbSequenceBase::~RPBsbSequenceBase() {}

/**
 * @brief Creates the cameras, the guides and the sound object
 * @details The derived classes create the judge, the controllers, the players
 * and the ball.
 */
void RPBsbSequenceBase::Configure(RPBsbConfig* pConfig) {
    mpGameText = RPBsbGameText2D::GetInstance();
    mpConfig = pConfig;

    RPBsbRemote* pRemotes = pConfig->mpRemotes;
    RPBsbField* pField = pConfig->mpField;
    RPBsbCameraData* pCameraData0 = pConfig->mpCameraData0;
    RPBsbCameraData* pCameraData1 = pConfig->mpCameraData1;
    mpRemotes[0] = &pRemotes[0];
    mpRemotes[1] = &pRemotes[1];

    mpSound = new RPBsbSoundActor();

    RPUtlVec3 homePos = pField->GetHomePos();

    mpCameras[0] = new RPBsbCamera(pCameraData0, homePos, 0);
    mpCameras[0]->OnConfigure();
    mpCameras[1] = new RPBsbCamera(pCameraData1, homePos, 1);
    mpCameras[1]->OnConfigure();

    mpAdvice = new SwingAdvice();

    mpGuide = new Guide2D();
    mpGuide->OnConfigure();

    mpPitchGuide = new PitchGuide2D();
    mpPitchGuide->OnConfigure();
}

/**
 * @brief Loads the resources of the cameras and the guides
 */
void RPBsbSequenceBase::LoadResource() {
    mpCameras[0]->OnLoadResource();
    mpCameras[1]->OnLoadResource();
    mpGuide->OnLoadResource();
    mpPitchGuide->OnLoadResource();
}

/**
 * @brief Resets the state machine and the objects of the base class
 */
void RPBsbSequenceBase::Reset() {
    RPUtlBaseSequence::Reset();

    mStep = 0;
    mpJudge->Init();

    mpCameras[0]->OnReset();
    mpCameras[1]->OnReset();

    for (int i = 0; i < cTeamNum; i++) {
        mpCtrls[i]->Reset();
    }

    mpGuide->OnReset();
    mpPitchGuide->OnReset();
    mpAdvice->OnReset();
}

BOOL RPBsbSequenceBase::Update(f32) {
    return FALSE;
}

void RPBsbSequenceBase::CalcView() {}

/**
 * @brief Cleans up the cameras and the guides
 */
void RPBsbSequenceBase::Exit() {
    mpCameras[0]->OnExit();
    mpCameras[1]->OnExit();
    mpGuide->OnExit();
    mpPitchGuide->OnExit();
}

/**
 * @brief Gets the height of the score that a match shows after a run
 */
f32 RPBsbSequenceBase::GetScoreTextY() {
    return sScoreTextY;
}

/**
 * @brief Points the camera at the batter, except in the fitness test
 */
void RPBsbSequenceBase::EnterIntro() {
    if (RPSportsStaticMem::instance()->mMode !=
        RPSportsBaseScene::EMode_Physical) {
        mpCameras[0]->mpAvatar = mpBatter;
        mpCameras[0]->SetMode(RPBsbCamera::EMode_BatterIntro);
    }

    mStep = 0;
    mTimer = 0.0f;
}

static inline GXColor GetWhite() {
    return (GXColor){255, 255, 255, 255};
}

static inline void OpenIntro() {
    RPSportsLytPlayerIntro* pIntro =
        RPSportsBaseScene::GetInstance()->GetLytPlayerIntro();
    if (pIntro != NULL) {
        pIntro->Open();
    }
}

static inline bool IsIntroClosed() {
    RPSportsLytPlayerIntro* pIntro =
        RPSportsBaseScene::GetInstance()->GetLytPlayerIntro();
    if (pIntro != NULL && pIntro->IsClosed()) {
        return true;
    }

    return false;
}

/**
 * @brief Introduces the player of a training
 * @details The fitness test only has the voice and goes on to the start
 * caption.
 */
void RPBsbSequenceBase::CalcIntro() {
    int mode = RPSportsStaticMem::instance()->mMode;
    RPSportsWipeText3D* pWipe =
        RPSportsBaseScene::GetInstance()->GetWipeText3D();
    f32 step = mFrameStep;

    CalcBatter(step);
    mpPitcher->Move(step);

    mTimer += step;

    switch (mStep) {
    case 0: {
        if (mTimer > sIntroDelay) {
            mpSound->Start(VOICE_TR_PlayBall);

            if (mode == RPSportsBaseScene::EMode_Physical) {
                SetNextState(&mReadyState);
            } else {
                OpenIntro();
                mStep++;
            }
        }
        break;
    }

    case 1: {
        if (IsIntroClosed()) {
            pWipe->StartFade(EView_Layout2, 1, GetWhite());
            mStep++;
        }
        break;
    }

    case 2: {
        mpCameras[0]->SetMode(RPBsbCamera::EMode_Pitch);
        mpBatter->mIsLooking = false;

        if (IsNeedGuide()) {
            SetNextState(&mGuideState);
        } else {
            SetNextState(&mReadyState);
        }
        break;
    }
    }
}

/**
 * @brief Opens the guide for the hand of the batter
 * @details The page about pitching is only for a match of two players.
 */
void RPBsbSequenceBase::EnterGuide() {
    mTimer = 0.0f;
    mStep = 0;
    mpCameras[0]->SetMode(RPBsbCamera::EMode_Pitch);
    mpCtrls[1]->mpBall = mpBall;

    if (mpConfig->mGameType == RPBsbConfig::EGameType_Vs && IsNoCpu()) {
        if (mpBatter->mIsLeftHanded) {
            mpGuide->Start(RPBsbLytGuide::EPage_BatLeft,
                           RPBsbLytGuide::EPage_PitchLeft);
        } else {
            mpGuide->Start(RPBsbLytGuide::EPage_BatRight,
                           RPBsbLytGuide::EPage_PitchRight);
        }
    } else {
        if (mpBatter->mIsLeftHanded) {
            mpGuide->Start(RPBsbLytGuide::EPage_BatLeft, -1);
        } else {
            mpGuide->Start(RPBsbLytGuide::EPage_BatRight, -1);
        }
    }
}

/**
 * @brief Runs the guide, during which the players can try to pitch and to swing
 * @details Only a second player can pitch. The CPU does not pitch in the guide.
 */
void RPBsbSequenceBase::CalcGuide() {
    RPBsbCtrl* pCtrl = mpCtrls[1];
    RPBsbBall* pBall = mpBall;
    RPBsbField* pField = mpConfig->mpField;
    RPUtlVec3 ballPos = pBall->mpPhysics->GetPos();

    pCtrl->mpBall = pBall;
    pCtrl->CalcPitch(mFrameStep);

    RPBsbSequenceBase::CalcPlay(mFrameStep);

    switch (mStep) {
    // Get ready for a pitch
    case 0: {
        pCtrl->StartGuidePitch();
        mStep++;
        break;
    }

    // Wait for the pitch
    case 1: {
        if (pCtrl->mIsPitchStarted) {
            ResetBallTime(pBall);
            mTimer = 0.0f;
            mStep++;
        } else if (mpGuide->IsEnd()) {
            mStep = 3;
            mTimer = 0.0f;
        }

        if (RPSportsBaseScene::GetInstance()->IsSkipDemoAny()) {
            mpGuide->Skip();
            mStep = 4;
        }
        break;
    }

    // The ball is on its way, then the next pitch follows
    case 2: {
        if (mpGuide->IsEnd()) {
            mStep++;
            mTimer = 0.0f;
        } else if (mTimer > sGuidePitchInterval) {
            mStep = 0;
        }

        if (pField->IsBehindHome(ballPos)) {
            pBall->Hide(false);
        }

        if (RPSportsBaseScene::GetInstance()->IsSkipDemoAny()) {
            mpGuide->Skip();
            mStep = 4;
        }
        break;
    }

    // Short delay after the guide
    case 3: {
        if (mTimer > sGuideEndDelay) {
            SetNextState(&mReadyState);
        }
        break;
    }

    // Wait for the fade-out after a skip
    case 4: {
        if (mpGuide->IsEnd()) {
            mStep = 3;
            mTimer = 0.0f;
        }

        if (pField->IsBehindHome(ballPos)) {
            pBall->Hide(false);
        }
        break;
    }
    }

    mTimer += mFrameStep;
}

void RPBsbSequenceBase::EnterReady() {
    mStep = 0;
    mTimer = 0.0f;
}

/**
 * @brief Shows the start caption of a training, then starts the game
 */
void RPBsbSequenceBase::CalcReady() {
    f32 step = mFrameStep;
    RPBsbSequenceBase::CalcPlay(step);

    mTimer += step;

    switch (mStep) {
    case 0: {
        if (mTimer > sReadyDelay) {
            switch (mpConfig->mGameType) {
            case RPBsbConfig::EGameType_Homerun: {
                RPSportsBaseScene::GetInstance()->GetLytGameStart()->Start(
                    BGM_Training_Homerun);
                break;
            }

            case RPBsbConfig::EGameType_Renzoku: {
                RPSportsBaseScene::GetInstance()->GetLytGameStart()->Start(
                    BGM_Training_Renzoku);
                break;
            }

            case RPBsbConfig::EGameType_Uchiwake: {
                RPSportsBaseScene::GetInstance()->GetLytGameStart()->Start(
                    BGM_Training_Uchiwake);
                break;
            }
            }

            mTimer = 0.0f;
            mStep++;
        }
        break;
    }

    case 1: {
        if (mTimer > sReadyLength) {
            SetNextState(&mMainState);
        }
        break;
    }
    }
}

void RPBsbSequenceBase::EnterMain() {}

void RPBsbSequenceBase::CalcMain() {}

void RPBsbSequenceBase::EnterFinish() {}

void RPBsbSequenceBase::CalcFinish() {}

void RPBsbSequenceBase::EnterEnd() {}

void RPBsbSequenceBase::CalcEnd() {}

/**
 * @brief Tests whether two players play against each other
 * @details Only useful in a match. A training has no CPU team either.
 */
bool RPBsbSequenceBase::IsNoCpu() {
    return mpConfig->mCpuTeam == 0;
}

/**
 * @brief Tests whether the players are new and need the guides
 * @details In a match no player may have a skill level above 0. In a training
 * no player may have a best score in any of the three games, and only the first
 * player sees the guide. The fitness test has no guide.
 */
bool RPBsbSequenceBase::IsNeedGuide() {
    RPSportsPlayerMgr* pPlayerMgr = RPSportsPlayerMgr::GetInstance();
    RPSportsStaticMem* pStaticMem = RPSportsStaticMem::instance();
    int player = pPlayerMgr->GetCurrentPlayer();
    int playerNum = pPlayerMgr->GetPlayerNum();

    if (mpConfig->mGameType == RPBsbConfig::EGameType_Vs) {
        if (IsNoCpu()) {
            f32 skill0 = pPlayerMgr->GetPlayer(0)->GetSkillLevel(0);
            f32 skill1 = pPlayerMgr->GetPlayer(1)->GetSkillLevel(0);
            if (skill0 <= 0.0f && skill1 <= 0.0f) {
                return true;
            }
        } else {
            if (pPlayerMgr->GetPlayer(0)->GetSkillLevel(0) <= 0.0f) {
                return true;
            }
        }
    } else if (pStaticMem->mMode != RPSportsBaseScene::EMode_Physical &&
               player == 0) {
        int total = 0;

        for (int i = 0; i < playerNum; i++) {
            RPSportsPlayer* pPlayer = pPlayerMgr->GetPlayer(i);
            int homerun = pPlayer->GetBsbHomerunRunsBest();
            int uchiwake = pPlayer->GetBsbUchiwakeBest();
            int renzoku = pPlayer->GetBsbRenzokuBest();
            total += homerun + uchiwake + renzoku;
        }

        if (total == 0) {
            return true;
        }
    }

    return false;
}

/**
 * @brief Tests whether the players are weak and need the swing advice
 * @details In a match no player may have a skill level above 300. In the home
 * run training the best score of the player may not be above 5 home runs. The
 * other trainings have no advice.
 */
bool RPBsbSequenceBase::IsNeedAdvice() {
    RPSportsPlayerMgr* pPlayerMgr = RPSportsPlayerMgr::GetInstance();
    // The results are not used
    pPlayerMgr->GetCurrentPlayer();
    pPlayerMgr->GetPlayerNum();

    if (mpConfig->mGameType == RPBsbConfig::EGameType_Vs) {
        if (IsNoCpu()) {
            f32 skill0 = pPlayerMgr->GetPlayer(0)->GetSkillLevel(0);
            f32 skill1 = pPlayerMgr->GetPlayer(1)->GetSkillLevel(0);
            if (skill0 <= 300.0f && skill1 <= 300.0f) {
                return true;
            }
        } else {
            if (pPlayerMgr->GetPlayer(0)->GetSkillLevel(0) <= 300.0f) {
                return true;
            }
        }
    } else if (mpConfig->mGameType == RPBsbConfig::EGameType_Homerun) {
        int best = pPlayerMgr->GetPlayer(-1)->GetBsbHomerunRunsBest();
        if (best <= 5) {
            return true;
        }
    }

    return false;
}

/**
 * @brief Creates the pitcher of a training, a random CPU player
 */
void RPBsbSequenceBase::CreatePitcher() {
    RPSportsCpuData* pCpuData = RPSportsBaseScene::GetInstance()->GetCpuData();
    int id = RPUtlMath::RandI(pCpuData->GetNum());
    pCpuData->FindBsb(id); // The result is not used

    mpPitcher = new RPBsbPitcher();
    mpPitcher->mCpuID = id;
    mpPitcher->mIsCpu = TRUE;
    mpPitcher->SetTeam(1, -1);
    mpPitcher->mPosition = 1; // RPBsbFielder::EPosition_Pitcher
    mpPitcher->InitCpuHand();
    mpPitcher->LoadResource();
    mpPitcher->SetCtrl(mpCtrls[1]);
    mpCtrls[1]->SetPitcher(mpPitcher);
    mpCtrls[0]->mpRival = mpPitcher;
}

/**
 * @brief Prepares the cameras, the judge, the crowd and the advice for a game
 */
void RPBsbSequenceBase::StartPlay() {
    mpCameras[0]->Insert(0x4000, NULL);
    mpCameras[0]->mpAvatar = mpBatter;
    mpCameras[0]->SetMode(RPBsbCamera::EMode_Pitch);
    mpCameras[1]->Insert(0x4000, NULL);

    mpJudge->Init();

    RPBsbField* pField = mpConfig->mpField;
    pField->mIsCheerOn = true;

    mpAdvice->mpJudge = mpJudge;
    mpAdvice->mpGameText = mpGameText;
    mpAdvice->mpField = pField;
}

/**
 * @brief Resets all batters of a training and selects the one who plays
 *
 * @param no Number of the player
 */
void RPBsbSequenceBase::SetBatter(int no) {
    for (int i = 0; i < cBatterNum; i++) {
        mpBatters[i].Reset();
    }

    mpBatter = &mpBatters[no];
    mpBatter->mpPitcher = mpPitcher;
}

/**
 * @brief Shows the speed of a pitch once the ball has passed GetSpeedPos
 * @details Does nothing while the display is still open.
 *
 * @param pSpeed Display, or NULL
 * @param pBall Ball
 * @param type RPBsbPitchParam::EType
 */
void RPBsbSequenceBase::ShowSpeed(RPBsbSpeed2D* pSpeed, RPBsbBall* pBall,
                                  int type) {
    if (pSpeed != NULL && !pSpeed->IsRegistered()) {
        RPUtlVec3 speedPos = GetSpeedPos();
        RPUtlVec3 pos = pBall->mpPhysics->GetPos();

        if (pos.x < speedPos.x && pos.z < speedPos.z) {
            RPUtlVec3 vel = pBall->mpPhysics->GetVel();
            pSpeed->Show(PSVECMag(vel), type);
        }
    }
}

/**
 * @brief Shows the distance once the ball has flown for half a second
 *
 * @param pFeet Display, or NULL
 * @param pBall Ball, its time starts at the hit
 */
void RPBsbSequenceBase::ShowFeet(RPBsbFeet2D* pFeet, RPBsbBall* pBall) {
    if (pFeet != NULL && !pFeet->IsRegistered()) {
        if (pBall->mpPhysics->mTime > 30.0f) {
            pFeet->Show();
        }
    }
}

RPUtlVec3 RPBsbSequenceBase::GetSpeedPos() {
    RPUtlVec3 pos;
    pos = sSpeedPos;
    return pos;
}

/**
 * @brief Gets the length of one unit of the field in meters
 */
f32 RPBsbSequenceBase::GetMeterScale() {
    return 0.125f;
}

void RPBsbSequenceBase::ResetBallTime(RPBsbBall* pBall) {
    mBallTime = 0.0f;
    pBall->mpPhysics->mTime = 0.0f;
}

/**
 * @brief Counts the time of the ball, which nothing else reads
 */
void RPBsbSequenceBase::CalcTime(f32 step) {
    f32 max = sBallTimeMax;
    f32 old = mBallTime;
    f32 time = old + step;
    mBallTime = time;

    if (time > max) {
        mBallTime = 0.0f;
    }
}

/**
 * @brief Puts the pitcher at his place, turned for the hand that he uses
 */
void RPBsbSequenceBase::SetPitcherPos(RPBsbAvatar* pPitcher) {
    // RPBsbFielder::EPosition_Pitcher
    RPUtlVec3 pos = mpConfig->mpField->GetFielderPos(1);

    EGG::Matrix34f mtx;
    RPUtlMath::Identity(&mtx);

    if (pPitcher->mIsLeftHanded) {
        RPUtlMath::RotXYZRad(&mtx, 0.0f, NW4R_MATH_PI + sPitcherAngle, 0.0f);
    } else {
        RPUtlMath::RotXYZRad(&mtx, 0.0f, sPitcherAngle, 0.0f);
    }

    mtx(0, 3) = pos.x;
    mtx(1, 3) = pos.y;
    mtx(2, 3) = pos.z;
    pPitcher->SetMtx(mtx);
}

/**
 * @brief Puts a batter in the batter's box for the hand that he uses
 */
void RPBsbSequenceBase::SetBatterPos(RPBsbAvatar* pBatter) {
    RPBsbField* pField = mpConfig->mpField;

    EGG::Matrix34f mtx;
    RPUtlMath::Identity(&mtx);

    if (pBatter->mIsLeftHanded) {
        RPUtlMath::RotXYZRad(&mtx, 0.0f, NW4R_MATH_PI + sBatterAngle, 0.0f);

        RPUtlVec3 pos = pField->GetBatterBoxPos(1);
        mtx(0, 3) = pos.x;
        mtx(1, 3) = pos.y;
        mtx(2, 3) = pos.z;
    } else {
        RPUtlMath::RotXYZRad(&mtx, 0.0f, sBatterAngle, 0.0f);

        RPUtlVec3 pos = pField->GetBatterBoxPos(0);
        mtx(0, 3) = pos.x;
        mtx(1, 3) = pos.y;
        mtx(2, 3) = pos.z;
    }

    pBatter->SetMtx(mtx);
}

void RPBsbSequenceBase::CalcCtrls(f32 step) {
    for (int i = 0; i < cTeamNum; i++) {
        if (mpCtrls[i] != NULL) {
            mpCtrls[i]->Calc(step);
        }
    }
}

/**
 * @brief Moves the ball, the batter and the pitcher, then judges the play
 */
void RPBsbSequenceBase::CalcPlay(f32 step) {
    CalcBall(mpBall, step);
    mpPitcher->Move(step);

    SetJudgeInput(mpJudge->mpInput);
    mpJudge->Update();
}

/**
 * @brief Moves the batter without a ball to hit
 */
void RPBsbSequenceBase::CalcBatter(f32 step) {
    mpBatter->mpBall = NULL;
    mpBatter->CalcSwing(false, step, 0.0f);
}

/**
 * @brief Moves a pitched ball together with the batter
 * @details Both move in small steps, so that the bat can meet the ball. When
 * the bat hits the ball, the rest of the frame is dropped.
 */
void RPBsbSequenceBase::CalcPitchBall(RPBsbBall* pBall, f32 step) {
    RPBsbBallPhysics* pPhysics;
    RPBsbBatter* pBatter = mpBatter;
    pPhysics = pBall->mpPhysics;
    RPBsbField* pField = mpConfig->mpField;

    static RPBsbKCol::Result sHit;

    int stepNum = sPitchBallStepNum;
    f32 subStep = step / stepNum;
    f32 time = 0.0f;

    pBatter->mpBall = pBall;

    for (int i = 0; i < stepNum; i++) {
        pBall->Calc(subStep);
        pBatter->CalcSwing(false, subStep, time);

        if (pPhysics->mIsJustHit) {
            pPhysics->mIsLanded = false;
            ResetBallTime(pBall);
            pBall->SetHitEffect(true);
            break;
        }

        time += subStep;
    }

    if (pField->CheckBall(&sHit, pBall)) {
        pPhysics->mIsTouching = true;
        pBall->mpHit->attribute = sHit.attribute;
    }
}

/**
 * @brief Moves a batted ball in small steps and tests it against the stadium
 */
void RPBsbSequenceBase::CalcHitBall(RPBsbBall* pBall, f32 step) {
    RPBsbBallPhysics* pPhysics = pBall->GetPhysics();
    RPBsbField* pField = mpConfig->mpField;

    static RPBsbKCol::Result sHit;

    int stepNum = sHitBallStepNum;
    f32 subStep = step / stepNum;
    bool isHit = false;
    f32 time = 0.0f;

    for (int i = 0; i < stepNum; i++) {
        pBall->Calc(subStep);

        if (pBall->mIsVisible && pField->CheckBall(&sHit, pBall)) {
            isHit = true;
            pBall->mpHit->attribute = sHit.attribute;
        }

        time += subStep;
    }

    // Each step clears this flag, so a touch in any step has to set it again
    if (isHit) {
        pPhysics->mIsTouching = true;
    }
}

/**
 * @brief Moves the ball and the batter, before or after the hit
 */
void RPBsbSequenceBase::CalcBall(RPBsbBall* pBall, f32 step) {
    if (!pBall->mpPhysics->mIsFlying) {
        CalcPitchBall(pBall, step);
    } else {
        CalcHitBall(pBall, step);
        mpBatter->CalcSwing(false, step, 0.0f);
    }
}

/**
 * @brief Tells the judge which objects are in play
 */
void RPBsbSequenceBase::SetJudgeInput(RPBsbJudge::Input* pInput) {
    pInput->pPitcher = mpPitcher;
    pInput->pBatter = mpBatter;
    pInput->pBall = mpBall;
    pInput->catcher = -1;
}

/**
 * @brief Tests whether a ball is in foul territory
 *
 * @param pBall Ball
 * @param landing Whether to test like for a ball on the ground. A ball that has
 * already bounced is tested like this in any case.
 */
BOOL RPBsbSequenceBase::IsFoul(RPBsbBall* pBall, BOOL landing) {
    RPBsbBallPhysics* pPhysics = pBall->mpPhysics;
    RPUtlVec3 pos = pPhysics->GetPos();
    RPBsbField* pField = mpConfig->mpField;

    if (pField != NULL) {
        if (pPhysics->mIsLanded || landing) {
            return pField->IsFoulGround(pos);
        }

        return pField->IsFoulFly(pos);
    }

    return FALSE;
}

void RPBsbSequenceBase::StartSound(u32 id) {
    mpSound->Start(id);
}

/**
 * @brief Plays the voice for a hit
 *
 * @param num Number of bases, from 1 to 3
 */
void RPBsbSequenceBase::StartHitSound(int num) {
    switch (num) {
    case 1: {
        mpSound->Start(VOICE_TR_Hit);
        break;
    }

    case 2: {
        mpSound->Start(VOICE_TR_TwoBaseHit);
        break;
    }

    case 3: {
        mpSound->Start(VOICE_TR_ThreeBaseHit);
        break;
    }
    }
}

/**
 * @brief Plays the voice and the fanfare for a home run
 *
 * @param isBig Whether the ball hit the wall behind the seats
 */
void RPBsbSequenceBase::StartHomerunSound(BOOL isBig) {
    if (!isBig) {
        mpSound->Start(VOICE_TR_HomeRun);
        RPSndAudioMgr::GetInstance()->startFanfare(FANFARE_HomeRun);
    } else {
        mpSound->Start(VOICE_TR_OutOfThePark);
        RPSndAudioMgr::GetInstance()->startFanfare(FANFARE_OutOfTheParkHomer);
    }
}

/**
 * @brief Starts the music of the result
 *
 * @param type 0 = match, 1 = training, which plays nothing here
 */
void RPBsbSequenceBase::StartStream(int type) {
    switch (type) {
    case 0: {
        RPSndAudioMgr::GetInstance()->playStreamOnce(BGM_GameResultDisp);
        break;
    }

    case 1: {
        break;
    }
    }
}

void RPBsbSequenceBase::StartFanfare(u32 id) {
    RPSndAudioMgr::GetInstance()->startFanfare(id);
}

/**
 * @brief Stops the music
 *
 * @param frames Length of the fade-out
 */
void RPBsbSequenceBase::StopStream(int frames) {
    RPSndAudioMgr::GetInstance()->stopStream(frames);
}

void RPBsbSequenceBase::StartSystemSe(u32 id) {
    RPSndAudioMgr::GetInstance()->playSystemSe(id);
}

/**
 * @brief Tests whether a ball is far below the ground, where it should not be
 */
bool RPBsbSequenceBase::IsBelowGround(const nw4r::math::VEC3& rPos) {
    return rPos.y < sGroundLimit;
}

/**
 * @brief Shows the 3D text for a home run in a match
 */
void RPBsbSequenceBase::StartTextHomerun() {
    RPSportsWipeText3D* pWipe =
        RPSportsBaseScene::GetInstance()->GetWipeText3D();
    if (pWipe != NULL) {
        pWipe->StartText(EView_Text, RPSportsText3D::EType_HomeRun0, false,
                         0.0f, sHomerunTextY);
    }
}

/**
 * @brief Shows the 3D text for a big home run in a match
 */
void RPBsbSequenceBase::StartTextBigHomerun() {
    RPSportsWipeText3D* pWipe =
        RPSportsBaseScene::GetInstance()->GetWipeText3D();
    if (pWipe != NULL) {
        pWipe->StartText(EView_Text, RPSportsText3D::EType_HomeRun1, false,
                         0.0f, sBigHomerunTextY);
    }
}

/**
 * @brief Shows the 3D text "Play ball!"
 */
void RPBsbSequenceBase::StartTextPlayBall() {
    RPSportsWipeText3D* pWipe =
        RPSportsBaseScene::GetInstance()->GetWipeText3D();
    if (pWipe != NULL) {
        pWipe->StartText(EView_Text, RPSportsText3D::EType_PlayBall, false,
                         0.0f, sPlayBallTextY);
    }
}

/**
 * @brief Shows the 3D text for the end of a match
 */
void RPBsbSequenceBase::StartTextGameSet() {
    RPSportsWipeText3D* pWipe =
        RPSportsBaseScene::GetInstance()->GetWipeText3D();
    if (pWipe != NULL) {
        pWipe->StartText(EView_Text, RPSportsText3D::EType_GameSet, false,
                         0.0f, sGameSetTextY);
    }
}

/**
 * @brief Shows the win, lose or tie text
 *
 * @param view Renderer view, always EView_Text
 * @param result 1 = win, 0 = tie, -1 = lose
 * @param sound Whether to play the fanfare for the result
 */
void RPBsbSequenceBase::StartTextResult(int view, int result, bool sound) {
    RPSportsWipeText3D* pWipe =
        RPSportsBaseScene::GetInstance()->GetWipeText3D();
    if (pWipe != NULL) {
        switch (result) {
        case -1: {
            pWipe->StartText(view, RPSportsText3D::EType_Lose, sound, 0.0f,
                             sResultTextY);
            break;
        }

        case 0: {
            pWipe->StartText(view, RPSportsText3D::EType_Tie, sound, 0.0f,
                             sResultTextY);
            break;
        }

        case 1: {
            pWipe->StartText(view, RPSportsText3D::EType_Win, sound, 0.0f,
                             sResultTextY);
            break;
        }
        }
    }
}

void RPBsbSequenceBase::Draw2D() {}

void RPBsbSequenceBase::SysDraw() {}

void RPBsbSequenceBase::DrawBefore() {}

void RPBsbSequenceBase::DrawOpa() {
    if (mpPitcher != NULL) {
        mpPitcher->Draw();
    }
}

void RPBsbSequenceBase::DrawXlu() {}

void RPBsbSequenceBase::DrawShadow() {
    mpBall->DrawShadow();
}

void RPBsbSequenceBase::DrawSubView() {}

RPBsbSequenceBase::SwingAdvice::~SwingAdvice() {}

/**
 * @brief Stops the advice
 */
void RPBsbSequenceBase::SwingAdvice::OnReset() {
    mStep = cStep_None;
    mTimer = 0.0f;
}

/**
 * @brief Watches the swing and shows the advice
 */
BOOL RPBsbSequenceBase::SwingAdvice::OnCalculate() {
    u32 flags = mpJudge->mFlags;
    RPBsbBallPhysics* pPhysics = mpBall->mpPhysics;
    RPUtlVec3 pos = pPhysics->GetPos();
    BOOL isSplitter = mpCtrl->mPitch.type == RPBsbPitchParam::EType_Splitter;
    // Frames since the start of the swing
    f32 timing = mpBatter->mSwingTime;

    switch (mStep) {
    case cStep_None: {
        mTimer = 0.0f;
        break;
    }

    case cStep_Pitch: {
        if (isSplitter) {
            break;
        }

        // Is the ball still in front of the batter when the bat comes around?
        if (mpBatter->mIsSwing) {
            if (timing >= sAdviceSwingTime) {
                static RPUtlVec3 sBasePos(4.5f, 0.0f, 4.5f);

                if (pos.x + pos.z + -1.0f * sBasePos.x + -1.0f * sBasePos.z >
                    0.0f) {
                    mStep = cStep_Early;
                } else {
                    mStep = cStep_Late;
                }
            } else if (pPhysics->mIsJustHit) {
                mStep = cStep_Late;
            }
        } else if (flags & RPBsbJudge::cFlag_PitchEnd) {
            // Never true, see above
            if (mpBatter->mIsSwing) {
                mTextId = RPBsbGameText2D::EText_LateMiss;
                mTimer = 0.0f;
                mStep = cStep_Text;
            } else {
                mStep = cStep_Wait;
            }
        }
        break;
    }

    // A hit that flies backwards gets its text after a delay, a miss at once
    case cStep_Early: {
        if (pPhysics->mIsFlying) {
            if (timing > sAdviceEarlyTime && !IsHitForward()) {
                mTextId = RPBsbGameText2D::EText_EarlyFoul;
                mTimer = 20.0f;
                mStep = cStep_Text;
            } else {
                mStep = cStep_Wait;
            }
        } else if (flags & RPBsbJudge::cFlag_PitchEnd) {
            mTextId = RPBsbGameText2D::EText_EarlyMiss;
            mTimer = 0.0f;
            mStep = cStep_Text;
        }
        break;
    }

    case cStep_Late: {
        if (pPhysics->mIsFlying) {
            if (timing < sAdviceLateTime && !IsHitForward()) {
                mTextId = RPBsbGameText2D::EText_LateFoul;
                mTimer = 20.0f;
                mStep = cStep_Text;
            } else {
                mStep = cStep_Wait;
            }
        } else if (flags & RPBsbJudge::cFlag_PitchEnd) {
            mTextId = RPBsbGameText2D::EText_LateMiss;
            mTimer = 0.0f;
            mStep = cStep_Text;
        }
        break;
    }

    case cStep_Text: {
        if (mTimer < 0.0f) {
            mpGameText->Show(mTextId, false);
            mStep = cStep_Wait;
        }
        break;
    }

    case cStep_Wait: {
        if (!mpGameText->IsShown(mTextId)) {
            mStep = cStep_End;
        }
        break;
    }

    case cStep_End: {
        break;
    }
    }

    mTimer -= 1.0f;
    return FALSE;
}

/**
 * @brief Watches the next pitch
 *
 * @param pBatter Batter
 * @param pBall Ball
 * @param pCtrl Controller of the pitcher
 */
void RPBsbSequenceBase::SwingAdvice::Start(RPBsbBatter* pBatter,
                                           RPBsbBall* pBall,
                                           RPBsbCtrl* pCtrl) {
    mpBatter = pBatter;
    mpBall = pBall;
    mStep = cStep_Pitch;
    mpCtrl = pCtrl;
    Insert(0x4000, NULL);
}

void RPBsbSequenceBase::SwingAdvice::Stop() {
    mStep = cStep_None;
}

/**
 * @brief Tests whether the ball flies away from the home base to the front
 */
BOOL RPBsbSequenceBase::SwingAdvice::IsHitForward() const {
    return mpField->IsInAngle(mpBall, 180.0f);
}

/**
 * @brief Constructor. Creates the layout.
 */
RPBsbSequenceBase::Guide2D::Guide2D()
    : mpLyt(NULL),
      mStep(cStep_Start),
      mCurrentPage(-1),
      mIsBgm(false),
      mTimer(-1.0f) {
    mpLyt = new RPBsbLytGuide();
    mPage = -1;
    mNextPage = -1;
}

RPBsbSequenceBase::Guide2D::~Guide2D() {}

/**
 * @brief Creates the parts of the layout
 */
void RPBsbSequenceBase::Guide2D::OnConfigure() {
    mpLyt->Create();
}

/**
 * @brief Loads the layout
 */
void RPBsbSequenceBase::Guide2D::OnLoadResource() {
    mpLyt->LoadResource();
}

/**
 * @brief Resets the layout and the step
 */
void RPBsbSequenceBase::Guide2D::OnReset() {
    mpLyt->Reset();
    mStep = cStep_Start;
}

/**
 * @brief Goes through the pages and starts and stops the music
 */
BOOL RPBsbSequenceBase::Guide2D::OnCalculate() {
    mpLyt->Calc();
    mTimer += 1.0f;

    switch (mStep) {
    case cStep_Start: {
        if (mPage >= 0) {
            StartPage(mPage);
            mStep = cStep_Play;
        }
        break;
    }

    case cStep_Play: {
        if (mTimer > sGuideBgmDelay) {
            if (!mIsBgm) {
                RPSndAudioMgr::GetInstance()->startWaveSound("Bgm_Tutorial");
                mIsBgm = true;
            }

            mStep = cStep_Wait;
        }
        break;
    }

    case cStep_Wait: {
        if (!mpLyt->IsShown()) {
            if (mNextPage < 0) {
                Remove();
                mStep = cStep_End;
            } else {
                mStep = cStep_StartNext;
            }
        }
        break;
    }

    case cStep_StartNext: {
        if (mNextPage >= 0) {
            StartPage(mNextPage);
            mStep = cStep_WaitNext;
        }
        break;
    }

    case cStep_WaitNext: {
        if (!mpLyt->IsShown()) {
            mStep = cStep_End;
            Remove();
        }
        break;
    }

    case cStep_Skip: {
        if (!mpLyt->IsShown()) {
            mStep = cStep_End;
            Remove();
        }
        break;
    }

    case cStep_End: {
        break;
    }
    }

    // mTimer runs on through both pages
    if (mIsBgm && mTimer > mLength - sGuideBgmEnd) {
        StopBgm();
    }

    return FALSE;
}

/**
 * @brief Draws the pages over everything else
 */
BOOL RPBsbSequenceBase::Guide2D::OnUserDraw() {
    if (GetConfig().layoutView == RPGrpRenderer::GetCurrentViewID() &&
        RPGrpRenderer::GetDrawPass() == RPGrpRenderer::RENDERPASS_DRAW2D &&
        mpLyt != NULL) {
        mpLyt->Draw();
    }

    return FALSE;
}

/**
 * @brief Cleans up the layout
 */
void RPBsbSequenceBase::Guide2D::OnExit() {
    mpLyt->Exit();
}

/**
 * @brief Shows one or two pages
 *
 * @param page First page (RPBsbLytGuide::EPage)
 * @param nextPage Second page, or -1
 */
void RPBsbSequenceBase::Guide2D::Start(int page, int nextPage) {
    Insert(0x4000, NULL);

    mStep = cStep_Start;
    mPage = page;
    mNextPage = nextPage;
    mIsBgm = false;
    mTimer = 0.0f;
    mLength = 60.0f * sGuidePageLength;

    if (nextPage >= 0) {
        mLength = 2.0f * mLength;
    }
}

void RPBsbSequenceBase::Guide2D::StopBgm() {
    RPSndAudioMgr::GetInstance()->stopWaveSound(
        static_cast<int>(sGuideBgmFade));
    mIsBgm = false;
}

/**
 * @brief Fades out the current page and leaves out the next one
 */
void RPBsbSequenceBase::Guide2D::Skip() {
    if (mStep != cStep_End) {
        mStep = cStep_Skip;
        mpLyt->End();

        if (mIsBgm) {
            StopBgm();
        }
    }
}

/**
 * @brief Opens a page for sGuidePageLength
 */
void RPBsbSequenceBase::Guide2D::StartPage(int page) {
    int frames = sGuidePageLength * 60;
    mCurrentPage = page;

    switch (page) {
    case RPBsbLytGuide::EPage_BatRight: {
        mpLyt->Start(RPBsbLytGuide::EPage_BatRight, frames);
        break;
    }

    case RPBsbLytGuide::EPage_PitchRight: {
        mpLyt->Start(RPBsbLytGuide::EPage_PitchRight, frames);
        break;
    }

    case RPBsbLytGuide::EPage_BatLeft: {
        mpLyt->Start(RPBsbLytGuide::EPage_BatLeft, frames);
        break;
    }

    case RPBsbLytGuide::EPage_PitchLeft: {
        mpLyt->Start(RPBsbLytGuide::EPage_PitchLeft, frames);
        break;
    }
    }
}

RPBsbSequenceBase::PitchGuide2D::PitchGuide2D()
    : mpLyt(NULL), mStep(cStep_None) {
    mpLyt = new RPBsbLytPitchGuide();
    unk1C = -1;
}

RPBsbSequenceBase::PitchGuide2D::~PitchGuide2D() {}

/**
 * @brief Creates the parts of the layout
 */
void RPBsbSequenceBase::PitchGuide2D::OnConfigure() {
    mpLyt->Create();
}

/**
 * @brief Loads the layout
 */
void RPBsbSequenceBase::PitchGuide2D::OnLoadResource() {
    mpLyt->LoadResource();
}

/**
 * @brief Resets the layout and the step
 */
void RPBsbSequenceBase::PitchGuide2D::OnReset() {
    mpLyt->Reset();
    mStep = cStep_None;
}

/**
 * @brief Opens and closes the picture
 */
BOOL RPBsbSequenceBase::PitchGuide2D::OnCalculate() {
    mpLyt->Calc();

    switch (mStep) {
    case cStep_None: {
        break;
    }

    case cStep_StartIn: {
        mpLyt->Start(0, -1); // Until End
        mStep = cStep_Shown;
        break;
    }

    case cStep_Shown: {
        break;
    }

    case cStep_StartOut: {
        mpLyt->End(0);
        mStep = cStep_Out;
        break;
    }

    case cStep_Out: {
        if (!mpLyt->IsShown()) {
            mStep = cStep_None;
            Remove();
        }
        break;
    }
    }

    return FALSE;
}

/**
 * @brief Draws the picture over everything else
 */
BOOL RPBsbSequenceBase::PitchGuide2D::OnUserDraw() {
    if (GetConfig().layoutView == RPGrpRenderer::GetCurrentViewID() &&
        RPGrpRenderer::GetDrawPass() == RPGrpRenderer::RENDERPASS_DRAW2D &&
        mpLyt != NULL) {
        mpLyt->Draw();
    }

    return FALSE;
}

/**
 * @brief Cleans up the layout
 */
void RPBsbSequenceBase::PitchGuide2D::OnExit() {
    mpLyt->Exit();
}

void RPBsbSequenceBase::PitchGuide2D::Show() {
    Insert(0x4000, NULL);

    if (mStep == cStep_None) {
        mStep = cStep_StartIn;
    }
}

void RPBsbSequenceBase::PitchGuide2D::Hide() {
    if (mStep == cStep_Shown) {
        mStep = cStep_StartOut;
    }
}

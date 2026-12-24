#include <Pack/RPSports/RPBsbScene/RPBsbSequenceHomerun.h>

#include <Pack/RPAudio/archive/rp_Bsb_sound.h>
#include <Pack/RPSports/RPBsbScene/RPBsbBall.h>
#include <Pack/RPSports/RPBsbScene/RPBsbBatter.h>
#include <Pack/RPSports/RPBsbScene/RPBsbCamera.h>
#include <Pack/RPSports/RPBsbScene/RPBsbConfig.h>
#include <Pack/RPSports/RPBsbScene/RPBsbCtrl.h>
#include <Pack/RPSports/RPBsbScene/RPBsbFeet2D.h>
#include <Pack/RPSports/RPBsbScene/RPBsbField.h>
#include <Pack/RPSports/RPBsbScene/RPBsbGameText2D.h>
#include <Pack/RPSports/RPBsbScene/RPBsbHomerun2D.h>
#include <Pack/RPSports/RPBsbScene/RPBsbJudge.h>
#include <Pack/RPSports/RPBsbScene/RPBsbLytCommon.h>
#include <Pack/RPSports/RPBsbScene/RPBsbLytHomerun.h>
#include <Pack/RPSports/RPBsbScene/RPBsbPitcher.h>
#include <Pack/RPSports/RPBsbScene/RPBsbRemote.h>
#include <Pack/RPSports/RPBsbScene/RPBsbSpeed2D.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsBaseScene.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytGameStart.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayer.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayerMgr.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsScore.h>

// NOTE: The names of the static variables are guesses. Times are in frames.

static int sShortBallNum = 3;
static int sBallNum = 10;
//! Until the finish caption
static f32 sFinishDelay = 60.0f;
//! From the finish caption to the end of the game
static f32 sFinishLength = 120.0f;
static f32 sNextBallDelay = 30.0f;
//! Meters for the highest score of one ball
static f32 sScoreDistance = 180.0f;

/**
 * @brief Constructor. Connects the states with their functions.
 */
RPBsbSequenceHomerun::RPBsbSequenceHomerun()
    : mpFeet(NULL),
      mpSpeed(NULL),
      mpHomerun2D(NULL),
      mpLytCommon(NULL),
      mpLytHomerun(NULL),
      unk218(0),
      mMode(EMode_Short),
      mBallCount(0),
      mHomerunCount(0),
      mScore(0.0f),
      unk234(0.0f) {
    mSetupState.Set(this, &RPBsbSequenceHomerun::EnterSetup,
                    &RPBsbSequenceHomerun::CalcSetup);
    mPitchWaitState.Set(this, &RPBsbSequenceHomerun::EnterPitchWait,
                        &RPBsbSequenceHomerun::CalcPitchWait);
    mPitchState.Set(this, &RPBsbSequenceHomerun::EnterPitch,
                    &RPBsbSequenceHomerun::CalcPitch);
    mHitState.Set(this, &RPBsbSequenceHomerun::EnterHit,
                  &RPBsbSequenceHomerun::CalcHit);
    mJudgeState.Set(this, &RPBsbSequenceHomerun::EnterJudge,
                    &RPBsbSequenceHomerun::CalcJudge);
    mNextBallState.Set(this, &RPBsbSequenceHomerun::EnterNextBall,
                       &RPBsbSequenceHomerun::CalcNextBall);
}

RPBsbSequenceHomerun::~RPBsbSequenceHomerun() {}

/**
 * @brief Creates the judge, the controllers, the players, the ball and the
 * layouts
 * @details There is a batter for each of the four possible players.
 */
void RPBsbSequenceHomerun::Configure(RPBsbConfig* pConfig) {
    RPSportsPlayerMgr* pPlayerMgr = RPSportsPlayerMgr::GetInstance();

    RPBsbSequenceBase::Configure(pConfig);

    RPUtlVec3 homePos = pConfig->mpField->GetHomePos();

    mpJudge = new RPBsbJudge();
    mpJudge->SetHomePos(homePos);
    mpJudge->mpSequence = this;

    mpCtrls[0] = new RPBsbPlayerCtrl(mpRemotes[0]);
    mpCtrls[0]->mpConfig = pConfig;
    mpCtrls[1] = new RPBsbCpuCtrl();
    mpCtrls[1]->mpConfig = pConfig;

    mpBatters = new RPBsbBatter[cBatterNum];

    for (int i = 0; i < cBatterNum; i++) {
        RPBsbBatter* pBatter = &mpBatters[i];

        pBatter->mIsCpu = FALSE;
        pBatter->SetTeam(i, RPSportsPlayerMgr::GetInstance()->GetChannel(i));
        pBatter->mPosition = 0; // Not a fielder
        pBatter->LoadResource();
        pBatter->SetCtrl(mpCtrls[0]);
        pBatter->mHomePlatePos = homePos;
        pBatter->mIsLeftHanded = pPlayerMgr->GetPlayer(i)->GetHandSecondary();
        pBatter->mIsBuntHitEnabled = true;
        pBatter->mIsBuntEnabled = false;
    }

    CreatePitcher();

    mpBall = new RPBsbBall();
    mpBall->Create();

    RPBsbBall* pBall = mpBall;
    pBall->mScale.x = 1.0f;
    pBall->mScale.y = 1.0f;
    pBall->mScale.z = 1.0f;

    mpLytCommon = new RPBsbLytCommon();
    mpLytCommon->OnConfigure();

    mpFeet = new RPBsbFeet2D(GetMeterScale(), mpBall, homePos);
    mpFeet->OnConfigure();
    mpFeet->mpLyt = mpLytCommon;

    mpSpeed = new RPBsbSpeed2D();
    mpSpeed->OnConfigure();
    mpSpeed->mpLyt = mpLytCommon;

    mpLytHomerun = new RPBsbLytHomerun();
    mpLytHomerun->OnConfigure();

    mpHomerun2D = new RPBsbHomerun2D();
    mpHomerun2D->OnConfigure();
    mpHomerun2D->mpLyt = mpLytHomerun;
}

/**
 * @brief Loads the players, the ball and the layouts
 */
void RPBsbSequenceHomerun::LoadResource() {
    RPBsbSequenceBase::LoadResource();

    mpBall->LoadResource();

    for (int i = 0; i < cBatterNum; i++) {
        mpBatters[i].Create();
    }

    mpPitcher->Create();

    mpHomerun2D->OnLoadResource();
    mpSpeed->OnLoadResource();
    mpLytCommon->OnLoadResource();
    mpLytHomerun->OnLoadResource();
}

/**
 * @brief Resets everything and selects the player whose turn it is
 */
void RPBsbSequenceHomerun::Reset() {
    RPBsbSequenceBase::Reset();

    mpBall->Reset();

    int player = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
    SetBatter(player);
    mpRemotes[0]->mChannel =
        RPSportsPlayerMgr::GetInstance()->GetChannel(player);

    mpPitcher->Reset();

    mpHomerun2D->OnReset();
    mpSpeed->OnReset();
    mpFeet->OnReset();
    mpLytCommon->OnReset();
    mpLytHomerun->OnReset();
}

/**
 * @brief Runs the current state
 *
 * @return Whether the game is over
 */
BOOL RPBsbSequenceHomerun::Update(f32 step) {
    mFrameStep = step;
    Calc();
    CalcTime(step);

    return IsCurrentState(&mEndState);
}

/**
 * @brief Draws the players and the ball
 */
void RPBsbSequenceHomerun::CalcView() {
    RPBsbSequenceBase::CalcView();

    mpPitcher->CalcFace();
    mpBatter->CalcFace();
    mpJudge->CalcView();
    mpBall->CalcView();
}

/**
 * @brief Cleans up the layouts
 */
void RPBsbSequenceHomerun::Exit() {
    RPBsbSequenceBase::Exit();

    mpHomerun2D->OnExit();
    mpSpeed->OnExit();
    mpFeet->OnExit();
    mpLytCommon->OnExit();
    mpLytHomerun->OnExit();
}

/**
 * @brief Gets the score for the fitness test, from 0 to 1000
 */
u32 RPBsbSequenceHomerun::GetPhysicalScore() {
    return static_cast<int>(mScore);
}

/**
 * @brief Stores the number of home runs and their total distance
 */
void RPBsbSequenceHomerun::StoreResult() {
    RPSportsPlayerMgr* pPlayerMgr = RPSportsPlayerMgr::GetInstance();

    RPSportsScore score;
    score.SetValue(0, mHomerunCount);
    score.SetValue(1, mTotalDistance);

    pPlayerMgr->SetScore(score, -1);
}

void RPBsbSequenceHomerun::CalcInit() {
    SetNextState(&mSetupState);
}

void RPBsbSequenceHomerun::EnterSetup() {}

/**
 * @brief Puts everything in its place, then starts the introduction
 */
void RPBsbSequenceHomerun::CalcSetup() {
    StartPlay();

    mpLytCommon->OnReset();
    mpLytCommon->Insert(0x3FFE, NULL);
    mpLytHomerun->OnReset();
    mpLytHomerun->Insert(0x3FFE, NULL);

    SetPitcherPos(mpPitcher);
    SetBatterPos(mpBatter);
    mpBatter->mpBat->SetTrail(true);

    RPBsbField* pField = mpConfig->mpField;
    pField->SetBatterShadow(mpBatter);
    pField->SetPitcherShadow(mpPitcher);

    mBallCount = 0;
    mHomerunCount = 0;
    mScore = 0.0f;
    unk234 = 0.0f;
    mBestDistance = 0;
    mTotalDistance = 0;
    mMode = EMode_Normal;

    SetNextState(&mIntroState);
}

/**
 * @brief Clears the results and shows the marks for the balls
 */
void RPBsbSequenceHomerun::EnterMain() {
    mBallCount = 0;
    mHomerunCount = 0;
    mScore = 0.0f;
    unk234 = 0.0f;
    mBestDistance = 0;
    mTotalDistance = 0;

    mpHomerun2D->Show(GetBallsLeft());
    mpBatter->mIsWatchEnabled = true;
    mpBall->Reset();
}

/**
 * @brief Goes on to the first ball after one frame
 */
void RPBsbSequenceHomerun::CalcMain() {
    CalcBatter(mFrameStep);
    mpPitcher->Move(mFrameStep);

    SetNextState(&mPitchWaitState);
}

/**
 * @brief Starts the next pitch
 * @details The speed level is 0 until the first home run and 1 from one to five
 * home runs. After that each home run adds one level, up to 5.
 */
void RPBsbSequenceHomerun::EnterPitchWait() {
    RPBsbCpuCtrl* pCtrl;
    RPBsbBall* pBall = mpBall;
    pCtrl = static_cast<RPBsbCpuCtrl*>(mpCtrls[1]);

    pBall->Reset();
    pCtrl->mpBall = pBall;

    if (mMode == EMode_Short) {
        pCtrl->SelectPitchHomerun(mpBatter->mIsLeftHanded, 0);
    } else {
        int level = 0;

        if (mHomerunCount >= 1 && mHomerunCount <= 5) {
            level = 1;
        } else if (mHomerunCount > 5) {
            level = mHomerunCount - 4;
        }

        if (level > 5) {
            level = 5;
        }

        pCtrl->SelectPitchHomerun(mpBatter->mIsLeftHanded, level);
    }

    mpJudge->Start();
    ResetBallTime(pBall);
}

/**
 * @brief Waits until the pitcher lets the ball go
 */
void RPBsbSequenceHomerun::CalcPitchWait() {
    CalcPlay(mFrameStep);

    if (mpPitcher->mIsReleased) {
        SetNextState(&mPitchState);
    }
}

/**
 * @brief Counts the ball, turns its mark off and starts the swing advice
 */
void RPBsbSequenceHomerun::EnterPitch() {
    mBallCount++;
    mpHomerun2D->PlayOff(GetBallsLeft());

    if (IsNeedAdvice()) {
        mpAdvice->Start(mpBatter, mpBall, mpCtrls[1]);
    }
}

/**
 * @brief Waits until the batter hits the ball or the pitch is over
 */
void RPBsbSequenceHomerun::CalcPitch() {
    RPBsbBallPhysics* pPhysics;
    u32 flags;
    RPBsbBall* pBall = mpBall;
    pPhysics = pBall->mpPhysics;
    RPUtlVec3 pos = pPhysics->GetPos(); // Not used
    flags = mpJudge->mFlags;            // From the last frame

    CalcPlay(mFrameStep);

    if (pPhysics->mIsJustHit) {
        SetNextState(&mHitState);
    } else if (flags & RPBsbJudge::cFlag_PitchEnd) {
        pBall->Hide(false);
        pBall->PlayMittSound();
        StartSystemSe(SE_TR_Common_Sports_Training_NotGood);
        StartSystemSe(SE_TR_Kansei_HomerunFailure);

        mTimer = 80.0f;
        SetNextState(&mJudgeState);
    }

    ShowSpeed(mpSpeed, pBall, RPBsbPitchParam::EType_Fastball);
}

/**
 * @brief Lets the camera follow the ball and the crowd get louder
 */
void RPBsbSequenceHomerun::EnterHit() {
    RPBsbField* pField = mpConfig->mpField;
    RPBsbBall* pBall = mpBall;

    mTimer = 0.0f;
    pField->mCheerVolume = 0.75f;
    mpCameras[0]->mpBall = pBall;
    mpCameras[0]->SetMode(RPBsbCamera::EMode_HitHomerun);
}

/**
 * @brief Waits until the judge has a result for the ball
 * @details Gives up when the ball falls through the ground or after 15 seconds.
 */
void RPBsbSequenceHomerun::CalcHit() {
    u32 flags;
    RPBsbBall* pBall = mpBall;
    RPUtlVec3 pos = pBall->mpPhysics->GetPos();
    flags = mpJudge->mFlags; // From the last frame

    CalcPlay(mFrameStep);
    mTimer += mFrameStep;

    if (flags &
        (RPBsbJudge::cFlag_Foul | RPBsbJudge::cFlag_GroundRuleDouble |
         RPBsbJudge::cFlag_Homerun | RPBsbJudge::cFlag_BigHomerun |
         RPBsbJudge::cFlag_Landed)) {
        SetNextState(&mJudgeState);
    } else if (IsBelowGround(pos) || mTimer > 900.0f) {
        mTimer = 0.0f;
        SetNextState(&mJudgeState);
    }

    ShowFeet(mpFeet, pBall);
}

/**
 * @brief Shows the result of the ball and counts a home run
 * @details mTimer gets the time until the next ball. After a missed ball
 * CalcPitch has already set it and played the sounds.
 */
void RPBsbSequenceHomerun::EnterJudge() {
    u32 flags;
    RPBsbBallPhysics* pPhysics = mpBall->mpPhysics;
    RPBsbField* pField = mpConfig->mpField;
    RPUtlVec3 pos = pPhysics->GetPos();
    flags = mpJudge->mFlags;

    if (flags &
        (RPBsbJudge::cFlag_Foul | RPBsbJudge::cFlag_GroundRuleDouble)) {
        mTimer = pPhysics->mIsLanded ? 80.0f : 160.0f;
        mpFeet->Hide();
    } else if (flags &
               (RPBsbJudge::cFlag_Homerun | RPBsbJudge::cFlag_BigHomerun)) {
        if (flags & RPBsbJudge::cFlag_BigHomerun) {
            mpHomerun2D->PlayHit(true, GetBallsLeft());
            mpGameText->Show(RPBsbGameText2D::EText_BigHomerun, false);
            StartHomerunSound(TRUE);
            StartSound(SE_TR_KanseiFun);
        } else if (flags & RPBsbJudge::cFlag_Homerun) {
            mpHomerun2D->PlayHit(false, GetBallsLeft());
            mpGameText->Show(RPBsbGameText2D::EText_Homerun, false);
            StartHomerunSound(FALSE);
            StartSound(SE_TR_KanseiFun);
        }

        pField->mCheerVolume = 1.0f;
        mpCameras[0]->mIsBallOutside = true;
        mHomerunCount++;
        AddDistance(mpJudge->GetLandingPos(), TRUE);
        mTimer = 80.0f;
    } else if (flags & RPBsbJudge::cFlag_Landed) {
        AddDistance(pos, FALSE);
        mTimer = 120.0f;
    }

    // Hit, but not a home run
    if (!(flags & RPBsbJudge::cFlag_Homerun) &&
        !(flags & RPBsbJudge::cFlag_BigHomerun) &&
        !(flags & RPBsbJudge::cFlag_PitchEnd)) {
        StartSystemSe(SE_TR_Common_Sports_Training_NotGood);
        StartSystemSe(SE_TR_Kansei_HomerunFailure);
    }
}

/**
 * @brief Waits for the time and until all messages are gone
 */
void RPBsbSequenceHomerun::CalcJudge() {
    CalcPlay(mFrameStep);
    mTimer -= mFrameStep;

    if (mTimer < 0.0f) {
        mTimer = 0.0f;

        if (!mpGameText->IsAnyShown()) {
            SetNextState(&mNextBallState);
        }
    }
}

/**
 * @brief Goes back to the view for a pitch
 */
void RPBsbSequenceHomerun::EnterNextBall() {
    RPBsbField* pField = mpConfig->mpField;

    mTimer = sNextBallDelay;
    mpCameras[0]->SetMode(RPBsbCamera::EMode_Pitch);
    mpFeet->Hide();
    pField->mCheerVolume = 0.4f;
}

/**
 * @brief Waits, then starts the next ball or ends the game
 */
void RPBsbSequenceHomerun::CalcNextBall() {
    CalcPlay(mFrameStep);
    mTimer -= mFrameStep;

    if (mTimer < 0.0f) {
        mTimer = 0.0f;

        if (mBallCount >= GetBallNum()) {
            SetNextState(&mFinishState);
        } else {
            SetNextState(&mPitchWaitState);
        }
    }
}

void RPBsbSequenceHomerun::EnterFinish() {
    mStep = 0;
    mTimer = 0.0f;
    mpHomerun2D->Hide();
}

/**
 * @brief Shows the finish caption, then ends the game
 */
void RPBsbSequenceHomerun::CalcFinish() {
    f32 step = mFrameStep;

    CalcPlay(step);
    mTimer += step;

    switch (mStep) {
    case 0: {
        if (mTimer > sFinishDelay) {
            RPSportsBaseScene::GetInstance()->GetLytGameStart()->End();
            StopStream(5);
            mpConfig->mpField->mIsCheerOn = false;
            mTimer = 0.0f;
            mStep++;
        }
        break;
    }

    case 1: {
        if (mTimer > sFinishLength) {
            StartStream(1); // Does nothing
            SetNextState(&mEndState);
        }
        break;
    }
    }
}

inline int RPBsbSequenceHomerun::GetBallNum() const {
    if (mMode == EMode_Short) {
        return sShortBallNum;
    }

    return sBallNum;
}

inline int RPBsbSequenceHomerun::GetBallsLeft() const {
    if (mMode == EMode_Short) {
        return sShortBallNum - mBallCount;
    }

    return sBallNum - mBallCount;
}

static inline f32 Clamp(f32 x, f32 min, f32 max) {
    if (x > max) {
        x = max;
    } else if (x < min) {
        x = min;
    }

    return x;
}

/**
 * @brief Shows how far a ball went and adds its score
 * @details A ball gives up to 100 points. The points grow with the square of
 * the distance.
 *
 * @param rPos Landing position
 * @param homerun Whether the distance counts for the total
 */
void RPBsbSequenceHomerun::AddDistance(const nw4r::math::VEC3& rPos,
                                       BOOL homerun) {
    RPUtlVec3 homePos = mpConfig->mpField->GetHomePos();
    RPUtlVec3 diff = static_cast<const RPUtlVec3&>(rPos) - homePos;
    diff.y = 0.0f;

    f32 distance = PSVECMag(diff);
    int feet = static_cast<int>(distance * GetMeterScale());

    // Still in meters here
    if (feet > mBestDistance) {
        mBestDistance = feet;
    }

    // Feet or meters, as the region uses
    feet = static_cast<int>(RPSportsScore::ConvertDistance(feet));

    if (homerun) {
        mTotalDistance += feet;
    }

    mpFeet->SetFeet(feet);

    f32 maxDistance = sScoreDistance;
    f32 ratio = Clamp(distance * GetMeterScale() / maxDistance, 0.0f, 1.0f);

    f32 score = 100.0f * (ratio * ratio);
    mScore += score;
    mScore = Clamp(mScore, 0.0f, 1000.0f);
}

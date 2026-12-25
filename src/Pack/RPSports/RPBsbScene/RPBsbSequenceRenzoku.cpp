#include <Pack/RPSports/RPBsbScene/RPBsbSequenceRenzoku.h>

#include <Pack/RPAudio/archive/rp_Bsb_sound.h>
#include <Pack/RPSports/RPBsbScene/RPBsbBall.h>
#include <Pack/RPSports/RPBsbScene/RPBsbBatter.h>
#include <Pack/RPSports/RPBsbScene/RPBsbBatting2D.h>
#include <Pack/RPSports/RPBsbScene/RPBsbConfig.h>
#include <Pack/RPSports/RPBsbScene/RPBsbCtrl.h>
#include <Pack/RPSports/RPBsbScene/RPBsbField.h>
#include <Pack/RPSports/RPBsbScene/RPBsbJudge.h>
#include <Pack/RPSports/RPBsbScene/RPBsbPitcher.h>
#include <Pack/RPSports/RPBsbScene/RPBsbRemote.h>
#include <Pack/RPSports/RPBsbScene/RPBsbSoundActor.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsBaseScene.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytGameStart.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayer.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayerMgr.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsScore.h>

// NOTE: The names of the static variables are guesses. Times are in frames.

static int sBallNum = 30;
//! A ball that is neither hit nor behind the home base after this is a miss
static f32 sMaxPitchTime = 100.0f;
//! Until the finish caption
static f32 sFinishDelay = 60.0f;
//! From the finish caption to the end of the game
static f32 sFinishLength = 120.0f;
//! Between two balls, for 30 hits so far and for none
static f32 sNextBallDelayMin = 30.0f;
static f32 sNextBallDelayMax = 120.0f;
//! Values for RPBsbPitcher and RPBsbBatter. With these they are ready for the
//! next ball sooner than with their own values.
static f32 sPitcherFollowTime = 30.0f;
static f32 sBatterReturnRate = 1.5f;
static f32 sBatterFollowTime = 20.0f;
static f32 sBatterReturnBlend = 20.0f;
static f32 sBatterReturnFrame = 10.0f;
//! Range in which a hit counts (degrees). It is wider than the 90 degrees
//! between the foul lines.
static f32 sHitAngle = 120.0f;

static f32 sMaxHitCount = sBallNum;

//! Sounds for 1 to 10 hits in a row. The last one is also used for more.
static const u32 COMBO_SOUNDS[] = {
    SE_TR_Training_RenzokuBatting_BallHitCombo1,
    SE_TR_Training_RenzokuBatting_BallHitCombo2,
    SE_TR_Training_RenzokuBatting_BallHitCombo3,
    SE_TR_Training_RenzokuBatting_BallHitCombo4,
    SE_TR_Training_RenzokuBatting_BallHitCombo5,
    SE_TR_Training_RenzokuBatting_BallHitCombo6,
    SE_TR_Training_RenzokuBatting_BallHitCombo7,
    SE_TR_Training_RenzokuBatting_BallHitCombo8,
    SE_TR_Training_RenzokuBatting_BallHitCombo9,
    SE_TR_Training_RenzokuBatting_BallHitCombo10,
};
//! Voices for every fifth hit in a row
static const u32 COMBO_VOICES[] = {VOICE_TR_Renzoku5,  VOICE_TR_Renzoku10,
                                   VOICE_TR_Renzoku15, VOICE_TR_Renzoku20,
                                   VOICE_TR_Renzoku25, VOICE_TR_Renzoku30};

static inline int Clamp(int x, int min, int max) {
    if (x < min) {
        x = min;
    } else if (x > max) {
        x = max;
    }

    return x;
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
 * @brief Constructor. Connects the states with their functions.
 */
RPBsbSequenceRenzoku::RPBsbSequenceRenzoku()
    : unk1C4(0),
      mpBatting(NULL),
      mBallCount(0),
      mHitCount(0),
      mBallIdx(-1),
      mComboScore(0.0f) {
    mSetupState.Set(this, &RPBsbSequenceRenzoku::EnterSetup,
                    &RPBsbSequenceRenzoku::CalcSetup);
    mPitchWaitState.Set(this, &RPBsbSequenceRenzoku::EnterPitchWait,
                        &RPBsbSequenceRenzoku::CalcPitchWait);
    mPitchState.Set(this, &RPBsbSequenceRenzoku::EnterPitch,
                    &RPBsbSequenceRenzoku::CalcPitch);
    mNextBallState.Set(this, &RPBsbSequenceRenzoku::EnterNextBall,
                       &RPBsbSequenceRenzoku::CalcNextBall);
}

RPBsbSequenceRenzoku::~RPBsbSequenceRenzoku() {}

/**
 * @brief Creates the judge, the controllers, the players, the balls and the
 * layout
 * @details There is a batter for each of the four possible players.
 */
void RPBsbSequenceRenzoku::Configure(RPBsbConfig* pConfig) {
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
    }

    CreatePitcher();

    mpBalls = new RPBsbBall[cBallObjNum];

    for (int i = 0; i < cBallObjNum; i++) {
        RPBsbBall* pBall = &mpBalls[i];

        pBall->Create();
        pBall->mScale.x = 1.0f;
        pBall->mScale.y = 1.0f;
        pBall->mScale.z = 1.0f;
    }

    mpBall = mpBalls;

    mpBatting = new RPBsbBatting2D();
    mpBatting->OnConfigure();
}

/**
 * @brief Loads the players, the balls and the layout
 */
void RPBsbSequenceRenzoku::LoadResource() {
    RPBsbSequenceBase::LoadResource();

    mpBatting->OnLoadResource();

    RPBsbBall* pBall = mpBalls;
    for (int i = 0; i < cBallObjNum; i++, pBall++) {
        pBall->LoadResource();
    }

    for (int i = 0; i < cBatterNum; i++) {
        mpBatters[i].Create();
    }

    mpPitcher->Create();
}

/**
 * @brief Resets everything and selects the player whose turn it is
 */
void RPBsbSequenceRenzoku::Reset() {
    RPBsbSequenceBase::Reset();

    RPBsbBall* pBall = mpBalls;
    for (int i = 0; i < cBallObjNum; i++, pBall++) {
        pBall->Reset();
    }

    int player = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
    SetBatter(player);
    mpRemotes[0]->mChannel =
        RPSportsPlayerMgr::GetInstance()->GetChannel(player);

    mpPitcher->Reset();
    mpBatting->OnReset();
}

/**
 * @brief Runs the current state
 *
 * @return Whether the game is over
 */
BOOL RPBsbSequenceRenzoku::Update(f32 step) {
    mFrameStep = step;
    Calc();
    CalcTime(step);

    return IsCurrentState(&mEndState);
}

/**
 * @brief Draws the players and the balls
 */
void RPBsbSequenceRenzoku::CalcView() {
    RPBsbSequenceBase::CalcView();

    mpPitcher->CalcFace();
    mpBatter->CalcFace();
    mpJudge->CalcView();

    RPBsbBall* pBall = mpBalls;
    for (int i = 0; i < cBallObjNum; i++, pBall++) {
        pBall->CalcView();
    }
}

/**
 * @brief Draws the pitcher in the opaque pass
 */
void RPBsbSequenceRenzoku::DrawOpa() {
    mpPitcher->Draw();
}

void RPBsbSequenceRenzoku::DrawShadow() {
    RPBsbBall* pBall = mpBalls;
    for (int i = 0; i < cBallObjNum; i++, pBall++) {
        pBall->DrawShadow();
    }
}

/**
 * @brief Cleans up the layout
 */
void RPBsbSequenceRenzoku::Exit() {
    RPBsbSequenceBase::Exit();

    mpBatting->OnExit();
}

/**
 * @brief Gets the combo score of a game in which every ball is hit
 */
static inline f32 GetMaxComboScore() {
    f32 maxHitCount = sMaxHitCount;
    return 0.5f * ((1.0f + maxHitCount) * maxHitCount);
}

/**
 * @brief Gets the score for the fitness test, from 0 to 1000
 * @details The number of hits gives up to 750 points, the hits in a row up to
 * 250.
 */
u32 RPBsbSequenceRenzoku::GetPhysicalScore() {
    f32 maxComboScore = GetMaxComboScore();
    f32 maxHitCount = sMaxHitCount;
    f32 comboScore = mComboScore;
    f32 hitCount = mHitCount;

    comboScore = Clamp(comboScore, 0.0f, maxComboScore);
    hitCount = Clamp(hitCount, 0.0f, maxHitCount);

    return static_cast<int>(250.0f * (comboScore / maxComboScore) +
                            750.0f * (hitCount / maxHitCount));
}

/**
 * @brief Stores the number of hits
 */
void RPBsbSequenceRenzoku::StoreResult() {
    RPSportsPlayerMgr* pPlayerMgr = RPSportsPlayerMgr::GetInstance();

    RPSportsScore score;
    score.SetValue(0, mHitCount);

    pPlayerMgr->SetScore(score, -1);
}

void RPBsbSequenceRenzoku::CalcInit() {
    SetNextState(&mSetupState);
}

void RPBsbSequenceRenzoku::EnterSetup() {}

/**
 * @brief Puts everything in its place, then starts the introduction
 */
void RPBsbSequenceRenzoku::CalcSetup() {
    Setup();
    SetNextState(&mIntroState);
}

/**
 * @brief Shows the layout with all balls and no hits
 */
void RPBsbSequenceRenzoku::EnterMain() {
    mpBatting->SetBallNum(sBallNum);
    mpBatting->SetHitNum(0);
    mpBatting->StartIn();
}

/**
 * @brief Goes on to the first ball after one frame
 */
void RPBsbSequenceRenzoku::CalcMain() {
    CalcBatter(mFrameStep);
    mpPitcher->Move(mFrameStep);

    SetNextState(&mPitchWaitState);
}

/**
 * @brief Takes a ball object that is free and starts the next pitch
 */
void RPBsbSequenceRenzoku::EnterPitchWait() {
    RPBsbBall* pBall = mpBalls;
    for (int i = 0; i < cBallObjNum; pBall++, i++) {
        if (!pBall->mIsVisible) {
            mBallIdx = i;
            mpBall = pBall;
            break;
        }
    }

    pBall = mpBall;
    pBall->Reset();

    RPBsbCpuCtrl* pCtrl = static_cast<RPBsbCpuCtrl*>(mpCtrls[1]);
    pCtrl->mpBall = pBall;
    pCtrl->SelectPitchRenzoku(mHitCount / sMaxHitCount);

    mpJudge->Start();
    ResetBallTime(pBall);
}

/**
 * @brief Waits until the pitcher lets the ball go
 */
void RPBsbSequenceRenzoku::CalcPitchWait() {
    CalcPlay(mFrameStep);

    if (mpPitcher->mIsReleased) {
        SetNextState(&mPitchState);
    }
}

/**
 * @brief Counts the ball
 */
void RPBsbSequenceRenzoku::EnterPitch() {
    mBallCount++;
    mTimer = 0.0f;
    mpBatting->PlayBallNum(sBallNum - mBallCount);
}

/**
 * @brief Waits until the batter hits or misses the ball
 * @details A hit counts when the batter has swung and the ball flies to the
 * front (sHitAngle). Everything else is a miss and ends the row.
 */
void RPBsbSequenceRenzoku::CalcPitch() {
    RPBsbBallPhysics* pPhysics;
    RPBsbBall* pBall = mpBall;
    pPhysics = pBall->mpPhysics;
    RPUtlVec3 pos = pPhysics->GetPos(); // From the last frame
    RPBsbField* pField = mpConfig->mpField;
    BOOL isMiss = FALSE;

    CalcPlay(mFrameStep);
    mTimer += mFrameStep;

    if (pPhysics->mIsJustHit) {
        pBall->mHitEffectTimer = 480.0f;

        if (mpBatter->mIsSwing && pField->IsInAngle(pBall, sHitAngle)) {
            mHitCount++;
            mpBatting->PlayHitNum(mHitCount);

            if (mCombo == 0) {
                mpBatting->StartComboIn();
            }

            mCombo++;
            if (mCombo > 1) {
                mpBatting->PlayCombo(mCombo);
            }

            StartComboSound(mCombo);

            // The voice counts every fifth hit in a row
            if (mCombo > 0 && mCombo % 5 == 0) {
                StartSound(COMBO_VOICES[Clamp(mCombo / 5 - 1, 0, 5)]);
            }

            mComboScore += mCombo;
            if (mCombo > mMaxCombo) {
                mMaxCombo = mCombo;
            }
        } else {
            StartComboSound(-1);
            isMiss = TRUE;
        }

        SetNextState(&mNextBallState);
    } else if (pField->IsBehindHome(pos)) {
        pBall->Hide(false);
        pBall->PlayMittSound();
        StartComboSound(-1);
        isMiss = TRUE;
        SetNextState(&mNextBallState);
    } else if (mTimer > sMaxPitchTime) {
        isMiss = TRUE;
        SetNextState(&mNextBallState);
    }

    if (isMiss) {
        if (mCombo > 0) {
            mpBatting->StartComboOut();
        }

        mCombo = 0;
    }
}

/**
 * @brief Sets the delay. It gets shorter with each hit.
 */
void RPBsbSequenceRenzoku::EnterNextBall() {
    f32 rate = Clamp(mHitCount / sMaxHitCount, 0.0f, 1.0f);
    mTimer = rate * (sNextBallDelayMin - sNextBallDelayMax) + sNextBallDelayMax;
}

/**
 * @brief Waits, then starts the next ball or ends the game
 */
void RPBsbSequenceRenzoku::CalcNextBall() {
    CalcPlay(mFrameStep);
    mTimer -= mFrameStep;

    if (mTimer < 0.0f) {
        mTimer = 0.0f;

        if (sBallNum - mBallCount == 0) {
            if (mCombo > 0) {
                mpBatting->StartComboOut();
            }

            mCombo = 0;
            SetNextState(&mFinishState);
        } else {
            SetNextState(&mPitchWaitState);
        }
    }
}

void RPBsbSequenceRenzoku::EnterFinish() {
    mStep = 0;
    mTimer = 0.0f;
    mpBatting->StartOut();
}

/**
 * @brief Shows the finish caption, then ends the game
 */
void RPBsbSequenceRenzoku::CalcFinish() {
    CalcPlay(mFrameStep);
    mTimer += mFrameStep;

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

/**
 * @brief Puts the players in their places and clears the results
 */
void RPBsbSequenceRenzoku::Setup() {
    StartPlay();

    mpBatting->OnReset();
    mpBatting->Insert(0x3FFE, NULL);

    SetPitcherPos(mpPitcher);
    SetBatterPos(mpBatter);

    RPBsbBall* pBall = mpBalls;
    for (int i = 0; i < cBallObjNum; i++, pBall++) {
        pBall->Hide(false);
    }

    mpBatter->mpBat->SetTrail(true);
    mpBatter->mWatchTime = 0.0f;
    mpBatter->mReturnRate = sBatterReturnRate;
    mpBatter->mFollowTime = sBatterFollowTime;
    mpBatter->mReturnBlend = sBatterReturnBlend;
    mpBatter->mReturnFrame = sBatterReturnFrame;
    mpPitcher->mFollowTime = sPitcherFollowTime;

    RPBsbField* pField = mpConfig->mpField;
    pField->SetBatterShadow(mpBatter);
    pField->SetPitcherShadow(mpPitcher);

    mBallIdx = -1;
    mBallCount = 0;
    mHitCount = 0;
    mCombo = 0;
    mMaxCombo = 0;
    mComboScore = 0.0f;
}

/**
 * @brief Moves the balls, the batter and the pitcher, then judges the play
 */
void RPBsbSequenceRenzoku::CalcPlay(f32 step) {
    CalcBalls(step);
    mpPitcher->Move(step);

    SetJudgeInput(mpJudge->mpInput);
    mpJudge->Update();
}

/**
 * @brief Moves all balls and the batter
 * @details Also bounces the balls off each other.
 */
void RPBsbSequenceRenzoku::CalcBalls(f32 step) {
    RPBsbBall* pBall = mpBalls;

    for (int i = 0; i < cBallObjNum; i++, pBall++) {
        RPBsbBallPhysics* pPhysics = pBall->mpPhysics;

        if (mBallIdx == i) {
            if (!pPhysics->mIsFlying) {
                CalcPitchBall(pBall, step);
            } else {
                CalcHitBall(pBall, step);
                mpBatter->CalcSwing(false, step, 0.0f);
            }
        } else {
            CalcHitBall(pBall, step);
        }

        for (int j = i + 1; j < cBallObjNum; j++) {
            pBall->CollideBall(&mpBalls[j]);
        }
    }
}

/**
 * @brief Plays the sound of a hit or a miss
 *
 * @param combo Hits in a row, or a negative value for a miss
 */
void RPBsbSequenceRenzoku::StartComboSound(int combo) {
    if (combo < 0) {
        StartSystemSe(SE_TR_Training_RenzokuBatting_BallFaul);
        mpSound->StartCount(0);
    } else {
        StartSystemSe(COMBO_SOUNDS[Clamp(combo - 1, 0, 9)]);

        if (combo == 15 || combo == 20 || (combo >= 25 && combo <= 30)) {
            StartSystemSe(SE_TR_Training_RenzokuBatting_BallHitComboOver);
        }

        mpSound->StartCount(combo);
    }
}

/**
 * @brief Stands for a function that the linker stripped from the original
 * @details Only its constants are known. The name and the body are guesses.
 */
f32 RPBsbSequenceRenzoku::GetMissRate() const {
    return 1.0f - mHitCount / sMaxHitCount;
}

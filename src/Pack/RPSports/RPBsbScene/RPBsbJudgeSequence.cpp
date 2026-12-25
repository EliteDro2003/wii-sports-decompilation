#include <Pack/RPSports/RPBsbScene/RPBsbJudgeSequence.h>

#include <Pack/RPAudio/archive/rp_Bsb_sound.h>
#include <Pack/RPSports/RPBsbScene/RPBsbBall.h>
#include <Pack/RPSports/RPBsbScene/RPBsbBatter.h>
#include <Pack/RPSports/RPBsbScene/RPBsbCamera.h>
#include <Pack/RPSports/RPBsbScene/RPBsbConfig.h>
#include <Pack/RPSports/RPBsbScene/RPBsbCtrl.h>
#include <Pack/RPSports/RPBsbScene/RPBsbDrawManager.h>
#include <Pack/RPSports/RPBsbScene/RPBsbField.h>
#include <Pack/RPSports/RPBsbScene/RPBsbFielder.h>
#include <Pack/RPSports/RPBsbScene/RPBsbFielderManager.h>
#include <Pack/RPSports/RPBsbScene/RPBsbGameText2D.h>
#include <Pack/RPSports/RPBsbScene/RPBsbJudge.h>
#include <Pack/RPSports/RPBsbScene/RPBsbPitcher.h>
#include <Pack/RPSports/RPBsbScene/RPBsbRunner2D.h>
#include <Pack/RPSports/RPBsbScene/RPBsbRunnerManager.h>
#include <Pack/RPSports/RPBsbScene/RPBsbSequenceVs.h>
#include <Pack/RPSports/RPBsbScene/RPBsbVsScore2D.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsBaseScene.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsWipeText3D.h>

//! View of RPBsbDrawManager
enum { EView_Layout2 = 5 };

// NOTE: The names of the static variables are guesses. All are in frames.

//! From the start of the change of sides to the text "Change"
static f32 sChangeTextDelay = 70.0f;
//! From this text to the fade
static f32 sChangeFadeDelay = 50.0f;
//! Shortest wait after a foul or a hit before the view returns to the pitcher.
//! EnterNext can replace it.
static f32 sResultLength = 120.0f;
//! Same after a strike or a ball
static f32 sCountLength = 80.0f;
//! From the voice of a strikeout to the next batter
static f32 sStrikeOutLength = 60.0f;
//! From a caught ball to the text "Out"
static f32 sFlyOutDelay = 20.0f;
//! Same when the ball had touched the field before
static f32 sGroundOutDelay = 60.0f;
//! From this text to the next batter
static f32 sOutLength = 80.0f;
//! Delay before the next pitch if the player bats against the CPU
static f32 sCpuPitchDelay = 80.0f;
//! From the start of the wait for a pitch to the pitch guide
static f32 sPitchGuideDelay = 60.0f;

static inline GXColor GetWhite() {
    return (GXColor){255, 255, 255, 255};
}

/**
 * @brief Constructor. The match must call Configure after it.
 */
RPBsbJudgeSequence::RPBsbJudgeSequence()
    : mpSequence(NULL),
      mStep(0),
      mTimer(0.0f),
      mEndDelay(0.0f),
      mFrameStep(1.0f) {
    for (int i = 0; i < Sound::cTypeNum; i++) {
        mpSounds[i] = NULL;
    }

    mStartState.Set(this, &RPBsbJudgeSequence::EnterStart,
                    &RPBsbJudgeSequence::CalcStart);
    mSetupState.Set(this, &RPBsbJudgeSequence::EnterSetup,
                    &RPBsbJudgeSequence::CalcSetup);
    mPitchWaitState.Set(this, &RPBsbJudgeSequence::EnterPitchWait,
                        &RPBsbJudgeSequence::CalcPitchWait);
    mPitchState.Set(this, &RPBsbJudgeSequence::EnterPitch,
                    &RPBsbJudgeSequence::CalcPitch);
    mHitState.Set(this, &RPBsbJudgeSequence::EnterHit,
                  &RPBsbJudgeSequence::CalcHit);
    mCountState.Set(this, &RPBsbJudgeSequence::EnterCount,
                    &RPBsbJudgeSequence::CalcCount);
    mResultState.Set(this, &RPBsbJudgeSequence::EnterResult,
                     &RPBsbJudgeSequence::CalcResult);
    mOutState.Set(this, &RPBsbJudgeSequence::EnterOut,
                  &RPBsbJudgeSequence::CalcOut);
    mChangeSideState.Set(this, &RPBsbJudgeSequence::EnterChangeSide,
                         &RPBsbJudgeSequence::CalcChangeSide);
    mEndPlayState.Set(this, &RPBsbJudgeSequence::EnterEndPlay,
                      &RPBsbJudgeSequence::CalcEndPlay);
    mNextState.Set(this, &RPBsbJudgeSequence::EnterNext,
                   &RPBsbJudgeSequence::CalcNext);
    mEndState.Set(this, &RPBsbJudgeSequence::EnterEnd,
                  &RPBsbJudgeSequence::CalcEnd);
    mNextBatterState.Set(this, &RPBsbJudgeSequence::EnterNextBatter,
                         &RPBsbJudgeSequence::CalcNextBatter);
}

RPBsbJudgeSequence::~RPBsbJudgeSequence() {}

/**
 * @brief Sets the sequence of the match and creates the sounds
 */
void RPBsbJudgeSequence::Configure(RPBsbSequenceVs* pSequence) {
    mpSequence = pSequence;
    RPBsbField* pField = pSequence->mpConfig->mpField;

    mpSounds[Sound::cType_Fly] = new Sound(Sound::cType_Fly);
    mpSounds[Sound::cType_Fly]->mpField = pField;
    mpSounds[Sound::cType_Fly]->mpSequence = pSequence;

    mpSounds[Sound::cType_Outfield] = new Sound(Sound::cType_Outfield);
    mpSounds[Sound::cType_Outfield]->mpField = pField;
    mpSounds[Sound::cType_Outfield]->mpSequence = pSequence;

    mpSounds[Sound::cType_Landing] = new Sound(Sound::cType_Landing);
    mpSounds[Sound::cType_Landing]->mpField = pField;
    mpSounds[Sound::cType_Landing]->mpSequence = pSequence;

    mpSounds[Sound::cType_Drop] = new Sound(Sound::cType_Drop);
    mpSounds[Sound::cType_Drop]->mpFielderManager = pSequence->mpFielderManager;
    mpSounds[Sound::cType_Drop]->mpSequence = pSequence;

    mpSounds[Sound::cType_Catch] = new Sound(Sound::cType_Catch);
    mpSounds[Sound::cType_Catch]->mpFielderManager =
        pSequence->mpFielderManager;
    mpSounds[Sound::cType_Catch]->mpSequence = pSequence;
}

/**
 * @brief Returns to the initial state
 * @details Never called. The match calls the function of the base class.
 */
void RPBsbJudgeSequence::Reset() {
    RPUtlBaseSequence::Reset();
}

BOOL RPBsbJudgeSequence::IsEnd() const {
    return IsCurrentState(&mEndState);
}

void RPBsbJudgeSequence::CalcInit() {
    SetNextState(&mStartState);
}

/**
 * @brief Introduces the first batter
 */
void RPBsbJudgeSequence::EnterStart() {
    mpSequence->mpChangeDemo->Start(false);
}

void RPBsbJudgeSequence::CalcStart() {
    if (mpSequence->mpChangeDemo->IsEnd()) {
        SetNextState(&mSetupState);
    }
}

/**
 * @brief Gets the ball, the fielders and the judge ready for a pitch
 */
void RPBsbJudgeSequence::EnterSetup() {
    RPBsbFielderManager* pManager;
    RPBsbSequenceVs* pSequence;

    pSequence = mpSequence;
    pManager = pSequence->mpFielderManager;

    pSequence->mpBall->Reset();
    pManager->Reset();
    pSequence->mpJudge->Start();

    mTimer = 0.0f;
    if (!pSequence->IsNoCpu() && pSequence->mBatTeam == 0) {
        mTimer = sCpuPitchDelay;
    }
}

/**
 * @brief Waits until all fielders are on their places
 */
void RPBsbJudgeSequence::CalcSetup() {
    RPBsbFielderManager* pManager;
    RPBsbSequenceVs* pSequence;

    pSequence = mpSequence;
    pManager = pSequence->mpFielderManager;

    mTimer -= mFrameStep;

    if (pManager->IsAllWaiting() && mTimer < 0.0f) {
        pSequence->mpBatter->mIsLooking = false;
        pManager->StartReady();
        SetNextState(&mPitchWaitState);
    }
}

/**
 * @brief Gets both controllers ready for a pitch
 */
void RPBsbJudgeSequence::EnterPitchWait() {
    RPBsbSequenceVs* pSequence = mpSequence;
    RPBsbCtrl* pPitchCtrl = pSequence->mpCtrls[pSequence->mBatTeam ^ 1];
    RPBsbCtrl* pBatCtrl = pSequence->mpCtrls[pSequence->mBatTeam];

    pPitchCtrl->PreparePitch();
    pBatCtrl->PreparePitch();

    mStep = 0;
    mTimer = 0.0f;
}

/**
 * @brief Waits until the pitcher starts the motion and then lets go
 * @details When the CPU bats, the player pitches and can get a guide for it.
 */
void RPBsbJudgeSequence::CalcPitchWait() {
    RPBsbSequenceVs* pSequence = mpSequence;
    RPBsbBall* pBall = pSequence->mpBall;
    RPBsbCtrl* pPitchCtrl = pSequence->mpCtrls[pSequence->mBatTeam ^ 1];
    RPBsbCtrl* pBatCtrl = pSequence->mpCtrls[pSequence->mBatTeam];

    mTimer += mFrameStep;

    switch (mStep) {
    case 0: {
        pPitchCtrl->mpBall = pBall;
        pBatCtrl->mpBall = pBall;

        if (mTimer > sPitchGuideDelay &&
            pSequence->mpConfig->mTeams[pSequence->mBatTeam].isCpu) {
            pSequence->ShowPitchGuide();
        }

        if (pPitchCtrl->mIsPitchStarted) {
            pSequence->ResetBallTime(pBall);
            mStep++;
        }
        break;
    }

    case 1: {
        if (pSequence->mpPitcher->mIsReleased) {
            pSequence->HidePitchGuide();

            if (pPitchCtrl->mIsMistake) {
                pSequence->mpPitcher->StartShock();
            }

            SetNextState(&mPitchState);
        }
        break;
    }
    }
}

/**
 * @brief Starts the advice for the swing, or stops it while the CPU bats
 */
void RPBsbJudgeSequence::EnterPitch() {
    RPBsbSequenceVs* pSequence = mpSequence;
    mTimer = 0.0f;

    if (pSequence->IsNeedAdvice()) {
        if (pSequence->mpConfig->mTeams[pSequence->mBatTeam].isCpu) {
            pSequence->mpAdvice->Stop();
        } else {
            pSequence->mpAdvice->Start(
                pSequence->mpBatter, pSequence->mpBall,
                pSequence->mpCtrls[pSequence->mBatTeam ^ 1]);
        }
    }
}

/**
 * @brief Shows the speed of the pitch and waits for a hit or its end
 */
void RPBsbJudgeSequence::CalcPitch() {
    RPBsbCtrl* pPitchCtrl;
    RPBsbBall* pBall;
    RPBsbBallPhysics* pPhysics;
    RPBsbSequenceVs* pSequence;

    pSequence = mpSequence;
    pBall = pSequence->mpBall;
    pPitchCtrl = pSequence->mpCtrls[pSequence->mBatTeam ^ 1];
    pPhysics = pBall->mpPhysics;
    // Neither the position nor the catcher is used
    RPUtlVec3 pos = pPhysics->GetPos();
    pSequence->mpFielderManager->FindFielder(
        RPBsbFielder::EPosition_Catcher);
    u32 flags = pSequence->mpJudge->mFlags;

    if (pPhysics->mIsJustHit) {
        SetNextState(&mHitState);
    } else if (flags & RPBsbJudge::cFlag_PitchEnd) {
        SetNextState(&mCountState);
    }

    pSequence->ShowSpeed(pSequence->mpSpeed, pBall, pPitchCtrl->mPitch.type);
}

/**
 * @brief Turns the cameras to the ball and starts to wait for the crowd sounds
 */
void RPBsbJudgeSequence::EnterHit() {
    RPBsbCamera* pCamera1;
    RPBsbBall* pBall;
    RPBsbSequenceVs* pSequence;
    RPBsbCamera* pCamera0;

    pSequence = mpSequence;
    pCamera0 = pSequence->mpCameras[0];
    pCamera1 = pSequence->mpCameras[1];
    pBall = pSequence->mpBall;

    pCamera0->mpBall = pBall;
    pCamera0->SetMode(RPBsbCamera::EMode_Hit);
    pCamera1->mpBall = pBall;
    pCamera1->SetMode(RPBsbCamera::EMode_Hit);

    pSequence->IsNoCpu();
    mTimer = 0.0f;

    mpSounds[Sound::cType_Fly]->mpBall = pBall;
    mpSounds[Sound::cType_Fly]->Start();
    mpSounds[Sound::cType_Outfield]->mpBall = pBall;
    mpSounds[Sound::cType_Outfield]->Start();
    mpSounds[Sound::cType_Landing]->mpBall = pBall;
    mpSounds[Sound::cType_Landing]->Start();
    mpSounds[Sound::cType_Drop]->Start();
    mpSounds[Sound::cType_Catch]->Start();
}

/**
 * @brief Waits for the judge
 * @details After 3000 frames the play ends without a result. Then nobody runs,
 * and the next batter comes.
 */
void RPBsbJudgeSequence::CalcHit() {
    RPBsbBallPhysics* pPhysics;
    RPBsbJudge* pJudge;
    RPBsbSequenceVs* pSequence;
    RPBsbCamera* pCamera0;
    RPBsbCamera* pCamera1;
    u32 flags;

    pSequence = mpSequence;
    pJudge = pSequence->mpJudge;
    pPhysics = pSequence->mpBall->mpPhysics;
    // Not used
    RPUtlVec3 pos = pPhysics->GetPos();
    flags = pJudge->mFlags;
    pCamera0 = pSequence->mpCameras[0];
    pCamera1 = pSequence->mpCameras[1];

    if (flags & RPBsbJudge::cFlag_Homerun) {
        SetNextState(&mResultState);
    } else if (flags & RPBsbJudge::cFlag_BigHomerun) {
        SetNextState(&mResultState);
    } else if (flags & RPBsbJudge::cFlag_GroundRuleDouble) {
        SetNextState(&mResultState);
    } else if (flags & RPBsbJudge::cFlag_Out) {
        SetNextState(&mOutState);
    } else if (flags & RPBsbJudge::cFlag_Hit1) {
        SetNextState(&mResultState);
    } else if (flags & RPBsbJudge::cFlag_Hit2) {
        SetNextState(&mResultState);
    } else if (flags & RPBsbJudge::cFlag_Hit3) {
        SetNextState(&mResultState);
    } else if (flags & RPBsbJudge::cFlag_Foul) {
        SetNextState(&mCountState);
    }

    if (flags & RPBsbJudge::cFlag_OverFence) {
        pCamera0->mIsBallOutside = true;
        pCamera1->mIsBallOutside = true;
    }

    mTimer += mFrameStep;
    if (pPhysics->mTime > 3000.0f) {
        SetNextState(&mResultState);
    }
}

/**
 * @brief Sets a wait that has no effect, because CalcCount ends at once
 */
void RPBsbJudgeSequence::EnterCount() {
    mTimer = 60.0f;
}

/**
 * @brief Shows a strike, a ball or a foul
 * @details mEndDelay is the wait until the fielders go back. mTimer goes on in
 * the state after that, as the wait for the next pitch.
 */
void RPBsbJudgeSequence::CalcCount() {
    u32 flags;
    RPBsbSequenceVs* pSequence;
    RPBsbGameText2D* pGameText;
    RPBsbJudge* pJudge;
    pSequence = mpSequence;
    pGameText = pSequence->mpGameText;
    pJudge = pSequence->mpJudge;

    mTimer -= mFrameStep;
    flags = pJudge->mFlags;

    if (flags & RPBsbJudge::cFlag_Foul) {
        pGameText->Show(RPBsbGameText2D::EText_Foul, false);
        pSequence->StartSound(VOICE_TR_Faul);
        mTimer = sResultLength;
        mEndDelay = 60.0f;
        SetNextState(&mEndPlayState);
    } else {
        u32 isStrike = flags & RPBsbJudge::cFlag_Strike;

        if (isStrike || (flags & RPBsbJudge::cFlag_Ball)) {
            if (isStrike) {
                pGameText->Show(RPBsbGameText2D::EText_Strike, false);
                pSequence->StartSound(VOICE_TR_Strike);

                if (flags & RPBsbJudge::cFlag_StrikeOut) {
                    SetNextState(&mOutState);
                } else {
                    mTimer = sCountLength;
                    mEndDelay = 0.0f;
                    SetNextState(&mEndPlayState);
                }
            } else if (flags & RPBsbJudge::cFlag_Ball) {
                pGameText->Show(RPBsbGameText2D::EText_Ball, false);
                pSequence->StartSound(VOICE_TR_Ball);

                if (flags & RPBsbJudge::cFlag_Walk) {
                    SetNextState(&mResultState);
                } else {
                    mTimer = sCountLength;
                    mEndDelay = 0.0f;
                    SetNextState(&mEndPlayState);
                }
            }
        } else {
            mTimer = sCountLength;
            mEndDelay = 0.0f;
            SetNextState(&mEndPlayState);
        }
    }
}

/**
 * @brief Shows a hit or a walk and gives the team its points
 */
void RPBsbJudgeSequence::EnterResult() {
    RPBsbField* pField;
    RPBsbCamera* pCamera0;
    RPBsbCamera* pCamera1;
    u32 flags;
    RPBsbSequenceVs* pSequence;
    RPBsbJudge* pJudge;
    RPBsbGameText2D* pGameText;
    RPBsbDrawManager* pDrawManager;

    pSequence = mpSequence;
    // The cast has no effect but gives the pointer the register of the original
    pDrawManager =
        static_cast<RPBsbDrawManager*>(RPBsbDrawManager::GetInstance());
    pJudge = pSequence->GetJudge();
    pCamera0 = pSequence->mpCameras[0];
    pCamera1 = pSequence->mpCameras[1];
    pField = pSequence->mpConfig->mpField;
    pGameText = pSequence->mpGameText;
    flags = pJudge->mFlags;

    mStep = 0;
    mTimer = 80.0f;

    if (flags & RPBsbJudge::cFlag_Homerun) {
        pField->mCheerVolume = 1.0f;
        pCamera0->mIsBallOutside = true;
        pCamera1->mIsBallOutside = true;
        pSequence->StartTextHomerun();
        pSequence->StartHomerunSound(FALSE);
        pSequence->StartSound(SE_TR_KanseiFun);
        pJudge->AddHitPoints(pSequence->mBatTeam, 4);
        mTimer = 180.0f;
    } else if (flags & RPBsbJudge::cFlag_BigHomerun) {
        pField->mCheerVolume = 1.0f;
        pCamera0->mIsBallOutside = true;
        pCamera1->mIsBallOutside = true;
        pSequence->StartTextBigHomerun();
        pDrawManager->SetScreenEnable(true, false);
        pSequence->StartHomerunSound(TRUE);
        pSequence->StartSound(SE_TR_KanseiFun);
        pJudge->AddHitPoints(pSequence->mBatTeam, 5);
        mTimer = 180.0f;
    } else if (flags & RPBsbJudge::cFlag_GroundRuleDouble) {
        pGameText->Show(RPBsbGameText2D::EText_Double, false);
        pSequence->StartFanfare(FANFARE_TwoBaseHit);
        pSequence->StartSound(VOICE_TR_EntitledTwoBase);
        pJudge->AddHitPoints(pSequence->mBatTeam, 2);
    } else if (flags & RPBsbJudge::cFlag_Hit1) {
        pGameText->Show(RPBsbGameText2D::EText_Single, false);
        pSequence->StartFanfare(FANFARE_SingleHit);
        pSequence->StartHitSound(1);
        pJudge->AddHitPoints(pSequence->mBatTeam, 1);
    } else if (flags & RPBsbJudge::cFlag_Hit2) {
        pGameText->Show(RPBsbGameText2D::EText_Double, false);
        pSequence->StartFanfare(FANFARE_TwoBaseHit);
        pSequence->StartHitSound(2);
        pJudge->AddHitPoints(pSequence->mBatTeam, 2);
    } else if (flags & RPBsbJudge::cFlag_Hit3) {
        pGameText->Show(RPBsbGameText2D::EText_Triple, false);
        pSequence->StartFanfare(FANFARE_ThreeBaseHit);
        pSequence->StartHitSound(3);
        pJudge->AddHitPoints(pSequence->mBatTeam, 3);
    } else if (flags & RPBsbJudge::cFlag_Walk) {
        pSequence->IsNoCpu();
        pGameText->Show(RPBsbGameText2D::EText_Walk, false);
        pJudge->AddHitPoints(pSequence->mBatTeam, 1);
        mTimer = 60.0f;
    }
}

/**
 * @brief Lets the runners go and brings the next batter
 * @details The new batter stays hidden until the runners have arrived.
 */
void RPBsbJudgeSequence::CalcResult() {
    RPBsbFielderManager* pManager;
    RPBsbJudge* pJudge;
    RPBsbRunner2D* pRunner2D;
    RPBsbRunnerManager* pRunnerManager;
    RPBsbBatter* pBatter;
    RPBsbDrawManager* pDrawManager;
    RPBsbSequenceVs* pSequence;
    RPBsbField* pField;
    int num;
    RPBsbVsScore2D* pScore2D;

    pSequence = mpSequence;
    pManager = pSequence->mpFielderManager;
    pJudge = pSequence->mpJudge;
    pRunner2D = pSequence->mpRunner2D;
    pRunnerManager = pSequence->mpRunnerManager;
    pField = pSequence->mpConfig->mpField;
    pBatter = pSequence->mpBatter;
    pScore2D = pSequence->mpScore2D;
    // The cast has no effect but gives the pointer the register of the original
    pDrawManager =
        static_cast<RPBsbDrawManager*>(RPBsbDrawManager::GetInstance());
    num = 0;

    mTimer -= mFrameStep;

    switch (mStep) {
    // After the text: save the result, start the runners
    case 0: {
        if (mTimer < 0.0f) {
            u32 flags = pJudge->mFlags;
            BOOL forced = FALSE;

            if (flags & RPBsbJudge::cFlag_Walk) {
                forced = TRUE;
                num = 1;
                pSequence->StartSound(VOICE_TR_FourBall);
                pBatter->AddHistory(RPBsbBatter::EHistory_Walk);
            } else if (flags & RPBsbJudge::cFlag_Hit1) {
                num = 1;
                pBatter->AddHistory(RPBsbBatter::EHistory_Hit1);
            } else if (flags & RPBsbJudge::cFlag_Hit2) {
                num = 2;
                pBatter->AddHistory(RPBsbBatter::EHistory_Hit2);
            } else if (flags & RPBsbJudge::cFlag_GroundRuleDouble) {
                num = 2;
                pBatter->AddHistory(RPBsbBatter::EHistory_Hit2);
            } else if (flags & RPBsbJudge::cFlag_Hit3) {
                num = 3;
                pBatter->AddHistory(RPBsbBatter::EHistory_Hit3);
            } else if (flags & RPBsbJudge::cFlag_Homerun) {
                num = 4;
                pBatter->AddHistory(RPBsbBatter::EHistory_Homerun);
            } else if (flags & RPBsbJudge::cFlag_BigHomerun) {
                num = 4;
                pBatter->AddHistory(RPBsbBatter::EHistory_BigHomerun);

                if (pSequence->IsNoCpu()) {
                    pDrawManager->SetScreenEnable(true, true);
                }
            }

            BOOL isRun = FALSE;
            if (num != 0) {
                pRunnerManager->StartRun(pSequence->mpBatter->mPlayerNo, num,
                                         forced);
                isRun = TRUE;
                pRunner2D->Start(num, forced);
            }

            pJudge->ResetCount();
            pSequence->NextBatter(FALSE, FALSE);

            if (isRun) {
                pSequence->mpBatter->mIsVisible = false;
                pField->HideShadow(0);
            }

            pManager->ReturnOthers(-1);

            mTimer = sResultLength;
            mEndDelay = 0.0f;
            mStep++;
        }
        break;
    }

    // Until the runners have arrived and the next batter was introduced
    case 1: {
        u32 flags = pJudge->mFlags;

        if (!pRunnerManager->mIsRunning &&
            !pSequence->mpChangeDemo->IsPlaying()) {
            if (flags & RPBsbJudge::cFlag_GameOver) {
                pSequence->ShowInningScore();
                pScore2D->Hide();
                SetNextState(&mEndState);
            } else {
                SetNextState(&mNextState);
            }
        }
        break;
    }
    }
}

/**
 * @brief Shows a strikeout, or waits a moment before another out is shown
 */
void RPBsbJudgeSequence::EnterOut() {
    RPBsbBatter* pBatter;
    RPBsbGameText2D* pGameText;
    RPBsbSequenceVs* pSequence;
    u32 flags;

    pSequence = mpSequence;
    pGameText = pSequence->mpGameText;
    pBatter = pSequence->mpBatter;
    flags = pSequence->mpJudge->mFlags;

    if (flags & RPBsbJudge::cFlag_StrikeOut) {
        pGameText->Show(RPBsbGameText2D::EText_StrikeOut, false);
        pBatter->AddHistory(RPBsbBatter::EHistory_StrikeOut);
        mStep = 0;
        mTimer = 90.0f;
    } else {
        if ((flags & RPBsbJudge::cFlag_Landed) ||
            (flags & RPBsbJudge::cFlag_TouchedFair)) {
            mTimer = sGroundOutDelay;
        } else {
            mTimer = sFlyOutDelay;
        }
        mStep = 1;
    }
}

/**
 * @brief Announces an out. Then the batter or the sides change, or the match
 * ends.
 */
void RPBsbJudgeSequence::CalcOut() {
    RPBsbJudge* pJudge;
    RPBsbFielderManager* pManager;
    RPBsbGameText2D* pGameText;
    RPBsbVsScore2D* pScore2D;
    RPBsbBatter* pBatter;
    RPBsbSequenceVs* pSequence;

    pSequence = mpSequence;
    pJudge = pSequence->mpJudge;
    pScore2D = pSequence->mpScore2D;
    pManager = pSequence->mpFielderManager;
    pGameText = pSequence->mpGameText;
    pBatter = pSequence->mpBatter;

    mTimer -= mFrameStep;

    switch (mStep) {
    // Strikeout, the text is already there
    case 0: {
        if (mTimer < 0.0f) {
            pSequence->StartSound(VOICE_TR_BatterOut);
            mTimer = sStrikeOutLength;
            mStep = 10;
        }
        break;
    }

    // Out by the fielders
    case 1: {
        if (mTimer < 0.0f) {
            pGameText->Show(RPBsbGameText2D::EText_Out, false);
            pBatter->AddHistory(RPBsbBatter::EHistory_Out);
            pSequence->StartSound(VOICE_TR_Out);
            mStep = 10;
            mTimer = sOutLength;
        }
        break;
    }

    case 10: {
        if (mTimer < 0.0f) {
            u32 flags = pJudge->mFlags;

            if (flags & RPBsbJudge::cFlag_ThreeOut) {
                pSequence->ShowInningScore();

                if (flags & RPBsbJudge::cFlag_GameOver) {
                    pScore2D->Hide();
                    SetNextState(&mEndState);
                } else {
                    SetNextState(&mChangeSideState);
                }
            } else {
                pManager->ReturnOthers(-1);
                mTimer = 80.0f;
                mEndDelay = 0.0f;
                SetNextState(&mNextBatterState);
            }
        }
        break;
    }
    }
}

/**
 * @brief Starts the change of the sides after three outs
 */
void RPBsbJudgeSequence::EnterChangeSide() {
    RPBsbSequenceVs* pSequence = mpSequence;

    pSequence->IsNoCpu();
    mTimer = sChangeTextDelay;
    mStep = 0;
    pSequence->StartSystemSe(SE_TR_KanseiChangeSide);
}

/**
 * @brief Changes the sides during a fade and introduces the new batter
 */
void RPBsbJudgeSequence::CalcChangeSide() {
    RPBsbGameText2D* pGameText;
    RPBsbBall* pBall;
    RPBsbRunner2D* pRunner2D;
    RPBsbVsScore2D* pScore2D;
    RPBsbSequenceVs* pSequence;
    RPBsbCamera* pCamera;
    RPSportsWipeText3D* pWipe;

    pSequence = mpSequence;
    pGameText = pSequence->mpGameText;
    pBall = pSequence->mpBall;
    pRunner2D = pSequence->mpRunner2D;
    pCamera = pSequence->mpCameras[0];
    pScore2D = pSequence->mpScore2D;
    pWipe =
        RPSportsBaseScene::GetInstance()->GetWipeText3D();

    mTimer -= mFrameStep;

    switch (mStep) {
    // Say and show "Change"
    case 0: {
        if (mTimer < 0.0f) {
            pSequence->StartSound(VOICE_TR_Change);
            pGameText->Show(RPBsbGameText2D::EText_Change, false);
            mTimer = sChangeFadeDelay;
            mStep++;
        }
        break;
    }

    // Start the fade
    case 1: {
        if (mTimer < 0.0f) {
            pWipe->StartFade(EView_Layout2, 1, GetWhite());
            mStep++;
        }
        break;
    }

    // Swap the teams
    case 2: {
        pCamera->SetMode(RPBsbCamera::EMode_Turn);
        pBall->Hide(false);
        pSequence->ChangeSide(FALSE);
        pSequence->PlaceFielders();
        pRunner2D->Clear();
        pScore2D->UpdateInning();
        mStep++;
        break;
    }

    // Wait for the camera, then introduce the batter
    case 3: {
        if (pCamera->IsTurnEnd()) {
            pSequence->mpChangeDemo->Start(false);
            pSequence->SetupCameras();
            mTimer = 0.0f;
            mStep++;
        }
        break;
    }

    // Wait for the end of the introduction
    case 4: {
        if (pSequence->mpChangeDemo->IsEnd()) {
            mTimer = 60.0f;
            SetNextState(&mNextState);
        }
        break;
    }
    }
}

void RPBsbJudgeSequence::EnterEndPlay() {
    mStep = 0;
}

/**
 * @brief Waits a moment after a foul, a strike or a ball
 * @details Then the fielders go back to their places.
 */
void RPBsbJudgeSequence::CalcEndPlay() {
    RPBsbFielderManager* pManager;
    RPBsbVsScore2D* pScore2D;
    RPBsbField* pField;
    RPBsbJudge* pJudge;
    RPBsbRunnerManager* pRunnerManager;
    u32 flags;
    RPBsbSequenceVs* pSequence;

    pSequence = mpSequence;
    pJudge = pSequence->mpJudge;
    pManager = pSequence->mpFielderManager;
    pRunnerManager = pSequence->mpRunnerManager;
    pField = pSequence->mpConfig->mpField;
    pScore2D = pSequence->mpScore2D;
    flags = pJudge->mFlags;

    mEndDelay -= mFrameStep;

    switch (mStep) {
    case 0: {
        if (mEndDelay < 0.0f) {
            pManager->ReturnOthers(-1);
            SetNextState(&mNextState);
        }
        break;
    }

    // Not used, nothing sets this step
    case 1: {
        if (!pRunnerManager->mIsRunning) {
            if ((flags & RPBsbJudge::cFlag_Called) ||
                (flags & RPBsbJudge::cFlag_WalkOff)) {
                pSequence->ShowInningScore();
                pScore2D->Hide();
                SetNextState(&mEndState);
            } else {
                pSequence->mpBatter->mIsVisible = true;
                pField->SetBatterShadow(pSequence->mpBatter);
                SetNextState(&mNextState);
            }
        }
        break;
    }
    }
}

/**
 * @brief Ends the wait for the crowd sounds
 * @details When the player bats against the CPU, sCpuPitchDelay replaces what
 * is left of the wait for the next pitch.
 */
void RPBsbJudgeSequence::EnterNext() {
    RPBsbSequenceVs* pSequence = mpSequence;

    if (!pSequence->IsNoCpu() && pSequence->mBatTeam == 0) {
        mTimer = sCpuPitchDelay;
    }

    for (int i = 0; i < Sound::cTypeNum; i++) {
        mpSounds[i]->Remove();
    }
}

/**
 * @brief Returns the view to the pitcher and the batter when the texts are gone
 */
void RPBsbJudgeSequence::CalcNext() {
    RPBsbCamera* pCamera0;
    RPBsbCamera* pCamera1;
    RPBsbFielderManager* pManager;
    RPBsbSequenceVs* pSequence;
    RPBsbField* pField;
    RPBsbGameText2D* pGameText;

    pSequence = mpSequence;
    pGameText = pSequence->mpGameText;
    pCamera0 = pSequence->mpCameras[0];
    pCamera1 = pSequence->mpCameras[1];
    pField = pSequence->mpConfig->mpField;
    pManager = pSequence->mpFielderManager;

    mTimer -= mFrameStep;

    if (mTimer < 0.0f) {
        mTimer = 0.0f;

        if (!pGameText->IsAnyShown()) {
            if (pCamera0->mMode == RPBsbCamera::EMode_Hit) {
                pManager->ResetToHome();
            }

            pCamera0->SetMode(RPBsbCamera::EMode_Pitch);
            pCamera1->SetMode(RPBsbCamera::EMode_Pitch);
            pSequence->IsNoCpu();
            pField->mCheerVolume = 0.4f;
            SetNextState(&mSetupState);
        }
    }
}

/**
 * @brief Brings the next batter after an out
 */
void RPBsbJudgeSequence::EnterNextBatter() {
    mStep = 0;
    mTimer = 0.0f;
    mpSequence->mpChangeDemo->Start(true);
}

void RPBsbJudgeSequence::CalcNextBatter() {
    RPBsbSequenceVs* pSequence = mpSequence;
    RPBsbBall* pBall = pSequence->mpBall;

    if (pSequence->mpChangeDemo->IsEnd()) {
        SetNextState(&mNextState);
        pBall->Hide(false);
    }
}

void RPBsbJudgeSequence::EnterEnd() {}

void RPBsbJudgeSequence::CalcEnd() {}

RPBsbJudgeSequence::Sound::~Sound() {}

/**
 * @brief Tests once per frame whether the moment of the sound has come
 * @details The object removes itself when it has played the sound or when the
 * moment cannot come anymore.
 */
BOOL RPBsbJudgeSequence::Sound::OnCalculate() {
    u32 flags = 0;
    if (mpSequence != NULL && mpSequence->GetJudge() != NULL) {
        flags = mpSequence->GetJudge()->mFlags;
    }

    switch (mType) {
    // Some frames after the hit, the ball moves away from the home base in fair
    // territory. The 100 degrees are a little more than the angle between the
    // foul lines.
    case cType_Fly: {
        if (mTimer > 8.0f) {
            if (mpField->IsInAngle(mpBall, 100.0f)) {
                mpSequence->StartSound(SE_TR_KanseiFun_soon);
            }
            Remove();
        }
        break;
    }

    // A ball that reaches the outfield in any way
    case cType_Outfield: {
        RPUtlVec3 pos = mpBall->mpPhysics->GetPos();

        if (mpField->IsOutfield(pos)) {
            mpSequence->StartSound(SE_TR_KanseiFun);
            Remove();
        } else if (flags & RPBsbJudge::cFlag_Foul) {
            Remove();
        }
        break;
    }

    // A ball that flies to the outfield and lands on the grass there
    case cType_Landing: {
        if (flags & RPBsbJudge::cFlag_Foul) {
            Remove();
            break;
        }

        switch (mStep) {
        case 0: {
            RPUtlVec3 pos = mpBall->mpPhysics->GetPos();

            if (mpField->IsOutfield(pos)) {
                if (mpBall->mpPhysics->mIsLanded) {
                    Remove();
                } else {
                    mStep++;
                }
            }
            break;
        }

        case 1: {
            if (mpBall->mpPhysics->mIsTouching) {
                if (mpBall->mpHit->attribute == RPBsbField::EAttribute_Grass) {
                    mpSequence->StartSound(SE_TR_KanseiFun);
                }
                Remove();
            }
            break;
        }
        }
        break;
    }

    // An error of a fielder, some frames later
    case cType_Drop: {
        switch (mStep) {
        case 0: {
            if (mpFielderManager->IsAnyDropping()) {
                mTimer = 0.0f;
                mStep++;
            }
            break;
        }

        case 1: {
            if (mTimer > 18.0f) {
                if (!(flags & RPBsbJudge::cFlag_Homerun)) {
                    mpSequence->StartSound(SE_TR_KanseiBooing);
                }
                Remove();
            }
            break;
        }
        }
        break;
    }

    // A fielder who jumps or dives and gets the ball
    case cType_Catch: {
        switch (mStep) {
        case 0: {
            if (mpFielderManager->IsAnyJumpingOrDiving(&mPosition)) {
                mStep++;
            }
            break;
        }

        case 1: {
            int position;

            if (mpFielderManager->HasAnyCaught(&position)) {
                if (mPosition == position) {
                    mpSequence->StartSound(SE_TR_KanseiSurprise);
                }
                Remove();
            }
            break;
        }

        // Not used, nothing sets this step
        case 2: {
            if (mTimer > 18.0f) {
                mpSequence->StartSound(SE_TR_KanseiSurprise);
                Remove();
            }
            break;
        }
        }
        break;
    }
    }

    mTimer += 1.0f;
    return FALSE;
}

/**
 * @brief Starts to wait for the moment of the sound
 */
// MATCH: Always inlined. This copy puts 0.0f first in .sdata2.
void RPBsbJudgeSequence::Sound::Start() {
    mStep = 0;
    mTimer = 0.0f;

    if (!IsRegistered()) {
        Insert(0x4000, NULL);
    }
}

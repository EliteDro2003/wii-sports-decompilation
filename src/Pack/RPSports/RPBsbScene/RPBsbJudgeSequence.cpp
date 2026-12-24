#include <Pack/RPSports/RPBsbScene/RPBsbJudgeSequence.h>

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

// NOTE: The names of the static variables are guesses.

static f32 sChangeTextDelay = 70.0f;
static f32 sChangeFadeDelay = 50.0f;
static f32 sResultLength = 120.0f;
static f32 sCountLength = 80.0f;
static f32 sStrikeOutLength = 60.0f;
static f32 sFlyOutDelay = 20.0f;
static f32 sGroundOutDelay = 60.0f;
static f32 sOutLength = 80.0f;
//! Delay before the next pitch if the player bats against the CPU
static f32 sCpuPitchDelay = 80.0f;
static f32 sPitchGuideDelay = 60.0f;

static inline GXColor GetWhite() {
    return (GXColor){255, 255, 255, 255};
}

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

void RPBsbJudgeSequence::Configure(RPBsbSequenceVs* pSequence) {
    mpSequence = pSequence;
    RPBsbField* pField = pSequence->mpConfig->mpField;

    mpSounds[Sound::cType_Fly] = new Sound(Sound::cType_Fly);
    mpSounds[Sound::cType_Fly]->mpField = pField;
    mpSounds[Sound::cType_Fly]->mpSequence = pSequence;

    mpSounds[Sound::cType_Outfield] = new Sound(Sound::cType_Outfield);
    mpSounds[Sound::cType_Outfield]->mpField = pField;
    mpSounds[Sound::cType_Outfield]->mpSequence = pSequence;

    mpSounds[Sound::cType_Fence] = new Sound(Sound::cType_Fence);
    mpSounds[Sound::cType_Fence]->mpField = pField;
    mpSounds[Sound::cType_Fence]->mpSequence = pSequence;

    mpSounds[Sound::cType_Drop] = new Sound(Sound::cType_Drop);
    mpSounds[Sound::cType_Drop]->mpFielderManager = pSequence->mpFielderManager;
    mpSounds[Sound::cType_Drop]->mpSequence = pSequence;

    mpSounds[Sound::cType_Catch] = new Sound(Sound::cType_Catch);
    mpSounds[Sound::cType_Catch]->mpFielderManager =
        pSequence->mpFielderManager;
    mpSounds[Sound::cType_Catch]->mpSequence = pSequence;
}

void RPBsbJudgeSequence::VF_0x1C() {
    Reset();
}

BOOL RPBsbJudgeSequence::IsEnd() const {
    return IsCurrentState(&mEndState);
}

void RPBsbJudgeSequence::CalcInit() {
    SetNextState(&mStartState);
}

void RPBsbJudgeSequence::EnterStart() {
    mpSequence->mpChangeDemo->Start(false);
}

void RPBsbJudgeSequence::CalcStart() {
    if (mpSequence->mpChangeDemo->IsEnd()) {
        SetNextState(&mSetupState);
    }
}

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

void RPBsbJudgeSequence::EnterPitchWait() {
    RPBsbSequenceVs* pSequence = mpSequence;
    RPBsbCtrl* pPitchCtrl = pSequence->mpCtrls[pSequence->mBatTeam ^ 1];
    RPBsbCtrl* pBatCtrl = pSequence->mpCtrls[pSequence->mBatTeam];

    pPitchCtrl->PreparePitch();
    pBatCtrl->PreparePitch();

    mStep = 0;
    mTimer = 0.0f;
}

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

void RPBsbJudgeSequence::CalcPitch() {
    RPBsbCtrl* pPitchCtrl;
    RPBsbBall* pBall;
    RPBsbBallPhysics* pPhysics;
    RPBsbSequenceVs* pSequence;

    pSequence = mpSequence;
    pBall = pSequence->mpBall;
    pPitchCtrl = pSequence->mpCtrls[pSequence->mBatTeam ^ 1];
    pPhysics = pBall->mpPhysics;
    // The original does not use the position and the catcher
    RPUtlVec3 pos = pPhysics->GetPos();
    pSequence->mpFielderManager->FindFielder(2);
    u32 flags = pSequence->mpJudge->mFlags;

    if (pPhysics->mIsJustHit) {
        SetNextState(&mHitState);
    } else if (flags & RPBsbJudge::cFlag_Catcher) {
        SetNextState(&mCountState);
    }

    pSequence->ShowSpeed(pSequence->mpSpeed, pBall, pPitchCtrl->mPitch.type);
}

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
    pCamera0->SetMode(6);
    pCamera1->mpBall = pBall;
    pCamera1->SetMode(6);

    pSequence->IsNoCpu();
    mTimer = 0.0f;

    mpSounds[Sound::cType_Fly]->mpBall = pBall;
    mpSounds[Sound::cType_Fly]->Start();
    mpSounds[Sound::cType_Outfield]->mpBall = pBall;
    mpSounds[Sound::cType_Outfield]->Start();
    mpSounds[Sound::cType_Fence]->mpBall = pBall;
    mpSounds[Sound::cType_Fence]->Start();
    mpSounds[Sound::cType_Drop]->Start();
    mpSounds[Sound::cType_Catch]->Start();
}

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
    // Not used in the original either
    RPUtlVec3 pos = pPhysics->GetPos();
    flags = pJudge->mFlags;
    pCamera0 = pSequence->mpCameras[0];
    pCamera1 = pSequence->mpCameras[1];

    if (flags & RPBsbJudge::cFlag_Homerun) {
        SetNextState(&mResultState);
    } else if (flags & RPBsbJudge::cFlag_BigHomerun) {
        SetNextState(&mResultState);
    } else if (flags & RPBsbJudge::cFlag_0x400) {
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

    if (flags & RPBsbJudge::cFlag_0x200000) {
        pCamera0->mIsBallOutside = true;
        pCamera1->mIsBallOutside = true;
    }

    mTimer += mFrameStep;
    if (pPhysics->mTime > 3000.0f) {
        SetNextState(&mResultState);
    }
}

void RPBsbJudgeSequence::EnterCount() {
    mTimer = 60.0f;
}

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
        pGameText->Show(7, false);
        pSequence->StartSound(0x53);
        mTimer = sResultLength;
        mEndDelay = 60.0f;
        SetNextState(&mEndPlayState);
    } else {
        u32 isStrike = flags & RPBsbJudge::cFlag_Strike;

        if (isStrike || (flags & RPBsbJudge::cFlag_Ball)) {
            if (isStrike) {
                pGameText->Show(13, false);
                pSequence->StartSound(0x51);

                if (flags & RPBsbJudge::cFlag_StrikeOut) {
                    SetNextState(&mOutState);
                } else {
                    mTimer = sCountLength;
                    mEndDelay = 0.0f;
                    SetNextState(&mEndPlayState);
                }
            } else if (flags & RPBsbJudge::cFlag_Ball) {
                pGameText->Show(14, false);
                pSequence->StartSound(0x52);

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
        pSequence->StartTextHomerun0();
        pSequence->StartHomerunSound(FALSE);
        pSequence->StartSound(0x33);
        pJudge->AddHitNum(pSequence->mBatTeam, 4);
        mTimer = 180.0f;
    } else if (flags & RPBsbJudge::cFlag_BigHomerun) {
        pField->mCheerVolume = 1.0f;
        pCamera0->mIsBallOutside = true;
        pCamera1->mIsBallOutside = true;
        pSequence->StartTextHomerun1();
        pDrawManager->SetScreenEnable(true, false);
        pSequence->StartHomerunSound(TRUE);
        pSequence->StartSound(0x33);
        pJudge->AddHitNum(pSequence->mBatTeam, 5);
        mTimer = 180.0f;
    } else if (flags & RPBsbJudge::cFlag_0x400) {
        pGameText->Show(9, false);
        pSequence->StartFanfare(0x48);
        pSequence->StartSound(0x5A);
        pJudge->AddHitNum(pSequence->mBatTeam, 2);
    } else if (flags & RPBsbJudge::cFlag_Hit1) {
        pGameText->Show(8, false);
        pSequence->StartFanfare(0x47);
        pSequence->StartOutSound(1);
        pJudge->AddHitNum(pSequence->mBatTeam, 1);
    } else if (flags & RPBsbJudge::cFlag_Hit2) {
        pGameText->Show(9, false);
        pSequence->StartFanfare(0x48);
        pSequence->StartOutSound(2);
        pJudge->AddHitNum(pSequence->mBatTeam, 2);
    } else if (flags & RPBsbJudge::cFlag_Hit3) {
        pGameText->Show(10, false);
        pSequence->StartFanfare(0x49);
        pSequence->StartOutSound(3);
        pJudge->AddHitNum(pSequence->mBatTeam, 3);
    } else if (flags & RPBsbJudge::cFlag_Walk) {
        pSequence->IsNoCpu();
        pGameText->Show(15, false);
        pJudge->AddHitNum(pSequence->mBatTeam, 1);
        mTimer = 60.0f;
    }
}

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
    case 0: {
        if (mTimer < 0.0f) {
            u32 flags = pJudge->mFlags;
            BOOL forced = FALSE;

            if (flags & RPBsbJudge::cFlag_Walk) {
                forced = TRUE;
                num = 1;
                pSequence->StartSound(0x57);
                pBatter->AddHistory(1);
            } else if (flags & RPBsbJudge::cFlag_Hit1) {
                num = 1;
                pBatter->AddHistory(3);
            } else if (flags & RPBsbJudge::cFlag_Hit2) {
                num = 2;
                pBatter->AddHistory(4);
            } else if (flags & RPBsbJudge::cFlag_0x400) {
                num = 2;
                pBatter->AddHistory(4);
            } else if (flags & RPBsbJudge::cFlag_Hit3) {
                num = 3;
                pBatter->AddHistory(5);
            } else if (flags & RPBsbJudge::cFlag_Homerun) {
                num = 4;
                pBatter->AddHistory(6);
            } else if (flags & RPBsbJudge::cFlag_BigHomerun) {
                num = 4;
                pBatter->AddHistory(7);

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

    case 1: {
        u32 flags = pJudge->mFlags;

        if (!pRunnerManager->mIsRunning &&
            !pSequence->mpChangeDemo->IsPlaying()) {
            if (flags & RPBsbJudge::cFlag_NoChangeDemo) {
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
        pGameText->Show(16, false);
        pBatter->AddHistory(0);
        mStep = 0;
        mTimer = 90.0f;
    } else {
        if ((flags & RPBsbJudge::cFlag_Landed) ||
            (flags & RPBsbJudge::cFlag_0x4000)) {
            mTimer = sGroundOutDelay;
        } else {
            mTimer = sFlyOutDelay;
        }
        mStep = 1;
    }
}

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
    case 0: {
        if (mTimer < 0.0f) {
            pSequence->StartSound(0x56);
            mTimer = sStrikeOutLength;
            mStep = 10;
        }
        break;
    }

    case 1: {
        if (mTimer < 0.0f) {
            pGameText->Show(17, false);
            pBatter->AddHistory(2);
            pSequence->StartSound(0x58);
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

                if (flags & RPBsbJudge::cFlag_NoChangeDemo) {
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

void RPBsbJudgeSequence::EnterChangeSide() {
    RPBsbSequenceVs* pSequence = mpSequence;

    pSequence->IsNoCpu();
    mTimer = sChangeTextDelay;
    mStep = 0;
    pSequence->StartSystemSe(0x37);
}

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
    case 0: {
        if (mTimer < 0.0f) {
            pSequence->StartSound(0x4F);
            pGameText->Show(20, false);
            mTimer = sChangeFadeDelay;
            mStep++;
        }
        break;
    }

    case 1: {
        if (mTimer < 0.0f) {
            pWipe->StartFade(5, 1, GetWhite());
            mStep++;
        }
        break;
    }

    case 2: {
        pCamera->SetMode(12);
        pBall->Hide(false);
        pSequence->ChangeSide(FALSE);
        pSequence->PlaceFielders();
        pRunner2D->Clear();
        pScore2D->UpdateInning();
        mStep++;
        break;
    }

    case 3: {
        if (pCamera->IsTurnEnd()) {
            pSequence->mpChangeDemo->Start(false);
            pSequence->SetupCameras();
            mTimer = 0.0f;
            mStep++;
        }
        break;
    }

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

    case 1: {
        if (!pRunnerManager->mIsRunning) {
            if ((flags & RPBsbJudge::cFlag_NoFinishDelay) ||
                (flags & RPBsbJudge::cFlag_0x80000)) {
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

void RPBsbJudgeSequence::EnterNext() {
    RPBsbSequenceVs* pSequence = mpSequence;

    if (!pSequence->IsNoCpu() && pSequence->mBatTeam == 0) {
        mTimer = sCpuPitchDelay;
    }

    for (int i = 0; i < Sound::cTypeNum; i++) {
        mpSounds[i]->Remove();
    }
}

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
            if (pCamera0->mMode == 6) {
                pManager->ResetToHome();
            }

            pCamera0->SetMode(3);
            pCamera1->SetMode(3);
            pSequence->IsNoCpu();
            pField->mCheerVolume = 0.4f;
            SetNextState(&mSetupState);
        }
    }
}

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

BOOL RPBsbJudgeSequence::Sound::VF_0x18() {
    u32 flags = 0;
    if (mpSequence != NULL && mpSequence->GetJudge() != NULL) {
        flags = mpSequence->GetJudge()->mFlags;
    }

    switch (mType) {
    case cType_Fly: {
        if (mTimer > 8.0f) {
            if (mpField->IsInAngle(mpBall, 100.0f)) {
                mpSequence->StartSound(0x34);
            }
            Remove();
        }
        break;
    }

    case cType_Outfield: {
        RPUtlVec3 pos = mpBall->mpPhysics->GetPos();

        if (mpField->IsOutfield(pos)) {
            mpSequence->StartSound(0x33);
            Remove();
        } else if (flags & RPBsbJudge::cFlag_Foul) {
            Remove();
        }
        break;
    }

    case cType_Fence: {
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
                if (mpBall->mpHit->attribute == 6) {
                    mpSequence->StartSound(0x33);
                }
                Remove();
            }
            break;
        }
        }
        break;
    }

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
                    mpSequence->StartSound(0x35);
                }
                Remove();
            }
            break;
        }
        }
        break;
    }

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
                    mpSequence->StartSound(0x36);
                }
                Remove();
            }
            break;
        }

        case 2: {
            if (mTimer > 18.0f) {
                mpSequence->StartSound(0x36);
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

// Always inlined. The linker strips this copy, which puts 0.0f first in .sdata2.
void RPBsbJudgeSequence::Sound::Start() {
    mStep = 0;
    mTimer = 0.0f;

    if (!IsRegistered()) {
        Insert(0x4000, NULL);
    }
}

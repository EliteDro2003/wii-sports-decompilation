#include <Pack/RPSports/RPBsbScene/RPBsbSequenceRenzoku.h>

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

// NOTE: The names of the static variables are guesses.

static int sBallNum = 30;
static f32 sMaxPitchTime = 100.0f;
static f32 sFinishDelay = 60.0f;
static f32 sFinishLength = 120.0f;
static f32 sNextBallDelayMin = 30.0f;
static f32 sNextBallDelayMax = 120.0f;
static f32 sPitcherUnk48C = 30.0f;
static f32 sBatterUnk29C = 1.5f;
static f32 sBatterUnk28C = 20.0f;
static f32 sBatterUnk290 = 20.0f;
static f32 sBatterUnk294 = 10.0f;
static f32 sHitAngle = 120.0f;

static f32 sMaxHitCount = sBallNum;

// Sounds of the hits in a row
static const u32 COMBO_SOUNDS[] = {28, 29, 30, 31, 32, 33, 34, 35, 36, 37};
// Cheers for every fifth hit in a row
static const u32 CHEER_SOUNDS[] = {99, 100, 101, 102, 103, 104};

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
        pBatter->unk114 = 0;
        pBatter->LoadResource();
        pBatter->SetCtrl(mpCtrls[0]);
        pBatter->unkDC = homePos;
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
    mpBatting->VF_0xC();
}

void RPBsbSequenceRenzoku::LoadResource() {
    RPBsbSequenceBase::LoadResource();

    mpBatting->VF_0x10();

    RPBsbBall* pBall = mpBalls;
    for (int i = 0; i < cBallObjNum; i++, pBall++) {
        pBall->LoadResource();
    }

    for (int i = 0; i < cBatterNum; i++) {
        mpBatters[i].Create();
    }

    mpPitcher->Create();
}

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
    mpBatting->VF_0x14();
}

BOOL RPBsbSequenceRenzoku::Update(f32 step) {
    mFrameStep = step;
    Calc();
    CalcTime(step);

    return IsCurrentState(&mEndState);
}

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

void RPBsbSequenceRenzoku::DrawOpa() {
    mpPitcher->Draw();
}

void RPBsbSequenceRenzoku::DrawShadow() {
    RPBsbBall* pBall = mpBalls;
    for (int i = 0; i < cBallObjNum; i++, pBall++) {
        pBall->DrawShadow();
    }
}

void RPBsbSequenceRenzoku::Exit() {
    RPBsbSequenceBase::Exit();

    mpBatting->VF_0x24();
}

// NOTE: Five instructions differ, only in float registers: the sum, the constant
// 0.5 and the product get f0, f2 and f3 instead of f1, f0 and f2. Tried without
// change: named locals, declaration and statement orders, a sum helper with one
// or three parameters, * 0.5f and / 2.0f, Clamp in the initializers.
u32 RPBsbSequenceRenzoku::GetPhysicalScore() {
    // Every ball is hit
    f32 maxHitCount = sMaxHitCount;
    f32 maxComboScore = 0.5f * ((1.0f + maxHitCount) * maxHitCount);
    f32 comboScore = mComboScore;
    f32 hitCount = mHitCount;

    comboScore = Clamp(comboScore, 0.0f, maxComboScore);
    hitCount = Clamp(hitCount, 0.0f, maxHitCount);

    return static_cast<int>(250.0f * (comboScore / maxComboScore) +
                            750.0f * (hitCount / maxHitCount));
}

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

void RPBsbSequenceRenzoku::CalcSetup() {
    Setup();
    SetNextState(&mIntroState);
}

void RPBsbSequenceRenzoku::EnterMain() {
    mpBatting->SetBallNum(sBallNum);
    mpBatting->SetHitNum(0);
    mpBatting->StartIn();
}

void RPBsbSequenceRenzoku::CalcMain() {
    CalcBatter(mFrameStep);
    mpPitcher->Move(mFrameStep);

    SetNextState(&mPitchWaitState);
}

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

void RPBsbSequenceRenzoku::CalcPitchWait() {
    CalcPlay(mFrameStep);

    if (mpPitcher->mIsReleased) {
        SetNextState(&mPitchState);
    }
}

void RPBsbSequenceRenzoku::EnterPitch() {
    mBallCount++;
    mTimer = 0.0f;
    mpBatting->PlayBallNum(sBallNum - mBallCount);
}

void RPBsbSequenceRenzoku::CalcPitch() {
    RPBsbBallPhysics* pPhysics;
    RPBsbBall* pBall = mpBall;
    pPhysics = pBall->mpPhysics;
    RPUtlVec3 pos = pPhysics->GetPos();
    RPBsbField* pField = mpConfig->mpField;
    BOOL isMiss = FALSE;

    CalcPlay(mFrameStep);
    mTimer += mFrameStep;

    if (pPhysics->unkAC) {
        pBall->unk78 = 480.0f;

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

            if (mCombo > 0 && mCombo % 5 == 0) {
                StartSound(CHEER_SOUNDS[Clamp(mCombo / 5 - 1, 0, 5)]);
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
        pBall->CalcSpeedSound();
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

void RPBsbSequenceRenzoku::EnterNextBall() {
    f32 rate = Clamp(mHitCount / sMaxHitCount, 0.0f, 1.0f);
    mTimer = rate * (sNextBallDelayMin - sNextBallDelayMax) + sNextBallDelayMax;
}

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

void RPBsbSequenceRenzoku::CalcFinish() {
    CalcPlay(mFrameStep);
    mTimer += mFrameStep;

    switch (mStep) {
    case 0: {
        if (mTimer > sFinishDelay) {
            RPSportsBaseScene::GetInstance()->GetLytGameStart()->End();
            StopStream(5);
            mpConfig->mpField->unk5C = false;
            mTimer = 0.0f;
            mStep++;
        }
        break;
    }

    case 1: {
        if (mTimer > sFinishLength) {
            StartStream(1);
            SetNextState(&mEndState);
        }
        break;
    }
    }
}

void RPBsbSequenceRenzoku::Setup() {
    StartPlay();

    mpBatting->VF_0x14();
    mpBatting->Insert(0x3FFE, NULL);

    SetPitcherPos(mpPitcher);
    SetBatterPos(mpBatter);

    RPBsbBall* pBall = mpBalls;
    for (int i = 0; i < cBallObjNum; i++, pBall++) {
        pBall->Hide(false);
    }

    mpBatter->mpBat->SetVisible(true);
    mpBatter->mWatchTime = 0.0f;
    mpBatter->mReturnRate = sBatterUnk29C;
    mpBatter->mFollowTime = sBatterUnk28C;
    mpBatter->mReturnBlend = sBatterUnk290;
    mpBatter->mReturnFrame = sBatterUnk294;
    mpPitcher->mFollowTime = sPitcherUnk48C;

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

void RPBsbSequenceRenzoku::CalcPlay(f32 step) {
    CalcBalls(step);
    mpPitcher->Move(step);

    SetJudgeInput(mpJudge->mpInput);
    mpJudge->Update();
}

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

void RPBsbSequenceRenzoku::StartComboSound(int combo) {
    if (combo < 0) {
        StartSystemSe(38);
        mpSound->StartCount(0);
    } else {
        StartSystemSe(COMBO_SOUNDS[Clamp(combo - 1, 0, 9)]);

        if (combo == 15 || combo == 20 || (combo >= 25 && combo <= 30)) {
            StartSystemSe(47);
        }

        mpSound->StartCount(combo);
    }
}

// NOTE: Nothing calls this function, so the linker removes it. The order of the
// constants shows that something here used 1.0 and an integer. The name and the
// body are guesses.
f32 RPBsbSequenceRenzoku::GetMissRate() const {
    return 1.0f - mHitCount / sMaxHitCount;
}

#include <Pack/RPSports/RPGolScene/RPGolSequenceTarget.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPAudio/archive/rp_Gol_sound.h>
#include <Pack/RPSports/RPGolScene/RPGolBall.h>
#include <Pack/RPSports/RPGolScene/RPGolBallManager.h>
#include <Pack/RPSports/RPGolScene/RPGolCameraManager.h>
#include <Pack/RPSports/RPGolScene/RPGolCameraMap.h>
#include <Pack/RPSports/RPGolScene/RPGolConfig.h>
#include <Pack/RPSports/RPGolScene/RPGolFieldManager.h>
#include <Pack/RPSports/RPGolScene/RPGolLayoutArg.h>
#include <Pack/RPSports/RPGolScene/RPGolLayoutManager.h>
#include <Pack/RPSports/RPGolScene/RPGolMain.h>
#include <Pack/RPSports/RPGolScene/RPGolPlayer.h>
#include <Pack/RPSports/RPGolScene/RPGolPlayerManager.h>
#include <Pack/RPSports/RPGolScene/RPGolSequenceManager.h>
#include <Pack/RPSports/RPGolScene/RPGolWind.h>
#include <Pack/RPUtility/RPUtlRandom.h>

#include <nw4r/ut.h>

// NOTE: GetScore, GetTotal and ShowShotInfo are inlined everywhere and stripped.
// The order of the constants shows where they were.
//
// The functions are written in reverse address order (-inline deferred).

static inline RPGolSequenceTarget* GetSequence() {
    return RPGolSequenceManager::GetInstance()->GetTarget();
}

static inline RPGolPlayer* GetPlayer() {
    return RPGolPlayerManager::GetInstance()->GetCurrentPlayer();
}

static inline RPGolBall* GetBall() {
    return RPGolBallManager::GetInstance()->GetCurrentBall();
}

/**
 * @brief Tests whether a layout is closed
 */
static inline bool IsLayoutFinished(int layout) {
    return RPGolLayoutManager::GetInstance()->IsFinished(layout);
}

/**
 * @brief Tests whether the ball still moves, or has just left the course
 */
static inline bool IsBallMoving() {
    RPGolBall* pBall = GetBall();
    if (pBall->mState != RPGolBall::EState_Normal &&
        pBall->mStateCount / RPGolBall::STEP_NUM > 60) {
        return false;
    }
    return pBall->IsMoving();
}

/**
 * @brief Gets the icon of the ball for a shot
 */
static inline int GetBallIcon(int score) {
    if (score == RPGolSequenceTarget::SCORE_NONE) {
        return RPGolLayoutArg::EBall_None;
    }
    if (score == 0) {
        return RPGolLayoutArg::EBall_Miss;
    }
    return score == 100 ? RPGolLayoutArg::EBall_Best
                        : RPGolLayoutArg::EBall_Hit;
}

void RPGolSequenceTarget::Start::Calc() {
    BeginStep();

    if (Step() && NextStep()) {
        RPGolMain::GetInstance()->SetupShot(FALSE);
    }

    if (Step() && NextStep()) {
        RPGolSequenceTarget* pSequence = GetSequence();
        for (int i = 0; i < SHOT_NUM; i++) {
            pSequence->mScores[i] = SCORE_NONE;
        }
        pSequence->mShotIndex = 0;
        pSequence->unkD0 = 0;
    }

    if (Step() && NextStep()) {
        GetSequence()->SetupWinds();
    }

    switch (RPGolConfig::GetInstance()->GetMode()) {
    case RPGolConfig::EMode_TrainingTarget:
        RPGolSequenceManager::SetNext(&GetSequence()->mIntro);
        break;
    case RPGolConfig::EMode_PhysicalTarget:
        RPGolSequenceManager::SetNext(&GetSequence()->mFitnessStart);
        break;
    }
}

void RPGolSequenceTarget::Intro::Calc() {
    BeginStep();

    if (Step() && NextStep()) {
        RPGolCameraManager::GetInstance()->StartDemo();
        RPSndAudioMgr::GetInstance()->startStreamOnce(
            FANFARE_TR_Training_Target);
    }
    bool isDemo = RPGolCameraManager::GetInstance()->IsDemo();
    if (StepWhile(isDemo, IsPressA())) {
        return;
    }

    if (Step() && NextStep()) {
        StartWipe();
    }
    if (StepFrame(1, false)) {
        return;
    }

    if (Step() && NextStep()) {
        RPSndAudioMgr::GetInstance()->stopStream(60);
        RPGolCameraManager::StartPlayerView();
    }
    if (StepWhile(!IsWipeEnd(), false)) {
        return;
    }

    if (Step() && NextStep()) {
        OpenPlayerIntro();
    }
    if (StepWhile(!IsPlayerIntroClosed(), false)) {
        return;
    }

    if (Step() && NextStep()) {
        StartWipe();
    }
    if (StepFrame(1, false)) {
        return;
    }

    if (Step() && NextStep()) {
        RPGolCameraManager::StartShot();
    }
    if (StepWhile(!IsWipeEnd(), false)) {
        return;
    }

    RPGolSequenceManager::SetNext(&GetSequence()->mGameStart);
}

void RPGolSequenceTarget::FitnessStart::Calc() {
    BeginStep();
    RPGolSequenceManager::SetNext(&GetSequence()->mGameStart);
}

void RPGolSequenceTarget::GameStart::Calc() {
    BeginStep();

    if (StepFrame(10, false)) {
        return;
    }

    if (Step() && NextStep()) {
        StartGameStart(BGM_Training_Target);
    }
    if (StepWhile(!IsGameStartEnd(), false)) {
        return;
    }

    RPGolSequenceManager::SetNext(&GetSequence()->mShot);
}

void RPGolSequenceTarget::Shot::Calc() {
    BeginStep();

    if (Step() && NextStep()) {
        RPGolSequenceTarget* pSequence = GetSequence();
        RPGolSequenceManager::StartGuide(pSequence->mShotIndex == 0);
        RPGolFieldManager::GetInstance()->SetWind(
            pSequence->mWindDirs[pSequence->mShotIndex],
            pSequence->mWindSpeeds[pSequence->mShotIndex]);
        pSequence->mIsHit = false;
        GetSequence()->ShowShotInfo();

        RPGolFieldManager::GetInstance()->SetWindVisible(true);
        RPGolFieldManager::GetInstance()->SetMapVisible(true);
        RPGolCameraManager::GetMap()->StartZoom();
        RPGolPlayerManager::GetInstance()->ShowGauge();
        RPGolPlayerManager::GetInstance()->EnableShot();
    }

    if (IsStep()) {
        RPGolPlayerManager::GetInstance()->UpdateLayout();
        RPGolSequenceManager::CalcGuide();
        GetSequence()->CalcWind();
    }
    if (StepWhile(!GetBall()->IsMoving() || RPGolSequenceManager::IsGuideEnd(),
                  false)) {
        return;
    }

    if (Step() && NextStep()) {
        RPGolSequenceManager::StartGuide(false);
        RPSndAudioMgr::GetInstance()->stopStream(5);
    }
    if (StepWhile(!GetSequence()->IsScored(), false)) {
        return;
    }

    if (Step() && NextStep()) {
        GetSequence()->PlayHitSe();
    }
    if (StepFrame(45, false)) {
        return;
    }

    RPGolSequenceManager::SetNext(&GetSequence()->mResult);
}

/**
 * @brief Tests whether the pin of the last shot still falls on the target
 */
static inline bool IsTargetPinMoving() {
    RPGolSequenceTarget* pSequence = GetSequence();
    if (pSequence->mScores[pSequence->mShotIndex] == 0) {
        return false;
    }
    return RPGolFieldManager::GetInstance()->GetTargetPinFrame(
               pSequence->mShotIndex) < 270;
}

void RPGolSequenceTarget::Result::Calc() {
    BeginStep();

    if (Step() && NextStep()) {
        GetSequence()->PlayScoreFanfare();

        RPGolSequenceTarget* pSequence = GetSequence();
        RPGolLayoutManager* pLayout = RPGolLayoutManager::GetInstance();
        pLayout->GetArg()->mTargetPoint =
            pSequence->mScores[pSequence->mShotIndex];
        pLayout->Show(RPGolLayoutManager::ELayout_TargetPoint, true);
    }

    if (IsStep()) {
        if (RPGolFieldManager::GetInstance()->GetTargetPinFrame(
                GetSequence()->mShotIndex) == 100) {
            RPSndAudioMgr::GetInstance()->startSystemSe(
                SE_TR_Training_Target_FallPoint);
        }
    }
    if (StepWhile(!IsLayoutFinished(RPGolLayoutManager::ELayout_TargetPoint),
                  false)) {
        return;
    }
    if (StepWhile(IsTargetPinMoving(), false)) {
        return;
    }
    if (StepWhile(IsBallMoving(), false)) {
        return;
    }

    if (Step() && NextStep()) {
        if (++GetSequence()->mShotIndex >= SHOT_NUM) {
            RPGolSequenceManager::SetNext(&GetSequence()->mEnd);
        } else {
            RPGolSequenceManager::SetNext(&GetSequence()->mNextShot);
        }
    }
}

void RPGolSequenceTarget::NextShot::Calc() {
    BeginStep();

    if (Step() && NextStep()) {
        StartWipe();
    }
    if (StepFrame(1, false)) {
        return;
    }

    if (Step() && NextStep()) {
        GetPlayer()->SetResult(FALSE, FALSE);
        RPGolLayoutManager::GetInstance()->Show(
            RPGolLayoutManager::ELayout_ShotInfo, false);

        RPGolBall* pBall = GetBall();
        if (pBall->IsMoving()) {
            pBall->Stop();
        }
        RPGolMain::GetInstance()->SetupShot(FALSE);
        RPSndAudioMgr::GetInstance()->startStreamOnce(BGM_Training_Target);
    }
    if (StepWhile(!IsWipeEnd(), false)) {
        return;
    }

    RPGolSequenceManager::SetNext(&GetSequence()->mShot);
}

void RPGolSequenceTarget::End::Calc() {
    BeginStep();

    if (Step() && NextStep()) {
        GetPlayer()->SetResult(FALSE, FALSE);
    }
    if (Step() && NextStep()) {
        RPGolLayoutManager::GetInstance()->Show(
            RPGolLayoutManager::ELayout_ShotInfo, false);
    }
    if (StepFrame(60, false)) {
        return;
    }

    if (Step() && NextStep()) {
        EndGameStart();
    }
    if (StepWhile(!IsGameStartEnd2(), false)) {
        return;
    }

    if (Step() && NextStep()) {
        int total = GetSequence()->GetTotal();
        int score = GetSequence()->GetScore();
        EndTraining(score, total, 0);
    }
}

void RPGolSequenceTarget::SetupWinds() {
    bool used[8];
    for (int i = 0; i < 8; i++) {
        used[i] = false;
    }

    // The first two shots have no wind
    mWindDirs[0] = mWindDirs[1] = 0;

    // The others have all directions in a random order
    int usedNum = 0;
    for (int i = 0; i < 8; i++) {
        int n = RPUtlRandom::getU32(8 - usedNum);
        for (int j = 0; j < 8; j++) {
            if (!used[j]) {
                if (--n < 0) {
                    mWindDirs[i + 2] = j;
                    used[j] = true;
                    usedNum++;
                    break;
                }
            }
        }
    }

    mWindSpeeds[0] = 0;
    mWindSpeeds[1] = 0;
    mWindSpeeds[2] = RPGolWind::GetRandomLow();
    mWindSpeeds[3] = RPGolWind::GetRandomLow();
    mWindSpeeds[4] = RPGolWind::GetRandomLow();
    mWindSpeeds[5] = RPGolWind::GetRandomMid();
    mWindSpeeds[6] = RPGolWind::GetRandomMid();
    mWindSpeeds[7] = RPGolWind::GetRandomMid();
    mWindSpeeds[8] = RPGolWind::GetRandomHigh();
    mWindSpeeds[9] = RPGolWind::GetRandomHigh();
}

int RPGolSequenceTarget::GetScore() const {
    f32 total = GetTotal();
    int base = static_cast<int>(0.9f * total);
    int bonus = nw4r::ut::Max(
        100 - RPGolPlayerManager::GetInstance()->GetPracticeNum() * 4, 0);
    int score = base + bonus;
    if (score < 0) {
        score = 0;
    } else if (score > 1000) {
        score = 1000;
    }
    return score;
}

int RPGolSequenceTarget::GetTotal() const {
    int total = 0;
    for (int i = 0; i < SHOT_NUM; i++) {
        if (mScores[i] != SCORE_NONE) {
            total += mScores[i];
        }
    }
    return total;
}

void RPGolSequenceTarget::ShowShotInfo() {
    RPGolLayoutManager::GetInstance()->Show(
        RPGolLayoutManager::ELayout_ShotInfo, true);

    RPGolLayoutArg* pArg = RPGolLayoutManager::GetInstance()->GetArg();
    pArg->mMode = RPGolLayoutArg::EMode_Target;
    pArg->mIsHideInfo = false;
    pArg->mTrainingTotal = GetTotal();

    for (int i = 0; i < SHOT_NUM; i++) {
        pArg->mBalls[i] = GetBallIcon(mScores[i]);
    }

    pArg->mIsWindChanged = false;
    mWindTimer = 110;
    unk12C = false;
}

void RPGolSequenceTarget::SetScore(int score, const RPGolVec3& rPos,
                                   int target) {
    if (mIsHit) {
        return;
    }

    mIsHit = true;
    mScores[mShotIndex] = score;
    if (score != 0) {
        RPGolFieldManager::GetInstance()->StartTargetPin(mShotIndex, rPos,
                                                         target);
    }
}

BOOL RPGolSequenceTarget::IsScored() const {
    return mScores[mShotIndex] != SCORE_NONE;
}

void RPGolSequenceTarget::PlayHitSe() {
    switch (mScores[mShotIndex]) {
    case 0:
        RPSndAudioMgr::GetInstance()->startSystemSe(
            SE_TR_Training_Target_PointGet0);
        break;
    case 10:
        RPSndAudioMgr::GetInstance()->startSystemSe(
            SE_TR_Training_Target_PointGet5);
        break;
    case 25:
        RPSndAudioMgr::GetInstance()->startSystemSe(
            SE_TR_Training_Target_PointGet25);
        break;
    case 50:
        RPSndAudioMgr::GetInstance()->startSystemSe(
            SE_TR_Training_Target_PointGet50);
        break;
    case 75:
        RPSndAudioMgr::GetInstance()->startSystemSe(
            SE_TR_Training_Target_PointGet75);
        break;
    case 100:
        RPSndAudioMgr::GetInstance()->startSystemSe(
            SE_TR_Training_Target_PointGet100);
        break;
    }
}

void RPGolSequenceTarget::PlayScoreFanfare() {
    switch (mScores[mShotIndex]) {
    case 0:
        RPSndAudioMgr::GetInstance()->startWaveSound(
            FANFARE_Training_Target_PointGet_2D_0);
        break;
    case 10:
        RPSndAudioMgr::GetInstance()->startWaveSound(
            FANFARE_Training_Target_PointGet_2D_5);
        break;
    case 25:
        RPSndAudioMgr::GetInstance()->startWaveSound(
            FANFARE_Training_Target_PointGet_2D_25);
        break;
    case 50:
        RPSndAudioMgr::GetInstance()->startWaveSound(
            FANFARE_Training_Target_PointGet_2D_50);
        break;
    case 75:
        RPSndAudioMgr::GetInstance()->startWaveSound(
            FANFARE_Training_Target_PointGet_2D_75);
        break;
    case 100:
        RPSndAudioMgr::GetInstance()->startWaveSound(
            FANFARE_Training_Target_PointGet_2D_100);
        break;
    }
}

void RPGolSequenceTarget::CalcWind() {
    RPGolLayoutArg* pArg = RPGolLayoutManager::GetInstance()->GetArg();

    if (RPGolSequenceManager::IsGuideIdle() && mWindTimer > 0) {
        if (!GetPlayer()->IsAddress()) {
            if (mWindTimer-- == 90) {
                unk12C = true;
                pArg->mIsWindChanged = true;
            }
            if (mWindTimer <= 90) {
                RPGolFieldManager::GetInstance()->PlayWindSound();
            }
        } else if (unk12C) {
            mWindTimer--;
        } else {
            mWindTimer = 110;
        }
    } else {
        pArg->mIsWindChanged = false;
    }
}

#include <Pack/RPSports/RPGolScene/RPGolSequenceOnepat.h>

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
#include <Pack/RPSports/RPSportsCommon/RPSportsBaseScene.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayer.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayerMgr.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsWipeText3D.h>

#include <nw4r/math.h>

// NOTE: The functions are written in reverse address order (-inline deferred).

static inline RPGolSequenceOnepat* GetSequence() {
    return RPGolSequenceManager::GetInstance()->GetOnepat();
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
 * @brief Moves the player to the current hole
 */
static inline void SetupHole(BOOL keepPos) {
    RPGolSequenceOnepat* pSequence = GetSequence();
    RPGolBall* pBall = GetBall();
    if (pBall->IsMoving()) {
        pBall->Stop();
    }

    RPGolConfig::GetInstance()->SelectPinTee(
        pSequence->mPins[pSequence->mClearNum],
        pSequence->mTees[pSequence->mClearNum]);
    RPGolFieldManager::GetInstance()->SetupTraining();
    GetPlayer()->SetupTee(keepPos, TRUE);
    RPGolMain::GetInstance()->SetupShot(FALSE);
}

/**
 * @brief Selects the places of the pin and the tee for all holes
 */
static inline void SelectHoles() {
    RPGolSequenceOnepat* pSequence = GetSequence();
    RPGolConfig* pConfig = RPGolConfig::GetInstance();
    for (int i = 0; i < RPGolSequenceOnepat::HOLE_NUM; i++) {
        pConfig->GetRandomPinTee(i + 1, &pSequence->mPins[i],
                                 &pSequence->mTees[i]);
    }
}

void RPGolSequenceOnepat::Start::Calc() {
    BeginStep();

    if (Step() && NextStep()) {
        SelectHoles();

        RPGolSequenceOnepat* pSequence = GetSequence();
        pSequence->mDistance = 0.0f;
        pSequence->mClearNum = 0;
        pSequence->unkE8 = 0;
        pSequence->mBallNum = BALL_NUM;

        SetupHole(FALSE);
    }

    switch (RPGolConfig::GetInstance()->GetMode()) {
    case RPGolConfig::EMode_TrainingOnepat:
        RPGolSequenceManager::SetNext(&GetSequence()->mIntro);
        break;
    case RPGolConfig::EMode_PhysicalOnepat:
        RPGolSequenceManager::SetNext(&GetSequence()->mFitnessStart);
        break;
    }
}

void RPGolSequenceOnepat::Intro::Calc() {
    BeginStep();

    if (Step() && NextStep()) {
        RPGolCameraManager::StartPlayerView();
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

void RPGolSequenceOnepat::FitnessStart::Calc() {
    BeginStep();
    RPGolSequenceManager::SetNext(&GetSequence()->mGameStart);
}

void RPGolSequenceOnepat::GameStart::Calc() {
    BeginStep();

    if (StepFrame(10, false)) {
        return;
    }

    if (Step() && NextStep()) {
        StartGameStart(BGM_Training_Onepat);
    }
    if (StepWhile(!IsGameStartEnd(), false)) {
        return;
    }

    RPGolSequenceManager::SetNext(&GetSequence()->mShot);
}

void RPGolSequenceOnepat::NextHole::Calc() {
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
        SetupHole(FALSE);
        RPSndAudioMgr::GetInstance()->startStreamOnce(BGM_Training_Onepat);
    }
    if (StepWhile(!IsWipeEnd(), false)) {
        return;
    }

    if (Step() && NextStep()) {
        RPGolLayoutManager* pLayout = RPGolLayoutManager::GetInstance();
        pLayout->GetArg()->mStartPoint = GetSequence()->mClearNum + 1;
        pLayout->Show(RPGolLayoutManager::ELayout_StartPoint, true);
        RPSndAudioMgr::GetInstance()->startSystemSe(SE_TR_Training_PointDisp);
    }
    if (StepWhile(!IsLayoutFinished(RPGolLayoutManager::ELayout_StartPoint),
                  false)) {
        return;
    }

    RPGolSequenceManager::SetNext(&GetSequence()->mShot);
}

void RPGolSequenceOnepat::Shot::Calc() {
    BeginStep();

    if (Step() && NextStep()) {
        RPGolSequenceManager::StartGuide(GetSequence()->mClearNum == 0 &&
                                         GetSequence()->mBallNum == BALL_NUM);
        RPGolFieldManager::GetInstance()->SetWind(0, 0);
        GetSequence()->ShowShotInfo();

        RPGolFieldManager::GetInstance()->SetWindVisible(true);
        RPGolFieldManager::GetInstance()->SetMapVisible(true);
        RPGolCameraManager::GetMap()->StartZoomed();
        GetPlayer()->mIsMapZoomed = true;
        RPGolPlayerManager::GetInstance()->ShowGauge();
        RPGolPlayerManager::GetInstance()->EnableShot();
    }

    if (IsStep()) {
        RPGolPlayerManager::GetInstance()->UpdateLayout();
        RPGolSequenceManager::CalcGuide();
    }
    if (StepWhile(!GetBall()->IsMoving() || RPGolSequenceManager::IsGuideEnd(),
                  false)) {
        return;
    }

    if (Step() && NextStep()) {
        RPGolSequenceManager::StartGuide(false);
        RPSndAudioMgr::GetInstance()->stopStream(5);
    }
    if (StepWhile(IsBallMoving(), false)) {
        return;
    }

    RPGolSequenceManager::SetNext(&GetSequence()->mResult);
}

/**
 * @brief Gets the distance from the ball to the pin on the ground
 */
static inline f32 Dist(const RPGolVec3& rA, const RPGolVec3& rB) {
    RPGolVec2 diff(rA.x - rB.x, rA.z - rB.z);
    return nw4r::math::FSqrt(diff.LenSq());
}

static inline f32 GetPinDist(const RPGolBall* pBall) {
    return Dist(pBall->GetPos(), RPGolFieldManager::GetInstance()->GetPinPos());
}

void RPGolSequenceOnepat::Result::Calc() {
    BeginStep();

    if (Step() && NextStep()) {
        RPGolSequenceOnepat* pSequence = GetSequence();
        if (GetBall()->IsInCup()) {
            pSequence->mDistance = 0.0f;
        } else {
            pSequence->mDistance = GetPinDist(GetBall());
        }

        if (0.0f == pSequence->mDistance) {
            pSequence->mClearNum++;
        } else {
            pSequence->mBallNum--;
        }

        GetSequence()->ShowResult();
    }

    IsStep();
    if (StepFrame(120, IsPressA())) {
        return;
    }

    if (Step() && NextStep()) {
        RPGolLayoutManager::GetInstance()->Show(
            RPGolLayoutManager::ELayout_LiePinTA, false);
    }
    if (StepWhile(
            !RPGolLayoutManager::GetInstance()->IsFinished(
                RPGolLayoutManager::ELayout_LiePinTA) ||
                !RPSportsBaseScene::GetInstance()->GetWipeText3D()->IsTextEnd(
                    RPSportsText3D::EType_NiceIn),
            false)) {
        return;
    }

    if (Step() && NextStep()) {
        RPGolSequenceOnepat* pSequence = GetSequence();
        if (pSequence->mClearNum >= HOLE_NUM) {
            RPGolSequenceManager::SetNext(&pSequence->mCleared);
        } else if (pSequence->mBallNum == 0) {
            RPGolSequenceManager::SetNext(&pSequence->mFailed);
        } else if (0.0f == pSequence->mDistance) {
            RPGolSequenceManager::SetNext(&pSequence->mNextHole);
        } else {
            RPGolSequenceManager::SetNext(&pSequence->mRetry);
        }
    }
}

void RPGolSequenceOnepat::Cleared::Calc() {
    BeginStep();

    if (Step() && NextStep()) {
        GetPlayer()->SetResult(FALSE, FALSE);
    }

    if (Step() && NextStep()) {
        RPGolLayoutManager::GetInstance()->Show(
            RPGolLayoutManager::ELayout_ShotInfo, false);
        RPGolLayoutManager::GetInstance()->Show(
            RPGolLayoutManager::ELayout_Challenge, true);
        RPSndAudioMgr::GetInstance()->startSystemSe(VOICE_TR_CharangeCleared);
    }
    if (StepFrame(120, false)) {
        return;
    }

    if (Step() && NextStep()) {
        RPGolLayoutManager::GetInstance()->Show(
            RPGolLayoutManager::ELayout_Challenge, false);
    }
    if (StepWhile(!IsLayoutFinished(RPGolLayoutManager::ELayout_Challenge),
                  false)) {
        return;
    }

    RPGolSequenceManager::SetNext(&GetSequence()->mEnd);
}

void RPGolSequenceOnepat::Failed::Calc() {
    BeginStep();

    if (Step() && NextStep()) {
        GetPlayer()->SetResult(FALSE, FALSE);
    }

    if (Step() && NextStep()) {
        RPGolLayoutManager::GetInstance()->Show(
            RPGolLayoutManager::ELayout_ShotInfo, false);
    }

    RPGolSequenceManager::SetNext(&GetSequence()->mEnd);
}

void RPGolSequenceOnepat::Retry::Calc() {
    BeginStep();

    if (Step() && NextStep()) {
        StartWipe();
    }
    if (StepFrame(1, false)) {
        return;
    }

    if (Step() && NextStep()) {
        GetPlayer()->SetResult(TRUE, FALSE);
        RPGolLayoutManager::GetInstance()->Show(
            RPGolLayoutManager::ELayout_ShotInfo, false);
        SetupHole(TRUE);
        RPSndAudioMgr::GetInstance()->startStreamOnce(BGM_Training_Onepat);
    }
    if (StepWhile(!IsWipeEnd(), false)) {
        return;
    }

    RPGolSequenceManager::SetNext(&GetSequence()->mShot);
}

/**
 * @brief Gets the score of the training, up to 1000
 */
static inline int GetScore(const RPGolSequenceOnepat* pSequence) {
    int base = pSequence->mClearNum * 90 + pSequence->mBallNum * 10;
    int bonus = nw4r::ut::Max(
        50 - RPGolPlayerManager::GetInstance()->GetPracticeNum() * 4, 0);
    int score = base + bonus;
    if (score < 0) {
        score = 0;
    } else if (score > 1000) {
        score = 1000;
    }
    return score;
}

// NOTE: Not matching yet. Only the registers of pSequence, score and clearNum
// differ. The order of the declarations and inline helpers did not fix it.
void RPGolSequenceOnepat::End::Calc() {
    BeginStep();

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
        RPGolSequenceOnepat* pSequence = GetSequence();
        int score = GetScore(pSequence);
        int clearNum = pSequence->mClearNum;
        bool hasBest =
            RPSportsPlayerMgr::GetInstance()
                ->GetPlayer(RPGolPlayerManager::GetInstance()->GetCurrentIndex())
                ->GetTrainingMedal() == 4;
        bool isPerfect = pSequence->mClearNum == HOLE_NUM;
        if (isPerfect) {
            isPerfect = pSequence->mBallNum == BALL_NUM;
        }
        if (isPerfect) {
            isPerfect = !hasBest;
        }
        EndTraining(score, clearNum, isPerfect);
    }
}

void RPGolSequenceOnepat::ShowShotInfo() {
    RPGolLayoutManager::GetInstance()->Show(
        RPGolLayoutManager::ELayout_ShotInfo, true);

    RPGolLayoutArg* pArg = RPGolLayoutManager::GetInstance()->GetArg();
    pArg->mMode = 2;
    pArg->mIsHideMap = false;

    for (int i = 0; i < BALL_NUM; i++) {
        int idx = BALL_NUM - 1 - i;
        if (mBallNum + i > BALL_NUM) {
            pArg->mBalls[idx] = RPGolLayoutArg::EBall_None;
        } else if (mBallNum + i == BALL_NUM) {
            pArg->mBalls[idx] = RPGolLayoutArg::EBall_Current;
        } else {
            pArg->mBalls[idx] = RPGolLayoutArg::EBall_Used;
        }
    }
}

void RPGolSequenceOnepat::ShowResult() {
    if (0.0f == mDistance) {
        RPSportsBaseScene::GetInstance()->GetWipeText3D()->StartText(
            0, RPSportsText3D::EType_NiceIn, false, 0.0f, 0.0f);
        RPSndAudioMgr::GetInstance()->startSystemSe(
            SE_TR_Training_OnePat_NiceIn);
        RPSndAudioMgr::GetInstance()->startSystemSe(VOICE_TR_NiceIn);
        return;
    }

    RPGolLayoutArg* pArg = RPGolLayoutManager::GetInstance()->GetArg();
    RPSndAudioMgr::GetInstance()->startSystemSe(
        SE_TR_Training_OnePatTry_TriAgain);

    if (mBallNum > 0) {
        pArg->mIsTryAgain = true;
        RPSndAudioMgr::GetInstance()->startSystemSe(VOICE_TR_TryAgain);
    } else {
        pArg->mIsTryAgain = false;
    }

    bool isOnGreen = GetBall()->IsOnGreen();
    pArg->SetShotDistance(mDistance);
    pArg->mIsFeet = isOnGreen;
    pArg->mIsOutOfRange = false;
    pArg->mLie =
        isOnGreen ? RPGolLayoutArg::ELie_Green : RPGolLayoutArg::ELie_None;
    RPGolLayoutManager::GetInstance()->Show(
        RPGolLayoutManager::ELayout_LiePinTA, true);
}

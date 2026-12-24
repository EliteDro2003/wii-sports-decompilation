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
 * @brief Tests whether the ball still moves
 * @details A lost ball (water, out of bounds) no longer counts as moving after
 * one second.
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
 * @brief Moves the pin, the tee and the player to those of the current hole
 *
 * @param keepPos Whether to keep the position and the direction of the player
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
    RPGolFieldManager::GetInstance()->SetupPin();
    GetPlayer()->SetupTee(keepPos, TRUE);
    RPGolMain::GetInstance()->SetupShot(FALSE);
}

/**
 * @brief Selects a random pin and tee for every hole, each one level higher
 */
static inline void SelectHoles() {
    RPGolSequenceOnepat* pSequence = GetSequence();
    RPGolConfig* pConfig = RPGolConfig::GetInstance();
    for (int i = 0; i < RPGolSequenceOnepat::HOLE_NUM; i++) {
        pConfig->GetRandomPinTee(i + 1, &pSequence->mPins[i],
                                 &pSequence->mTees[i]);
    }
}

/**
 * @brief Selects the holes, and prepares the first one with all balls
 */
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

/**
 * @brief Shows the player from the front with the introduction, then fades to
 * the view of the shot
 */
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

/**
 * @brief Shows the "Start" caption
 */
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

/**
 * @brief Fades to the next hole and shows its number
 */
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

/**
 * @brief Lets the player putt, and waits until the ball stops
 * @details There is no wind, and the map is zoomed in from the start.
 */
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
    // Wait for the putt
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
 * @brief Gets the distance between two points, seen from above
 */
static inline f32 Dist(const RPGolVec3& rA, const RPGolVec3& rB) {
    RPGolVec2 diff(rA.x - rB.x, rA.z - rB.z);
    return nw4r::math::FSqrt(diff.LenSq());
}

static inline f32 GetPinDist(const RPGolBall* pBall) {
    return Dist(pBall->GetPos(), RPGolFieldManager::GetInstance()->GetPinPos());
}

/**
 * @brief Counts the putt, and shows its result for two seconds, or until the
 * player presses the A Button
 */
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

    // MATCH: The original has this call, although nothing uses the result.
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

/**
 * @brief Shows for two seconds that the player has cleared all holes
 */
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

/**
 * @brief Closes the shot information after the last ball is lost
 */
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

/**
 * @brief Fades to the same putt again after a miss
 */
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
 * @brief Ends the game with the number of cleared holes
 * @details A game without a miss is marked as perfect, but only if the player
 * has no platinum medal in this training game yet.
 */
// MATCH: The registers of the original show this function.
inline void RPGolSequenceOnepat::End::Finish(RPGolSequenceOnepat* pSequence) {
    int score = pSequence->GetScore();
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

/**
 * @brief Shows the "Finish" caption, and ends the game
 */
void RPGolSequenceOnepat::End::Calc() {
    BeginStep();

    if (StepFrame(60, false)) {
        return;
    }

    if (Step() && NextStep()) {
        StartFinish();
    }
    if (StepWhile(!IsFinishEnd(), false)) {
        return;
    }

    if (Step() && NextStep()) {
        Finish(GetSequence());
    }
}

/**
 * @brief Gets the score for the fitness test, from 0 to 1000
 * @details A cleared hole gives 90 points, and a ball that is left gives 10.
 * The other 50 points are for few practice swings: each one costs 4.
 */
int RPGolSequenceOnepat::GetScore() const {
    int base = mClearNum * 90 + mBallNum * 10;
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

/**
 * @brief Shows the shot information with the balls
 * @details The last entry is the first ball. From there come the lost ones,
 * the ball for this putt and those that wait.
 */
void RPGolSequenceOnepat::ShowShotInfo() {
    RPGolLayoutManager::GetInstance()->Show(
        RPGolLayoutManager::ELayout_ShotInfo, true);

    RPGolLayoutArg* pArg = RPGolLayoutManager::GetInstance()->GetArg();
    pArg->mMode = RPGolLayoutArg::EMode_Onepat;
    pArg->mIsHideInfo = false;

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

/**
 * @brief Shows the result of the putt: "Nice in", or the distance to the pin
 * @details "Try again" goes with the distance as long as balls are left.
 */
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
    pArg->SetPinDistance(mDistance);
    pArg->mIsFeet = isOnGreen;
    pArg->mIsOutOfRange = false;
    pArg->mLie =
        isOnGreen ? RPGolLayoutArg::ELie_Green : RPGolLayoutArg::ELie_None;
    RPGolLayoutManager::GetInstance()->Show(
        RPGolLayoutManager::ELayout_LiePinTA, true);
}

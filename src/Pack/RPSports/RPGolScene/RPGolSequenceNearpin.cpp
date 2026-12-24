#include <Pack/RPSports/RPGolScene/RPGolSequenceNearpin.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPAudio/archive/rp_Gol_sound.h>
#include <Pack/RPSports/RPGolScene/RPGolBall.h>
#include <Pack/RPSports/RPGolScene/RPGolBallManager.h>
#include <Pack/RPSports/RPGolScene/RPGolCameraManager.h>
#include <Pack/RPSports/RPGolScene/RPGolCameraMap.h>
#include <Pack/RPSports/RPGolScene/RPGolClubManager.h>
#include <Pack/RPSports/RPGolScene/RPGolConfig.h>
#include <Pack/RPSports/RPGolScene/RPGolFieldManager.h>
#include <Pack/RPSports/RPGolScene/RPGolLayoutArg.h>
#include <Pack/RPSports/RPGolScene/RPGolLayoutManager.h>
#include <Pack/RPSports/RPGolScene/RPGolMain.h>
#include <Pack/RPSports/RPGolScene/RPGolPlayer.h>
#include <Pack/RPSports/RPGolScene/RPGolPlayerManager.h>
#include <Pack/RPSports/RPGolScene/RPGolSequenceManager.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsBaseScene.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsWipeText3D.h>
#include <Pack/RPSystem.h>

#include <nw4r/math.h>

// NOTE: The functions are written in reverse address order (-inline deferred).

static inline RPGolSequenceNearpin* GetSequence() {
    return RPGolSequenceManager::GetInstance()->GetNearpin();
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

//! Special values of the distances
static const f32 DISTANCE_CUP_IN = -9999.0f;
static const f32 DISTANCE_NONE = -99999.0f;    // Not played
static const f32 DISTANCE_OFF_GREEN = 9999.0f;

/**
 * @brief Gets the distance that counts for a shot
 */
static inline f32 GetDistance(f32 dist) {
    if (DISTANCE_NONE == dist) {
        return 0.0f;
    }
    if (DISTANCE_CUP_IN == dist) {
        return 0.0f;
    }
    if (DISTANCE_OFF_GREEN == dist) {
        // 100 feet or 30 meters
        return RP_GET_INSTANCE(RPSysProjectLocal)->getRegion() ==
                       RPSysProjectLocal::ERegion_NTSC_U
                   ? 0.3048f * 1000.0f
                   : 300.0f;
    }
    if (dist < 1.0f) {
        return 1.0f;
    }
    return dist;
}

static inline f32 Scale(f32 x, f32 s) {
    return s * x;
}

/**
 * @brief Gets the icon of the ball for a shot
 */
static inline int GetBallIcon(f32 dist) {
    if (DISTANCE_NONE == dist) {
        return RPGolLayoutArg::EBall_None;
    }
    if (DISTANCE_OFF_GREEN == dist) {
        return RPGolLayoutArg::EBall_Miss;
    }
    if (DISTANCE_CUP_IN == dist) {
        return RPGolLayoutArg::EBall_Best;
    }
    return RPGolLayoutArg::EBall_Hit;
}

/**
 * @brief Moves the player to the next shot
 */
static inline void SetupHole() {
    RPGolSequenceNearpin* pSequence = GetSequence();
    RPGolBall* pBall = GetBall();
    if (pBall->IsMoving()) {
        pBall->Stop();
    }

    RPGolConfig::GetInstance()->SelectPinTee(
        pSequence->mPins[pSequence->mShotIndex],
        pSequence->mTees[pSequence->mShotIndex]);
    RPGolFieldManager::GetInstance()->SetupTraining();
    GetPlayer()->SetupTee(FALSE, FALSE);
    RPGolMain::GetInstance()->SetupShot(FALSE);
}

/**
 * @brief Selects the places of the pin and the tee for all shots
 */
static inline void SelectHoles() {
    RPGolSequenceNearpin* pSequence = GetSequence();
    RPGolConfig* pConfig = RPGolConfig::GetInstance();
    for (int i = 0; i < RPGolSequenceNearpin::SHOT_NUM; i++) {
        pConfig->GetRandomPinTee(i + 1, &pSequence->mPins[i],
                                 &pSequence->mTees[i]);
    }
}

void RPGolSequenceNearpin::Start::Calc() {
    BeginStep();

    if (Step() && NextStep()) {
        SelectHoles();

        RPGolSequenceNearpin* pSequence = GetSequence();
        for (int i = 0; i < SHOT_NUM; i++) {
            pSequence->mDistances[i] = DISTANCE_NONE;
        }
        pSequence->mShotIndex = 0;
        pSequence->unkD0 = 0;
        pSequence->mTotal = 0;

        SetupHole();
    }

    switch (RPGolConfig::GetInstance()->GetMode()) {
    case RPGolConfig::EMode_TrainingNearpin:
        RPGolSequenceManager::SetNext(&GetSequence()->mIntro);
        break;
    case RPGolConfig::EMode_PhysicalNearpin:
        RPGolSequenceManager::SetNext(&GetSequence()->mFitnessStart);
        break;
    }
}

void RPGolSequenceNearpin::Intro::Calc() {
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

void RPGolSequenceNearpin::FitnessStart::Calc() {
    BeginStep();
    RPGolSequenceManager::SetNext(&GetSequence()->mGameStart);
}

void RPGolSequenceNearpin::GameStart::Calc() {
    BeginStep();

    if (StepFrame(10, false)) {
        return;
    }

    if (Step() && NextStep()) {
        StartGameStart(BGM_Training_Nearpin);
    }
    if (StepWhile(!IsGameStartEnd(), false)) {
        return;
    }

    RPGolSequenceManager::SetNext(&GetSequence()->mShot);
}

void RPGolSequenceNearpin::NextShot::Calc() {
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
        SetupHole();
        RPSndAudioMgr::GetInstance()->startStreamOnce(BGM_Training_Nearpin);
    }
    if (StepWhile(!IsWipeEnd(), false)) {
        return;
    }

    if (Step() && NextStep()) {
        RPGolLayoutManager* pLayout = RPGolLayoutManager::GetInstance();
        pLayout->GetArg()->mStartPoint = GetSequence()->mShotIndex + 1;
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
 * @brief Shows the shot layout with the results so far
 */
static inline void ShowShotInfo() {
    RPGolSequenceNearpin* pSequence = GetSequence();
    RPGolLayoutManager::GetInstance()->Show(
        RPGolLayoutManager::ELayout_ShotInfo, true);

    RPGolLayoutArg* pArg = RPGolLayoutManager::GetInstance()->GetArg();
    pArg->mMode = 1;
    pArg->mIsHideInfo = false;
    pArg->mTrainingTotal = pSequence->GetTotal(FALSE);

    for (int i = 0; i < RPGolSequenceNearpin::SHOT_NUM; i++) {
        pArg->mBalls[i] = GetBallIcon(pSequence->mDistances[i]);
    }
}

void RPGolSequenceNearpin::Shot::Calc() {
    BeginStep();

    if (Step() && NextStep()) {
        RPGolSequenceManager::StartGuide(GetSequence()->mShotIndex == 0);
        RPGolFieldManager::GetInstance()->SetWind(0, 0);
        ShowShotInfo();

        RPGolFieldManager::GetInstance()->SetWindVisible(true);
        RPGolFieldManager::GetInstance()->SetMapVisible(true);
        RPGolCameraManager::GetMap()->StartZoom();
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

static inline f32 Dist(const RPGolVec3& rA, const RPGolVec3& rB) {
    RPGolVec2 diff(rA.x - rB.x, rA.z - rB.z);
    return nw4r::math::FSqrt(diff.LenSq());
}

static inline f32 GetPinDist(const RPGolBall* pBall) {
    return Dist(pBall->GetPos(), RPGolFieldManager::GetInstance()->GetPinPos());
}

/**
 * @brief Calculates the distance of the last shot
 */
static inline void CalcDistance() {
    RPGolSequenceNearpin* pSequence = GetSequence();
    RPGolBall* pBall = GetBall();

    if (pBall->IsInCup()) {
        pSequence->mDistances[pSequence->mShotIndex] = DISTANCE_CUP_IN;
    } else if (!pBall->IsOnGreen()) {
        pSequence->mDistances[pSequence->mShotIndex] = DISTANCE_OFF_GREEN;
    } else {
        f32 dist = GetPinDist(GetBall());
        if (RP_GET_INSTANCE(RPSysProjectLocal)->getRegion() !=
            RPSysProjectLocal::ERegion_NTSC_U) {
            dist = static_cast<int>(dist);
        }
        pSequence->mDistances[pSequence->mShotIndex] = dist;
    }
}

void RPGolSequenceNearpin::Result::Calc() {
    BeginStep();

    if (Step() && NextStep()) {
        CalcDistance();
    }

    bool isCupIn = DISTANCE_CUP_IN ==
                   GetSequence()->mDistances[GetSequence()->mShotIndex];
    if (StepFrame(45, isCupIn)) {
        return;
    }

    if (Step() && NextStep()) {
        GetSequence()->ShowResult();
        GetSequence()->PlayResultSe();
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
                    RPSportsText3D::EType_ChipIn) ||
                !RPSportsBaseScene::GetInstance()->GetWipeText3D()->IsTextEnd(
                    RPSportsText3D::EType_NiceOn),
            false)) {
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

/**
 * @brief Gets the score of the training, up to 1000
 */
static inline int GetScore() {
    int base = 900 - static_cast<int>(3.0f * GetSequence()->GetTotal(FALSE));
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

void RPGolSequenceNearpin::End::Calc() {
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
        int score = GetScore();
        EndTraining(score, static_cast<int>(GetSequence()->GetTotal(TRUE)), 0);
    }
}

void RPGolSequenceNearpin::PlayResultSe() {
    f32 dist = mDistances[mShotIndex];

    if (DISTANCE_OFF_GREEN == dist) {
        RPSndAudioMgr::GetInstance()->startSystemSe(
            SE_TR_Training_NearPin_Miss);
    } else if (DISTANCE_CUP_IN == dist) {
        if (RPGolClubManager::GetInstance()->GetClubType() ==
            RPGolClubManager::EClub_PT) {
            RPSndAudioMgr::GetInstance()->startSystemSe(VOICE_TR_NiceIn);
        } else {
            RPSndAudioMgr::GetInstance()->startSystemSe(VOICE_TR_ChipIn);
        }
    } else if (dist < 30.0f) {
        RPSndAudioMgr::GetInstance()->startSystemSe(VOICE_TR_NiceApproach);
    } else {
        RPSndAudioMgr::GetInstance()->startSystemSe(VOICE_TR_NiceOn);
    }
}

/**
 * @brief Converts centimeters to tenths of a foot
 */
static inline int ToFeet10(int cm) {
    f32 feet = 3.2808f * (cm / 100.0f);
    return static_cast<int>(100.0f * feet + 5.0f) / 10;
}

f32 RPGolSequenceNearpin::GetTotal(BOOL cm) const {
    f32 total = 0.0f;

    if (RP_GET_INSTANCE(RPSysProjectLocal)->getRegion() ==
        RPSysProjectLocal::ERegion_NTSC_U) {
        total = 0.3048f * mTotal / 10.0f;
        if (cm) {
            // Find the lowest value that gives the same length in feet
            int value = static_cast<int>(100.0f * total) + 1;
            int feet;
            do {
                value--;
                feet = ToFeet10(value);
            } while (feet == mTotal);
            value++;
            if (value < 0) {
                value = 0;
            }
            total = value;
        }
    } else {
        for (int i = 0; i < SHOT_NUM; i++) {
            total += Scale(GetDistance(mDistances[i]), 0.1f);
        }
        if (cm) {
            total *= 100.0f;
        }
    }

    return total;
}

void RPGolSequenceNearpin::ShowResult() {
    f32 dist = mDistances[mShotIndex];

    if (DISTANCE_CUP_IN == dist) {
        if (RPGolClubManager::GetInstance()->GetClubType() ==
            RPGolClubManager::EClub_PT) {
            RPSportsBaseScene::GetInstance()->GetWipeText3D()->StartText(
                0, RPSportsText3D::EType_NiceIn, false, 0.0f, 0.0f);
            RPSndAudioMgr::GetInstance()->startSystemSe(
                SE_TR_Training_OnePat_NiceIn);
        } else {
            RPSportsBaseScene::GetInstance()->GetWipeText3D()->StartText(
                0, RPSportsText3D::EType_ChipIn, false, 0.0f, 0.0f);
            RPSndAudioMgr::GetInstance()->startSystemSe(
                SE_TR_Training_NearPin_ChipIn);
        }
        return;
    }

    bool isOnGreen = GetBall()->IsOnGreen();
    RPGolLayoutArg* pArg = RPGolLayoutManager::GetInstance()->GetArg();
    mTotal += pArg->SetPinDistance(GetDistance(mDistances[mShotIndex]));
    pArg->mIsFeet = isOnGreen;
    pArg->mIsOutOfRange = !isOnGreen;
    pArg->mIsTryAgain = false;
    pArg->mLie =
        isOnGreen ? RPGolLayoutArg::ELie_Green : RPGolLayoutArg::ELie_None;
    RPGolLayoutManager::GetInstance()->Show(
        RPGolLayoutManager::ELayout_LiePinTA, true);

    if (DISTANCE_OFF_GREEN != dist) {
        RPSportsBaseScene::GetInstance()->GetWipeText3D()->StartText(
            0, RPSportsText3D::EType_NiceOn, false, 0.0f, 0.0f);
        RPSndAudioMgr::GetInstance()->startSystemSe(
            SE_TR_Training_NearPin_NiceOn);
    }
}

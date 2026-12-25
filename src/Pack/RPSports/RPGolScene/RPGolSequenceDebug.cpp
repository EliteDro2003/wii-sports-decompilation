#include <Pack/RPSports/RPGolScene/RPGolSequenceDebug.h>

#include <Pack/RPSports/RPGolScene/RPGolBall.h>
#include <Pack/RPSports/RPGolScene/RPGolBallManager.h>
#include <Pack/RPSports/RPGolScene/RPGolCameraManager.h>
#include <Pack/RPSports/RPGolScene/RPGolCameraMap.h>
#include <Pack/RPSports/RPGolScene/RPGolClub.h>
#include <Pack/RPSports/RPGolScene/RPGolClubManager.h>
#include <Pack/RPSports/RPGolScene/RPGolConfig.h>
#include <Pack/RPSports/RPGolScene/RPGolFieldManager.h>
#include <Pack/RPSports/RPGolScene/RPGolLayoutArg.h>
#include <Pack/RPSports/RPGolScene/RPGolLayoutManager.h>
#include <Pack/RPSports/RPGolScene/RPGolMain.h>
#include <Pack/RPSports/RPGolScene/RPGolPlayer.h>
#include <Pack/RPSports/RPGolScene/RPGolPlayerManager.h>
#include <Pack/RPSports/RPGolScene/RPGolSequenceManager.h>
#include <Pack/RPSports/RPGolScene/RPGolString.h>

#include <nw4r/math.h>

// NOTE: The functions are written in reverse address order (-inline deferred).

//! Yards in one unit of the course, which is 10 cm
static const f32 UNIT_TO_YARD = 0.1093613f;

//! Frames until the shot ends for a ball out of bounds or in a valley
static const int LOST_FRAME = 120;
//! Frames until the shot ends for a ball in the water
static const int WATER_FRAME = 90;

static inline RPGolSequenceDebug* GetSequence() {
    return RPGolSequenceManager::GetInstance()->GetDebug();
}

static inline f32 GetDistance(const RPGolVec3& rA, const RPGolVec3& rB) {
    return nw4r::math::FSqrt(nw4r::math::VEC3DistSq(&rA, &rB));
}

static inline f32 Round(f32 x) {
    if (x >= 0.0f) {
        x += 0.5f;
    } else {
        x -= 0.5f;
    }
    return x;
}

/**
 * @brief Converts a distance to yards, rounded to the nearest
 */
static inline s16 ToYard(f32 dist) {
    f32 yard = UNIT_TO_YARD * dist;
    return nw4r::math::F32ToS16(Round(yard));
}

/**
 * @brief Sets up the shot and writes the name of the course for a moment
 */
void RPGolSequenceDebug::Start::Calc() {
    BeginStep();

    if (Step() && NextStep()) {
        RPGolMain::GetInstance()->SetupShot(FALSE);
    }

    if (IsStep()) {
        // "Course %s"
        RPGolString::GetInstance()->FormatFixed(0, "コース %s",
                                                RPGolConfig::GetCourseName());
    }

    if (StepFrame(60, false)) {
        return;
    }
    if (StepFrame(30, false)) {
        return;
    }

    RPGolSequenceManager::SetNext(&GetSequence()->mShot);
}

/**
 * @brief Lets the player shoot and waits until the ball stops
 *
 * A ball that left the course goes to Retry, any other to CupIn or Distance.
 */
void RPGolSequenceDebug::Shot::Calc() {
    BeginStep();

    if (Step()) {
        NextStep();
    }

    RPGolBall* pBall = RPGolBallManager::GetInstance()->GetCurrentBall();
    RPGolPlayer* pPlayer =
        RPGolPlayerManager::GetInstance()->GetCurrentPlayer();

    if (StepFrame(30, false)) {
        return;
    }

    IsStep();
    if (StepFrame(120, false)) {
        return;
    }

    // Show the layout and enable the shot
    if (Step() && NextStep()) {
        RPGolLayoutManager::GetInstance()->Show(
            RPGolLayoutManager::ELayout_ShotInfo, true);

        RPGolLayoutArg* pArg = RPGolLayoutManager::GetInstance()->GetArg();
        pArg->mMode = RPGolLayoutArg::EMode_Stroke;
        pArg->mIsHideInfo = false;
        pArg->mSide = 1;

        RPGolFieldManager::GetInstance()->SetWindVisible(true);
        RPGolFieldManager::GetInstance()->SetMapVisible(true);
        RPGolCameraManager::GetMap()->StartZoom();
        RPGolPlayerManager::GetInstance()->ShowGauge();
        RPGolPlayerManager::GetInstance()->EnableShot();
        RPGolPlayerManager::GetInstance()->EnableShot();
    }

    // Wait for the shot. The two distances are not used.
    if (IsStep()) {
        ToYard(pPlayer->GetPinDistance());
        RPGolClubManager::GetInstance()->GetClub()->GetMaxDistance();
        RPGolPlayerManager::GetInstance()->UpdateLayout();
    }

    if (StepWhile(!pBall->IsMoving(), false)) {
        return;
    }

    // Wait for the ball. The wait is limited for one that left the course.
    bool moving = pBall->IsMoving();
    if (IsStep()) {
        if (pBall->mState == RPGolBall::EState_OB &&
            pBall->mStateCount / RPGolBall::STEP_NUM > LOST_FRAME) {
            moving = false;
        }
        if (pBall->mState == RPGolBall::EState_Valley &&
            pBall->mStateCount / RPGolBall::STEP_NUM > LOST_FRAME) {
            moving = false;
        }
        if (pBall->mState == RPGolBall::EState_Water &&
            pBall->mStateCount / RPGolBall::STEP_NUM > WATER_FRAME) {
            moving = false;
        }
    }
    if (StepWhile(moving, false)) {
        return;
    }

    // Select the next phase
    if (Step() && NextStep()) {
        RPGolLayoutManager::GetInstance()->Show(
            RPGolLayoutManager::ELayout_ShotInfo, false);
        pPlayer->SetResult(FALSE, FALSE);
    }

    if (Step() && NextStep()) {
        if (pBall->mState != RPGolBall::EState_Normal) {
            RPGolSequenceManager::SetNext(&GetSequence()->mRetry);
        } else if (pPlayer->mResult == RPGolPlayer::EResult_CupIn) {
            RPGolSequenceManager::SetNext(&GetSequence()->mCupIn);
        } else {
            RPGolSequenceManager::SetNext(&GetSequence()->mDistance);
        }
    }
}

/**
 * @brief Writes the length of the shot, and sets up the next one
 */
void RPGolSequenceDebug::CupIn::Calc() {
    BeginStep();

    RPGolBall* pBall = RPGolBallManager::GetInstance()->GetCurrentBall();
    RPGolPlayer* pPlayer =
        RPGolPlayerManager::GetInstance()->GetCurrentPlayer();

    if (IsStep()) {
        s16 yard = ToYard(GetDistance(pPlayer->mBallPos, pBall->GetPos()));
        // "%d yards, in the cup!"
        RPGolString::GetInstance()->FormatFixed(
            0, "%dヤード カップイン！", yard);
    }

    if (StepFrame(120, false)) {
        return;
    }

    if (Step() && NextStep()) {
        RPGolMain::GetInstance()->SetupShot(FALSE);
    }

    RPGolSequenceManager::SetNext(&GetSequence()->mShot);
}

/**
 * @brief Writes the length of the shot and the distance to the pin, and sets up
 * the next shot
 */
void RPGolSequenceDebug::Distance::Calc() {
    BeginStep();

    if (StepFrame(15, false)) {
        return;
    }

    RPGolBall* pBall = RPGolBallManager::GetInstance()->GetCurrentBall();
    RPGolPlayer* pPlayer =
        RPGolPlayerManager::GetInstance()->GetCurrentPlayer();

    if (IsStep()) {
        s16 yard = ToYard(GetDistance(pPlayer->mBallPos, pBall->GetPos()));
        // "Distance %d yards"
        RPGolString::GetInstance()->FormatFixed(0, "飛距離%dヤード", yard);
    }

    if (StepFrame(120, false)) {
        return;
    }

    if (!RPGolConfig::GetInstance()->IsTarget()) {
        if (IsStep()) {
            const RPGolVec3& rPos = pBall->GetPos();
            const RPGolVec3& rPin =
                RPGolFieldManager::GetInstance()->GetPinPos();
            s16 yard = ToYard(GetDistance(rPos, rPin));
            // "%d yards left"
            RPGolString::GetInstance()->FormatFixed(0, "残り%dヤード", yard);
        }

        if (StepFrame(120, false)) {
            return;
        }
    }

    if (Step() && NextStep()) {
        RPGolMain::GetInstance()->SetupShot(FALSE);
    }

    RPGolSequenceManager::SetNext(&GetSequence()->mShot);
}

/**
 * @brief Stops the ball and sets up the next shot
 */
void RPGolSequenceDebug::Retry::Calc() {
    BeginStep();

    RPGolBall* pBall = RPGolBallManager::GetInstance()->GetCurrentBall();

    if (Step() && NextStep()) {
        if (pBall->IsMoving()) {
            pBall->Stop();
        }
        RPGolMain::GetInstance()->SetupShot(FALSE);
    }

    RPGolSequenceManager::SetNext(&GetSequence()->mShot);
}

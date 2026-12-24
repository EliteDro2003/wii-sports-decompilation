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
    f32 yard = 0.1093613f * dist;
    return nw4r::math::F32ToS16(Round(yard));
}

void RPGolSequenceDebug::Start::Calc() {
    BeginStep();

    if (Step() && NextStep()) {
        RPGolMain::GetInstance()->SetupShot(FALSE);
    }

    if (IsStep()) {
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

    if (Step() && NextStep()) {
        RPGolLayoutManager::GetInstance()->Show(
            RPGolLayoutManager::ELayout_ShotInfo, true);

        RPGolLayoutArg* pArg = RPGolLayoutManager::GetInstance()->GetArg();
        pArg->mMode = RPGolLayoutArg::EMode_HoleInfo;
        pArg->mIsHideMap = false;
        pArg->mSide = 1;

        RPGolFieldManager::GetInstance()->SetWindVisible(true);
        RPGolFieldManager::GetInstance()->SetMapVisible(true);
        RPGolCameraManager::GetMap()->StartZoom();
        RPGolPlayerManager::GetInstance()->ShowGauge();
        RPGolPlayerManager::GetInstance()->EnableShot();
        RPGolPlayerManager::GetInstance()->EnableShot();
    }

    if (IsStep()) {
        ToYard(pPlayer->GetPinDistance());
        RPGolClubManager::GetInstance()->GetClub()->GetMaxDistance();
        RPGolPlayerManager::GetInstance()->UpdateLayout();
    }

    if (StepWhile(!pBall->IsMoving(), false)) {
        return;
    }

    bool moving = pBall->IsMoving();
    if (IsStep()) {
        if (pBall->mState == RPGolBall::EState_OB &&
            pBall->mStateCount / RPGolBall::STEP_NUM > 120) {
            moving = false;
        }
        if (pBall->mState == RPGolBall::EState_Valley &&
            pBall->mStateCount / RPGolBall::STEP_NUM > 120) {
            moving = false;
        }
        if (pBall->mState == RPGolBall::EState_Water &&
            pBall->mStateCount / RPGolBall::STEP_NUM > 90) {
            moving = false;
        }
    }
    if (StepWhile(moving, false)) {
        return;
    }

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

void RPGolSequenceDebug::CupIn::Calc() {
    BeginStep();

    RPGolBall* pBall = RPGolBallManager::GetInstance()->GetCurrentBall();
    RPGolPlayer* pPlayer =
        RPGolPlayerManager::GetInstance()->GetCurrentPlayer();

    if (IsStep()) {
        s16 yard = ToYard(GetDistance(pPlayer->mBallPos, pBall->GetPos()));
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

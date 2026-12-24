#include <Pack/RPSports/RPGolScene/RPGolBallManager.h>

#include <Pack/RPSports/RPGolScene/RPGolCameraBase.h>
#include <Pack/RPSports/RPGolScene/RPGolCameraManager.h>
#include <Pack/RPSports/RPGolScene/RPGolFieldManager.h>
#include <Pack/RPSports/RPGolScene/RPGolPlayerManager.h>

RPGolBallManager* RPGolBallManager::spInstance;

/**
 * @brief Raises a maximum to a value
 *
 * @return Whether the value is a new maximum
 */
static inline BOOL UpdateMax(f32* pMax, f32 value) {
    if (value > *pMax) {
        *pMax = value;
        return TRUE;
    }
    return FALSE;
}

void RPGolBallManager::CreateInstance() {
    spInstance = new RPGolBallManager();
}

void RPGolBallManager::DestroyInstance() {
    delete spInstance;
    spInstance = NULL;
}

RPGolBallManager::RPGolBallManager() {
    RPGolBall::InitTables();
    RPGolBall::CreateSimBalls();
    mpBalloons = new RPGolBalloon[4];
}

RPGolBallManager::~RPGolBallManager() {}

/**
 * @brief Loads all four balls, and the balloons of the players that take part
 */
void RPGolBallManager::LoadResource() {
    for (int i = 0; i < 4; i++) {
        mBalls[i].LoadResource(i);
    }
    for (int i = 0; i < RPGolPlayerManager::GetInstance()->GetPlayerNum();
         i++) {
        mpBalloons[i].LoadResource(i);
    }
}

/**
 * @brief Puts all balls on the tee
 */
void RPGolBallManager::Reset() {
    for (int i = 0; i < 4; i++) {
        mBalls[i].Reset();
    }
    mpCurrentBall = mBalls;
}

/**
 * @brief Prepares the ball of the current player, and shows the balloons for
 * three seconds
 */
void RPGolBallManager::SetupShot() {
    for (int i = 0; i < 4; i++) {
        mBalls[i].HideTee();
    }

    mpCurrentBall =
        &mBalls[RPGolPlayerManager::GetInstance()->GetCurrentIndex()];
    mpCurrentBall->SetupShot();

    for (int i = 0; i < 4; i++) {
        mpBalloons[i].Show();
        mpBalloons[i].FadeOut(FALSE);
    }
}

/**
 * @brief Updates the models of the balls and the balloons
 * @details This also runs while the game is stopped. The current player gets no
 * balloon.
 */
void RPGolBallManager::CalcModel() {
    int num = RPGolPlayerManager::GetInstance()->GetPlayerNum();
    const RPGolVec3& rCamera =
        RPGolCameraManager::GetInstance()->GetCurrent()->GetPos();

    int orders[4];
    f32 dists[4];
    for (int i = 0; i < num; i++) {
        dists[i] =
            nw4r::math::VEC3DistSq(&rCamera, &mpBalloons[i].GetPos());
    }

    // Sort the balloons, the farthest one first
    for (int i = 0; i < num; i++) {
        f32 max = -1.0f;
        int idx = -1;
        for (int j = 0; j < num; j++) {
            f32 dist = dists[j];
            if (dist != -1.0f && UpdateMax(&max, dist)) {
                idx = j;
            }
        }
        orders[idx] = i;
        dists[idx] = -1.0f;
    }

    for (int i = 0; i < num; i++) {
        if (RPGolPlayerManager::GetInstance()->IsBallVisible(i)) {
            mBalls[i].CalcModel(
                i != RPGolPlayerManager::GetInstance()->GetCurrentIndex() &&
                mBalls[i].IsOnGreen());
            if (i != RPGolPlayerManager::GetInstance()->GetCurrentIndex()) {
                mpBalloons[i].SetDrawOrder(orders[i]);
                RPGolBall& rBall = mBalls[i];
                mpBalloons[i].CalcModel(&rBall);
            }
        }
    }
}

/**
 * @brief Moves the current ball by one of the four steps of a frame
 * @details While the swing still changes the shot, Calc moves the ball instead.
 */
void RPGolBallManager::SubCalc(BOOL /* last */) {
    if (mpCurrentBall->mIsMoving && mpCurrentBall->mpSwing == NULL) {
        mpCurrentBall->Step(FALSE);
    }
}

/**
 * @brief Updates the shot, the sound and the effects once in each frame
 */
void RPGolBallManager::Calc() {
    if (mpCurrentBall->mIsMoving) {
        if (mpCurrentBall->mpSwing != NULL) {
            mpCurrentBall->CalcSwing();
        } else {
            mpCurrentBall->CalcPredict();
        }
    } else if (!mpCurrentBall->mIsReady && mpCurrentBall->mIsOnTarget) {
        mpCurrentBall->FollowTarget();
    }

    mpCurrentBall->CalcSound();
    mpCurrentBall->CalcEffect();

    // A camera that does not follow the ball keeps the balloons visible. Only
    // those of balls on the green fade out once the ball is within 100 units of
    // the pin
    if (!RPGolCameraManager::IsFollowing()) {
        BOOL near =
            nw4r::math::VEC3DistSq(
                &mpCurrentBall->GetPos(),
                &RPGolFieldManager::GetInstance()->GetPinPos()) < 10000.0f;
        for (int i = 0; i < 4; i++) {
            mpBalloons[i].FadeOut(mBalls[i].IsOnGreen() && near);
        }
    }
}

/**
 * @brief Draws the shadows of the balls that no marker replaces
 */
void RPGolBallManager::DrawShadow() {
    int num = RPGolPlayerManager::GetInstance()->GetPlayerNum();
    for (int i = 0; i < num; i++) {
        if (RPGolPlayerManager::GetInstance()->IsBallVisible(i)) {
            BOOL marker =
                i != RPGolPlayerManager::GetInstance()->GetCurrentIndex() &&
                mBalls[i].IsOnGreen();
            if (!marker) {
                mBalls[i].DrawShadow();
            }
        }
    }
}

/**
 * @brief Shows the balloons for three more seconds
 * @details Those that RPGolBalloon::FadeOut(TRUE) has hidden stay hidden.
 */
void RPGolBallManager::KeepBalloons() {
    for (int i = 0; i < 4; i++) {
        mpBalloons[i].FadeOut(FALSE);
    }
}

/**
 * @brief Updates which balloons are turned around, after a camera change
 */
void RPGolBallManager::UpdateBalloonSides() {
    for (int i = 0; i < 4; i++) {
        mpBalloons[i].UpdateSide();
    }
}

#include <Pack/RPSports/RPGolScene/RPGolCameraZoom.h>

#include <Pack/RPGraphics/RPGrpCamera.h>
#include <Pack/RPGraphics/RPGrpScreen.h>
#include <Pack/RPSports/RPGolScene/RPGolBallManager.h>
#include <Pack/RPSports/RPGolScene/RPGolDrawManager.h>
#include <Pack/RPSports/RPGolScene/RPGolMathTrig.h>
#include <Pack/RPSports/RPGolScene/RPGolPlayerManager.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlMtx.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlVec.h>
#include <Pack/RPSports/RPGolScene/RPGolViewClipper.h>

// Clamps a value
extern "C" f32 RPGolTreeClamp(f32 x, f32 min, f32 max);

//! Widest camera angle (degrees)
static f32 sMaxFovy = RPGolCameraBase::DEFAULT_FOVY;

static inline f32 Max(f32 x, f32 min) {
    return x < min ? min : x;
}
static inline f32 Min(f32 x, f32 max) {
    return x > max ? max : x;
}

static inline void LerpTo(f32& rX, f32 target, f32 t) {
    rX = rX + t * (target - rX);
}

/**
 * @brief Moves a point along a direction
 */
static inline void Move(RPGolVec3* pOut, const RPGolVec3& rPos,
                        const RPGolVec3& rDir, f32 dist) {
    f32 x = rPos.x;
    f32 y = rPos.y;
    f32 z = rPos.z;
    pOut->x = x + rDir.x * dist;
    pOut->y = y + rDir.y * dist;
    pOut->z = z + rDir.z * dist;
}

/**
 * @brief Moves a value towards another one
 */
static inline void Approach(f32& rX, f32 target, f32 step) {
    if (target > rX) {
        rX = Min(rX + step, target);
    } else {
        rX = Max(rX - step, target);
    }
}

RPGolCameraZoom::~RPGolCameraZoom() {}

RPGolCameraZoom::RPGolCameraZoom() {
    mType = EType_Zoom;
    mpViewClipper = new RPGolViewClipper();
}

/**
 * @brief Starts from the view of the shot camera
 * @details The camera will sink by 8 units, or by 18 units on the green.
 */
void RPGolCameraZoom::StartFrom(const RPGolCameraBase* pCamera) {
    RPGolCameraBase::StartFrom(pCamera);

    mTurnRate = 0.0f;
    mHeight = mpPos->y;
    mEndHeight =
        mpPos->y +
        (RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->IsOnGreen()
             ? -18.0f
             : -8.0f);
    mHeightSpeed = 0.0f;
    mTarget = RPGolBallManager::GetInstance()->GetCurrentBall()->GetPos();
}

/**
 * @brief Sinks, turns to the ball and zooms in
 * @details The camera looks ahead of the ball: at the place where it would be
 * in one second, or when it lands, if it kept its velocity.
 */
void RPGolCameraZoom::Calc() {
    const RPGolBall* pBall = RPGolBallManager::GetInstance()->GetCurrentBall();
    bool isGreen =
        RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->IsOnGreen();

    // How far the highest point of the shot is above the screen
    mpViewClipper->SetFrustum(RPGolDrawManager::GetInstance()->GetMainScreen(),
                              0.95f);
    f32 topDist = mpViewClipper->GetTopDistance(
        mpCamera->GetViewMtx(), pBall->mHighestPos, RPGolBall::GetRadius());

    // Sink slowly
    if (pBall->mIsMoving) {
        Approach(mHeightSpeed, 0.05f, 0.002f);
        Approach(mHeight, mEndHeight, mHeightSpeed);
    }
    LerpTo(mpPos->y, mHeight, isGreen ? 0.01f : 0.06f);

    if (pBall->mState == RPGolBall::EState_Normal) {
        // Frames to look ahead
        int frame =
            (pBall->mLandFrame >= 0 ? pBall->mLandFrame : pBall->mSimFrame) -
            pBall->mFrame;
        f32 time = frame < 60 ? frame : 60;

        RPGolVec3 target = pBall->GetPos();
        if (time > 0.0f) {
            Move(&target, target, pBall->mVelocity * RPGolBall::STEP_NUM, time);
        }

        // On the green, do not follow the height of a ball that bounces or
        // falls into the cup
        if (isGreen) {
            if (!pBall->IsFlying() && !pBall->IsInCup()) {
                mTarget = target;
            } else {
                mTarget.x = target.x;
                mTarget.z = target.z;
            }
        } else {
            mTarget = target;
        }
    }

    // Look above the ball on the green
    RPGolVec3 dir = *mpPos - mTarget;
    if (isGreen) {
        dir.y -= 10.0f;
    }

    // Turn faster and faster, above all when the shot goes above the screen
    f32 dist = RPGolUtlVec::Normalize(dir, &dir);
    if (dist > 0.0f) {
        mTurnRate = Min(mTurnRate + (topDist > 0.0f ? 0.002f : 0.0002f), 0.03f);
        nw4r::math::VEC3Lerp(&dir, &mpDir->z, &dir, mTurnRate);
        if (RPGolUtlVec::Normalize(dir, &mpDir->z) > 0.0f) {
            RPGolUtlMtx::MakeFromZ(mpDir);
        }
    }

    // Zoom in on a ball that is far away. A view that tilts up or down, or a
    // fast ball, needs a wider angle.
    if (dist > 0.0f) {
        f32 rate = RPGolMathTrig::Bias(0.0001f, mpDir->y.y);
        f32 fovy = sMaxFovy * (isGreen ? 20.0f : 40.0f) / (dist * rate);
        f32 speed = pBall->mSpeed;
        fovy += speed * 10.0f;
        fovy = RPGolTreeClamp(fovy, 35.0f, sMaxFovy);
        LerpTo(mView.fovy, fovy, isGreen ? 0.01f : 0.02f);
    }
}

/**
 * @brief Gets the depth of the landing point, or of the simulated ball before
 * that point is known
 */
f32 RPGolCameraZoom::GetBallScaleDepth(const RPGolBall* pBall) {
    return GetDepth(pBall->mLandFrame >= 0 ? pBall->mLandPos : pBall->mSimPos);
}

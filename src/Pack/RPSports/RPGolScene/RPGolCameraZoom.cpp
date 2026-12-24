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

// TODO: the unit that owns this is not decompiled yet
extern "C" f32 fn_8029683C(f32 x, f32 min, f32 max); // clamp

static f32 sFovy = RPGolCameraBase::DEFAULT_FOVY;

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

void RPGolCameraZoom::Calc() {
    const RPGolBall* pBall = RPGolBallManager::GetInstance()->GetCurrentBall();
    bool isGreen =
        RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->IsOnGreen();

    mpViewClipper->SetFrustum(RPGolDrawManager::GetInstance()->GetMainScreen(),
                              0.95f);
    f32 topDist = mpViewClipper->TestPlane1(
        mpCamera->GetViewMtx(), pBall->mHighestPos, RPGolBall::GetRadius());

    if (pBall->mIsMoving) {
        Approach(mHeightSpeed, 0.05f, 0.002f);
        Approach(mHeight, mEndHeight, mHeightSpeed);
    }
    LerpTo(mpPos->y, mHeight, isGreen ? 0.01f : 0.06f);

    if (pBall->mState == RPGolBall::EState_Normal) {
        // Look at the place where the ball is in a second
        int frame =
            (pBall->mLandFrame >= 0 ? pBall->mLandFrame : pBall->mSimFrame) -
            pBall->mFrame;
        f32 time = frame < 60 ? frame : 60;

        RPGolVec3 target = pBall->GetPos();
        if (time > 0.0f) {
            Move(&target, target, pBall->mVelocity * RPGolBall::STEP_NUM, time);
        }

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

    RPGolVec3 dir = *mpPos - mTarget;
    if (isGreen) {
        dir.y -= 10.0f;
    }

    f32 dist = RPGolUtlVec::Normalize(dir, &dir);
    if (dist > 0.0f) {
        mTurnRate = Min(mTurnRate + (topDist > 0.0f ? 0.002f : 0.0002f), 0.03f);
        nw4r::math::VEC3Lerp(&dir, &mpDir->z, &dir, mTurnRate);
        if (RPGolUtlVec::Normalize(dir, &mpDir->z) > 0.0f) {
            RPGolUtlMtx::MakeFromZ(mpDir);
        }
    }

    if (dist > 0.0f) {
        f32 rate = RPGolMathTrig::fn_802A3CF4(0.0001f, mpDir->y.y);
        f32 fovy = sFovy * (isGreen ? 20.0f : 40.0f) / (dist * rate);
        f32 speed = pBall->mSpeed;
        fovy += speed * 10.0f;
        fovy = fn_8029683C(fovy, 35.0f, sFovy);
        LerpTo(mView.fovy, fovy, isGreen ? 0.01f : 0.02f);
    }
}

f32 RPGolCameraZoom::GetBallScaleDepth(const RPGolBall* pBall) {
    return GetDepth(pBall->mLandFrame >= 0 ? pBall->mLandPos : pBall->mSimPos);
}

#include <Pack/RPSports/RPGolScene/RPGolCameraPursuit.h>

#include <Pack/RPGraphics/RPGrpCamera.h>
#include <Pack/RPSports/RPGolScene/RPGolBallManager.h>
#include <Pack/RPSports/RPGolScene/RPGolFieldManager.h>
#include <Pack/RPSports/RPGolScene/RPGolKColManager.h>
#include <Pack/RPSports/RPGolScene/RPGolMath.h>
#include <Pack/RPSports/RPGolScene/RPGolPlayerManager.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlInline.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlMtx.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlVec.h>

// Clamps a value
extern "C" f32 RPGolTreeClamp(f32 x, f32 min, f32 max);

//! Narrowest camera angle (degrees)
static const f32 FOVY_MIN = 18.0f;
//! Smallest height of the camera above the ground
static const f32 EYE_HEIGHT_MIN = 7.0f;

static inline f32 Abs(f32 x) {
    return x > 0.0f ? x : -x;
}
static inline f32 Min(f32 x, f32 max) {
    return x > max ? max : x;
}

/**
 * @brief Raises a value up to a limit
 */
static inline void AddTo(f32& rX, f32 step, f32 max) {
    rX = Min(rX + step, max);
}
static inline f32 Lerp(f32 from, f32 to, f32 t) {
    return from + t * (to - from);
}
static inline void LerpTo(RPGolVec3& rVec, const RPGolVec3& rTarget,
                          const RPGolVec3& rRate) {
    rVec.x += rRate.x * (rTarget.x - rVec.x);
    rVec.y += rRate.y * (rTarget.y - rVec.y);
    rVec.z += rRate.z * (rTarget.z - rVec.z);
}

// MATCH: Without this helper, the registers of the pin position are swapped
static inline const RPGolVec3& GetPinPos() {
    return RPGolFieldManager::GetInstance()->GetPinPos();
}

static inline f32 GetDistSqXZ(const RPGolVec3& rA, const RPGolVec3& rB) {
    return RPGolVec2(rA.x - rB.x, rA.z - rB.z).LenSq();
}
static inline f32 GetDistXZ(const RPGolVec3& rA, const RPGolVec3& rB) {
    return nw4r::math::FSqrt(RPGolVec2(rA.x - rB.x, rA.z - rB.z).LenSq());
}
static inline f32 GetLenSqXZ(const RPGolVec3& rVec) {
    return RPGolVec2(rVec.x, rVec.z).LenSq();
}
static inline f32 GetLenXZ(const RPGolVec3& rVec) {
    return nw4r::math::FSqrt(RPGolVec2(rVec.x, rVec.z).LenSq());
}
static inline bool IsWithinXZ(const RPGolVec3& rA, const RPGolVec3& rB,
                              f32 dist) {
    return GetDistSqXZ(rA, rB) < dist * dist;
}
static inline bool IsBeyondXZ(const RPGolVec3& rA, const RPGolVec3& rB,
                              f32 dist) {
    return GetDistSqXZ(rA, rB) > dist * dist;
}

static inline f32 GetViewDist(f32 y, f32 x, f32 lenSq) {
    y = Abs(y);
    x = Abs(x);
    f32 len = nw4r::math::FSqrt(lenSq);
    return len + (0.7f * x + 1.4f * y);
}
/**
 * @brief Gets a distance that is longer at the sides of the screen
 */
static inline f32 GetViewDist(const RPGolVec3& rVec, const RPGolDir& rDir) {
    return GetViewDist(RPGolUtlVec::Dot(rVec, rDir.y),
                       RPGolUtlVec::Dot(rVec, rDir.x), GetLenSqXZ(rVec));
}

static inline void Negate(RPGolVec3& rDst, const RPGolVec3& rSrc) {
    rDst.x = -rSrc.x;
    rDst.y = -rSrc.y;
    rDst.z = -rSrc.z;
}
static inline void Lerp(RPGolVec3* pDst, const RPGolVec3& rFrom,
                        const RPGolVec3& rTo, f32 t) {
    nw4r::math::VEC3Lerp(pDst, &rFrom, &rTo, t);
}

/**
 * @brief Gets the longest distance of the camera to its target
 */
static inline f32 GetMaxDist(f32 near, f32 far, f32 rate) {
    return RPGolUtlInline::MapClamp(near, far, 1.0f, 0.25f, rate);
}

RPGolCameraPursuit::~RPGolCameraPursuit() {}

RPGolCameraPursuit::RPGolCameraPursuit() {
    mType = EType_Pursuit;
}

/**
 * @brief Starts from the view of the shot camera
 * @details The first target is the point above the ball that the shot camera
 * looks at.
 */
void RPGolCameraPursuit::StartFrom(const RPGolCameraBase* pCamera) {
    RPGolCameraBase::StartFrom(pCamera);

    const RPGolVec3& rPinPos = RPGolFieldManager::GetInstance()->GetPinPos();
    const RPGolVec3& rStart =
        RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->mBallPos;

    mBallPos = RPGolBallManager::GetInstance()->GetCurrentBall()->GetPos();
    mFollowRate = 0.0f;
    mStartBallDist = GetDistXZ(mBallPos, *mpPos);
    mStartPinDist = GetDistXZ(mBallPos, rPinPos);

    f32 dirLen = GetLenXZ(mpDir->z);
    mStartEyeHeight = mpPos->y - rStart.y;
    f32 dist = GetDistXZ(rStart, *mpPos);
    mStartTargetHeight = mStartEyeHeight - mpDir->z.y * dist / dirLen;
    mStartFovy = mView.fovy;
    mFovySpeed = 0.0f;

    mEye = *mpPos;
    mEyeVel.Set(0.0f, 0.0f, 0.0f);
    mTarget = rStart;
    mTarget.y += mStartTargetHeight;
    mTargetVel.Set(0.0f, 0.0f, 0.0f);

    mIsApproach = true;
    mIsZoomOut = false;
    mIsCupSide = false;
    mEdgeRate = 0.0f;
    mMoveRate = 0.0f;
    mPinRate = 0.0f;
    mMoveSpeed = 0.0f;
    mPinSpeed = 0.0f;
}

/**
 * @brief Follows the ball
 */
void RPGolCameraPursuit::Calc() {
    const RPGolBall* pBall = RPGolBallManager::GetInstance()->GetCurrentBall();
    const RPGolVec3& rPinPos = GetPinPos();

    // Ignore the height of a ball that bounces or falls into the cup
    if (!pBall->IsFlying() && !pBall->IsInCup()) {
        mBallPos = pBall->GetPos();
    } else {
        mBallPos.x = pBall->GetPos().x;
        mBallPos.z = pBall->GetPos().z;
    }

    // Distance to the pin, longer when it is at the side of the screen
    RPGolVec3 pinDir = rPinPos - mBallPos;
    f32 dist = GetViewDist(pinDir, *mpDir);

    // Move from the ball to the pin, but not all the way after a short putt
    f32 max =
        RPGolUtlInline::MapClamp(0.0f, 1.0f, 0.0f, 80.0f, mStartPinDist);

    if (mIsApproach) {
        mMoveSpeed = -mMoveRate;
        mPinSpeed = -mPinRate;
        f32 moveRate = RPGolUtlInline::MapBias(0.6f, 0.0f, max, mStartPinDist,
                                               10.0f, dist);
        f32 pinRate = RPGolUtlInline::MapBias(0.2f, 0.0f, max, mStartPinDist,
                                              10.0f, dist);
        mMoveRate = RPGolUtlInline::Clamp(moveRate, 0.0f, max);
        mPinRate = RPGolUtlInline::Clamp(pinRate, 0.0f, max);
        mMoveSpeed += moveRate;
        mPinSpeed += pinRate;
    } else {
        mMoveRate = RPGolUtlInline::Clamp(mMoveRate + mMoveSpeed, 0.0f, 1.0f);
        mPinRate = RPGolUtlInline::Clamp(mPinRate + mPinSpeed, 0.0f, 1.0f);
        mMoveSpeed *= 0.985f;
        mPinSpeed *= 0.985f;
    }

    // The approach ends when the ball has passed the pin or is close to it
    int frame = pBall->mFrame;
    if ((pBall->IsPredicted() && frame > pBall->mNearestFrame) ||
        mMoveRate == max) {
        mIsApproach = false;
    }

    // Target, between the ball and the pin
    Negate(mTargetVel, mTarget);
    RPGolVec3 target;
    Lerp(&target, mBallPos, rPinPos, mPinRate);
    target.y = mBallPos.y + Lerp(mStartTargetHeight, 0.5f, mMoveRate);
    LerpTo(mTarget, target, RPGolVec3(0.035f, 0.05f, 0.035f));
    mTargetVel += mTarget;
    mTargetVel.y = 0.0f;

    if (!mIsApproach) {
        mTarget += mTargetVel;
        mTargetVel *= 0.95f;
    }

    // Follow the target when it gets too far away
    if (mIsApproach) {
        Negate(mEyeVel, mEye);

        RPGolVec2 dir;
        RPGolMath::SubXZ(&dir, mEye, mTarget);
        f32 maxDist = GetMaxDist(35.0f, mStartBallDist, mMoveRate);
        f32 over = RPGolMath::Normalize(&dir) - maxDist;
        if (over > 0.0f) {
            mEye.x += dir.x * over;
            mEye.z += dir.y * over;
        }

        mEyeVel += mEye;
        mEyeVel.y = 0.0f;
    } else {
        mEye += mEyeVel;
        mEyeVel *= 0.95f;
    }

    if (pBall->mAttr == RPGolKColManager::EAttribute_CupSide) {
        mIsCupSide = true;
    }

    // Zoom out when the ball is no longer near the middle of the screen, if it
    // was at the rim of the cup or is farther from its start than the pin
    if (!mIsApproach && pBall->IsPredicted()) {
        mEdgeRate = GetEdgeRate();
        if (mEdgeRate > 0.98f) {
            if (mIsCupSide) {
                mIsZoomOut = true;
            } else {
                const RPGolVec3& rStartPos = RPGolPlayerManager::GetInstance()
                                                 ->GetCurrentPlayer()
                                                 ->GetBallPos();
                if (GetDistSqXZ(rStartPos, mBallPos) >
                    GetDistSqXZ(rStartPos, rPinPos)) {
                    mIsZoomOut = true;
                }
            }
        }
    }

    // Camera angle
    if (mIsApproach) {
        mFovySpeed = -mView.fovy;
        f32 fovy = Lerp(mView.fovy, Lerp(mStartFovy, FOVY_MIN, mPinRate), 1.0f);
        mView.fovy +=
            RPGolUtlInline::Clamp(fovy - mView.fovy, -0.5f, 0.5f);
        mFovySpeed += mView.fovy;
    } else {
        if (mIsZoomOut) {
            mFovySpeed +=
                Min(mEdgeRate * (0.00025f * (55.0f - mView.fovy)), 0.0065f);
        }
        mView.fovy += mFovySpeed;
        mFovySpeed *= 0.95f;
        mView.fovy = RPGolUtlInline::Clamp(mView.fovy, FOVY_MIN, DEFAULT_FOVY);
    }

    // Height
    if (mIsApproach) {
        mEye.y = mBallPos.y + Lerp(mStartEyeHeight, EYE_HEIGHT_MIN, mMoveRate);
    } else if (mIsZoomOut) {
        mEye.y += 0.01f * mEdgeRate;
    }

    // Stay above the ground
    RPGolVec2 pos;
    RPGolMath::GetXZ(&pos, mEye);
    RPGolVec3 ground;
    if (RPGolKColManager::GetInstance()->FindGround(pos, &ground, NULL, NULL,
                                                    NULL)) {
        f32 min = EYE_HEIGHT_MIN + ground.y;
        if (min > mEye.y) {
            mEye.y = min;
        }
    }

    // Move to the new place smoothly
    AddTo(mFollowRate, 0.002f, 0.05f);
    LerpTo(*mpPos, mEye, RPGolVec3(mFollowRate, 0.02f, mFollowRate));

    mpDir->z = *mpPos - mTarget;
    RPGolUtlVec::Normalize(mpDir->z, &mpDir->z);
    RPGolUtlMtx::MakeFromZ(mpDir);
}

/**
 * @brief Tests whether a ball that moves is on its way to the pin
 * @return ECheck. The last test gives ECheck_Wait for the first 10 frames, and
 * then ECheck_Start.
 */
static inline int CheckToPin(const RPGolCameraBase* pCamera,
                             const RPGolBall* pBall,
                             const RPGolPlayer* pPlayer) {
    const RPGolVec3& rStartPos = pPlayer->mBallPos;
    const RPGolVec3& rPinPos = GetPinPos();

    // Only a shot to the pin that is not too short
    RPGolVec3 dir = rStartPos - rPinPos;
    if (Abs(RPGolUtlVec::GetAngle(pCamera->GetDir().z, dir, RPGolUtlVec::Y)) >
        NW4R_MATH_DEG_TO_RAD(45.0f)) {
        return RPGolCameraPursuit::ECheck_None;
    }
    if (IsWithinXZ(rStartPos, rPinPos, 35.0f)) {
        return RPGolCameraPursuit::ECheck_None;
    }

    return pBall->mFrame >= 10;
}

/**
 * @brief Tests whether this camera can take over from the shot camera
 *
 * @param pCamera Current camera
 * @return ECheck
 */
int RPGolCameraPursuit::CheckStart(const RPGolCameraBase* pCamera) {
    const RPGolPlayer* pPlayer =
        RPGolPlayerManager::GetInstance()->GetCurrentPlayer();
    if (!pPlayer->IsOnGreen()) {
        return ECheck_None;
    }
    if (!RPGolBallManager::GetInstance()->GetCurrentBall()->mIsMoving) {
        return ECheck_Wait;
    }

    return CheckToPin(pCamera,
                      RPGolBallManager::GetInstance()->GetCurrentBall(),
                      pPlayer);
}

f32 RPGolCameraPursuit::GetBallScaleDepth(const RPGolBall* /* pBall */) {
    return 1000.0f;
}

/**
 * @brief Tests whether a ball that missed rolls too far for this camera
 * @details RPGolCameraManager then changes to RPGolCameraPlace.
 */
BOOL RPGolCameraPursuit::IsBallAway() {
    if (mIsApproach) {
        return false;
    }

    const RPGolBall* pBall = RPGolBallManager::GetInstance()->GetCurrentBall();
    if (!pBall->IsPredicted()) {
        return false;
    }

    const RPGolVec3& rPinPos = GetPinPos();
    return IsBeyondXZ(mBallPos, pBall->mNearestPos, 30.0f) &&
           IsBeyondXZ(pBall->mEndPos, rPinPos, 100.0f);
}

/**
 * @brief Gets how far the ball is from the middle of the screen (0-1)
 * @details It is 1 well before the ball reaches the edge, and 0 if the ball is
 * behind the camera.
 */
f32 RPGolCameraPursuit::GetEdgeRate() {
    RPGolVec3 dir = mBallPos - *mpPos;
    f32 x = RPGolUtlVec::Dot(dir, mpDir->x);
    f32 y = RPGolUtlVec::Dot(dir, mpDir->y);
    f32 z = RPGolUtlVec::Dot(dir, mpDir->z);

    if (z < 1.0f) {
        f32 rate = nw4r::math::FSqrt(x * x + y * y) / (-z * mView.fovy);
        return RPGolTreeClamp(
            RPGolUtlInline::Map(0.0f, 1.0f, 0.0f, 0.005f, rate),
                              0.0f, 1.0f);
    }
    return 0.0f;
}

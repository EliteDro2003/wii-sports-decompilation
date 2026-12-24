#include <Pack/RPGraphics.h>
#include <Pack/RPSports/RPTnsScene/RPTnsBall.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCameraReplay.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsRuleMatch.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSequenceManager.h>
#include <Pack/RPUtility/RPUtlRand.h>

#include <cmath>

// Beside the net, at two corners of the court and behind its two ends
static const nw4r::math::VEC3 sPositions[RPTnsCameraReplay::cPlaceNum] = {
    nw4r::math::VEC3(100.0f, 40.0f, 0.0f),
    nw4r::math::VEC3(100.0f, 20.0f, 180.0f),
    nw4r::math::VEC3(100.0f, 20.0f, -180.0f),
    nw4r::math::VEC3(0.0f, 15.0f, 180.0f),
    nw4r::math::VEC3(0.0f, 15.0f, -180.0f)};

/**
 * @brief Brings an angle back into the range from -180 to 180 degrees
 */
static inline void ClampAngle(f32& rAngle) {
    if (rAngle > 180.0f) {
        rAngle -= 360.0f;
    } else if (rAngle < -180.0f) {
        rAngle += 360.0f;
    }
}

RPTnsCameraReplay::RPTnsCameraReplay() {}

/**
 * @brief Goes back to the start settings and forgets the ball
 */
void RPTnsCameraReplay::OnReset() {
    mPos = RPUtlDirMath::VEC3_ZERO;
    mBaseDir = mDir = RPUtlDirMath::DIR_IDENTITY;
    mFovy = 30.0f;
    mpBall = NULL;
    mShake = RPUtlDirMath::VEC3_ZERO;
    mShakeVelocity = RPUtlDirMath::VEC3_ZERO;
    mShakeTimer = 10.0f;
    mAngleSpeed = RPUtlDirMath::VEC2_ZERO;
    mIsPlaceChange = FALSE;
}

/**
 * @brief Prepares the camera for a new replay. OnCalcView picks the place
 */
void RPTnsCameraReplay::OnEnter() {
    mFovy = 30.0f;
    mAngleSpeed = RPUtlDirMath::VEC2_ZERO;
    mShake = RPUtlDirMath::VEC3_ZERO;
    mShakeVelocity = RPUtlDirMath::VEC3_ZERO;
    mShakeTimer = 1.0f;
    mAngleSpeed = RPUtlDirMath::VEC2_ZERO;
    mIsPlaceChange = TRUE;
}

/**
 * @brief Picks a random place and looks at the ball
 */
void RPTnsCameraReplay::SetPlace() {
    int place = RPUtlRand::Next() % cPlaceNum;
    mPos = sPositions[place];

    // When the point ended in the other half, a place at a corner goes up and a
    // place behind the court changes to the other end
    const RPTnsRuleMatch* pRule =
        RPTnsMain::GetInstance()->GetSequenceManager()->mpRuleMatch;
    if (mPos.z * pRule->mBallPos.z < 0.0f) {
        if (mPos.x > 0.0f) {
            mPos.y += 25.0f;
        } else {
            mPos.z = -mPos.z;
        }
    }

    mDir.z.x = mPos.x - mpBall->mViewPos.x;
    mDir.z.y = mPos.y - mpBall->mViewPos.y;
    mDir.z.z = mPos.z - mpBall->mViewPos.z;
    if (!RPUtlDirMath::Normalize(&mDir.z, mDir.z)) {
        mDir.z = RPUtlDirMath::VEC3_Z;
    }
    mDir.y = RPUtlDirMath::VEC3_Y;
    nw4r::math::VEC3Cross(&mDir.x, &mDir.y, &mDir.z);
    if (!RPUtlDirMath::Normalize(&mDir.x, mDir.x)) {
        mDir.x = RPUtlDirMath::VEC3_X;
    }
    nw4r::math::VEC3Cross(&mDir.y, &mDir.z, &mDir.x);

    // The same direction without the pitch
    mBaseDir.y = RPUtlDirMath::VEC3_Y;
    nw4r::math::VEC3Cross(&mBaseDir.x, &mBaseDir.y, &mDir.z);
    if (!RPUtlDirMath::Normalize(&mBaseDir.x, mBaseDir.x)) {
        mBaseDir.x = RPUtlDirMath::VEC3_X;
    }
    nw4r::math::VEC3Cross(&mBaseDir.z, &mBaseDir.x, &mBaseDir.y);

    CalcAngles(mDir.z, mBaseDir, &mPitch, &mYaw);
}

void RPTnsCameraReplay::OnLeave() {
    mpBall = NULL;
}

/**
 * @brief Turns to the ball, zooms, shakes and sets the focus on the ball
 */
void RPTnsCameraReplay::OnCalcView() {
    if (mIsPlaceChange) {
        SetPlace();
        mIsPlaceChange = FALSE;
    }

    const nw4r::math::VEC3& rBallPos = mpBall->mViewPos;
    nw4r::math::VEC3 diff;
    diff.x = mPos.x - rBallPos.x;
    diff.y = mPos.y - rBallPos.y;
    diff.z = mPos.z - rBallPos.z;

    nw4r::math::VEC3 dir;
    f32 dist = nw4r::math::VEC3Len(&diff);
    if (0.0f == dist) {
        dir = RPUtlDirMath::VEC3_Z;
    } else {
        f32 inv = 1.0f / dist;
        dir.x = diff.x * inv;
        dir.y = diff.y * inv;
        dir.z = diff.z * inv;
    }

    // Zoom in on a ball that is more than 150 units away
    if (0.0f == dist) {
        mFovy = 30.0f;
    } else {
        f32 distSq = std::pow(dist, 2.0);
        mFovy = 30.0f * static_cast<f32>(std::pow(150.0, 2.0)) / distSq;
    }
    if (mFovy < 5.0f) {
        mFovy = 5.0f;
    } else if (mFovy > 30.0f) {
        mFovy = 30.0f;
    }

    f32 ballPitch;
    f32 ballYaw;
    CalcAngles(dir, mBaseDir, &ballPitch, &ballYaw);

    // Take the short way around
    f32 dPitch = ballPitch - mPitch;
    f32 dYaw = ballYaw - mYaw;
    ClampAngle(dPitch);
    ClampAngle(dYaw);
    ballPitch = mPitch + dPitch;
    ballYaw = mYaw + dYaw;

    // Keep the ball close to the center, closer with more zoom
    f32 pitch = mPitch;
    f32 yaw = mYaw;
    f32 range = 3.0f * mFovy / 30.0f;
    if (pitch > ballPitch + range) {
        pitch = ballPitch + range;
    } else if (pitch < ballPitch - range) {
        pitch = ballPitch - range;
    }
    if (yaw > ballYaw + range) {
        yaw = ballYaw + range;
    } else if (yaw < ballYaw - range) {
        yaw = ballYaw - range;
    }

    f32 prevPitch = mPitch;
    f32 prevYaw = mYaw;
    mPitch += 0.1f * (pitch - mPitch);
    mYaw += 0.1f * (yaw - mYaw);

    nw4r::math::VEC2 prevSpeed = mAngleSpeed;
    mAngleSpeed.x = mPitch - prevPitch;
    mAngleSpeed.y = mYaw - prevYaw;
    nw4r::math::VEC2 accel;
    accel.x = mAngleSpeed.x - prevSpeed.x;
    accel.y = mAngleSpeed.y - prevSpeed.y;

    nw4r::math::MTX34 mtx;
    nw4r::math::MTX34RotXYZDeg(&mtx, mPitch, mYaw, 0.0f);
    RPUtlDirMath::MultLocal(&mDir, mBaseDir, mtx);

    // Shake like a camera held by hand: a random push every few frames, and a
    // spring that pulls back. The push is stronger with more zoom and when the
    // camera starts or stops turning
    mShakeTimer -= 1.0f;
    if (mShakeTimer <= 0.0f) {
        mShakeTimer = 10.0f * RPUtlRand::RandF();
        f32 power = 0.002f * (1.0f - (mFovy - 5.0f) / (30.0f - 5.0f));
        power += 0.05f * nw4r::math::VEC2Len(&accel);
        mShakeVelocity.x += power * RPUtlRand::RandSignedF();
        mShakeVelocity.y += power * RPUtlRand::RandSignedF();
        mShakeVelocity.z += power * RPUtlRand::RandSignedF();
    }

    mShakeVelocity.x *= 0.5f;
    mShakeVelocity.y *= 0.5f;
    mShakeVelocity.z *= 0.5f;
    mShakeVelocity.x -= 0.2f * mShake.x;
    mShakeVelocity.y -= 0.2f * mShake.y;
    mShakeVelocity.z -= 0.2f * mShake.z;
    mShake.x += mShakeVelocity.x;
    mShake.y += mShakeVelocity.y;
    mShake.z += mShakeVelocity.z;
    nw4r::math::VEC3Add(&mDir.z, &mDir.z, &mShake);

    if (!RPUtlDirMath::Normalize(&mDir.z, mDir.z)) {
        mDir.z = RPUtlDirMath::VEC3_Z;
    }
    mDir.y = RPUtlDirMath::VEC3_Y;
    nw4r::math::VEC3Cross(&mDir.x, &mDir.y, &mDir.z);
    if (!RPUtlDirMath::Normalize(&mDir.x, mDir.x)) {
        mDir.x = RPUtlDirMath::VEC3_X;
    }
    nw4r::math::VEC3Cross(&mDir.y, &mDir.z, &mDir.x);

    RPGrpDrawPathDOF* pDOF = RPGrpModelManager::GetCurrent()
                                 ->GetDrawPathManager(0)
                                 ->GetDrawPathDOF();
    f32 focus = mDir.z.x * diff.x + mDir.z.y * diff.y + mDir.z.z * diff.z;
    if (focus < 0.0001f) {
        focus = 0.0001f;
    }
    pDOF->SetFocusDist(focus);
    pDOF->SetFocusRange(200.0f);
    pDOF->SetBlurRadius(1.8f);
}

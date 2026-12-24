#include <Pack/RPSports/RPTnsScene/RPTnsBall.h>
#include <Pack/RPSports/RPTnsScene/RPTnsBallManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCameraManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCameraPlace.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>

RPTnsCameraPlace::RPTnsCameraPlace() {}

/**
 * @brief Goes back to the start settings and forgets the ball
 */
void RPTnsCameraPlace::OnReset() {
    mPos = RPUtlDirMath::VEC3_ZERO;
    mBaseDir = mDir = RPUtlDirMath::DIR_IDENTITY;
    mFovy = 30.0f;
    mpBall = NULL;
}

/**
 * @brief Takes the view of the previous camera
 */
void RPTnsCameraPlace::OnEnter() {
    if (mpBall == NULL) {
        mpBall = RPTnsMain::GetInstance()->GetBallManager()->GetFirstBall();
    }

    mPos = mpManager->mpPrevious->mPos;
    mDir = mpManager->mpPrevious->mDir;
    mFovy = mpManager->mpPrevious->mFovy;
    mBlend = 0.0f;
    mBlendSpeed = 0.0f;
    mBlendTarget = 0.0f;

    mBaseDir.y = RPUtlDirMath::VEC3_Y;
    nw4r::math::VEC3Cross(&mBaseDir.x, &mBaseDir.y, &mDir.z);
    if (!RPUtlDirMath::Normalize(&mBaseDir.x, mBaseDir.x)) {
        mBaseDir.x = RPUtlDirMath::VEC3_X;
    }
    nw4r::math::VEC3Cross(&mBaseDir.z, &mBaseDir.x, &mBaseDir.y);

    CalcAngles(mDir.z, mBaseDir, &mBasePitch, &mBaseYaw);
    mPitch = mBasePitch;
    mYaw = mBaseYaw;
}

void RPTnsCameraPlace::OnLeave() {
    mpBall = NULL;
}

void RPTnsCameraPlace::Calc() {}

/**
 * @brief Turns to the ball and zooms in on it
 */
void RPTnsCameraPlace::OnCalcView() {
    const nw4r::math::VEC3& rBallPos = mpBall->mPos;
    nw4r::math::VEC3 dir;
    dir.x = mPos.x - rBallPos.x;
    dir.y = mPos.y - rBallPos.y;
    dir.z = mPos.z - rBallPos.z;

    f32 dist = nw4r::math::VEC3Len(&dir);
    if (0.0f == dist) {
        dir = RPUtlDirMath::VEC3_Z;
    } else {
        f32 inv = 1.0f / dist;
        dir.x *= inv;
        dir.y *= inv;
        dir.z *= inv;
    }

    f32 ballPitch;
    f32 ballYaw;
    CalcAngles(dir, mBaseDir, &ballPitch, &ballYaw);

    f32 pitch = mPitch;
    f32 yaw = mYaw;

    // Keep the ball within 2 degrees of the center
    if (pitch > 2.0f + ballPitch) {
        pitch = 2.0f + ballPitch;
    } else if (pitch < ballPitch - 2.0f) {
        pitch = ballPitch - 2.0f;
    }
    if (yaw > 2.0f + ballYaw) {
        yaw = 2.0f + ballYaw;
    } else if (yaw < ballYaw - 2.0f) {
        yaw = ballYaw - 2.0f;
    }

    // Don't turn too far from the original view
    if (pitch > 8.0f + mBasePitch) {
        pitch = 8.0f + mBasePitch;
    } else if (pitch < mBasePitch - 8.0f) {
        pitch = mBasePitch - 8.0f;
    }
    if (yaw > 10.0f + mBaseYaw) {
        yaw = 10.0f + mBaseYaw;
    } else if (yaw < mBaseYaw - 10.0f) {
        yaw = mBaseYaw - 10.0f;
    }

    mPitch += 0.1f * (pitch - mPitch);
    mYaw += 0.1f * (yaw - mYaw);

    nw4r::math::MTX34 mtx;
    nw4r::math::MTX34RotXYZDeg(&mtx, mPitch, mYaw, 0.0f);
    RPUtlDirMath::MultLocal(&mDir, mBaseDir, mtx);

    // Zoom in on a ball that is more than 150 units away
    if (0.0f == dist) {
        mFovy = 30.0f;
    } else {
        mFovy = 4500.0f / dist;
    }
    if (mFovy < 15.0f) {
        mFovy = 15.0f;
    } else if (mFovy > 30.0f) {
        mFovy = 30.0f;
    }
}

/**
 * @brief Gets the view, blended with that of the previous camera
 */
void RPTnsCameraPlace::GetView(nw4r::math::VEC3* pPos, RPUtlDir* pDir,
                               f32* pFovy) {
    const RPTnsCameraBase* pPrevious = mpManager->mpPrevious;
    const nw4r::math::VEC3& rPrevPos = pPrevious->mPos;
    const RPUtlDir& rPrevDir = pPrevious->mDir;
    f32 prevFovy = pPrevious->mFovy;
    const nw4r::math::VEC3& rPos = mPos;
    const RPUtlDir& rDir = mDir;
    f32 fovy = mFovy;
    if (mBlendTarget < 1.0f) {
        mBlendTarget += 0.075f;
        if (mBlendTarget > 1.0f) {
            mBlendTarget = 1.0f;
        }
    }
    mBlend += 0.15f * (mBlendTarget - mBlend);

    nw4r::math::VEC3Lerp(pPos, &rPrevPos, &rPos, mBlend);
    RPUtlDirMath::Lerp(pDir, rPrevDir, rDir, mBlend);
    *pFovy = prevFovy + mBlend * (fovy - prevFovy);
}

#include <Pack/RPGraphics.h>
#include <Pack/RPSports/RPTnsScene/RPTnsBall.h>
#include <Pack/RPSports/RPTnsScene/RPTnsBallManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCameraDemo.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayer.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsRuleBase.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSequenceManager.h>

#include <cmath>

static const nw4r::math::VEC3 sPosition(0.0f, 0.0f, 200.0f);

RPTnsCameraDemo::RPTnsCameraDemo() {}

void RPTnsCameraDemo::OnReset() {
    mPos = RPUtlDirMath::VEC3_ZERO;
    mBaseDir = mDir = RPUtlDirMath::DIR_IDENTITY;
    mFovy = 45.0f;
    unk9C = TRUE;
    mArcYaw = 0.0f;
    mArcPitch = 0.0f;
    unkA0 = RPUtlDirMath::VEC3_ZERO;
    unkAC = RPUtlDirMath::VEC3_ZERO;
    unkB8 = 10.0f;
    mNear = 0.3f;
    mFollowRate = 0.0f;
    mBallVelocityZ = 0.0f;
}

void RPTnsCameraDemo::OnEnter() {
    LookAtBall();
    mFollowRate = 0.0f;
    mBallVelocityZ = 0.0f;
}

void RPTnsCameraDemo::LookAtBall() {
    CalcPos();

    nw4r::math::VEC3 target;
    RPTnsBall* pBall =
        RPTnsMain::GetInstance()->GetBallManager()->GetFirstBall();
    if (pBall == NULL) {
        int server = RPTnsMain::GetInstance()
                         ->GetSequenceManager()
                         ->GetRule()
                         ->GetServer();
        target = RPTnsMain::GetInstance()
                     ->GetPlayerManager()
                     ->GetPlayer(server)
                     ->mAvatarPos;
    } else {
        f32 step = 0.0f;
        pBall->Predict(static_cast<int>(step), &target, NULL);
    }

    mDir.z.x = mPos.x - target.x;
    mDir.z.y = mPos.y - target.y;
    mDir.z.z = mPos.z - target.z;
    if (!RPUtlDirMath::Normalize(&mDir.z, mDir.z)) {
        mDir.z = RPUtlDirMath::VEC3_Z;
    }
    mDir.y = RPUtlDirMath::VEC3_Y;
    nw4r::math::VEC3Cross(&mDir.x, &mDir.y, &mDir.z);
    if (!RPUtlDirMath::Normalize(&mDir.x, mDir.x)) {
        mDir.x = RPUtlDirMath::VEC3_X;
    }
    nw4r::math::VEC3Cross(&mDir.y, &mDir.z, &mDir.x);

    CalcAngles(mDir.z, mBaseDir, &mPitch, &mYaw);
}

void RPTnsCameraDemo::CalcPos() {
    nw4r::math::VEC3 pos;
    f32 cosPitch = nw4r::math::CosDeg(mArcPitch);
    pos.x = 118.0f * (cosPitch * nw4r::math::SinDeg(mArcYaw));
    pos.y = 17.0f + 130.0f * nw4r::math::SinDeg(mArcPitch);
    pos.z = 200.0f * (cosPitch * nw4r::math::CosDeg(mArcYaw));

    if (mArcPitch >= 23.0f) {
        f32 rate = 0.025f * (mArcPitch - 23.0f);
        pos.x *= 1.0f + rate * rate;
    }
    if (mArcPitch >= 0.0f) {
        f32 rate = 0.017f * mArcPitch;
        pos.z *= 1.0f + rate * rate;
    }

    mBaseDir.z = pos;
    if (!RPUtlDirMath::Normalize(&mBaseDir.z, mBaseDir.z)) {
        mBaseDir.z = RPUtlDirMath::VEC3_Z;
    }
    mBaseDir.y = RPUtlDirMath::VEC3_Y;
    nw4r::math::VEC3Cross(&mBaseDir.x, &mBaseDir.y, &mBaseDir.z);
    if (!RPUtlDirMath::Normalize(&mBaseDir.x, mBaseDir.x)) {
        mBaseDir.x = RPUtlDirMath::VEC3_X;
    }
    nw4r::math::VEC3Cross(&mBaseDir.z, &mBaseDir.x, &mBaseDir.y);

    mPos = pos;
}

void RPTnsCameraDemo::OnCalcView() {
    CalcPos();

    nw4r::math::VEC3 target;
    RPTnsBall* pBall =
        RPTnsMain::GetInstance()->GetBallManager()->GetFirstBall();
    if (pBall == NULL) {
        int server = RPTnsMain::GetInstance()
                         ->GetSequenceManager()
                         ->GetRule()
                         ->GetServer();
        target = RPTnsMain::GetInstance()
                     ->GetPlayerManager()
                     ->GetPlayer(server)
                     ->mAvatarPos;
        mBallVelocityZ = 0.0f;
    } else if (RPTnsMain::GetInstance()
                   ->GetSequenceManager()
                   ->GetRule()
                   ->mState == 2) {
        // Look at the player that the ball flies to
        if (pBall->mVelocity.z > 0.0f) {
            if (mBallVelocityZ <= 0.0f) {
                mFollowRate = 0.0f;
            }
            int player = RPTnsMain::GetInstance()
                             ->GetSequenceManager()
                             ->GetRule()
                             ->GetPlayerAt(0);
            target = RPTnsMain::GetInstance()
                         ->GetPlayerManager()
                         ->GetPlayer(player)
                         ->mAvatarPos;
            target.y = pBall->mPos.y;
        } else {
            if (mBallVelocityZ >= 0.0f) {
                mFollowRate = 0.0f;
            }
            int player = RPTnsMain::GetInstance()
                             ->GetSequenceManager()
                             ->GetRule()
                             ->GetPlayerAt(1);
            target = RPTnsMain::GetInstance()
                         ->GetPlayerManager()
                         ->GetPlayer(player)
                         ->mAvatarPos;
            target.y = pBall->mPos.y;
        }
        mBallVelocityZ = pBall->mVelocity.z;
    } else {
        if (0.0f != mBallVelocityZ) {
            mFollowRate = 0.0f;
            mBallVelocityZ = 0.0f;
        }
        target = pBall->mPos;
    }

    nw4r::math::VEC3 diff;
    diff.x = mPos.x - target.x;
    diff.y = mPos.y - target.y;
    diff.z = mPos.z - target.z;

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

    if (0.0f == dist) {
        mFovy = 45.0f;
    } else {
        f32 distSq = std::pow(dist, 2.0);
        mFovy = 45.0f * static_cast<f32>(std::pow(150.0, 2.0)) / distSq;
    }
    if (mFovy < 45.0f) {
        mFovy = 45.0f;
    } else if (mFovy > 45.0f) {
        mFovy = 45.0f;
    }

    f32 targetPitch;
    f32 targetYaw;
    CalcAngles(dir, mBaseDir, &targetPitch, &targetYaw);

    // Keep the target close to the center
    BOOL isFollow = FALSE;
    f32 pitch = mPitch;
    f32 yaw = mYaw;
    f32 range = 15.0f * mFovy / 45.0f;
    if (pitch > targetPitch + range) {
        pitch = targetPitch + range;
        isFollow = TRUE;
    } else if (pitch < targetPitch - range) {
        pitch = targetPitch - range;
        isFollow = TRUE;
    }
    range = EGG::Screen::GetTVMode() == EGG::Screen::TV_MODE_WIDE ? 28.0f
                                                                 : 18.0f;
    range = range * mFovy / 45.0f;
    if (yaw > targetYaw + range) {
        yaw = targetYaw + range;
        isFollow = TRUE;
    } else if (yaw < targetYaw - range) {
        yaw = targetYaw - range;
        isFollow = TRUE;
    }

    if (pitch > 180.0f) {
        pitch = 180.0f;
    } else if (pitch < -180.0f) {
        pitch = -180.0f;
    }
    if (yaw > 90.0f) {
        yaw = 90.0f;
    } else if (yaw < -90.0f) {
        yaw = -90.0f;
    }

    // Turn back to the center of the court slowly
    nw4r::math::VEC3 center;
    if (!RPUtlDirMath::Normalize(&center, mPos)) {
        center = RPUtlDirMath::VEC3_Z;
    }
    f32 centerPitch;
    f32 centerYaw;
    CalcAngles(center, mBaseDir, &centerPitch, &centerYaw);
    mPitch = centerPitch + 0.995f * (mPitch - centerPitch);
    mYaw = centerYaw + 0.995f * (mYaw - centerYaw);

    if (isFollow) {
        mFollowRate += 0.0007f;
        if (mFollowRate > 0.075f) {
            mFollowRate = 0.075f;
        }
    } else {
        mFollowRate = 0.0f;
    }
    mPitch += mFollowRate * (pitch - mPitch);
    mYaw += mFollowRate * (yaw - mYaw);

    // Don't look above the court from a high position
    f32 arc = 0.8f * mArcPitch;
    f32 pitchMax = 5.0f - arc;
    if (mPitch >= pitchMax) {
        mPitch = pitchMax;
    }

    nw4r::math::MTX34 mtx;
    nw4r::math::MTX34RotXYZDeg(&mtx, mPitch, mYaw, 0.0f);
    RPUtlDirMath::MultLocal(&mDir, mBaseDir, mtx);

    RPGrpDrawPathDOF* pDOF = RPGrpModelManager::GetCurrent()
                                 ->GetDrawPathManager(0)
                                 ->GetDrawPathDOF();
    f32 focus = nw4r::math::VEC3Len(&mPos);
    if (focus < 0.0001f) {
        focus = 0.0001f;
    }
    pDOF->SetFocusDist(focus);
    pDOF->SetFocusRange(1.85f * focus);
    pDOF->SetBlurRadius(1.8f);
}

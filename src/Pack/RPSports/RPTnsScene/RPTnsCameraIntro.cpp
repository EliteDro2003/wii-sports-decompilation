#include <Pack/RPGraphics.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCameraIntro.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayer.h>

RPTnsCameraIntro::RPTnsCameraIntro() {}

/**
 * @brief Sets the angle and the start of the zoom, without a player
 */
void RPTnsCameraIntro::OnReset() {
    mDistance = 40.7f;
    mPitch = 0.0f;
    mYaw = -20.0f;
    mpPlayer = NULL;
    mFovy = 40.0f;
}

void RPTnsCameraIntro::OnEnter() {}

/**
 * @brief Points the camera at the player and zooms in
 */
void RPTnsCameraIntro::OnCalcView() {
    // Look at the body, not at the feet
    nw4r::math::VEC3 target = mpPlayer->mPos;
    target.y += 5.3f;

    nw4r::math::MTX34 mtx;
    nw4r::math::MTX34RotXYZDeg(&mtx, mPitch, mYaw, 0.0f);

    nw4r::math::VEC3 dir(0.0f, 0.0f, -1.0f);
    nw4r::math::VEC3Transform(&dir, &mtx, &dir);

    mDir.z = dir;
    mDir.y = RPUtlDirMath::VEC3_Y;
    nw4r::math::VEC3Cross(&mDir.x, &mDir.y, &mDir.z);
    if (!RPUtlDirMath::Normalize(&mDir.x, mDir.x)) {
        mDir.x = RPUtlDirMath::VEC3_X;
    }
    nw4r::math::VEC3Cross(&mDir.y, &mDir.z, &mDir.x);

    nw4r::math::VEC3Scale(&mPos, &dir, mDistance);
    nw4r::math::VEC3Add(&mPos, &mPos, &target);

    // The zoom slows down as the field of view gets close to 30 degrees. It
    // starts at 40, so the first case never runs.
    if (mFovy > 40.0f) {
        mFovy += -0.03f;
    } else {
        mFovy += -0.03f * (mFovy - 30.0f) / 10.0f;
    }

    // Distance to the player along the line of sight
    dir.x = mPos.x - target.x;
    dir.y = mPos.y - target.y;
    dir.z = mPos.z - target.z;
    f32 dist = dir.x * mDir.z.x + dir.y * mDir.z.y + dir.z * mDir.z.z;

    mLookPos.x = mPos.x - mDir.z.x * dist;
    mLookPos.y = mPos.y - mDir.z.y * dist;
    mLookPos.z = mPos.z - mDir.z.z * dist;

    RPGrpDrawPathDOF* pDOF = RPGrpModelManager::GetCurrent()
                                 ->GetDrawPathManager(0)
                                 ->GetDrawPathDOF();
    if (dist < 0.0001f) {
        dist = 0.0001f;
    }
    pDOF->SetFocusDist(dist);
    pDOF->SetFocusRange(50.0f);
    pDOF->SetBlurRadius(1.8f);
}

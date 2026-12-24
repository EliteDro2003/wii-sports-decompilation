#include <Pack/RPSports/RPTnsScene/RPTnsPlayerMoveSelect.h>

#include <Pack/RPGraphics.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCameraBase.h>
#include <Pack/RPSports/RPTnsScene/RPTnsCameraManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsDrawManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayer.h>

//! RPTnsPlayerMoveSelect::mDistance without and with a cursor on the button
static const f32 DISTANCE_NORMAL = 9.0f;
static const f32 DISTANCE_HOVER = 7.5f;

static nw4r::math::VEC3 sDirection(0.5f, 0.0f, 1.0f);

// Position of each player's button, in pixels from the middle of the screen
static nw4r::math::VEC2 sScreenPositions[4] = {
    nw4r::math::VEC2(-170.0f, -45.0f),
    nw4r::math::VEC2(170.0f, 75.0f),
    nw4r::math::VEC2(-85.0f, 75.0f),
    nw4r::math::VEC2(85.0f, -45.0f),
};

// Position of each player on the court, in the player's own half
static nw4r::math::VEC3 sCourtPositions[4] = {
    nw4r::math::VEC3(25.0f, 0.0f, 125.0f),
    nw4r::math::VEC3(25.0f, 0.0f, 125.0f),
    nw4r::math::VEC3(-25.0f, 0.0f, 25.0f),
    nw4r::math::VEC3(-25.0f, 0.0f, 25.0f),
};

RPTnsPlayerMoveSelect::RPTnsPlayerMoveSelect() {}

/**
 * @brief Puts the player back on the button. Calc sets the position
 */
void RPTnsPlayerMoveSelect::OnReset() {
    mPos = RPUtlDirMath::VEC3_ZERO;
    unk58 = RPUtlDirMath::VEC3_ZERO;
    mDir = RPUtlDirMath::DIR_IDENTITY;
    mDir.x.x = -1.0f;
    mDir.z.z = -1.0f;
    unk68 = mDir;
    mState = EState_Button;
    unk4C = mPos;
    unk98 = 0.0f;

    unk8C = sDirection;
    if (!RPUtlDirMath::Normalize(&unk8C, unk8C)) {
        unk8C = RPUtlDirMath::VEC3_X;
    }

    mIsHover = FALSE;
    mDistance = DISTANCE_NORMAL;
}

/**
 * @brief Updates the position, once per frame
 */
void RPTnsPlayerMoveSelect::Calc() {
    switch (mState) {
    case EState_Button: {
        // Come closer to the camera while a cursor is on the button
        f32 distance = mIsHover ? DISTANCE_HOVER : DISTANCE_NORMAL;
        mDistance += 0.5f * (distance - mDistance);

        const nw4r::math::VEC2& rPos = sScreenPositions[mpPlayer->mIndex];
        CalcScreenPos(rPos.x, rPos.y);

        unk8C = sDirection;
        if (!RPUtlDirMath::Normalize(&unk8C, unk8C)) {
            unk8C = RPUtlDirMath::VEC3_X;
        }
        if (mpPlayer->GetCourtEnd()) {
            unk8C.z = -unk8C.z;
        }
        break;
    }

    case EState_Court: {
        mPos = sCourtPositions[mpPlayer->mIndex];
        mDir = RPUtlDirMath::DIR_IDENTITY;
        mDir.x.x = -1.0f;
        mDir.z.z = -1.0f;
        break;
    }
    }
}

/**
 * @brief Puts the player at a point of the screen, in front of the camera
 *
 * @param x Pixels to the right of the middle of the screen
 * @param y Pixels above the middle of the screen
 */
void RPTnsPlayerMoveSelect::CalcScreenPos(f32 x, f32 y) {
    const RPTnsCameraBase* pCamera = RPTnsMain::GetInstance()
                                         ->GetDrawManager()
                                         ->GetCameraManager(0)
                                         ->mpCurrent;

    // Size of a pixel on the near plane. The exact size has 2 * tan(fovy / 2)
    // in place of tan(fovy), so the players are a bit further out than x and y
    u32 height = RPGrpScreen::GetSizeYMax();
    f32 t = nw4r::math::TanDeg(pCamera->mFovy);
    f32 near = pCamera->mNear;
    f32 scale = near * t / height;

    // From the camera to the point on the near plane
    nw4r::math::VEC3 offset;
    offset.x = x * scale;
    offset.y = y * scale;
    offset.z = -pCamera->mNear;
    RPUtlDirMath::LocalToWorld(&offset, pCamera->mDir,
                               nw4r::math::VEC3(offset));

    mPos.x = offset.x * mDistance + pCamera->mPos.x;
    mPos.y = offset.y * mDistance + pCamera->mPos.y;
    mPos.z = offset.z * mDistance + pCamera->mPos.z;
    // The position is at the feet, so move it down on the screen
    mPos.x -= 2.0f * pCamera->mDir.y.x;
    mPos.y -= 2.0f * pCamera->mDir.y.y;
    mPos.z -= 2.0f * pCamera->mDir.y.z;

    // Look at the camera, with the head to the top of the screen
    mDir.z.x = -offset.x;
    mDir.z.y = -offset.y;
    mDir.z.z = -offset.z;
    if (!RPUtlDirMath::Normalize(&mDir.z, mDir.z)) {
        mDir.z = pCamera->mDir.z;
    }

    mDir.y = pCamera->mDir.y;
    nw4r::math::VEC3Cross(&mDir.x, &mDir.y, &mDir.z);
    if (!RPUtlDirMath::Normalize(&mDir.x, mDir.x)) {
        mDir.x = pCamera->mDir.x;
    }
    nw4r::math::VEC3Cross(&mDir.y, &mDir.z, &mDir.x);

    // Turn to the middle of the screen, and lean a bit
    bool isNear = mpPlayer->GetCourtEnd() == 0;
    nw4r::math::MTX34 mtx;
    nw4r::math::MTX34RotXYZDeg(&mtx, isNear ? -30.0f : 30.0f, 0.0f, -5.0f);
    RPUtlDirMath::Mult(&mDir, mDir, mtx);

    // RPTnsPlayer mirrors the movement of the far end, so undo that here
    mpPlayer->Mirror(&mPos, &mPos);
    mpPlayer->Mirror(&mDir.x, &mDir.x);
    mpPlayer->Mirror(&mDir.y, &mDir.y);
    mpPlayer->Mirror(&mDir.z, &mDir.z);

    unk4C = mPos;
    unk68 = mDir;
}

/**
 * @brief Sets whether a cursor is on the player's button
 */
void RPTnsPlayerMoveSelect::SetHover(BOOL isHover) {
    mIsHover = isHover;
}

#include <Pack/RPSports/RPGolScene/RPGolCameraShot.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPSports/RPGolScene/RPGolConfig.h>
#include <Pack/RPSports/RPGolScene/RPGolDrawManager.h>
#include <Pack/RPSports/RPGolScene/RPGolFieldManager.h>
#include <Pack/RPSports/RPGolScene/RPGolKColManager.h>
#include <Pack/RPSports/RPGolScene/RPGolMath.h>
#include <Pack/RPSports/RPGolScene/RPGolPlayerManager.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlInline.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlMtx.h>

static f32 sLowFovy = RPGolCameraBase::DEFAULT_FOVY;
static f32 sHighFovy = RPGolCameraBase::DEFAULT_FOVY;

static const f32 DEG_TO_RAD = NW4R_MATH_PI / 180.0f;

static inline f32 Max(f32 x, f32 min) {
    return x < min ? min : x;
}
static inline f32 Min(f32 x, f32 max) {
    return x > max ? max : x;
}
static inline f32 Lerp(f32 from, f32 to, f32 t) {
    return from + t * (to - from);
}

/**
 * @brief Tests whether the ball of the current player is on the green
 */
static inline BOOL IsOnGreen(const RPGolPlayer* pPlayer) {
    return (pPlayer->mGroundAttr == RPGolKColManager::EAttribute_Green ||
            pPlayer->mGroundAttr == RPGolKColManager::EAttribute_CupSide ||
            pPlayer->mGroundAttr == RPGolKColManager::EAttribute_Cup)
               ? TRUE
               : FALSE;
}

/**
 * @brief Changes the side of an angle for the other hand of the player
 */
static inline f32 MirrorAngle(f32 rad) {
    if (RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->unk80) {
        rad = -rad;
    }
    return rad;
}

/**
 * @brief Plays a sound, also on the controller of the current player
 */
static inline void PlaySound(unsigned int id) {
    RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
        id, 1 << RPGolPlayerManager::GetInstance()
                     ->GetCurrentPlayer()
                     ->mChannel);
}

/**
 * @brief Gets the direction from a point to the pin
 */
static inline void GetPinDir(RPGolVec2* pOut, const RPGolVec3& rPos) {
    const RPGolVec3& rPinPos = RPGolFieldManager::GetInstance()->GetPinPos();
    RPGolMath::NormalizeXZ(pOut, rPinPos - rPos);
}

/**
 * @brief Moves a point on the ground along a direction
 */
static inline void MoveXZ(RPGolVec2* pOut, const RPGolVec2& rPos,
                          const RPGolVec2& rDir, f32 dist) {
    pOut->x = rPos.x + rDir.x * dist;
    pOut->y = rPos.y + rDir.y * dist;
}

/**
 * @brief Turns to the pin, as long as the shot stays on the screen
 */
static inline void LookAtPin(RPGolVec2* pOut, const RPGolPlayer* pPlayer,
                             const RPGolVec2& rShotDir) {
    f32 limit = 10.0f * DEG_TO_RAD;

    GetPinDir(pOut, pPlayer->GetBallPos());
    f32 angle = RPGolMath::GetAngle(*pOut, rShotDir);

    if (angle > limit) {
        angle = RPGolUtlInline::Map(angle, limit, NW4R_MATH_PI, -limit, 0.0f);
        RPGolMath::Rotate(rShotDir, pOut, angle);
    } else if (angle < -limit) {
        angle = RPGolUtlInline::Map(angle, -limit, -NW4R_MATH_PI, limit, 0.0f);
        RPGolMath::Rotate(rShotDir, pOut, angle);
    }
}

RPGolCameraShot::~RPGolCameraShot() {}

RPGolCameraShot::RPGolCameraShot() {
    mType = EType_Shot;
}

void RPGolCameraShot::Start() {
    mIsLow = false;
    mHighRate = 1.0f;
    mIsPlayerView = false;

    if (RPGolConfig::GetInstance()->IsOnepat()) {
        GetPinDir(&mDir, RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->GetBallPos());
    } else {
        mDir = RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->mShotDir;
    }

    Update(TRUE);

    RPGolDrawManager::GetInstance()->ResetAlpha();
    RPGolFieldManager::GetInstance()->fn_80292678(this);
    RPGolFieldManager::GetInstance()->EnableShadow();
}

void RPGolCameraShot::StartFrom(const RPGolCameraBase* /* pCamera */) {
    Start();
}

void RPGolCameraShot::Calc() {
    Update(FALSE);
}

// NOTE: Only two loads differ. For the low view the original loads the rate
// before the constant 0.05f. Tried: Max as references, ternary and if, a helper
// for the step, a local for the rate or for the step, the accessor.
void RPGolCameraShot::Update(BOOL start) {
    const RPGolPlayer* pPlayer =
        RPGolPlayerManager::GetInstance()->GetCurrentPlayer();

    if (mIsPlayerView) {
        UpdatePlayerView();
        return;
    }

    if (mIsLow) {
        mHighRate = Max(mHighRate - 0.05f, 0.0f);
    } else {
        mHighRate = Min(mHighRate + 0.05f, 1.0f);
    }

    if (IsOnGreen(pPlayer)) {
        LookAtPin(&mDir, RPGolPlayerManager::GetInstance()->GetCurrentPlayer(),
                  RPGolPlayerManager::GetInstance()
                      ->GetCurrentPlayer()
                      ->GetShotDir());
    } else {
        mDir = pPlayer->mShotDir;
    }

    RPGolVec2 dir;
    dir.x = mDir.x;
    dir.y = mDir.y;
    dir.x = -dir.x;
    dir.y = -dir.y;
    RPGolUtlMtx::FromDirXZ(mpDir, dir,
                           DEG_TO_RAD * Lerp(0.0f, 14.0f, mHighRate));

    f32 height = Lerp(6.0f, 20.0f, mHighRate);
    f32 dist = Lerp(20.0f, 33.0f, mHighRate);
    *mpPos = pPlayer->mBallPos;
    mpPos->x += dir.x * dist;
    mpPos->y += height;
    mpPos->z += dir.y * dist;

    if (!start) {
        mView.fovy = Lerp(sLowFovy, sHighFovy, mHighRate);
    }
}

// NOTE: Only the registers of mpDir and mpPos differ, where the camera moves
// along z. Tried: compound or plain assignment for each axis, local pointers and
// references, helpers for one axis and for all three.
void RPGolCameraShot::UpdatePlayerView() {
    const RPGolPlayer* pPlayer =
        RPGolPlayerManager::GetInstance()->GetCurrentPlayer();

    mDir = pPlayer->mShotDir;
    RPGolVec2 dir;
    dir.x = mDir.x;
    dir.y = mDir.y;
    dir.x = -dir.x;
    dir.y = -dir.y;

    f32 pitch, yaw, side, height, back;
    if (RPGolConfig::IsTraining()) {
        pitch = 0.5f;
        yaw = -180.0f;
        side = 5.0f;
        height = 4.7f;
        back = 23.0f;
    } else if (IsOnGreen(
                   RPGolPlayerManager::GetInstance()->GetCurrentPlayer())) {
        pitch = -10.0f;
        yaw = -170.0f;
        side = 0.5f;
        height = 3.5f;
        back = 22.0f;
    } else {
        pitch = -8.0f;
        yaw = -180.0f;
        side = 3.5f;
        height = 4.0f;
        back = 22.0f;
    }

    if (pPlayer->unk80) {
        side = -side;
    }

    RPGolMath::Rotate(&dir, MirrorAngle(DEG_TO_RAD * yaw), FALSE);
    RPGolUtlMtx::FromDirXZ(mpDir, dir, DEG_TO_RAD * pitch);

    *mpPos = pPlayer->mBallPos;
    mpPos->x = mpDir->x.x * side + mpDir->z.x * back + mpPos->x;
    mpPos->y += height;
    mpPos->z = mpDir->x.z * side + mpDir->z.z * back + mpPos->z;

    // Keep the camera above the ground
    RPGolVec2 dirXZ;
    RPGolVec2 posXZ;
    RPGolMath::GetXZ(&dirXZ, mpDir->x);
    RPGolMath::GetXZ(&posXZ, *mpPos);

    RPGolVec2 points[5];
    points[0] = posXZ;
    MoveXZ(&points[1], posXZ, dirXZ, -10.0f);
    MoveXZ(&points[2], posXZ, dirXZ, -5.0f);
    MoveXZ(&points[3], posXZ, dirXZ, 5.0f);
    MoveXZ(&points[4], posXZ, dirXZ, 10.0f);
    f32 startY = mpPos->y;
    for (int i = 0; i < 5; i++) {
        RPGolVec3 ground;
        RPGolKColManager::GetInstance()->FindGround(points[i], &ground, NULL,
                                                    NULL, NULL);
        if (ground.y + height > mpPos->y) {
            mpPos->y = ground.y + height;
        }
    }

    // Turn to the player again
    if (mpPos->y > startY) {
        mpDir->z.y += (mpPos->y - startY) / back;
        RPGolUtlMtx::MakeFromZ(mpDir);
    }
}

void RPGolCameraShot::ToggleView() {
    if (mIsLow) {
        PlaySound(0x1F);
        PlaySound(0x20);
    } else {
        PlaySound(0x21);
        PlaySound(0x22);
    }
    mIsLow = !mIsLow;
}

bool RPGolCameraShot::IsPlayerView() const {
    return mIsPlayerView;
}

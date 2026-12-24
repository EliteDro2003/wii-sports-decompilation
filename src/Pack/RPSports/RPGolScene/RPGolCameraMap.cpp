#include <Pack/RPSports/RPGolScene/RPGolCameraMap.h>

#include <Pack/RPSports/RPGolScene/RPGolBallManager.h>
#include <Pack/RPSports/RPGolScene/RPGolConfig.h>
#include <Pack/RPSports/RPGolScene/RPGolDrawManager.h>
#include <Pack/RPSports/RPGolScene/RPGolFieldManager.h>
#include <Pack/RPSports/RPGolScene/RPGolPlayerManager.h>
#include <Pack/RPSports/RPGolScene/RPGolSystemSound.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlVec.h>

static inline f32 Min(f32 x, f32 max) {
    return x > max ? max : x;
}
/**
 * @brief Raises a value up to a limit
 */
static inline void AddTo(f32& rX, f32 step, f32 max) {
    rX = Min(rX + step, max);
}
/**
 * @brief Tests whether the player has started to address the ball
 */
static inline bool IsAddress(const RPGolPlayer* pPlayer) {
    return 0.0f != pPlayer->mAddressRate;
}
static inline f32 Abs(f32 x) {
    return x > 0.0f ? x : -x;
}
static inline f32 Dist(const RPGolVec3* pA, const RPGolVec3* pB) {
    return nw4r::math::FSqrt(nw4r::math::VEC3DistSq(pA, pB));
}

// MATCH: Without this helper, the registers of the pin position are swapped
static inline const RPGolVec3& GetPinPos() {
    return RPGolFieldManager::GetInstance()->GetPinPos();
}

//! Height of the camera
static const f32 CAMERA_Y = 5000.0f;
//! Size of the map, relative to the area that it must show
static const f32 MAP_MARGIN = 1.5f;
//! Smallest scale of the map
static const f32 MAP_SCALE_MIN = 1.3f;

RPGolCameraMap::~RPGolCameraMap() {}

RPGolCameraMap::RPGolCameraMap() {
    mType = EType_Map;

    // Look down
    mpDir->x.Set(1.0f, 0.0f, 0.0f);
    mpDir->y.Set(0.0f, 0.0f, -1.0f);
    mpDir->z.Set(0.0f, 1.0f, 0.0f);
    mpPos->Set(0.0f, CAMERA_Y, 0.0f);

    mpSound = new RPGolSystemSound();
}

/**
 * @brief Sets the scales of the map for the next shot
 * @details The camera then waits until StartZoom or StartZoomed.
 *
 * @param retry Whether the last shot does not count. The map then stays without
 * a zoom. Every caller passes FALSE.
 */
void RPGolCameraMap::SetupShot(BOOL retry) {
    // Training or fitness test, hitting the green or putting
    BOOL isPinEvent = RPGolConfig::GetInstance()->IsNearpin() ||
                      RPGolConfig::GetInstance()->IsOnepat();

    if (retry) {
        mIsZoom = false;
        mZoomRate = 0.0f;
        return;
    }

    const RPGolVec3& rBallPos =
        RPGolBallManager::GetInstance()->GetCurrentBall()->GetPos();
    const RPGolVec3& rPinPos = GetPinPos();
    const RPGolVec3& rTarget = RPGolConfig::GetMapTarget();
    RPGolVec3 teePos = RPGolFieldManager::GetCommonTeePos();
    RPGolPlayer* pPlayer =
        RPGolPlayerManager::GetInstance()->GetCurrentPlayer();

    // Zoom in when the ball is closer to the pin than half the hole
    f32 holeDist = Dist(&rPinPos, &teePos);
    f32 ballDist = Dist(&rPinPos, &rBallPos);
    mIsZoom = ballDist < 0.5f * holeDist;

    mpDir->x.Set(1.0f, 0.0f, 0.0f);
    mpDir->y.Set(0.0f, 0.0f, -1.0f);
    mpDir->z.Set(0.0f, 1.0f, 0.0f);

    mHoleScale = RPGolDrawManager::GetInstance()->CalcMapScale(
        Abs(rTarget.x - teePos.x), Abs(rTarget.z - teePos.z), MAP_MARGIN,
        MAP_SCALE_MIN);
    mBallScale = RPGolDrawManager::GetInstance()->CalcMapScale(
        Abs(rPinPos.x - rBallPos.x), Abs(rPinPos.z - rBallPos.z), MAP_MARGIN,
        MAP_SCALE_MIN);

    if (!isPinEvent && pPlayer->IsOnGreen()) {
        // Only the first shot on the green shows the zoom. After that the map
        // starts at the end of it.
        if (pPlayer->mIsMapZoomed) {
            mZoomRate = 1.0f;
        } else {
            pPlayer->mIsMapZoomed = true;
            mZoomRate = 0.0f;
        }
    } else {
        mZoomRate = 0.0f;
    }

    mWait = WAIT_FRAME + 1;
}

/**
 * @brief Starts the camera. The zoom, if there is one, follows
 * after WAIT_FRAME frames
 */
void RPGolCameraMap::StartZoom() {
    mWait = WAIT_FRAME;
}

/**
 * @brief Starts the camera at the end of the zoom
 */
void RPGolCameraMap::StartZoomed() {
    mWait = 0;
    mZoomRate = 1.0f;
}

/**
 * @brief Tests whether the camera has been started for this shot
 */
BOOL RPGolCameraMap::IsStarted() const {
    return mWait <= WAIT_FRAME;
}

/**
 * @brief Updates the zoom, and moves the map
 */
void RPGolCameraMap::Calc() {
    // Training or fitness test, hitting the green or putting
    BOOL isPinEvent = RPGolConfig::GetInstance()->IsNearpin() ||
                      RPGolConfig::GetInstance()->IsOnepat();

    if (mWait > WAIT_FRAME) {
        return;
    }

    const RPGolBall* pBall = RPGolBallManager::GetInstance()->GetCurrentBall();
    const RPGolVec3& rBallPos = pBall->GetPos();
    RPGolVec3 pinPos = GetPinPos();
    const RPGolVec3& rTarget = RPGolConfig::GetMapTarget();
    RPGolVec3 teePos = RPGolFieldManager::GetInstance()->GetTeePos();
    if (!isPinEvent) {
        RPGolConfig::OffsetMapPos(&teePos);
    }

    // Once the ball is shot, keep the map as it is
    if (!pBall->mIsReady) {
        return;
    }

    // Zoom, with a sound until the player addresses the ball
    if (mIsZoom) {
        if (mWait == 0) {
            AddTo(mZoomRate, 0.025f, 1.0f);
            if (mZoomRate < 1.0f) {
                mWait = 1;
            }

            if (!IsAddress(
                    RPGolPlayerManager::GetInstance()->GetCurrentPlayer()) &&
                !RPGolConfig::IsHideInfo()) {
                mpSound->holdSound(static_cast<u32>(0x4C),
                                   1 << RPGolPlayerManager::GetInstance()
                                            ->GetCurrentPlayer()
                                            ->mChannel);
            }
        }
        mWait--;
    }

    // Move from the area between tee and target to the one between ball and pin
    RPGolVec3 from;
    RPGolUtlVec::SmoothStep(teePos, rBallPos, &from, mZoomRate);
    RPGolUtlVec::SmoothStep(rTarget, pinPos, &pinPos, mZoomRate);
    nw4r::math::VEC3Lerp(mpPos, &from, &pinPos, 0.5f);
    mpPos->y = CAMERA_Y;

    f32 scale = mHoleScale;
    if (!isPinEvent) {
        RPGolConfig::OffsetMapScale(&scale);
    }
    RPGolDrawManager::GetInstance()->SetMapScale(
        SmoothStep(scale, mBallScale, mZoomRate));
}

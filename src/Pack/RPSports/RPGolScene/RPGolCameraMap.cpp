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
static inline bool IsUnk74Set(const RPGolPlayer* pPlayer) {
    return 0.0f != pPlayer->unk74;
}
static inline f32 Abs(f32 x) {
    return x > 0.0f ? x : -x;
}
static inline f32 Dist(const RPGolVec3* pA, const RPGolVec3* pB) {
    return nw4r::math::FSqrt(nw4r::math::VEC3DistSq(pA, pB));
}
/**
 * @brief Interpolates with a slow start and end
 */
static inline f32 SmoothStep(f32 from, f32 to, f32 t) {
    return from + (2.0f * t - 3.0f) * (t * (t * (from - to)));
}

RPGolCameraMap::~RPGolCameraMap() {}

RPGolCameraMap::RPGolCameraMap() {
    mType = EType_Map;

    // Look down
    mpDir->x.Set(1.0f, 0.0f, 0.0f);
    mpDir->y.Set(0.0f, 0.0f, -1.0f);
    mpDir->z.Set(0.0f, 1.0f, 0.0f);
    mpPos->Set(0.0f, 5000.0f, 0.0f);

    mpSound = new RPGolSystemSound();
}

// NOTE: Only registers differ: the pin is in r26 and the player in r27, and the
// original has them the other way around. Tried: the order and the types of the
// locals, helpers for the distances and for the scales.
void RPGolCameraMap::SetupShot(int player) {
    BOOL fixed = RPGolConfig::GetInstance()->IsNearpin() ||
                 RPGolConfig::GetInstance()->IsOnepat();

    if (player != 0) {
        mIsZoom = false;
        mZoomRate = 0.0f;
        return;
    }

    const RPGolVec3& rBallPos =
        RPGolBallManager::GetInstance()->GetCurrentBall()->GetPos();
    const RPGolVec3& rPinPos = RPGolFieldManager::GetInstance()->GetPinPos();
    const RPGolVec3& rTarget = RPGolConfig::GetMapTarget();
    RPGolVec3 teePos = RPGolFieldManager::GetCommonTeePos();
    RPGolPlayer* pPlayer =
        RPGolPlayerManager::GetInstance()->GetCurrentPlayer();

    f32 holeDist = Dist(&rPinPos, &teePos);
    f32 ballDist = Dist(&rPinPos, &rBallPos);
    mIsZoom = ballDist < 0.5f * holeDist;

    mpDir->x.Set(1.0f, 0.0f, 0.0f);
    mpDir->y.Set(0.0f, 0.0f, -1.0f);
    mpDir->z.Set(0.0f, 1.0f, 0.0f);

    mHoleScale = RPGolDrawManager::GetInstance()->CalcMapScale(
        Abs(rTarget.x - teePos.x), Abs(rTarget.z - teePos.z), 1.5f, 1.3f);
    mBallScale = RPGolDrawManager::GetInstance()->CalcMapScale(
        Abs(rPinPos.x - rBallPos.x), Abs(rPinPos.z - rBallPos.z), 1.5f, 1.3f);

    if (!fixed && pPlayer->IsOnGreen()) {
        // The zoom is shown only for the first shot on the green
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

void RPGolCameraMap::StartZoom() {
    mWait = WAIT_FRAME;
}

void RPGolCameraMap::StartZoomed() {
    mWait = 0;
    mZoomRate = 1.0f;
}

BOOL RPGolCameraMap::IsStarted() const {
    return mWait <= WAIT_FRAME;
}

void RPGolCameraMap::Calc() {
    BOOL fixed = RPGolConfig::GetInstance()->IsNearpin() ||
                 RPGolConfig::GetInstance()->IsOnepat();

    if (mWait > WAIT_FRAME) {
        return;
    }

    const RPGolBall* pBall = RPGolBallManager::GetInstance()->GetCurrentBall();
    const RPGolVec3& rBallPos = pBall->GetPos();
    RPGolVec3 pinPos = RPGolFieldManager::GetInstance()->GetPinPos();
    const RPGolVec3& rTarget = RPGolConfig::GetMapTarget();
    RPGolVec3 teePos = RPGolFieldManager::GetInstance()->fn_802922EC();
    if (!fixed) {
        RPGolConfig::OffsetMapPos(&teePos);
    }

    if (!pBall->mIsReady) {
        return;
    }

    if (mIsZoom) {
        if (mWait == 0) {
            AddTo(mZoomRate, 0.025f, 1.0f);
            if (mZoomRate < 1.0f) {
                mWait = 1;
            }

            if (!IsUnk74Set(
                    RPGolPlayerManager::GetInstance()->GetCurrentPlayer()) &&
                !RPGolConfig::IsDebugMode()) {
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
    mpPos->y = 5000.0f;

    f32 scale = mHoleScale;
    if (!fixed) {
        RPGolConfig::OffsetMapAngle(&scale);
    }
    RPGolDrawManager::GetInstance()->SetMapScale(
        SmoothStep(scale, mBallScale, mZoomRate));
}

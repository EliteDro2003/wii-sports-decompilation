#include <Pack/RPSports/RPGolScene/RPGolCameraPlace.h>

#include <Pack/RPGraphics/RPGrpCamera.h>
#include <Pack/RPSports/RPGolScene/RPGolBallManager.h>
#include <Pack/RPSports/RPGolScene/RPGolClubManager.h>
#include <Pack/RPSports/RPGolScene/RPGolConfig.h>
#include <Pack/RPSports/RPGolScene/RPGolDrawManager.h>
#include <Pack/RPSports/RPGolScene/RPGolFieldManager.h>
#include <Pack/RPSports/RPGolScene/RPGolKColManager.h>
#include <Pack/RPSports/RPGolScene/RPGolMath.h>
#include <Pack/RPSports/RPGolScene/RPGolPlayerManager.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlInline.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlVec.h>

#include <cstring>

//! Frames after which the camera has turned to the pin
#define PIN_WAIT 5

#define DEG_TO_RAD (NW4R_MATH_PI / 180.0f)

static inline f32 Max(f32 a, f32 b) {
    return a > b ? a : b;
}
static inline f32 Abs(f32 x) {
    return x > 0.0f ? x : -x;
}
static inline f32 Dist(const RPGolVec3& rA, const RPGolVec3& rB) {
    return nw4r::math::FSqrt(nw4r::math::VEC3DistSq(&rA, &rB));
}
static inline f32 Len(const RPGolVec3& rVec) {
    return nw4r::math::VEC3Len(&rVec);
}
static inline f32 Len(const RPGolVec2& rVec) {
    return nw4r::math::FSqrt(rVec.LenSq());
}
static inline f32 Approach(f32 x, f32 target, f32 t) {
    return x + t * (target - x);
}
static inline void LerpTo(f32& rX, f32 target, f32 t) {
    rX = rX + t * (target - rX);
}

static inline void LerpTo(RPGolVec3& rVec, const RPGolVec3& rTarget,
                          const RPGolVec3& rRate) {
    rVec.x += rRate.x * (rTarget.x - rVec.x);
    rVec.y += rRate.y * (rTarget.y - rVec.y);
    rVec.z += rRate.z * (rTarget.z - rVec.z);
}

/**
 * @brief Gets the angle between two directions in degrees
 */
static inline f32 GetAngleDeg(const RPGolVec2& rA, const RPGolVec2& rB) {
    return (1.0f / DEG_TO_RAD) * Abs(RPGolMath::GetAngle(rA, rB));
}

/**
 * @brief Tests for the target modes
 */
static inline BOOL IsTargetMode(const RPGolConfig* pConfig) {
    BOOL target = TRUE;
    if (pConfig->GetMode() != RPGolConfig::EMode_TrainingTarget &&
        pConfig->GetMode() != RPGolConfig::EMode_PhysicalTarget) {
        target = FALSE;
    }
    return target;
}
static inline f32 GetMaxHeight(BOOL target) {
    return target ? 100.0f : 50.0f;
}
static inline f32 GetMinHeight(BOOL target) {
    return target ? 50.0f : 25.0f;
}

// NOTE: These take the ball. With its members as arguments, the registers of
// Start are swapped.
/**
 * @brief Tests whether the shot ends in a state in which it failed
 */
static inline BOOL IsEndDangerState(const RPGolBall* pBall) {
    return pBall->mEndState == RPGolBall::EState_Water ||
           pBall->mEndState == RPGolBall::EState_3;
}
/**
 * @brief Tests whether the shot ends on bad ground
 */
static inline BOOL IsEndDangerAttr(const RPGolBall* pBall) {
    return pBall->mEndAttr == RPGolKColManager::EAttribute_Bunker ||
           pBall->mEndAttr == RPGolKColManager::EAttribute_OB ||
           pBall->mEndAttr == RPGolKColManager::EAttribute_SandOB;
}
static inline BOOL IsEndDanger(const RPGolBall* pBall) {
    return IsEndDangerState(pBall) || IsEndDangerAttr(pBall);
}

static inline f32 DotXZ(const RPGolVec2& rDir, const RPGolVec3& rVec) {
    RPGolVec2 vec;
    RPGolMath::GetXZ(&vec, rVec);
    return rDir.Dot(vec);
}
static inline f32 GetDistSqXZ(const RPGolVec2& rA, const RPGolVec3& rB) {
    RPGolVec2 dir;
    RPGolMath::SubXZ(&dir, rA, rB);
    return dir.LenSq();
}
static inline bool IsLess(f32 a, f32 b) {
    return a < b;
}

// NOTE: Without this, the registers of the pin position are swapped
static inline const RPGolVec3& GetPinPos() {
    return RPGolFieldManager::GetInstance()->GetPinPos();
}

/**
 * @brief Gets the distance of the shot to the pin
 */
static inline f32 GetPinDist() {
    const RPGolVec3& rNearPos =
        RPGolBallManager::GetInstance()->GetCurrentBall()->mNearestPos;
    const RPGolVec3& rPinPos = RPGolFieldManager::GetInstance()->GetPinPos();
    return Len(RPGolVec2(rNearPos.x - rPinPos.x, rNearPos.z - rPinPos.z));
}

RPGolCameraPlace::~RPGolCameraPlace() {}

RPGolCameraPlace::RPGolCameraPlace() {
    mType = EType_Place;
}

// NOTE: Not matching. Only the registers of IsEndDangerAttr differ (r3 and r4).
// Tried about 170 forms of it: the test as a switch, with a result or by value,
// getters, members of the ball, other orders and types, and other splits. With
// the attribute in a local before the test of the state, the registers are right
// but its load moves up.
// Found by match.py permute: it matches when IsEndDangerAttr copies pBall into a
// local and that into a second local. Nobody writes that, so it is not used. More
// inline levels, one copy, and references instead of the copies do not match.
void RPGolCameraPlace::Start() {
    const RPGolBall* pBall = RPGolBallManager::GetInstance()->GetCurrentBall();

    mPinFrame = 0;
    mpTarget = NULL;

    *mpPos = FindPlace(pBall->mLandPos, pBall->mEndPos, IsEndDanger(pBall));

    int frame = pBall->GetFrame();
    int land = pBall->mLandFrame;
    int end = pBall->mEndFrame;
    BOOL target = RPGolConfig::GetInstance()->IsTarget();
    f32 height = 0.5f * (GetMaxHeight(target) - GetMinHeight(target));

    if (frame < land) {
        int roll = end - land;
        f32 offset = RPGolUtlInline::Clamp(
            RPGolUtlInline::Map(0.0f, height, 0.0f, 200.0f, roll), 0.0f,
            height);
        mStartHeight = mpPos->y + offset;
        mEndHeight = mpPos->y - offset;
    } else {
        mEndHeight = mStartHeight = mpPos->y - height;
    }
    mpPos->y = mStartHeight;

    mStartBallPos = pBall->GetPos();
    mTargetVel = pBall->mVelocity;
    GetTarget(&mTarget, GetNearRate());

    f32 len = Len(mTarget - *mpPos);
    mView.fovy =
        RPGolUtlInline::MapClamp(42.0f, DEFAULT_FOVY, 1000.0f, 100.0f, len);

    nw4r::math::MTX34 mtx;
    C_MTXLookAt(mtx, *mpPos, RPGolUtlVec::Y, mTarget);
    PSMTXInverse(mtx, mtx);
    mView.SetMtx(mtx);

    RPGolDrawManager::GetInstance()->ResetAlpha();
    RPGolFieldManager::GetInstance()->fn_80292678(this);
    RPGolFieldManager::GetInstance()->EnableShadow();
}

void RPGolCameraPlace::StartFrom(const RPGolCameraBase* /* pCamera */) {
    Start();
}

void RPGolCameraPlace::Calc() {
    const RPGolBall* pBall = RPGolBallManager::GetInstance()->GetCurrentBall();
    const RPGolVec3& rPinPos = GetPinPos();
    const RPGolVec3& rBallPos = pBall->GetPos();
    int frame = pBall->mFrame;
    int land = pBall->mLandFrame;
    int end = pBall->mEndFrame;

    RPGolVec2 pinDir;
    RPGolMath::SubXZ(&pinDir, *mpPos, rPinPos);
    RPGolVec2 ballDir;
    RPGolMath::SubXZ(&ballDir, *mpPos, rBallPos);
    f32 ballAngle = GetAngleDeg(ballDir, pinDir);
    RPGolVec2 targetDir;
    RPGolMath::SubXZ(&targetDir, *mpPos, mTarget);
    f32 targetAngle = GetAngleDeg(targetDir, pinDir);

    // Show also the pin when the ball lies near it
    if (!pBall->mIsMoving && pBall->mState == RPGolBall::EState_Normal &&
        mPinFrame == 0 && Dist(rBallPos, rPinPos) < 450.0f &&
        ballAngle < 67.5f && targetAngle > 0.5f * (0.9f * mView.fovy) &&
        !RPGolConfig::GetInstance()->IsTarget()) {
        mPinFrame = 1;
    }
    if (mPinFrame > 0) {
        mPinFrame++;
    }

    f32 rate = GetNearRate();
    RPGolVec3 target;
    GetTarget(&target, rate);

    if (mPinFrame > PIN_WAIT) {
        LerpTo(mView.fovy, ballAngle / 0.9f, GetPinRate(mPinFrame));
    } else {
        f32 fovy = 300.0f / (1.0f + Len(mTarget - *mpPos));
        fovy = RPGolUtlInline::Clamp(
            DEFAULT_FOVY + rate * (fovy - DEFAULT_FOVY), 10.0f, DEFAULT_FOVY);
        LerpTo(mView.fovy, fovy, mView.fovy > fovy ? 0.02f : 0.008f);
    }

    bool landed = frame > land;
    if (landed) {
        if (RPGolConfig::GetInstance()->IsTarget()) {
            target.y = pBall->mLandPos.y;
        } else if (pBall->mGroundAttr != RPGolKColManager::EAttribute_Cliff) {
            RPGolVec2 pos;
            RPGolMath::GetXZ(&pos, target);
            if (RPGolKColManager::GetInstance()->FindGround(pos, &target, NULL,
                                                            NULL, NULL)) {
                target.y += RPGolBall::fn_8029792C();
            }
        }

        int duration = static_cast<int>(end - 0.65f * land) + 1;
        int time = frame - land;
        if (time <= duration) {
            f32 dur = duration;
            LerpTo(mpPos->y,
                   RPGolUtlInline::Map(mStartHeight, mEndHeight + -5.0f * rate,
                                       0.0f, dur, time),
                   0.04f);
        }
        target.y += RPGolUtlInline::Map(10.0f, 0.0f, 0.0f, duration, time);
    } else {
        target.y += 10.0f;
    }

    if (!landed || end - frame > 60) {
        RPGolVec3 prev = mTarget;
        LerpTo(mTarget, target, RPGolVec3(0.5f, 0.1f, 0.5f));
        mTargetVel.Set(mTarget.x - prev.x, 0.0f, mTarget.z - prev.z);
    } else {
        // The ball stops soon
        u16 attr = pBall->mAttr;
        f32 damp = 0.988f;
        BOOL cupIn;
        bool away = RPGolUtlVec::Dot(rBallPos - rPinPos, mTargetVel) > 0.0f;
        cupIn = pBall->IsInCup();
        if (cupIn) {
            // Whether the camera has turned past the pin
            cupIn = RPGolUtlVec::Dot(rPinPos - mTarget, mTargetVel) < 0.0f;
        }

        if (pBall->IsInCup() || attr == RPGolKColManager::EAttribute_Bunker) {
            damp = cupIn ? 0.9f : 0.95f;
        } else if (pBall->IsOnGreen() || away) {
            damp = 0.975f;
        }

        mTargetVel *= damp;
        mTarget += mTargetVel;

        if (mPinFrame > PIN_WAIT) {
            RPGolVec3 move = target - mTarget;
            move *= GetPinRate(mPinFrame);
            if (cupIn) {
                move *= 3.0f;
            } else {
                move.y = 0.0f;
            }
            mTarget += move;
        }
    }

    nw4r::math::MTX34 mtx;
    C_MTXLookAt(mtx, *mpPos, RPGolUtlVec::Y, mTarget);
    PSMTXInverse(mtx, mtx);
    mView.SetMtx(mtx);
}

bool RPGolCameraPlace::IsBallInRange(const RPGolCameraBase* /* pCamera */) {
    const RPGolBall* pBall = RPGolBallManager::GetInstance()->GetCurrentBall();

    if (!pBall->IsPredicted()) {
        return false;
    }
    if (pBall->mEndState == RPGolBall::EState_OB) {
        return false;
    }

    int frame = pBall->mFrame;
    int land = pBall->mLandFrame;
    int end = pBall->mEndFrame;

    int min = 45;
    int before = 20;
    if (pBall->mIsSimHitPin && RPGolClubManager::GetInstance()->GetClubType() ==
                                   RPGolClubManager::EClub_WD) {
        min = 30;
        before = 28;
    }

    if (frame < min) {
        return false;
    }
    if (frame > land - before && frame < land + 20) {
        return false;
    }
    if (frame > end - 60) {
        return false;
    }
    if (frame < land - 120) {
        return false;
    }
    if (frame > land && frame < land + 30 && frame < end - 21) {
        return false;
    }

    const RPGolVec3& rStartPos =
        RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->GetBallPos();
    return !(RPGolVec2(rStartPos.x - pBall->mEndPos.x,
                       rStartPos.z - pBall->mEndPos.z)
                 .LenSq() < 10000.0f);
}

RPGolVec3 RPGolCameraPlace::FindPlace(const RPGolVec3& rLandPos,
                                      const RPGolVec3& rEndPos, BOOL danger) {
    const RPGolVec3& rStartPos =
        RPGolPlayerManager::GetInstance()->GetCurrentPlayer()->GetBallPos();
    const RPGolBall* pBall = RPGolBallManager::GetInstance()->GetCurrentBall();

    RPGolVec2 land;
    RPGolMath::GetXZ(&land, rLandPos);
    RPGolVec2 dir;
    RPGolMath::SubXZ(&dir, rStartPos, land);
    RPGolMath::Normalize(&dir);

    f32 dist = DotXZ(dir, rEndPos - rLandPos);

    f32 angle = NW4R_MATH_DEG_TO_RAD(30.0f);
    if (pBall->IsPredicted() && pBall->mIsSimHitPin &&
        RPGolClubManager::GetInstance()->GetClubType() ==
            RPGolClubManager::EClub_WD) {
        danger = TRUE;
        angle += NW4R_MATH_PI;
    }

    RPGolVec2 right;
    RPGolMath::Rotate(dir, &right, angle);
    RPGolVec2 left;
    RPGolMath::Rotate(dir, &left, -angle);

    dist = RPGolUtlInline::Clamp(dist * (danger ? 0.9f : 0.5f), 200.0f, 500.0f);
    right.x = land.x + right.x * dist;
    right.y = land.y + right.y * dist;
    left.x = land.x + left.x * dist;
    left.y = land.y + left.y * dist;

    // Use the side that is farther from the end of the shot
    RPGolVec2 pos;
    pos = right;
    if (IsLess(GetDistSqXZ(right, rEndPos), GetDistSqXZ(left, rEndPos))) {
        pos = left;
    }

    if (strcmp(RPGolConfig::GetCourseName(), "fc9") == 0 &&
        GetPinDist() < 300.0f) {
        pos = left;
    }

    RPGolVec3 place;
    if (!RPGolKColManager::GetInstance()->FindGround(pos, &place, NULL, NULL,
                                                     NULL)) {
        place.Set(pos.x, rLandPos.y, pos.y);
    }

    BOOL target = IsTargetMode(RPGolConfig::GetInstance());
    f32 height = Max(place.y, Max(rEndPos.y, rLandPos.y));
    f32 center = 0.5f * (GetMaxHeight(target) + GetMinHeight(target));
    place.y = height + center;
    return place;
}

f32 RPGolCameraPlace::VF_0xC(const RPGolBall* pBall) {
    return Max(GetDepth(mStartBallPos), GetDepth(pBall->mEndPos));
}

RPGolVec3 RPGolCameraPlace::GetMiddle(const RPGolVec3& rA,
                                      const RPGolVec3& rB) {
    RPGolVec3 out;
    nw4r::math::VEC3Lerp(&out, &rA, &rB, 0.5f);
    return out;
}

void RPGolCameraPlace::GetTarget(RPGolVec3* pOut, f32 rate) {
    const RPGolVec3& rBallPos =
        RPGolBallManager::GetInstance()->GetCurrentBall()->GetPos();

    if (mpTarget != NULL) {
        nw4r::math::VEC3Lerp(pOut, &rBallPos, mpTarget, mTargetRate);
        pOut->y = mpTarget->y;
        mTargetRate = Approach(mTargetRate, 1.0f, 0.02f);
    } else if (mPinFrame > PIN_WAIT) {
        *pOut = GetMiddle(rBallPos,
                          GetPinPos());
    } else {
        nw4r::math::VEC3Lerp(pOut, &rBallPos,
                             &GetPinPos(),
                             0.8f * rate);
    }
}

f32 RPGolCameraPlace::GetNearRate() const {
    if (RPGolConfig::GetInstance()->IsTarget()) {
        return 0.0f;
    }

    // NOTE: The original computes the length of the velocity, but does not use
    // it
    const RPGolVec3& rBallPos =
        RPGolBallManager::GetInstance()->GetCurrentBall()->GetPos();
    const RPGolVec3& rPinPos = GetPinPos();
    f32 dist = 1.0f + Dist(rBallPos, rPinPos);
    dist += 0.0f * Len(RPGolVec2(mTargetVel.x, mTargetVel.z));
    return RPGolUtlInline::Clamp(
        RPGolUtlInline::MapBias(0.15f, 0.0f, 1.0f, 300.0f, 5.0f, dist), 0.0f,
        1.0f);
}

f32 RPGolCameraPlace::GetPinRate(int frame) {
    f32 time = frame - PIN_WAIT;
    return RPGolUtlInline::Clamp(
        RPGolUtlInline::Map(0.0f, 0.007f, 0.0f, 45.0f, time), 0.0f, 0.007f);
}

void RPGolCameraPlace::SetTarget(const RPGolVec3* pTarget) {
    mpTarget = pTarget;
    mTargetRate = 0.0f;
}

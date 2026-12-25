#include <Pack/RPSports/RPBoxScene/RPBoxBodyPart.h>
#include <Pack/RPSports/RPBoxScene/RPBoxBoxer.h>
#include <Pack/RPSports/RPBoxScene/RPBoxCurve.h>
#include <Pack/RPSports/RPBoxScene/RPBoxPunch.h>
#include <Pack/RPSports/RPBoxScene/RPBoxPunchHit.h>
#include <Pack/RPSports/RPBoxScene/RPBoxUtl.h>
#include <Pack/RPUtility/RPUtlDohMath.h>
#include <Pack/RPUtility/RPUtlDohObjMgrBase.h>

namespace {

/**
 * @brief Settings of one kind of punch
 */
struct PunchParam {
    f32 damage;    // at 0x0
    f32 linRate;   // at 0x4, push of the target
    f32 angRate;   // at 0x8, turn of the target
    f32 goSpeed;   // at 0xC, scale of mGoSpeed
    f32 backSpeed; // at 0x10, scale of mBackSpeed
    f32 hitRate;   // at 0x14, speed of the stop after the hit
    f32 accel;     // at 0x18, see mAccel
    // The tilt of the controller picks both turns, in half turns
    f32 tiltMin;       // at 0x1C
    f32 tiltMax;       // at 0x20
    f32 offsetTurnMin; // at 0x24
    f32 offsetTurnMax; // at 0x28
    f32 targetTurnMin; // at 0x2C
    f32 targetTurnMax; // at 0x30
    f32 offset;        // at 0x34, scale of the curve
};

} // namespace

//! Mirrors a turn for each arm
const s8 sSideSigns[] = {1, -1};

//! In the order of RPBoxPunch::EKind
const PunchParam sParams[RPBoxPunch::EKind_Max] = {
    {5.0f, 0.5f, 1.0f, 1.0f, 1.5f, 5.0f, 0.4f, 0.0f, 0.1f, 0.0f, 0.0f, 0.0f,
     0.0f, 1.0f},
    {10.0f, 4.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.4f, 0.0f, 0.1f, 0.0f, 0.0f, -0.15f,
     -0.15f, 1.0f},
    {6.0f, 4.0f, 1.0f, 0.8f, 1.3f, 1.0f, 0.4f, -1.0f, 0.0f, -1.0f, -1.0f, 0.8f,
     0.8f, 2.0f},
    {15.0f, 5.0f, 1.0f, 0.5f, 0.7f, 0.5f, 0.08f, -1.0f, 1.0f, 1.0f, 1.2f, 1.1f,
     0.8f, 0.5f},
    {15.0f, 5.0f, 1.0f, 0.5f, 0.6f, 0.8f, 0.08f, -1.0f, 1.0f, -0.8f, -0.2f,
     0.3f, -0.3f, 0.7f},
    {0.0f, 0.0f, 0.0f, 0.3f, 0.3f, 1.0f, 1.0f, -1.0f, 1.0f, 1.4f, 1.7f, 0.37f,
     -0.37f, 0.8f},
};

// Curves of the way back, over the progress that is left, and of a miss
static RPBoxCurve sPosBack(0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f);
static RPBoxCurve sRotBack(0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f);
static RPBoxCurve sHitShake(0.0f, 0.0f, 1.0f, 1.0f, 0.0f, -1.0f);
static RPBoxCurve sOffsetBack(0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f);

// Curves of the way to the target: the position along the line, then the
// offset, which goes through two curves
static RPBoxCurve sPosGo[RPBoxPunch::EKind_Max] = {
    RPBoxCurve(0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f),
    RPBoxCurve(0.0f, 0.0f, 0.01f, 1.0f, 1.0f, 3.0f),
    RPBoxCurve(0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f),
    RPBoxCurve(0.0f, 0.0f, 0.3f, 1.0f, 1.0f, 3.0f),
    RPBoxCurve(0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 3.0f),
    RPBoxCurve(0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f),
};
static RPBoxCurve sOffsetFrame[RPBoxPunch::EKind_Max] = {
    RPBoxCurve(0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f),
    RPBoxCurve(0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f),
    RPBoxCurve(0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0.0f),
    RPBoxCurve(0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 2.0f),
    RPBoxCurve(0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0.0f),
    RPBoxCurve(0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f),
};
static RPBoxCurve sOffsetGo[RPBoxPunch::EKind_Max] = {
    RPBoxCurve(0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f),
    RPBoxCurve(0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f),
    RPBoxCurve(0.0f, 0.0f, 2.0f, 1.0f, 0.0f, -2.0f),
    RPBoxCurve(0.0f, 0.0f, 50.0f, 1.0f, -15.0f, -30.0f),
    RPBoxCurve(0.0f, 0.0f, 50.0f, 1.0f, 0.0f, -40.0f),
    RPBoxCurve(0.0f, 0.0f, 15.0f, 1.0f, 1.0f, -10.0f),
};

/**
 * @brief Blends two turns the short way around
 */
inline f32 LerpTurn(f32 ratio, f32 from, f32 to) {
    f32 diff = RPBoxWrapTurn(to - from);
    return RPBoxWrapTurn(ratio * diff + from);
}

/**
 * @brief Gets how much health one point of damage takes. The other hand takes
 * less than the main hand
 */
f32 RPBoxPunch::GetHealthRate() const {
    return 0.02f * (mFlags & EFlag_MainHand ? 1.0f : 0.8f);
}

/**
 * @brief Gets how far a punch can go
 *
 * @param isShow Whether it is only for show
 */
f32 RPBoxPunch::GetReach(int isShow) const {
    if (isShow != 0) {
        return 4.0f;
    }

    return 18.0f;
}

/**
 * @brief Gets the frame of the stop that counts as the hit: the first one, or
 * none for a dodged punch
 */
u16 RPBoxPunch::GetHitFrame() const {
    if (mResult != EResult_Dodged) {
        return 0;
    }

    return 0xFFFF;
}

/**
 * @brief Records what the punch hit and stops it
 *
 * @param pTarget Who gets the hit from ApplyHit
 * @param result EResult
 * @param pPos Position of the glove
 * @param pOtherPos Position of the collider that it hit
 * @param power How straight it hit, 0 to 1
 * @return Whether the hit counts. It does not for a punch for show, or when the
 * punch already has a target
 */
BOOL RPBoxPunch::Hit(RPBoxHitTarget* pTarget, int result,
                     const nw4r::math::VEC3* pPos,
                     const nw4r::math::VEC3* pOtherPos, f32 power) {
    if (mKind == EKind_Show || mpTarget != NULL || result == EResult_None) {
        return FALSE;
    }

    mResult = result;
    mStateMgr.ChangeState(EState_Hit);
    mpTarget = pTarget;
    mHitPower = RPBoxLerp(power, 0.1f, 1.0f);
    mHitOtherPos = *pOtherPos;
    mHitPos = *pPos;
    nw4r::math::VEC3Scale(&mForce, &mDir, mForceRate);

    // The more damage, the longer the stop
    f32 damage = GetDamage();
    mHitStop = 1.5f * damage;

    switch (mResult) {
    case EResult_Glove: {
        mBackSpeed = 0.6f;
        break;
    }

    case EResult_Dodged: {
        mHitStop = 8;
        break;
    }

    case EResult_Head:
    case EResult_Body:
    case EResult_Sandbag:
    case EResult_10: {
        const u16& flags = mFlags;
        mBackSpeed = 1.0f;
        if (flags & EFlag_Counter || flags & EFlag_DodgeCounter) {
            mStrength = RPBoxHitStrength_Counter;
        } else if (mFlags & EFlag_First || damage <= 3.0f) {
            mStrength = RPBoxHitStrength_Light;
        } else if (damage <= 7.0f) {
            mStrength = RPBoxHitStrength_Middle;
        } else {
            mStrength = RPBoxHitStrength_Hard;
        }
        break;
    }

    case EResult_Mitt:
    case EResult_MittFoul: {
        mHitStop = 10;
        mBackSpeed = 0.8f;
        break;
    }

    case EResult_MeetPunch: {
        mBackSpeed = 0.6f;
        break;
    }

    case EResult_Cross: {
        mHitStop = 1;
        mBackSpeed = 0.2f;
        break;
    }

    default: {
        break;
    }
    }

    return TRUE;
}

/**
 * @brief Makes the stop twice as long, for a boxer without stamina
 */
void RPBoxPunch::SetTired() {
    mFlags |= EFlag_Tired;
    mHitStop *= 2;
}

/**
 * @brief Takes away the stop of a punch that is still on its way
 * @details RPBoxArm only calls it after the hit, so it does nothing.
 */
void RPBoxPunch::ClearHitStop() {
    if (mStateMgr.GetState() == EState_Go) {
        mHitStop = 0;
        mBackSpeed = 0.8f;
    }
}

/**
 * @brief Gives the punch to the target that it hit, once
 */
void RPBoxPunch::ApplyHit() {
    BOOL isEnd = FALSE;
    mFlags &= ~EFlag_TargetDown;

    if (mpTarget != NULL) {
        isEnd = mpTarget->Hit(reinterpret_cast<const RPBoxPunchHit*>(this),
                              10.0f * sParams[mKind].linRate,
                              sParams[mKind].angRate);
        mpTarget = NULL;
    }

    if (isEnd) {
        mFlags |= EFlag_TargetDown;
    }
}

/**
 * @brief Ends the punch, when the arm is back or the boxer goes down
 */
void RPBoxPunch::Cancel() {
    Reset();
}

/**
 * @brief Moves the arm along the punch by one simulation step
 *
 * @param[in,out] pRatio Progress of the punch, 0 at the guard, 1 at the target
 * @param[out] pPosRatio Progress of the position
 * @param[out] pRotRatio Progress of the rotation
 * @param min Lowest progress on the way back
 */
void RPBoxPunch::CalcRatio(f32* pRatio, f32* pPosRatio, f32* pRotRatio,
                           f32 min) {
    f32 step = mSpeed * mDistanceInv * RPUtlDohObjMgrBase::GetStep();

    switch (mStateMgr.GetState()) {
    case EState_Go: {
        mSpeed = RPBoxLerp(mAccel, mSpeed, mGoSpeed * sParams[mKind].goSpeed);
        *pRatio += step * RPBoxLerp(mPower, 0.4f, 1.0f);
        *pPosRatio = sPosGo[mKind].Get(*pRatio);
        mOffsetRatio =
            sParams[mKind].offset *
            sOffsetGo[mKind].Get(sOffsetFrame[mKind].Get(*pPosRatio));
        *pRotRatio = RPBoxGetRatio(*pRatio, 0.0f, 0.4f);
        mHitRatio = *pRatio;
        mHitPosRatio = *pPosRatio;
        mHitRotRatio = *pRotRatio;
        mHitOffsetRatio = mOffsetRatio;
        break;
    }

    case EState_Hit: {
        // A miss swings a little further and back
        if (mResult == EResult_None) {
            *pPosRatio = 0.1f * sHitShake.Get(mStopRatio) + mHitPosRatio;
            *pRotRatio = mHitRotRatio;
        }
        break;
    }

    case EState_Back: {
        if (mHitRatio > 0.0f) {
            f32 ratio = *pRatio / mHitRatio;
            mSpeed = mBackSpeed * sParams[mKind].backSpeed;
            *pRatio -= step;
            if (*pRatio <= min) {
                *pRatio = min;
            }
            mOffsetRatio = mHitOffsetRatio * sOffsetBack.Get(ratio);
            *pPosRatio = mHitPosRatio * sPosBack.Get(ratio);
            *pRotRatio = mHitRotRatio * sRotBack.Get(ratio);
        }
        break;
    }

    default: {
        break;
    }
    }

    if (mResult == EResult_Cross) {
        *pPosRatio = -*pRatio * (*pRatio - 2.0f);
        *pRotRatio = *pRatio;
    }

    nw4r::math::VEC3Scale(&mOffset, &mOffsetDir, mOffsetRatio);
    nw4r::math::VEC3TransformNormal(&mOffset, &mMtx, &mOffset);
}

/**
 * @brief Calculates the rotation of the glove at the target
 * @details Z goes along the punch, mTargetTurn turns the glove around it.
 *
 * @param[out] pMtx Matrix
 */
void RPBoxPunch::CalcTarget(nw4r::math::MTX34* pMtx) {
    nw4r::math::VEC3 axisX;
    axisX.x = mMtx._01;
    axisX.y = mMtx._11;
    axisX.z = mMtx._21;
    nw4r::math::MTX34 rot;
    PSMTXRotAxisRad(rot, mDir,
                    NW4R_MATH_PI * (-sSideSigns[mSide] * mTargetTurn));
    axisX *= sSideSigns[mSide];
    nw4r::math::VEC3TransformNormal(&axisX, &rot, &axisX);
    RPBoxMtxSetAxes(pMtx, &axisX, NULL, &mDir);
    RPUtlDohMath::MTX34Normalize(pMtx, pMtx, RPUtlDohMath::AxisOrder_ZX);
}

/**
 * @brief Starts a punch
 * @details The first straight of a combination is weak: a jab with the other
 * hand, half of the damage with the main hand.
 *
 * @bug mAccel uses mKind before it has the new kind. Cancel has set it back to
 * the jab, so an uppercut and a hook speed up as fast as a jab, not slowly as
 * the table says. Each of them arrives about one frame too early. A punch for
 * show speeds up a little too slowly. The others have the value of the jab.
 *
 * @param kind EKind
 * @param pTilt Tilt of the controller
 * @param pPos Start of the punch
 * @param pTarget End of the punch
 * @param pMtx Matrix of the boxer
 * @param isMainHand Whether the main hand punches
 * @param combo Number of punches before this one in the combination
 * @param power Power of the swing
 * @param rate Scale of the acceleration, always 1
 * @param nearRatio How close together the gloves of the boxer are, scales the
 * power
 */
void RPBoxPunch::Start(int kind, const nw4r::math::VEC3* pTilt,
                       const nw4r::math::VEC3* pPos, const RPBoxPose* pTarget,
                       const nw4r::math::MTX34* pMtx, BOOL isMainHand,
                       u16 combo, f32 power, f32 rate, f32 nearRatio) {
    // Direction and length of the line
    mFlags = 0;
    mTilt = *pTilt;
    nw4r::math::VEC3 up;
    up.x = pMtx->_01;
    up.y = pMtx->_11;
    up.z = pMtx->_21;
    nw4r::math::VEC3Sub(&mDir, &pTarget->pos, pPos);
    mDistanceInv = 1.0f / PSVECMag(mDir);
    nw4r::math::VEC3Scale(&mDir, &mDir, mDistanceInv);

    if (isMainHand) {
        mFlags |= EFlag_MainHand;
    }

    // Power
    power *= nearRatio;
    mNearRatio = nearRatio;
    if (power <= 0.1f) {
        power = 0.1f;
    }

    if (kind == EKind_Show) {
        power = 1.0f;
        rate = 1.0f;
    }

    f32 scale = 1.0f;
    mStartPos = *pPos;
    mTargetPos = pTarget->pos;
    mAccel = RPBoxLerp(rate, 0.02f, sParams[mKind].accel);
    mPower = power;
    mCombo = combo;

    // Weaker start of a combination
    if (combo == 0 && kind == EKind_Straight) {
        mFlags |= EFlag_First;
        if (!isMainHand) {
            kind = EKind_Jab;
        }
        if (isMainHand) {
            scale = 0.5f;
        }
    }

    PSMTXIdentity(mMtx);
    RPBoxMtxSetAxes(&mMtx, NULL, &up, &mDir);
    RPUtlDohMath::MTX34Normalize(&mMtx, &mMtx, RPUtlDohMath::AxisOrder_ZY);

    // Values of the kind, and a fresh result
    mKind = kind;
    unkDC = 0.0f;
    mHitPower = 0.0f;
    mHitRatioMax = 1.0f;
    mHitRatio = 0.0f;
    mHitPosRatio = 0.0f;
    mHitRotRatio = 0.0f;
    mDamageRate = scale * sParams[kind].damage;
    mForceRate = 1.0f;
    mResult = EResult_None;
    mStrength = RPBoxHitStrength_None;
    mStartFrame = 0;
    mDamageBase = 0.0f;
    mStopRatio = 0.0f;
    mForce = mHitPos = mHitOtherPos = RPUtlDohMath::VEC3_ZERO;
    mStateMgr.ChangeState(EState_Go);
    mSpeed = 0.0f;
    mGoSpeed = 1.8f;
    mBackSpeed = 0.8f;
    unk104 = 0.0f;
    mHitStop = 3;
    mpTarget = NULL;

    // The tilt turns the glove, and picks the side of the curve
    f32 ratio =
        RPBoxGetRatio(mTilt.y, sParams[kind].tiltMin, sParams[kind].tiltMax);
    mTargetTurn = LerpTurn(ratio, sParams[kind].targetTurnMin,
                           sParams[kind].targetTurnMax);
    mOffsetTurn = LerpTurn(ratio, sParams[mKind].offsetTurnMin,
                           sParams[mKind].offsetTurnMax);

    nw4r::math::MTX34 rot;
    PSMTXRotRad(rot, 'z', NW4R_MATH_PI * (sSideSigns[mSide] * mOffsetTurn));
    nw4r::math::VEC3TransformNormal(&mOffsetDir, &rot, &RPUtlDohMath::AXIS_YP);
    mOffset = RPUtlDohMath::VEC3_ZERO;
    mOffsetRatio = 0.0f;
}

/**
 * @brief Runs the state by one simulation step, and ends the stop after a hit
 */
void RPBoxPunch::Calc() {
    mStateMgr.Calc(RPUtlDohObjMgrBase::GetStep());

    f32 frame = mStateMgr.GetFrame();
    switch (mStateMgr.GetState()) {
    case EState_Start: {
        if (frame >= mStartFrame) {
            mStateMgr.ChangeState(EState_Wait);
        }
        break;
    }

    case EState_Hit: {
        if (mHitStop > 0.0f) {
            mStopRatio = frame / mHitStop * sParams[mKind].hitRate;
        } else {
            mStopRatio = 1.0f;
        }

        if (mStopRatio >= 1.0f) {
            mStopRatio = 1.0f;
            mStateMgr.ChangeState(EState_Back);
        }
        break;
    }

    case EState_Wait:
    case EState_Go:
    case EState_Back:
    default: {
        break;
    }
    }
}

/**
 * @brief Clears the punch and waits for the next one
 */
void RPBoxPunch::Reset() {
    mStateMgr.Clear();
    mStateMgr.Reset(EState_Wait);
    mKind = EKind_Jab;
    mPower = 0.0f;
    mDir = RPUtlDohMath::AXIS_ZP;
    mStartPos = mTargetPos = RPUtlDohMath::VEC3_ZERO;
    mNearRatio = 0.0f;
    PSMTXIdentity(mMtx);
    mOffsetRatio = 0.0f;
    mHitOffsetRatio = 0.0f;
    mOffset = RPUtlDohMath::VEC3_ZERO;
    mStartFrame = 0;
    mDamageRate = 0.0f;
    mDistanceInv = 0.0f;
    mForceRate = 0.0f;
    unkDC = 0.0f;
    mDamageBase = 0.0f;
    mSpeed = 0.0f;
    mGoSpeed = 0.0f;
    mBackSpeed = 0.0f;
    mHitPower = 0.0f;
    mHitRatioMax = 1.0f;
    mHitRatio = 0.0f;
    mHitPosRatio = 0.0f;
    mHitRotRatio = 0.0f;
    unk104 = 0.0f;
    mStopRatio = 0.0f;
    mFlags = 0;
    mCombo = 0;
    mHitStop = 0;
    mResult = EResult_None;
    mStrength = RPBoxHitStrength_None;
    mHitPos = mHitOtherPos = RPUtlDohMath::VEC3_ZERO;
    mForce = RPUtlDohMath::VEC3_ZERO;
    mTilt = RPUtlDohMath::VEC3_ZERO;
    mpTarget = NULL;
    mTargetTurn = 0.0f;
    mOffsetTurn = 0.0f;
}

RPBoxPunch::RPBoxPunch(int side) : mSide(side) {}

#include <Pack/RPSports/RPBoxScene/RPBoxBodyPart.h>
#include <Pack/RPSports/RPBoxScene/RPBoxBoxer.h>
#include <Pack/RPSports/RPBoxScene/RPBoxCurve.h>
#include <Pack/RPSports/RPBoxScene/RPBoxPunch.h>
#include <Pack/RPSports/RPBoxScene/RPBoxPunchHit.h>
#include <Pack/RPSports/RPBoxScene/RPBoxUtl.h>
#include <Pack/RPUtility/RPUtlDohMath.h>
#include <Pack/RPUtility/RP_DEBUG_STUB_7.h>

namespace {

/**
 * @brief Settings of one kind of punch
 */
struct PunchParam {
    f32 damage;        // at 0x0
    f32 linRate;       // at 0x4
    f32 angRate;       // at 0x8
    f32 goSpeed;       // at 0xC
    f32 backSpeed;     // at 0x10
    f32 hitRate;       // at 0x14
    f32 accel;         // at 0x18
    f32 tiltMin;       // at 0x1C
    f32 tiltMax;       // at 0x20
    f32 offsetTurnMin; // at 0x24
    f32 offsetTurnMax; // at 0x28
    f32 targetTurnMin; // at 0x2C
    f32 targetTurnMax; // at 0x30
    f32 offset;        // at 0x34
};

} // namespace

const s8 sSideSigns[] = {1, -1};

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

static RPBoxCurve sPosBack(0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f);
static RPBoxCurve sRotBack(0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f);
static RPBoxCurve sHitShake(0.0f, 0.0f, 1.0f, 1.0f, 0.0f, -1.0f);
static RPBoxCurve sOffsetBack(0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f);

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

f32 RPBoxPunch::GetStaminaRate() const {
    return 0.02f * (mFlags & EFlag_Front ? 1.0f : 0.8f);
}

f32 RPBoxPunch::GetReach(int kind) const {
    if (kind != 0) {
        return 4.0f;
    }

    return 18.0f;
}

u16 RPBoxPunch::GetHitFrame() const {
    if (mResult != EResult_Ball) {
        return 0;
    }

    return 0xFFFF;
}

BOOL RPBoxPunch::Hit(RPBoxHitTarget* pTarget, int result,
                     const nw4r::math::VEC3* pPos,
                     const nw4r::math::VEC3* pOtherPos, f32 power) {
    if (mKind == 5 || mpTarget != NULL || result == EResult_None) {
        return FALSE;
    }

    mResult = result;
    mStateMgr.ChangeState(EState_Hit);
    mpTarget = pTarget;
    mHitPower = RPBoxLerp(power, 0.1f, 1.0f);
    mHitOtherPos = *pOtherPos;
    mHitPos = *pPos;
    nw4r::math::VEC3Scale(&mForce, &mDir, mForceRate);

    f32 damage = GetDamage();
    mHitStop = 1.5f * damage;

    switch (mResult) {
    case EResult_Glove: {
        mBackSpeed = 0.6f;
        break;
    }

    case EResult_Ball: {
        mHitStop = 8;
        break;
    }

    case EResult_Head:
    case EResult_Body:
    case EResult_Sandbag:
    case EResult_10: {
        const u16& flags = mFlags;
        mBackSpeed = 1.0f;
        if (flags & EFlag_3 || flags & EFlag_7) {
            unk114 = 4;
        } else if (mFlags & EFlag_First || damage <= 3.0f) {
            unk114 = 1;
        } else if (damage <= 7.0f) {
            unk114 = 2;
        } else {
            unk114 = 3;
        }
        break;
    }

    case EResult_7:
    case EResult_8: {
        mHitStop = 10;
        mBackSpeed = 0.8f;
        break;
    }

    case EResult_Block: {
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

void RPBoxPunch::SetTired() {
    mFlags |= EFlag_Tired;
    mHitStop *= 2;
}

void RPBoxPunch::ClearHitStop() {
    if (mStateMgr.GetState() == EState_Go) {
        mHitStop = 0;
        mBackSpeed = 0.8f;
    }
}

void RPBoxPunch::ApplyHit() {
    BOOL isEnd = FALSE;
    mFlags &= ~EFlag_HitEnd;

    if (mpTarget != NULL) {
        isEnd = mpTarget->Hit(reinterpret_cast<const RPBoxPunchHit*>(this),
                              10.0f * sParams[mKind].linRate,
                              sParams[mKind].angRate);
        mpTarget = NULL;
    }

    if (isEnd) {
        mFlags |= EFlag_HitEnd;
    }
}

void RPBoxPunch::Cancel() {
    Reset();
}

// NOTE: Only the inlined RPBoxCurve::Calc differs (order and registers), and
// the original keeps one more float register. See the note in that class.
void RPBoxPunch::CalcRatio(f32* pRatio, f32* pPosRatio, f32* pRotRatio,
                           f32 min) {
    f32 step = mSpeed * mDistanceInv * RP_DEBUG_STUB_7::GetStep();

    switch (mStateMgr.GetState()) {
    case EState_Go: {
        mSpeed = RPBoxLerp(mAccel, mSpeed, mGoSpeed * sParams[mKind].goSpeed);
        *pRatio += step * RPBoxLerp(mPower, 0.4f, 1.0f);
        *pPosRatio = sPosGo[mKind].Get(*pRatio);
        mOffsetRatio = sParams[mKind].offset *
                       sOffsetGo[mKind].Get(sOffsetFrame[mKind].Get(*pPosRatio));
        *pRotRatio = RPBoxGetRatio(*pRatio, 0.0f, 0.4f);
        mHitRatio = *pRatio;
        mHitPosRatio = *pPosRatio;
        mHitRotRatio = *pRotRatio;
        mHitOffsetRatio = mOffsetRatio;
        break;
    }

    case EState_Hit: {
        if (mResult == EResult_None) {
            *pPosRatio = 0.1f * sHitShake.Get(unk108) + mHitPosRatio;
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

void RPBoxPunch::CalcTarget(nw4r::math::MTX34* pMtx) {
    nw4r::math::VEC3 side;
    side.x = mMtx._01;
    side.y = mMtx._11;
    side.z = mMtx._21;
    nw4r::math::MTX34 rot;
    PSMTXRotAxisRad(rot, mDir,
                    NW4R_MATH_PI * (-sSideSigns[mSide] * mTargetTurn));
    side *= sSideSigns[mSide];
    nw4r::math::VEC3TransformNormal(&side, &rot, &side);
    RPBoxMtxSetAxes(pMtx, &side, NULL, &mDir);
    RPUtlDohMath::MTX34Normalize(pMtx, pMtx, RPUtlDohMath::AxisOrder_ZX);
}

void RPBoxPunch::Start(int kind, const nw4r::math::VEC3* pTilt,
                       const nw4r::math::VEC3* pPos, const RPBoxPose* pTarget,
                       const nw4r::math::MTX34* pMtx, BOOL isFront, u16 combo,
                       f32 speed, f32 rate, f32 height) {
    mFlags = 0;
    mTilt = *pTilt;
    nw4r::math::VEC3 up;
    up.x = pMtx->_01;
    up.y = pMtx->_11;
    up.z = pMtx->_21;
    nw4r::math::VEC3Sub(&mDir, &pTarget->pos, pPos);
    mDistanceInv = 1.0f / PSVECMag(mDir);
    nw4r::math::VEC3Scale(&mDir, &mDir, mDistanceInv);

    if (isFront) {
        mFlags |= EFlag_Front;
    }

    speed *= height;
    mHeight = height;
    if (speed <= 0.1f) {
        speed = 0.1f;
    }

    if (kind == 5) {
        speed = 1.0f;
        rate = 1.0f;
    }

    f32 scale = 1.0f;
    mStartPos = *pPos;
    mTargetPos = pTarget->pos;
    mAccel = RPBoxLerp(rate, 0.02f, sParams[mKind].accel);
    mPower = speed;
    mCombo = combo;

    if (combo == 0 && kind == 1) {
        mFlags |= EFlag_First;
        if (!isFront) {
            kind = 0;
        }
        if (isFront) {
            scale = 0.5f;
        }
    }

    PSMTXIdentity(mMtx);
    RPBoxMtxSetAxes(&mMtx, NULL, &up, &mDir);
    RPUtlDohMath::MTX34Normalize(&mMtx, &mMtx, RPUtlDohMath::AxisOrder_ZY);

    mKind = kind;
    unkDC = 0.0f;
    mHitPower = 0.0f;
    mHitRatioMax = 1.0f;
    mHitRatio = 0.0f;
    mHitPosRatio = 0.0f;
    mHitRotRatio = 0.0f;
    unkD0 = scale * sParams[kind].damage;
    mForceRate = 1.0f;
    mResult = EResult_None;
    unk114 = 0;
    mStartFrame = 0;
    unkE0 = 0.0f;
    unk108 = 0.0f;
    mForce = mHitPos = mHitOtherPos = RPUtlDohMath::VEC3_ZERO;
    mStateMgr.ChangeState(EState_Go);
    mSpeed = 0.0f;
    mGoSpeed = 1.8f;
    mBackSpeed = 0.8f;
    unk104 = 0.0f;
    mHitStop = 3;
    mpTarget = NULL;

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

void RPBoxPunch::Calc() {
    mStateMgr.Calc(RP_DEBUG_STUB_7::GetStep());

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
            unk108 = frame / mHitStop * sParams[mKind].hitRate;
        } else {
            unk108 = 1.0f;
        }

        if (unk108 >= 1.0f) {
            unk108 = 1.0f;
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

void RPBoxPunch::Reset() {
    mStateMgr.Clear();
    mStateMgr.Reset(EState_Wait);
    mKind = 0;
    mPower = 0.0f;
    mDir = RPUtlDohMath::AXIS_ZP;
    mStartPos = mTargetPos = RPUtlDohMath::VEC3_ZERO;
    mHeight = 0.0f;
    PSMTXIdentity(mMtx);
    mOffsetRatio = 0.0f;
    mHitOffsetRatio = 0.0f;
    mOffset = RPUtlDohMath::VEC3_ZERO;
    mStartFrame = 0;
    unkD0 = 0.0f;
    mDistanceInv = 0.0f;
    mForceRate = 0.0f;
    unkDC = 0.0f;
    unkE0 = 0.0f;
    mSpeed = 0.0f;
    mGoSpeed = 0.0f;
    mBackSpeed = 0.0f;
    mHitPower = 0.0f;
    mHitRatioMax = 1.0f;
    mHitRatio = 0.0f;
    mHitPosRatio = 0.0f;
    mHitRotRatio = 0.0f;
    unk104 = 0.0f;
    unk108 = 0.0f;
    mFlags = 0;
    mCombo = 0;
    mHitStop = 0;
    mResult = EResult_None;
    unk114 = 0;
    mHitPos = mHitOtherPos = RPUtlDohMath::VEC3_ZERO;
    mForce = RPUtlDohMath::VEC3_ZERO;
    mTilt = RPUtlDohMath::VEC3_ZERO;
    mpTarget = NULL;
    mTargetTurn = 0.0f;
    mOffsetTurn = 0.0f;
}

RPBoxPunch::RPBoxPunch(int side) : mSide(side) {}

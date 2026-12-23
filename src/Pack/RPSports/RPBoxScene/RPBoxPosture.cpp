#include <Pack/RPSports/RPBoxScene/RPBoxBodyPart.h>
#include <Pack/RPSports/RPBoxScene/RPBoxBoxer.h>
#include <Pack/RPSports/RPBoxScene/RPBoxCondition.h>
#include <Pack/RPSports/RPBoxScene/RPBoxCurve.h>
#include <Pack/RPSports/RPBoxScene/RPBoxLeg.h>
#include <Pack/RPSports/RPBoxScene/RPBoxPosture.h>
#include <Pack/RPSports/RPBoxScene/RPBoxUtl.h>
#include <Pack/RPSports/RPBoxScene/RPBoxWeave.h>
#include <Pack/RPUtility/RPUtlDohMath.h>
#include <Pack/RPUtility/RPUtlRandom.h>
#include <Pack/RPUtility/RPUtlRigid.h>
#include <Pack/RPUtility/RP_DEBUG_STUB_7.h>

// NOTE: This unit is built with "-inline deferred", so the functions are in
// reverse order. CalcRigid inlines CalcMtx, which comes after it in the
// original. In address order that needs a second copy of CalcMtx.

/**
 * @brief Movement up and down while the boxer stands
 */
class RPBoxSway {
public:
    nw4r::math::VEC3 mPos; // at 0x0
    f32 mPhase;            // at 0xC, in half turns
    f32 unk10;             // at 0x10
    f32 mSpeed;            // at 0x14
    f32 mSpeedTired;       // at 0x18
    f32 mSplit;            // at 0x1C, phase where the first half ends
    f32 mSplitTired;       // at 0x20
    f32 mUp;               // at 0x24
    f32 mDown;             // at 0x28
    f32 mUpTired;          // at 0x2C
    f32 mDownTired;        // at 0x30
    f32 mRandom;           // at 0x34
    f32 unk38;             // at 0x38
    f32 unk3C;             // at 0x3C
    f32 unk40;             // at 0x40

public:
    RPBoxSway();
    virtual ~RPBoxSway() {} // at 0x8

    void Calc(const RPBoxBoxer* pBoxer);
    void Reset();
};

/**
 * @brief Settings of the lean
 */
struct LeanParam {
    nw4r::math::_VEC3 lean;            // at 0x0
    nw4r::math::_VEC3 stepMin;         // at 0xC
    nw4r::math::_VEC3 stepMax;         // at 0x18
    nw4r::math::_VEC3 shoulderMin;     // at 0x24
    nw4r::math::_VEC3 shoulderMax;     // at 0x30
};

const LeanParam sLeanParam = {
    {1.5f, -1.5f, 2.0f}, {0.0f, -1.0f, 1.0f},  {0.0f, -2.0f, 3.0f},
    {0.0f, -1.0f, 1.0f}, {0.0f, -2.5f, 3.5f},
};
const nw4r::math::_VEC3 sRigidSize = {2.0f, 2.0f, 2.0f};
//! Speed that is left after a frame, linear and angular
const f32 sRigidDamping[] = {0.99f, 0.95f};

static RPBoxCurve sStepCurve(0.0f, 0.0f, 3.0f, 1.0f, 1.0f, 0.5f);

RPBoxPosture::RPBoxPosture(RPBoxBoxer* pBoxer)
    : mpBoxer(pBoxer), mpSway(NULL), mpRigid(NULL) {
    mpSway = new RPBoxSway;
    mpRigid = new RPUtlRigid;
}

void RPBoxPosture::Reset() {
    mpSway->Reset();
    PSMTXIdentity(unk4);
    PSMTXIdentity(mLeanMtx);
    PSMTXIdentity(mMoveMtx);
    PSMTXIdentity(unk94);
    PSMTXIdentity(unk34);
    mStateMgr.ChangeState(static_cast<EState>(-1));
    mStateMgr.Reset(EState_Stand);
    mStepFrame = -1.0f;
    mStepLength = 0.0f;
    mStepPos = mStepEnd = mStepStart = RPUtlDohMath::VEC3_ZERO;
    mHitFrames[EHit_Push] = mHitFrames[EHit_Stagger] = -1.0f;
    mHitLengths[EHit_Push] = mHitLengths[EHit_Stagger] = 0.0f;
    mLegRatio = 1.0f;
    unk20C = mShoulderStart = mShoulderEnd = RPUtlDohMath::VEC3_ZERO;
    mLean = RPUtlDohMath::VEC3_ZERO;
    mPush = RPUtlDohMath::VEC3_ZERO;
    mSwayPos = RPUtlDohMath::VEC3_ZERO;
    mComplementer.Reset();
    mpRigid->init();
    mpRigid->mPos.y = 5.1f;
    mpRigid->setMass(2.0f);
    mpRigid->setBoxInertia(sRigidSize.x, sRigidSize.y, sRigidSize.z, 1.0f);
    mNextHeight = 0.0f;
    unk1C8 = 1.0f;
    mHeight = 0.0f;
    mBalance = 1.0f;
    mStandRatio = 1.0f;
    mGetUpSpeed = 0.0f;
    mFallSpeed = 0.0f;
    mFlags = 0;
    unk250 = RPUtlDohMath::VEC3_ZERO;
    mTurn = 0.0f;
}

void RPBoxPosture::Restart() {
    Reset();
    CalcMtx();
}

void RPBoxPosture::CalcFeet() {
    nw4r::math::VEC3 pos = mpRigid->mPos;
    pos.y = 0.0f;
    unk4._03 = pos.x;
    unk4._13 = pos.y;
    unk4._23 = pos.z;
}

void RPBoxPosture::Calc() {
    RPBoxBoxer* pBoxer = mpBoxer;
    mLegRatio = pBoxer->GetLegRatio();
    mStateMgr.Calc(RP_DEBUG_STUB_7::GetFrameStep());

    f32 frame = mStateMgr.GetFrame();
    switch (mStateMgr.GetState()) {
    case EState_Stand: {
        mStandRatio = 1.0f;
        break;
    }

    case EState_Fall: {
        if (frame == 0.0f) {
            mFlags = 0;
            mBalance = 1.0f;
            if (mFallSpeed < 0.1f) {
                mFallSpeed = 0.1f;
            }
        }

        mBalance -= 0.1f * (mFallSpeed * RP_DEBUG_STUB_7::GetFrameStep());
        if (mBalance <= 1.0f) {
            mFlags |= EFlag_0;
        }
        if (mBalance <= 0.8f) {
            mFlags |= EFlag_3;
        }
        if (mBalance <= 0.9f) {
            mFlags |= EFlag_2;
        }
        if (mBalance <= 0.8f) {
            mFlags |= EFlag_1;
        }
        if (mBalance < 0.0f) {
            mBalance = 0.0f;
            mStateMgr.ChangeState(EState_Down);
        }
        mStandRatio = 0.0f;
        break;
    }

    case EState_Down: {
        mStandRatio = 0.0f;
        break;
    }

    case EState_GetUp: {
        if (frame == 0.0f) {
            mBalance = 0.0f;
        }

        mBalance += 0.01f * (mGetUpSpeed * RP_DEBUG_STUB_7::GetFrameStep());
        if (mBalance >= 0.1f) {
            mFlags &= ~EFlag_0;
        }
        if (mBalance >= 0.8f) {
            mFlags &= ~EFlag_3;
        }
        if (mBalance >= 0.6f) {
            mFlags &= ~EFlag_2;
        }
        if (mBalance >= 0.1f) {
            mFlags &= ~EFlag_1;
        }
        if (mBalance >= 1.0f) {
            mBalance = 1.0f;
            mStateMgr.ChangeState(EState_Up);
        }
        mStandRatio = mBalance;
        break;
    }

    case EState_Up: {
        mStandRatio = 1.0f;
        break;
    }
    }

    mpSway->Calc(pBoxer);
    mSwayPos = mpSway->mPos;
    mHeight = RPBoxLerp(1.0f, mHeight, mNextHeight);

    if (pBoxer->IsAction(14)) {
        mStepFrame = -1.0f;
    }
    CalcStep(&pBoxer->mpWeave->mMove);

    CalcLean(&pBoxer->mpWeave->mLean);

    nw4r::math::VEC3 pos;
    nw4r::math::VEC3Add(&pos, &mSwayPos, &mStepPos);
    pos.y += mHeight;
    PSMTXTrans(mMoveMtx, pos.x, pos.y, pos.z);

    CalcMtx();
    mNextHeight = 0.0f;
}

void RPBoxPosture::CalcMtx() {
    nw4r::math::MTX34 mtx;
    mpRigid->getMatrix(&mtx);
    mtx._03 = mtx._23 = 0.0f;

    nw4r::math::MTX34 bodyMtx;
    nw4r::math::MTX34 leanMtx;
    PSMTXCopy(mLeanMtx, leanMtx);
    PSMTXConcat(mtx, leanMtx, bodyMtx);

    PSMTXCopy(mMoveMtx, mComplementer.mFrom);
    mComplementer.Calc();
    PSMTXConcat(bodyMtx, mComplementer.mMtx, bodyMtx);
    PSMTXConcat(mpBoxer->mMtx, bodyMtx, unk34);

    RPBoxMtxLerpRot(&unk34, 1.0f - mStandRatio, &unk34, &mpBoxer->unkE4->mMtx);
}

void RPBoxPosture::CalcRigid() {
    nw4r::math::VEC3 gravity(0.0f, -0.05f, 0.0f);
    nw4r::math::VEC3TransformNormal(&gravity, &mpBoxer->mInvMtx, &gravity);
    nw4r::math::VEC3Add(&mpRigid->mForce, &gravity, &mpRigid->mForce);

    nw4r::math::VEC3 pos = mpRigid->mPos;
    nw4r::math::VEC3 dir;
    nw4r::math::VEC3 base(0.0f, 0.0f, 0.0f);
    nw4r::math::VEC3Sub(&dir, &mpRigid->mPos, &base);
    dir.x = dir.z = 0.0f;

    f32 length = PSVECMag(dir);
    if (length > 0.0f) {
        f32 scale = 1.0f / length;
        f32 stretch = length - 5.1f;
        if (stretch < 0.0f) {
            f32 power = -1.0f * stretch;
            dir.x *= scale;
            dir.y *= scale;
            dir.z *= scale;

            nw4r::math::VEC3 force;
            nw4r::math::VEC3Scale(&force, &dir, power);
            f32 damping = -1.0f;
            force.x += mpRigid->mVel.x * damping;
            force.y += mpRigid->mVel.y * damping;
            force.z += mpRigid->mVel.z * damping;
            nw4r::math::VEC3Add(&mpRigid->mForce, &force, &mpRigid->mForce);
        }
    }

    RPUtlRigid* pRigid = mpRigid;
    nw4r::math::VEC3Scale(&pRigid->mVel, &pRigid->mVel, sRigidDamping[0]);
    nw4r::math::VEC3Scale(&pRigid->mAngMomentum, &pRigid->mAngMomentum, sRigidDamping[1]);
    pRigid->integrateImpulse(RP_DEBUG_STUB_7::GetStep());

    f32 rate = 1.0f;
    mpRigid->mVel.x *= rate;
    mpRigid->mVel.z *= rate;

    BOOL isStep = FALSE;
    if (mpBoxer->mpLegs[1]->mHitFlags & 0x1000 &&
        mpBoxer->mpLegs[0]->mHitFlags & 0x1000) {
        isStep = TRUE;
    }

    if (!IsHitEnd(EHit_Push)) {
        mHitFrames[EHit_Push] += rate * RP_DEBUG_STUB_7::GetFrameStep();
        if (mHitFrames[EHit_Push] >= mHitLengths[EHit_Push]) {
            mHitFrames[EHit_Push] = -1.0f;
            mHitLengths[EHit_Push] = -1.0f;
        }
    }

    if (IsHitEnd(EHit_Push) && mStateMgr.GetState() == EState_Stand) {
        f32 posRate = rate * (0.03f * RP_DEBUG_STUB_7::GetStep());
        f32 rotRate = rate * (0.1f * RP_DEBUG_STUB_7::GetStep());

        if (mHitFrames[EHit_Stagger] < 0.0f) {
            if (!(mFlags & EFlag_0) && isStep) {
                mpRigid->mPos.x = RPBoxLerp(posRate, mpRigid->mPos.x, 0.0f);
                mpRigid->mPos.z = RPBoxLerp(posRate, mpRigid->mPos.z, 0.0f);
            }
        } else {
            mHitFrames[EHit_Stagger] += rate * RP_DEBUG_STUB_7::GetFrameStep();
            mpRigid->mPos.x = pos.x;
            mpRigid->mPos.z = pos.z;
            if (mHitFrames[EHit_Stagger] >= mHitLengths[EHit_Stagger]) {
                mHitFrames[EHit_Stagger] = -1.0f;
            }
        }

        if (!(mFlags & EFlag_0)) {
            C_QUATSlerp(mpRigid->mRot, RPUtlDohMath::QUAT_IDENT, mpRigid->mRot,
                        rotRate);
        }
    }

    C_QUATSlerp(RPUtlDohMath::QUAT_IDENT, mpRigid->mRot, mpRigid->mRot,
                mStandRatio);
    CalcMtx();
}


void RPBoxPosture::Hit(f32 power, f32 linRate, f32 angRate,
                       const nw4r::math::VEC3* pPos,
                       const nw4r::math::VEC3* pForce) {
    mHitLengths[EHit_Push] = 16.0f * power;
    mHitLengths[EHit_Stagger] = 20.0f * power;
    f32 ratio = power * 0.05f;
    mHitFrames[EHit_Stagger] = 0.0f;
    mHitFrames[EHit_Push] = 0.0f;

    if (ratio < 0.0f) {
        ratio = 0.0f;
    } else if (ratio > 1.0f) {
        ratio = 1.0f;
    }

    angRate = ratio * angRate;
    linRate = ratio * linRate;
    f32 lin = RPBoxLerp(linRate, 6.0f, 12.0f);
    mpRigid->applyForceAt(*pPos, 0.0f, RPBoxLerp(angRate, 0.1f, 0.22f),
                          *pForce);

    RPUtlRigid* pRigid = mpRigid;
    pRigid->mForce.x += pForce->x * lin;
    pRigid->mForce.y += pForce->y * lin;
    pRigid->mForce.z += pForce->z * lin;
}

void RPBoxPosture::Push(const RPBoxBoxer* pBoxer,
                        const nw4r::math::VEC3* pPush) {
    if (mStateMgr.GetState() == EState_Down) {
        return;
    }

    mPush = *pPush;
    if (PSVECMag(mPush) > 0.0f) {
        nw4r::math::VEC3 push;
        nw4r::math::VEC3TransformNormal(&push, &pBoxer->mInvMtx, &mPush);
        mpRigid->collideVelocity(push, 0.0f, 0.0f, 1.0f);
        mPush = RPUtlDohMath::VEC3_ZERO;
    }
}

void RPBoxPosture::GetRigidMtx(nw4r::math::MTX34* pMtx) const {
    mpRigid->getMatrix(pMtx);
}

f32 RPBoxPosture::GetRigidHeight() const {
    return 5.1f;
}

void RPBoxPosture::CalcStep(const nw4r::math::VEC3* pMove) {
    if (mStepFrame >= 0.0f) {
        mStepFrame += RP_DEBUG_STUB_7::GetFrameStep();
        if (mStepFrame >= mStepLength) {
            mStepFrame = -1.0f;
            return;
        }

        f32 ratio = sStepCurve.Get(mStepFrame / mStepLength);
        if (ratio < 0.0f) {
            ratio = 0.0f;
        } else if (ratio > 1.0f) {
            ratio = 1.0f;
        }

        mStepPos.x = RPBoxLerp(ratio, mStepStart.x, mStepEnd.x);
        mStepPos.y = RPBoxLerp(ratio, mStepStart.y, mStepEnd.y);
        mStepPos.z = RPBoxLerp(ratio, mStepStart.z, mStepEnd.z);
        RPBoxVec3Lerp(&unk20C, ratio, mShoulderStart, mShoulderEnd);
    } else {
        RPBoxVec3Lerp(&mStepPos, 0.05f * RP_DEBUG_STUB_7::GetFrameStep(),
                      mStepPos, RPUtlDohMath::VEC3_ZERO);
        RPBoxVec3Lerp(&unk20C, 0.05f * RP_DEBUG_STUB_7::GetFrameStep(), unk20C,
                      RPUtlDohMath::VEC3_ZERO);

        f32 amount = 0.0f;
        f32 size = nw4r::math::FAbs(pMove->z);
        if (size > amount) {
            amount = size;
            mStepEnd.x =
                RPBoxLerp(size, sLeanParam.stepMin.x, sLeanParam.stepMax.x);
            mStepEnd.y =
                RPBoxLerp(size, sLeanParam.stepMin.y, sLeanParam.stepMax.y);
            mStepEnd.z =
                (pMove->z > 0.0f ? 1.0f : -1.0f) *
                RPBoxLerp(size, sLeanParam.stepMin.z, sLeanParam.stepMax.z);
        }

        if (amount > 0.0f) {
            mStepFrame = 0.0f;
            mStepLength = RPBoxLerp(amount, 12.0f, 20.0f);
            mStepStart = mStepPos;
            f32 sign = pMove->z > 0.0f ? 1.0f : -1.0f;
            mShoulderStart = unk20C;
            mShoulderEnd.x = 0.0f;
            mShoulderEnd.y = sign * RPBoxLerp(amount, sLeanParam.shoulderMin.y,
                                              sLeanParam.shoulderMax.y);
            mShoulderEnd.z = sign * RPBoxLerp(amount, sLeanParam.shoulderMin.z,
                                              sLeanParam.shoulderMax.z);
        }
    }
}

void RPBoxPosture::CalcLean(const nw4r::math::VEC3* pLean) {
    RPBoxVec3Lerp(&mLean,
                  mpBoxer->unk118 * 0.06f * RP_DEBUG_STUB_7::GetFrameStep(),
                  mLean, *pLean);
    nw4r::math::VEC3 lean(4.0f * (mLean.x * sLeanParam.lean.x),
                          mLean.y *
                              (mLean.y < 0.0f ? 5.0f : sLeanParam.lean.y),
                          2.0f * (mLean.z * sLeanParam.lean.z));
    PSMTXTrans(mLeanMtx, lean.x, lean.y, lean.z);

    mTurn = RPBoxLerp(0.0f, mTurn, mpBoxer->mpWeave->unk8C);
    nw4r::math::MTX34 rot;
    PSMTXRotRad(rot, 'y', NW4R_MATH_PI * mTurn);
    PSMTXConcat(mLeanMtx, rot, mLeanMtx);
}

RPBoxSway::RPBoxSway()
    : mSpeed(0.02f), mSpeedTired(0.03f), mSplit(0.6f), mSplitTired(0.5f),
      mUp(0.5f), mDown(0.5f), mUpTired(0.5f), mDownTired(0.5f), mRandom(0.2f),
      unk38(0.3f), unk3C(0.2f) {}

void RPBoxSway::Reset() {
    mPhase = 0.0f;
    unk10 = 1.0f;
    mPos = RPUtlDohMath::VEC3_ZERO;
    unk40 = 0.0f;
}

void RPBoxSway::Calc(const RPBoxBoxer* pBoxer) {
    f32 tired = 1.0f - pBoxer->mpCondition->mDownRatio;

    mPhase += RPBoxLerp(tired, mSpeed, mSpeedTired) *
              RP_DEBUG_STUB_7::GetFrameStep();
    if (mPhase > 2.0f) {
        mPhase -= 2.0f;
        unk40 += mRandom * (2.0f * (RPUtlRandom::getF32() - 0.5f));
    }

    f32 split = RPBoxLerp(tired, mSplit, mSplitTired);
    f32 phase = mPhase;
    if (phase > 1.0f) {
        phase -= 1.0f;
    }

    f32 height;
    if (phase <= split) {
        phase = phase / split;
        height = RPBoxLerp(tired, mUp, mUpTired);
    } else {
        phase = 1.0f + (phase - split) / (1.0f - split);
        height = RPBoxLerp(tired, mDown, mDownTired);
    }

    mPos.y = height * nw4r::math::SinRad(NW4R_MATH_PI * phase);
}

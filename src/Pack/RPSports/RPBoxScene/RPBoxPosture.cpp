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
#include <Pack/RPUtility/RPUtlDohObjMgrBase.h>

// MATCH: This unit is built with "-inline deferred", so the functions are in
// reverse order. CalcRigid inlines CalcMtx, which comes after it in the
// original. In address order that needs a second copy of CalcMtx.

//! Hit flag of a leg: the foot touches the floor (RPBoxField sets it)
static const u32 HIT_FLOOR = 1 << 12;
//! Height of the rigid body while the boxer stands
static const f32 RIGID_HEIGHT = 5.1f;

//! Scale of the lean of the upper body
const nw4r::math::_VEC3 sLeanScale = {1.5f, -1.5f, 2.0f};
//! Move of the body in a step, for the smallest and the largest step
const nw4r::math::_VEC3 sStepMin = {0.0f, -1.0f, 1.0f};
const nw4r::math::_VEC3 sStepMax = {0.0f, -2.0f, 3.0f};
//! Move of the shoulders in a step, in the same way
const nw4r::math::_VEC3 sShoulderMin = {0.0f, -1.0f, 1.0f};
const nw4r::math::_VEC3 sShoulderMax = {0.0f, -2.5f, 3.5f};
const nw4r::math::_VEC3 sRigidSize = {2.0f, 2.0f, 2.0f};
//! Speed that is left after a simulation step, linear and angular
const f32 sRigidDamping[] = {0.99f, 0.95f};

//! Progress of a step over its time, fast at the start
static RPBoxCurve sStepCurve(0.0f, 0.0f, 3.0f, 1.0f, 1.0f, 0.5f);

inline f32 GetSign(f32 value) {
    return value > 0.0f ? 1.0f : -1.0f;
}

RPBoxPosture::RPBoxPosture(RPBoxBoxer* pBoxer)
    : mpBoxer(pBoxer), mpSway(NULL), mpRigid(NULL) {
    mpSway = new Sway;
    mpRigid = new RPUtlRigid;
}

/**
 * @brief Stands still in the middle, with all of the balance
 */
void RPBoxPosture::Reset() {
    mpSway->Reset();
    PSMTXIdentity(mFeetMtx);
    PSMTXIdentity(mLeanMtx);
    PSMTXIdentity(mMoveMtx);
    PSMTXIdentity(unk94);
    PSMTXIdentity(mBaseMtx);
    mStateMgr.ChangeState(static_cast<EState>(-1));
    mStateMgr.Reset(EState_Stand);
    mStepFrame = -1.0f;
    mStepLength = 0.0f;
    mStepPos = mStepEnd = mStepStart = RPUtlDohMath::VEC3_ZERO;
    mHitFrames[EHit_Push] = mHitFrames[EHit_Stagger] = -1.0f;
    mHitLengths[EHit_Push] = mHitLengths[EHit_Stagger] = 0.0f;
    mLegRatio = 1.0f;
    mShoulderOffset = mShoulderStart = mShoulderEnd = RPUtlDohMath::VEC3_ZERO;
    mLean = RPUtlDohMath::VEC3_ZERO;
    mPush = RPUtlDohMath::VEC3_ZERO;
    mSwayPos = RPUtlDohMath::VEC3_ZERO;
    mComplementer.Reset();
    mpRigid->init();
    mpRigid->mPos.y = RIGID_HEIGHT;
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

/**
 * @brief Puts the feet on the floor below the rigid body
 */
void RPBoxPosture::CalcFeet() {
    nw4r::math::VEC3 pos = mpRigid->mPos;
    pos.y = 0.0f;
    mFeetMtx._03 = pos.x;
    mFeetMtx._13 = pos.y;
    mFeetMtx._23 = pos.z;
}

/**
 * @brief Runs the balance, the sway, the step and the lean, once per frame
 */
void RPBoxPosture::Calc() {
    RPBoxBoxer* pBoxer = mpBoxer;
    mLegRatio = pBoxer->GetLegRatio();
    mStateMgr.Calc(RPUtlDohObjMgrBase::GetFrameStep());

    // Balance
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

        // The legs give way at once, then the head, the body and the arms
        mBalance -= 0.1f * (mFallSpeed * RPUtlDohObjMgrBase::GetFrameStep());
        if (mBalance <= 1.0f) {
            mFlags |= EFlag_Legs;
        }
        if (mBalance <= 0.8f) {
            mFlags |= EFlag_Arms;
        }
        if (mBalance <= 0.9f) {
            mFlags |= EFlag_Head;
        }
        if (mBalance <= 0.8f) {
            mFlags |= EFlag_Body;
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

        // The legs and the body hold again first, then the head, then the arms
        mBalance += 0.01f * (mGetUpSpeed * RPUtlDohObjMgrBase::GetFrameStep());
        if (mBalance >= 0.1f) {
            mFlags &= ~EFlag_Legs;
        }
        if (mBalance >= 0.8f) {
            mFlags &= ~EFlag_Arms;
        }
        if (mBalance >= 0.6f) {
            mFlags &= ~EFlag_Head;
        }
        if (mBalance >= 0.1f) {
            mFlags &= ~EFlag_Body;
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

    // Up and down
    mpSway->Calc(pBoxer);
    mSwayPos = mpSway->mPos;
    mHeight = RPBoxLerp(1.0f, mHeight, mNextHeight);

    // A punch ends the step, but the next one can start right away
    if (pBoxer->IsAction(RPBoxBoxer::EBoxerIs_Punch)) {
        mStepFrame = -1.0f;
    }
    CalcStep(&pBoxer->mpWeave->mMove);

    CalcLean(&pBoxer->mpWeave->mLean);

    // Add it all up
    nw4r::math::VEC3 pos;
    nw4r::math::VEC3Add(&pos, &mSwayPos, &mStepPos);
    pos.y += mHeight;
    PSMTXTrans(mMoveMtx, pos.x, pos.y, pos.z);

    CalcMtx();
    mNextHeight = 0.0f;
}

/**
 * @brief Calculates mBaseMtx from the rigid body, the lean and the move
 * @details While the boxer falls or lies, it takes the rotation of the body.
 */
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
    PSMTXConcat(mpBoxer->mMtx, bodyMtx, mBaseMtx);

    RPBoxMtxLerpRot(&mBaseMtx, 1.0f - mStandRatio, &mBaseMtx,
                    &mpBoxer->mpBody->mMtx);
}

/**
 * @brief Moves the rigid body by one simulation step
 */
void RPBoxPosture::CalcRigid() {
    // Gravity
    nw4r::math::VEC3 gravity(0.0f, -0.05f, 0.0f);
    nw4r::math::VEC3TransformNormal(&gravity, &mpBoxer->mInvMtx, &gravity);
    nw4r::math::VEC3Add(&mpRigid->mForce, &gravity, &mpRigid->mForce);

    // Push it up when it is too low, like a spring with damping
    nw4r::math::VEC3 pos = mpRigid->mPos;
    nw4r::math::VEC3 dir;
    nw4r::math::VEC3 base(0.0f, 0.0f, 0.0f);
    nw4r::math::VEC3Sub(&dir, &mpRigid->mPos, &base);
    dir.x = dir.z = 0.0f;

    f32 length = PSVECMag(dir);
    if (length > 0.0f) {
        f32 scale = 1.0f / length;
        f32 stretch = length - RIGID_HEIGHT;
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

    // Slow it down and move it
    RPUtlRigid* pRigid = mpRigid;
    nw4r::math::VEC3Scale(&pRigid->mVel, &pRigid->mVel, sRigidDamping[0]);
    nw4r::math::VEC3Scale(&pRigid->mAngMomentum, &pRigid->mAngMomentum,
                          sRigidDamping[1]);
    pRigid->integrateImpulse(RPUtlDohObjMgrBase::GetStep());

    f32 rate = 1.0f;
    mpRigid->mVel.x *= rate;
    mpRigid->mVel.z *= rate;

    BOOL isOnFloor = mpBoxer->mpLegs[1]->mHitFlags & HIT_FLOOR &&
                     mpBoxer->mpLegs[0]->mHitFlags & HIT_FLOOR;

    // After a hit, the body first flies away
    if (!IsHitEnd(EHit_Push)) {
        mHitFrames[EHit_Push] += rate * RPUtlDohObjMgrBase::GetFrameStep();
        if (mHitFrames[EHit_Push] >= mHitLengths[EHit_Push]) {
            mHitFrames[EHit_Push] = -1.0f;
            mHitLengths[EHit_Push] = -1.0f;
        }
    }

    // Then it stays there for a moment and turns upright. After that it comes
    // back to the middle, with both feet on the floor
    if (IsHitEnd(EHit_Push) && mStateMgr.GetState() == EState_Stand) {
        f32 posRate = rate * (0.03f * RPUtlDohObjMgrBase::GetStep());
        f32 rotRate = rate * (0.1f * RPUtlDohObjMgrBase::GetStep());

        if (mHitFrames[EHit_Stagger] < 0.0f) {
            if (!(mFlags & EFlag_Legs) && isOnFloor) {
                mpRigid->mPos.x = RPBoxLerp(posRate, mpRigid->mPos.x, 0.0f);
                mpRigid->mPos.z = RPBoxLerp(posRate, mpRigid->mPos.z, 0.0f);
            }
        } else {
            mHitFrames[EHit_Stagger] +=
                rate * RPUtlDohObjMgrBase::GetFrameStep();
            mpRigid->mPos.x = pos.x;
            mpRigid->mPos.z = pos.z;
            if (mHitFrames[EHit_Stagger] >= mHitLengths[EHit_Stagger]) {
                mHitFrames[EHit_Stagger] = -1.0f;
            }
        }

        if (!(mFlags & EFlag_Legs)) {
            C_QUATSlerp(mpRigid->mRot, RPUtlDohMath::QUAT_IDENT, mpRigid->mRot,
                        rotRate);
        }
    }

    // No rotation while the boxer falls or lies
    C_QUATSlerp(RPUtlDohMath::QUAT_IDENT, mpRigid->mRot, mpRigid->mRot,
                mStandRatio);
    CalcMtx();
}

/**
 * @brief Pushes and turns the body after a hit
 *
 * @param power Strength, 20 and more is the hardest push
 * @param linRate Scale of the push
 * @param angRate Scale of the turn
 * @param pPos Position, in the space of the boxer
 * @param pForce Direction, in the space of the boxer
 */
void RPBoxPosture::Hit(f32 power, f32 linRate, f32 angRate,
                       const nw4r::math::VEC3* pPos,
                       const nw4r::math::VEC3* pForce) {
    mHitLengths[EHit_Push] = 16.0f * power;
    mHitLengths[EHit_Stagger] = 20.0f * power;
    f32 ratio = power;
    ratio *= 0.05f;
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

/**
 * @brief Moves the body out of something that it touches
 *
 * @param pBoxer Owner of this posture
 * @param pPush Offset in world space
 */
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

/**
 * @brief Gets the height of the rigid body while the boxer stands
 */
f32 RPBoxPosture::GetRigidHeight() const {
    return RIGID_HEIGHT;
}

/**
 * @brief Moves the body and the shoulders in a small step forward or back when
 * the lean changes fast
 *
 * @param pMove Recent change of the lean, only Z counts
 */
void RPBoxPosture::CalcStep(const nw4r::math::VEC3* pMove) {
    if (mStepFrame >= 0.0f) {
        mStepFrame += RPUtlDohObjMgrBase::GetFrameStep();
        if (mStepFrame >= mStepLength) {
            mStepFrame = -1.0f;
            return;
        }

        f32 frame = mStepFrame / mStepLength;
        f32 ratio = sStepCurve.Get(frame);
        if (ratio < 0.0f) {
            ratio = 0.0f;
        } else if (ratio > 1.0f) {
            ratio = 1.0f;
        }

        mStepPos.x = RPBoxLerp(ratio, mStepStart.x, mStepEnd.x);
        mStepPos.y = RPBoxLerp(ratio, mStepStart.y, mStepEnd.y);
        mStepPos.z = RPBoxLerp(ratio, mStepStart.z, mStepEnd.z);
        RPBoxVec3Lerp(&mShoulderOffset, ratio, mShoulderStart, mShoulderEnd);
    } else {
        // Come back slowly from the last step
        RPBoxVec3Lerp(&mStepPos, 0.05f * RPUtlDohObjMgrBase::GetFrameStep(),
                      mStepPos, RPUtlDohMath::VEC3_ZERO);
        RPBoxVec3Lerp(&mShoulderOffset,
                      0.05f * RPUtlDohObjMgrBase::GetFrameStep(),
                      mShoulderOffset, RPUtlDohMath::VEC3_ZERO);

        // Start a new one
        f32 amount = 0.0f;
        f32 size = nw4r::math::FAbs(pMove->z);
        if (size > 0.0f) {
            f32 x = RPBoxLerp(size, sStepMin.x, sStepMax.x);
            f32 y = RPBoxLerp(size, sStepMin.y, sStepMax.y);
            f32 z = RPBoxLerp(size, sStepMin.z, sStepMax.z);
            amount = size;
            mStepEnd.x = x;
            mStepEnd.y = y;
            f32 stepSign = GetSign(pMove->z);
            mStepEnd.z = stepSign * z;
        }

        if (amount > 0.0f) {
            mStepFrame = 0.0f;
            mStepLength = RPBoxLerp(amount, 12.0f, 20.0f);
            mStepStart = mStepPos;
            f32 sign = GetSign(pMove->z);
            f32 y = RPBoxLerp(amount, sShoulderMin.y, sShoulderMax.y);
            f32 z = RPBoxLerp(amount, sShoulderMin.z, sShoulderMax.z);
            mShoulderStart = mShoulderOffset;
            mShoulderEnd.x = 0.0f;
            mShoulderEnd.y = sign * y;
            mShoulderEnd.z = sign * z;
        }
    }
}

/**
 * @brief Moves the body along with the lean of the upper body
 *
 * @param pLean Lean, see RPBoxWeave::mLean
 */
void RPBoxPosture::CalcLean(const nw4r::math::VEC3* pLean) {
    f32 speed = mpBoxer->mMoveRate;
    RPBoxVec3Lerp(&mLean, 0.06f * speed * RPUtlDohObjMgrBase::GetFrameStep(),
                  mLean, *pLean);
    nw4r::math::VEC3 lean(4.0f * (mLean.x * sLeanScale.x),
                          mLean.y * (mLean.y < 0.0f ? 5.0f : sLeanScale.y),
                          2.0f * (mLean.z * sLeanScale.z));
    PSMTXTrans(mLeanMtx, lean.x, lean.y, lean.z);

    // The ratio of 0 keeps the turn at 0
    mTurn = RPBoxLerp(0.0f, mTurn, mpBoxer->mpWeave->mOldTiltSide);
    nw4r::math::MTX34 rot;
    PSMTXRotRad(rot, 'y', NW4R_MATH_PI * mTurn);
    PSMTXConcat(mLeanMtx, rot, mLeanMtx);
}

RPBoxPosture::Sway::Sway()
    : mSpeed(0.02f), mSpeedTired(0.03f), mSplit(0.6f), mSplitTired(0.5f),
      mUp(0.5f), mDown(0.5f), mUpTired(0.5f), mDownTired(0.5f), mRandom(0.2f),
      unk38(0.3f), unk3C(0.2f) {}

/**
 * @brief Starts again in the middle
 */
void RPBoxPosture::Sway::Reset() {
    mPhase = 0.0f;
    unk10 = 1.0f;
    mPos = RPUtlDohMath::VEC3_ZERO;
    unk40 = 0.0f;
}

/**
 * @brief Moves up and down along a sine wave
 *
 * @param pBoxer Boxer, its knockdowns change the speed and the shape
 */
void RPBoxPosture::Sway::Calc(const RPBoxBoxer* pBoxer) {
    f32 tired = 1.0f - pBoxer->mpCondition->mDownRatio;

    mPhase += RPBoxLerp(tired, mSpeed, mSpeedTired) *
              RPUtlDohObjMgrBase::GetFrameStep();
    if (mPhase > 2.0f) {
        mPhase -= 2.0f;
        unk40 += mRandom * (2.0f * (RPUtlRandom::getF32() - 0.5f));
    }

    // The first part of a cycle is above the middle, the second below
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

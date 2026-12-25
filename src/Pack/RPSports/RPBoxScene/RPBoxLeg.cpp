#include <Pack/RPSports/RPBoxScene/RPBoxBodyPart.h>
#include <Pack/RPSports/RPBoxScene/RPBoxBoxer.h>
#include <Pack/RPSports/RPBoxScene/RPBoxCurve.h>
#include <Pack/RPSports/RPBoxScene/RPBoxLeg.h>
#include <Pack/RPSports/RPBoxScene/RPBoxPosture.h>
#include <Pack/RPSports/RPBoxScene/RPBoxPunchHit.h>
#include <Pack/RPSports/RPBoxScene/RPBoxSpring.h>
#include <Pack/RPSports/RPBoxScene/RPBoxUtl.h>
#include <Pack/RPSports/RPBoxScene/RPBoxWeave.h>
#include <Pack/RPUtility/RPUtlDohMath.h>
#include <Pack/RPUtility/RPUtlRigidCollider.h>
#include <Pack/RPUtility/RPUtlDohObjMgrBase.h>

//! Set in the hit flags of a part that touches the floor
static const u32 HIT_FLOOR = 1 << 12;

/**
 * @brief Settings of the legs
 * @details Set by LoadResource. Nothing reads the ones without a name.
 */
struct RPBoxLegParam {
    // Spheres of the rigid body, from the ankle. The one of the knee moves, see
    // UpdateSpheres.
    f32 kneeY;             // at 0x0
    f32 kneeRadius;        // at 0x4
    f32 soleY;             // at 0x8
    f32 soleRadius;        // at 0xC
    f32 toeY;              // at 0x10
    f32 toeZ;              // at 0x14
    f32 toeRadius;         // at 0x18
    nw4r::math::_VEC3 unk1C; // at 0x1C
    f32 kneeOut;           // at 0x28, turn of the knee, negative is inwards
    f32 unk2C;             // at 0x2C
    f32 unk30;             // at 0x30
    f32 unk34;             // at 0x34
    f32 unk38;             // at 0x38
    f32 unk3C;             // at 0x3C
    f32 unk40;             // at 0x40
    f32 unk44;             // at 0x44
    f32 unk48;             // at 0x48
    f32 unk4C;             // at 0x4C
    f32 unk50;             // at 0x50
};

//! Range of the tilt of the body for CalcTarget
const nw4r::math::_VEC3 sTiltMin = {0.0f, 0.0f, 0.0f};
const nw4r::math::_VEC3 sTiltMax = {0.8f, 0.2f, 0.8f};
//! Distance of the feet from the middle. X grows when the body is low, Z with
//! the tilt, and Y is not used.
const nw4r::math::_VEC3 sWidthMin = {1.5f, 1.0f, 2.0f};
const nw4r::math::_VEC3 sWidthMax = {2.5f, 2.0f, 3.0f};
//! How far away the target can be before the leg takes a step: without a tilt
//! of the body, and with the full tilt. Y is not used.
const nw4r::math::_VEC3 sStepMin = {2.0f, 3.0f, 1.0f};
const nw4r::math::_VEC3 sStepMax = {3.0f, 1.0f, 2.0f};
//! How far the foot points to the outside
const nw4r::math::_VEC3 sFootOut = {0.05f, 0.0f, 0.0f};
//! Offsets of the hip, the knee and the foot, each from the one before
const nw4r::math::_VEC3 sHipOffset = {0.75f, -0.625f, 0.0f};
const nw4r::math::_VEC3 sKneeOffset = {0.0f, -2.125f, 0.0f};
const nw4r::math::_VEC3 sFootOffset = {0.0f, -1.75f, 0.0f};
//! Only three are used, see CalcSpring: 4 pull, 5 damping, 6 turn
const f32 sSpringParam[] = {8.0f, 4.0f, 4.0f, 4.0f, 0.2f, 8.0f, 0.0f, 1.0f};

static RPBoxLegParam sParam;

//! Moves of a step: to the target, up, and the rise of the body
static RPBoxCurve sStepCurve(0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f);
static RPBoxCurve sHeightCurve(0.0f, 0.0f, 6.0f, 1.0f, 0.0f, -6.0f);
static RPBoxCurve sBodyRiseCurve(0.0f, 0.0f, -3.0f, 1.0f, 0.0f, -8.0f);

static f32 sHipHeight = -sHipOffset.y;
static f32 sThighLength = nw4r::math::FSqrt(sKneeOffset.x * sKneeOffset.x +
                                            sKneeOffset.y * sKneeOffset.y +
                                            sKneeOffset.z * sKneeOffset.z);
static f32 sShinLength = nw4r::math::FSqrt(sFootOffset.x * sFootOffset.x +
                                           sFootOffset.y * sFootOffset.y +
                                           sFootOffset.z * sFootOffset.z);

/**
 * @brief Gets an axis or the translation of a matrix
 */
inline void GetColumn(nw4r::math::VEC3* pOut, const nw4r::math::MTX34& rMtx,
                      int i) {
    pOut->x = rMtx.m[0][i];
    pOut->y = rMtx.m[1][i];
    pOut->z = rMtx.m[2][i];
}

void CreateColliders(RPUtlRigidCollider* pRigid, RPBoxLeg* pLeg);

/**
 * @brief Does nothing, ApplyCollision reads the push of the rigid body
 */
// MATCH: calculates a position that nothing uses
void RPBoxLeg::Collider::OnHit(RPUtlCollider* /* pOther */,
                               const RPUtlColliderHit* pHit, f32 /* step */) {
    nw4r::math::VEC3 pos = mPos + *pHit->pContactPos;
}

void RPBoxLeg::Collider::ClearHit() {
    mState = EState_None;
    mPush.x = mPush.y = mPush.z = mPushOther.x = mPushOther.y = mPushOther.z =
        0.0f;
}

/**
 * @brief Describes this collider to the ones that hit it
 *
 * The number of the boxer (no) stays unset.
 */
void RPBoxLeg::Collider::CreateUserData() {
    RPBoxColliderInfo* pInfo = new RPBoxColliderInfo;
    pInfo->kind = RPBoxColliderInfo::EKind_Boxer;
    pInfo->partKind = 1; // leg, see ESidePart_Leg in RPBoxBoxer.cpp
    pInfo->partNo = mNo;
    pInfo->pOwner = mpLeg;
    mpUserData = pInfo;
}

/**
 * @brief Gets the position of the hip
 */
void RPBoxLeg::GetHipPos(nw4r::math::VEC3* pPos) const {
    nw4r::math::VEC3 offset(sHipOffset);
    offset.x *= gRPBoxSideSigns[mSide];
    PSMTXMultVec(mpBoxer->mpBody->mWaistMtx.mMtx, offset, *pPos);
}

/**
 * @brief Calculates where the foot should stand
 *
 * It is beside the body, on the floor. The feet go apart when the body is low,
 * or tilts towards +Z in the world.
 */
void RPBoxLeg::CalcTarget() {
    nw4r::math::VEC3 side;
    GetColumn(&side, mpBoxer->mpBody->mFootBaseMtx, 0);
    nw4r::math::VEC3 pos;
    GetColumn(&pos, mpBoxer->mpBody->mFootBaseMtx, 3);

    // tiltX is not used
    f32 tiltX = RPBoxGetRatio(mpBoxer->mpBody->mTilt.x, sTiltMin.x, sTiltMax.x);
    f32 tiltZ = RPBoxGetRatio(mpBoxer->mpBody->mTilt.z, sTiltMin.z, sTiltMax.z);
    f32 stand = RPBoxGetRatio(pos.y,
                              0.2f * mpBoxer->mpPosture->GetRigidHeight(),
                              mpBoxer->mpPosture->GetRigidHeight());
    f32 widthX = RPBoxLerp(1.0f - stand, sWidthMin.x, sWidthMax.x);
    f32 widthZ = RPBoxLerp(tiltZ, sWidthMin.z, sWidthMax.z);

    mTarget.x = gRPBoxSideSigns[mSide] * side.x * widthX + pos.x;
    mTarget.y = mpBoxer->GetFloorHeight();
    mTarget.z = gRPBoxSideSigns[mSide] * side.z * widthZ + pos.z;
}

/**
 * @brief Sets whether the leg holds the body
 *
 * Without support the rigid body takes over, and the leg hangs on its spring.
 */
void RPBoxLeg::SetSupport(BOOL support) {
    if (support) {
        mLegFlags |= ELegFlag_Support;
        BlendOut(1, TRUE, 0.1f);
    } else {
        mLegFlags &= ~ELegFlag_Support;
        BlendIn(1, 1.0f);
    }
}

/**
 * @brief Sets the weight of the animation for the foot only
 *
 * RPBoxBlendMgr uses it for a punch. The leg can still take steps.
 */
void RPBoxLeg::SetFootBlendRatio(f32 ratio) {
    mComplementer.SetLerp(ratio);
    mThighMtx.mRatio = 0.0f;
    mShinMtx.mRatio = 0.0f;
    mLegFlags &= ~ELegFlag_Blend;
}

/**
 * @brief Sets the weight of the animation for the whole leg
 *
 * The leg takes no new steps while there is any weight.
 */
void RPBoxLeg::SetBlendRatio(f32 ratio) {
    mComplementer.SetLerp(ratio);
    mThighMtx.mRatio = ratio;
    mShinMtx.mRatio = ratio;

    if (ratio > 0.0f) {
        mLegFlags |= ELegFlag_Blend;
    } else {
        mLegFlags &= ~ELegFlag_Blend;
    }
}

/**
 * @brief Tests whether an animation moves the leg (nothing calls it)
 */
BOOL RPBoxLeg::IsCollide() {
    return (mLegFlags & ELegFlag_Blend) != 0;
}

void RPBoxLeg::SetHitFlag(u32 flag) {
    RPBoxBodyPart::SetHitFlag(flag);
}

/**
 * @brief Gets the position from which a leg without support hangs
 *
 * @param[in,out] pPos Offset of the hip, becomes a position a bit further out
 */
void RPBoxLeg::GetSpringPos(nw4r::math::VEC3* pPos) const {
    pPos->x += 0.8f;
    pPos->x *= gRPBoxSideSigns[mSide];
    PSMTXMultVec(mpBoxer->mpBody->mWaistMtx.mMtx, *pPos, *pPos);
}

/**
 * @brief Makes the final matrices of the frame, and tests whether the foot has
 * just landed
 */
void RPBoxLeg::CalcMtx() {
    RPBoxBodyPart::CalcMtx();

    mPos.x = mMtx._03;
    mPos.y = mMtx._13;
    mPos.z = mMtx._23;
    CalcJointMtx();
    nw4r::math::VEC3Sub(&mMove, &mPos, &mLastPos);

    if (mFrameHitFlags & HIT_FLOOR) {
        if (!(mLegFlags & ELegFlag_Floor)) {
            mLandPower = 2.5f * nw4r::math::VEC3Len(&mMove);
            if (mLandPower < 0.0f) {
                mLandPower = 0.0f;
            } else if (mLandPower > 1.0f) {
                mLandPower = 1.0f;
            }
        } else {
            mLandPower = 0.0f;
        }
        mLegFlags |= ELegFlag_Floor;
    } else {
        mLegFlags &= ~ELegFlag_Floor;
        mLandPower = 0.0f;
    }

    mLastPos = mPos;
}

/**
 * @brief Calculates the hip and the knee for a position of the foot
 *
 * @param[out] pHip Hip
 * @param[out] pKnee Knee
 * @param[in,out] pFoot Foot, moves closer when the leg is too short
 * @return Whether the leg was too short
 */
inline BOOL RPBoxLeg::CalcJoints(nw4r::math::VEC3* pHip,
                                 nw4r::math::VEC3* pKnee,
                                 nw4r::math::VEC3* pFoot) const {
    BOOL over = FALSE;
    f32 distance;
    nw4r::math::VEC3 offset(sHipOffset);
    nw4r::math::VEC3 hip;
    nw4r::math::VEC3 diff;
    nw4r::math::VEC3 knee;

    offset.x *= gRPBoxSideSigns[mSide];
    PSMTXMultVec(mpBoxer->mpBody->mWaistMtx.mMtx, offset, hip);

    nw4r::math::VEC3Sub(&diff, pFoot, &hip);
    f32 length = nw4r::math::VEC3Len(&diff);
    f32 max = sThighLength + sShinLength;
    if (length >= max) {
        f32 ratio = max / length;
        pFoot->x = diff.x * ratio + hip.x;
        pFoot->y = diff.y * ratio + hip.y;
        pFoot->z = diff.z * ratio + hip.z;
        over = TRUE;
    }

    RPUtlDohMath::GetMidPoint(&knee, &distance, mKneeDir, hip, *pFoot,
                              sThighLength, sShinLength);
    *pHip = hip;
    *pKnee = knee;
    return over;
}

/**
 * @brief Moves the ends of the thigh and the shin for a position of the foot
 *
 * @param[in,out] pFoot Foot, moves closer when the leg is too short
 * @return Whether the leg was too short
 */
inline BOOL RPBoxLeg::SetFoot(nw4r::math::VEC3* pFoot) {
    nw4r::math::VEC3 hip;
    nw4r::math::VEC3 knee;
    BOOL over = CalcJoints(&hip, &knee, pFoot);
    mThighMtx.mFrom._03 = hip.x;
    mThighMtx.mFrom._13 = hip.y;
    mThighMtx.mFrom._23 = hip.z;
    mShinMtx.mFrom._03 = knee.x;
    mShinMtx.mFrom._13 = knee.y;
    mShinMtx.mFrom._23 = knee.z;
    return over;
}

/**
 * @brief Pushes the foot out of what it touches, and keeps it in reach of the
 * hip
 */
void RPBoxLeg::ApplyCollision() {
    nw4r::math::VEC3 push;

    if (mpRigid->CalcPush(&push)) {
        Push(push, 0.01f, 0.1f, 1.0f);
        f32 length = nw4r::math::VEC3Len(&push);
        // Has no effect, CalcMtx sets it again before it is read
        mLandPower = mLandPower > length ? mLandPower : length;
    }

    if (SetFoot(&mpRigidBody->mPos)) {
        mLegFlags |= ELegFlag_HitOver;
    }

    mMtx._03 = mpRigidBody->mPos.x;
    mMtx._13 = mpRigidBody->mPos.y;
    mMtx._23 = mpRigidBody->mPos.z;
    mPos.x = mpRigidBody->mPos.x;
    mPos.y = mpRigidBody->mPos.y;
    mPos.z = mpRigidBody->mPos.z;
}

/**
 * @brief Calculates the matrices of the thigh and the shin
 *
 * Y points from the lower end to the upper end, and X follows the foot.
 */
void RPBoxLeg::CalcJointMtx() {
    // Blend the positions with the animation
    mThighMtx.Calc();
    mShinMtx.Calc();

    nw4r::math::VEC3 hip;
    hip.x = mThighMtx.mMtx._03;
    hip.y = mThighMtx.mMtx._13;
    hip.z = mThighMtx.mMtx._23;
    nw4r::math::VEC3 knee;
    knee.x = mShinMtx.mMtx._03;
    knee.y = mShinMtx.mMtx._13;
    knee.z = mShinMtx.mMtx._23;
    nw4r::math::VEC3 side;
    side.x = mMtx._00;
    side.y = mMtx._10;
    side.z = mMtx._20;

    // Turn them to the blended positions
    nw4r::math::VEC3 thigh;
    nw4r::math::VEC3Sub(&thigh, &hip, &knee);
    nw4r::math::VEC3Normalize(&thigh, &thigh);
    RPBoxMtxSetAxes(&mThighMtx.mFrom, &side, &thigh, NULL);
    RPUtlDohMath::MTX34Normalize(&mThighMtx.mFrom, &mThighMtx.mFrom,
                                 RPUtlDohMath::AxisOrder_YX);

    nw4r::math::VEC3 shin;
    nw4r::math::VEC3Sub(&shin, &knee, &mPos);
    nw4r::math::VEC3Normalize(&shin, &shin);
    RPBoxMtxSetAxes(&mShinMtx.mFrom, &side, &shin, NULL);
    RPUtlDohMath::MTX34Normalize(&mShinMtx.mFrom, &mShinMtx.mFrom,
                                 RPUtlDohMath::AxisOrder_YX);

    mThighMtx.Calc();
    mShinMtx.Calc();
}

/**
 * @brief Moves the colliders to the knee and the foot
 */
void RPBoxLeg::UpdateSpheres() {
    nw4r::math::VEC3 knee;
    GetColumn(&knee, mShinMtx.mFrom, 3);
    nw4r::math::MTX34 inv;
    PSMTXInverse(mMtx, inv);
    PSMTXMultVec(inv, knee, mpRigid->mpSpheres[0].localPos);
    mpRigid->UpdateSpheres(mMtx);
}

/**
 * @brief Runs one simulation step: turns the foot, and lets it stand, step or
 * fall
 */
void RPBoxLeg::CalcPose() {
    CalcTarget();

    nw4r::math::MTX34 mtx;

    // Direction of the knee, a bit against the lean of the body
    nw4r::math::VEC3 bodyX;
    nw4r::math::VEC3 bodyZ;
    RPBoxMtxGetAxes(&mpBoxer->mpBody->mKneeBaseMtx, &bodyX, NULL, &bodyZ);
    f32 out = gRPBoxSideSigns[mSide] * sParam.kneeOut;
    bodyZ.x = bodyX.x * out + bodyZ.x;
    bodyZ.y = bodyX.y * out + bodyZ.y;
    bodyZ.z = bodyX.z * out + bodyZ.z;
    nw4r::math::VEC3Normalize(&bodyZ, &bodyZ);

    f32 lean = -0.2f * mpBoxer->mpWeave->mLean.x;
    mKneeDir.x = bodyX.x * lean + bodyZ.x;
    mKneeDir.y = bodyX.y * lean + bodyZ.y;
    mKneeDir.z = bodyX.z * lean + bodyZ.z;
    nw4r::math::VEC3Normalize(&mKneeDir, &mKneeDir);

    // Direction of the foot, follows the knee and the shin slowly
    nw4r::math::VEC3 baseX;
    nw4r::math::VEC3 baseY;
    nw4r::math::VEC3 baseZ;
    RPBoxMtxGetAxes(&mpBoxer->mpPosture->mBaseMtx, &baseX, &baseY, &baseZ);

    nw4r::math::VEC3 front = mKneeDir;
    RPBoxVec3Lerp(&mFront, 0.1f * RPUtlDohObjMgrBase::GetStep(), mFront, front);
    nw4r::math::VEC3Normalize(&mFront, &mFront);

    nw4r::math::VEC3 shin;
    GetColumn(&shin, mShinMtx.mMtx, 1);
    f32 tilt = 0.2f * nw4r::math::VEC3Dot(&shin, &baseX);
    baseY.x = baseX.x * tilt + baseY.x;
    baseY.y = baseX.y * tilt + baseY.y;
    baseY.z = baseX.z * tilt + baseY.z;
    nw4r::math::VEC3Normalize(&baseY, &baseY);
    RPBoxVec3Lerp(&mUp, 0.1f * RPUtlDohObjMgrBase::GetStep(), mUp, baseY);
    nw4r::math::VEC3Normalize(&mUp, &mUp);

    RPBoxMtxSetAxes(&mtx, NULL, &mUp, &mFront);
    RPUtlDohMath::MTX34Normalize(&mtx, &mtx,
                                 RPUtlDohMath::AxisOrder_YZ);

    nw4r::math::VEC3 footX;
    nw4r::math::VEC3 footZ;
    RPBoxMtxGetAxes(&mtx, &footX, NULL, &footZ);
    RPBoxVec3Lerp(&footZ, gRPBoxSideSigns[mSide] * sFootOut.x, footZ, footX);
    nw4r::math::VEC3Normalize(&footZ, &footZ);
    RPBoxMtxSetAxes(&mtx, NULL, &mUp, &footZ);
    RPUtlDohMath::MTX34Normalize(&mtx, &mtx,
                                 RPUtlDohMath::AxisOrder_YZ);

    // Choose the state
    if (!(mLegFlags & ELegFlag_Support)) {
        mStateMgr.ChangeState(EState_Free);
    } else if (mStateMgr.GetState() == EState_Free) {
        mStateMgr.ChangeState(EState_Fall);
    }

    mLegFlags |= ELegFlag_CanStep;
    mStateMgr.Calc(RPUtlDohObjMgrBase::GetStep());

    f32 frame = mStateMgr.GetFrame();
    BOOL land = FALSE;
    UpdateSpheres();

    // Move the foot
    switch (mStateMgr.GetState()) {
    case EState_Stand: {
        if (mLegFlags & ELegFlag_Blend) {
            break;
        }

        // Set while the other leg allows a step
        BOOL canStep =
            (mpBoxer->mpLegs[mSide == 0]->mLegFlags & ELegFlag_CanStep)
                ? TRUE
                : FALSE;
        BOOL step = FALSE;

        // Not used after this
        nw4r::math::VEC3 diff;
        GetHipPos(&diff);
        nw4r::math::VEC3Sub(&diff, &mPos, &diff);

        // Step or fall when something pushed the foot away
        nw4r::math::VEC3 move(mPos.x - mStandPos.x, mPos.y - mStandPos.y,
                              mPos.z - mStandPos.z);
        f32 distance = nw4r::math::FSqrt(move.x * move.x + move.z * move.z);

        if (move.y >= 2.0f && !(mHitFlags & HIT_FLOOR)) {
            mStateMgr.ChangeState(EState_Fall);
        } else if (distance >= 0.2f) {
            step = TRUE;
        } else {
            // Step when the target is too far away
            mPos = mStandPos;
            nw4r::math::VEC3 rest(mTarget.x - mPos.x, mTarget.y - mPos.y,
                                  mTarget.z - mPos.z);

            if (nw4r::math::VEC3Len(&rest) > 0.0f) {
                const RPBoxBody* pBody = mpBoxer->mpBody;
                nw4r::math::VEC3 axisX;
                nw4r::math::VEC3 axisY;
                nw4r::math::VEC3 axisZ;
                RPBoxMtxGetAxes(&pBody->mFootBaseMtx, &axisX, &axisY, &axisZ);

                nw4r::math::VEC3 max(
                    RPBoxLerp(nw4r::math::FAbs(pBody->mTilt.x), sStepMin.x,
                              sStepMax.x),
                    RPBoxLerp(pBody->mTilt.y, sStepMin.y, sStepMax.y),
                    RPBoxLerp(nw4r::math::FAbs(pBody->mTilt.z), sStepMin.z,
                              sStepMax.z));
                nw4r::math::VEC3 length(
                    nw4r::math::FAbs(nw4r::math::VEC3Dot(&axisX, &rest)),
                    nw4r::math::FAbs(nw4r::math::VEC3Dot(&axisY, &rest)),
                    nw4r::math::FAbs(nw4r::math::VEC3Dot(&axisZ, &rest)));

                if (length.x >= max.x || length.z >= max.z) {
                    step = TRUE;
                }
            }
        }

        if (step && canStep) {
            // A longer step is faster and higher
            mStepStart = mPos;
            nw4r::math::VEC3 way(mTarget.x - mPos.x, mTarget.y - mPos.y,
                                 mTarget.z - mPos.z);
            f32 length = nw4r::math::VEC3Len(&way);
            f32 ratio = RPBoxGetRatio(length, 0.01f, 10.0f);

            mStateMgr.ChangeState(EState_Step);
            mLegFlags &= ~ELegFlag_CanStep;
            mStepSpeed = RPBoxLerp(ratio, 0.1f, 0.7f) / length;
            mStepHeight = RPBoxLerp(ratio, 1.2f, 2.1f);
            mStepBodyRise = RPBoxLerp(ratio, 0.2f, 1.4f);
        }
        break;
    }

    case EState_Step: {
        if (frame == 0.0f) {
            unk194 = 0.0f;
            mStepRatio = 0.0f;
            mBodyRise = 0.0f;
        }

        mStepRatio += mStepSpeed * RPUtlDohObjMgrBase::GetStep();
        // The rigid body took over. mBodyRise keeps its value until the next
        // step.
        if (mBlendMgr.GetState() == EBlend_In) {
            mStateMgr.ChangeState(EState_Fall);
            break;
        }

        if (mStepRatio <= 0.5f) {
            mLegFlags &= ~ELegFlag_CanStep;
        }
        if (mStepRatio >= 1.0f) {
            land = TRUE;
            mStepRatio = 1.0f;
            mBodyRise = 0.0f;
        }

        f32 ratio = sStepCurve.Get(mStepRatio);
        f32 height = sHeightCurve.Get(mStepRatio);
        mPos.x = RPBoxLerp(ratio, mStepStart.x, mTarget.x);
        mPos.z = RPBoxLerp(ratio, mStepStart.z, mTarget.z);
        // This blends the floor heights by the height and not by the progress
        mPos.y = mStepHeight * height +
                 RPBoxLerp(height, mStepStart.y, mTarget.y);
        mBodyRise = mStepBodyRise * sBodyRiseCurve.Get(mStepRatio);
        break;
    }

    case EState_Fall: {
        if (mHitFlags & HIT_FLOOR) {
            land = TRUE;
        }
        BlendIn(1, 1.0f);
        mLegFlags &= ~ELegFlag_CanStep;
        break;
    }

    case EState_Free: {
        mLegFlags &= ~ELegFlag_CanStep;
        break;
    }
    }

    // Land on the floor
    if (land) {
        mStandPos = mPos;
        mStandToe = mpRigid->GetSpherePos(2);
        mStandPos.y = mStandToe.y = mpBoxer->GetFloorHeight();
        mStateMgr.ChangeState(EState_Stand);
        BlendOut(1, TRUE, 0.01f);
    }

    // Calculate the joints
    nw4r::math::VEC3 foot = mPos;
    if (SetFoot(&foot)) {
        mLegFlags |= ELegFlag_PoseOver;
    } else {
        mLegFlags &= ~ELegFlag_PoseOver;
    }

    mtx._03 = mPos.x;
    mtx._13 = mPos.y;
    mtx._23 = mPos.z;
    CalcJointMtx();
    RPBoxBodyPart::CalcPose();

    // Move the rigid body
    const RPBoxBoxer* pBoxer = mpBoxer;
    Move(&mtx, pBoxer->GetLegLinRate(), pBoxer->GetLegAngRate());
    C_QUATMtx(mpRigidBody->mRot, mtx);

    mPos.x = mpRigidBody->mPos.x;
    mPos.y = mpRigidBody->mPos.y;
    mPos.z = mpRigidBody->mPos.z;
    if (mStateMgr.GetState() == EState_Stand) {
        mStandPos.x = mPos.x;
        mStandPos.z = mPos.z;
    }

    UpdateSpheres();
}

/**
 * @brief Pulls a leg without support to where it hangs from the body
 *
 * That is one length of the leg from the hip, down along the body, but not
 * below the floor.
 */
void RPBoxLeg::CalcSpring() {
    if (mLegFlags & ELegFlag_Support) {
        return;
    }

    nw4r::math::VEC3 pos(sHipOffset);
    GetSpringPos(&pos);

    f32 length = sThighLength + sShinLength;
    const nw4r::math::MTX34& rMtx = mpBoxer->mpBody->mKneeBaseMtx;
    nw4r::math::VEC3 up;
    up.x = rMtx._01;
    up.y = rMtx._11;
    up.z = rMtx._21;
    pos.x = up.x * -length + pos.x;
    pos.y = up.y * -length + pos.y;
    pos.z = up.z * -length + pos.z;
    if (pos.y <= mpBoxer->GetFloorHeight()) {
        pos.y = mpBoxer->GetFloorHeight();
    }

    nw4r::math::MTX34 inv;
    PSMTXInverse(mpBoxer->mpBody->mMtx, inv);
    PSMTXMultVec(inv, pos, pos);
    mpSpring->SetOffset(1, pos);
    mpSpring->Calc(sSpringParam[4], sSpringParam[5], sSpringParam[4],
                   sSpringParam[5], 1.0f, sSpringParam[6]);
}

void RPBoxLeg::ClearHit() {
    RPBoxBodyPart::ClearHit();
    mpRigid->ClearHits();
}

void RPBoxLeg::AddGravity(f32 accel) {
    mpRigidBody->mForce.y += accel * mpRigidBody->mMass;
}

void RPBoxLeg::PrepareFrame() {
    RPBoxBodyPart::PrepareFrame();
    mLandPower = 0.0f;
}

void RPBoxLeg::Calc() {
    RPBoxBodyPart::Calc();
}

void RPBoxLeg::OnSetPosition() {
    Reset();
    mLegFlags &= ~ELegFlag_Blend;
}

/**
 * @brief Puts the foot beside the origin of the world, and starts over
 */
void RPBoxLeg::Reset() {
    // Rigid body
    RPBoxBodyPart::Reset();
    mpRigid->init();
    mpRigid->setBoxInertia(0.5f, 1.0f, 0.5f, 1.0f);

    for (int i = 0; i < 3; i++) {
        nw4r::math::VEC3 pos(0.0f, 0.0f, 0.0f);
        f32 radius = 0.0f;

        switch (i) {
        case 0: {
            pos.y = sParam.kneeY;
            radius = sParam.kneeRadius;
            break;
        }

        case 1: {
            pos.y = sParam.soleY;
            radius = sParam.soleRadius;
            break;
        }

        case 2: {
            pos.y = sParam.toeY;
            pos.z = sParam.toeZ;
            radius = sParam.toeRadius;
            break;
        }
        }

        mpRigid->SetSphere(static_cast<u8>(i), pos, radius);
    }

    // Foot
    nw4r::math::VEC3 front;
    front.x = mpBoxer->mMtx._02;
    front.y = mpBoxer->mMtx._12;
    front.z = mpBoxer->mMtx._22;

    mStepRatio = 0.0f;
    mStepHeight = 0.0f;
    unk194 = 0.0f;
    mStepBodyRise = 0.0f;
    mBodyRise = 0.0f;
    unk180 = 0.0f;
    unk190 = 1.0f;

    nw4r::math::VEC3 pos(gRPBoxSideSigns[mSide], mpBoxer->GetFloorHeight(),
                         0.0f);
    mPos = mTarget = mLastPos = mStepStart = unk238 = unk244 = pos;
    unk1D8 = RPUtlDohMath::VEC3_ZERO;
    mFront = mKneeDir = front;
    mUp = RPUtlDohMath::AXIS_YP;

    mThighMtx.Reset();
    mShinMtx.Reset();

    mStandPos = mPos;

    mStateMgr.Reset(EState_Stand);
    // X and Y of mStandToe are not set here
    mStandToe.z = mPos.z + 1.0f;
    nw4r::math::VEC3Sub(&mFootVec, &mStandToe, &mStandPos);
    nw4r::math::VEC3Normalize(&mFootDir, &mFootVec);

    mpSpring->Reset();
    mpSpring->SetRestLength(0.0f);
    mpSpring->SetRate(1, 0.2f); // the body only gets a part of the pull
    mLandPower = 0.0f;
    mLegFlags = 0;
    SetSupport(TRUE);
}

/**
 * @brief Creates the rigid body and the spring, and sets the settings of all
 * legs
 */
void RPBoxLeg::LoadResource() {
    RPBoxBodyPart::LoadResource();

    mpRigid = new RPUtlRigidCollider(3);
    mpRigidBody = mpRigid;
    CreateColliders(mpRigid, this);
    mpSpring = new RPBoxSpring(mpRigidBody, mpBoxer->mpBody->mpRigidBody);

    nw4r::math::_VEC3 zero = {0.0f, 0.0f, 0.0f};
    sParam.kneeY = 1.5f;
    sParam.kneeRadius = 0.8f;
    sParam.soleY = -0.2f;
    sParam.soleRadius = 1.1f;
    sParam.toeY = -0.64f;
    sParam.toeZ = 1.55f;
    sParam.toeRadius = 0.6f;
    sParam.kneeOut = -0.05f;
    sParam.unk1C.x = zero.x;
    sParam.unk1C.y = zero.y;
    sParam.unk1C.z = zero.z;
    sParam.unk2C = 2.0f;
    sParam.unk30 = 1.0f;
    sParam.unk34 = 4.0f;
    sParam.unk38 = 0.3f;
    sParam.unk3C = 0.2f;
    sParam.unk40 = 0.5f;
    sParam.unk44 = 2.0f;
    sParam.unk48 = 1.2f;
    sParam.unk4C = 0.7f;
    sParam.unk50 = 1.0f;
}

/**
 * @brief Creates the colliders for the spheres of a leg, still without a size
 */
void CreateColliders(RPUtlRigidCollider* pRigid, RPBoxLeg* pLeg) {
    for (int i = 0; i < pRigid->mSphereNum; i++) {
        pRigid->mpSpheres[i].pCollider =
            new RPBoxLeg::Collider(pRigid, pLeg, i);
        // CreateUserData replaces the user data
        pRigid->mpSpheres[i].pCollider->mpUserData =
            reinterpret_cast<void*>(i);
        pRigid->mpSpheres[i].pCollider->CreateUserData();
        pRigid->SetSphere(static_cast<u8>(i),
                          nw4r::math::VEC3(0.0f, 0.0f, 0.0f), 0.0f);
    }
}

RPBoxLeg::RPBoxLeg(RPBoxBoxer* pBoxer, int side)
    : RPBoxBodyPart(pBoxer), mSide(side), mpRigid(NULL) {}

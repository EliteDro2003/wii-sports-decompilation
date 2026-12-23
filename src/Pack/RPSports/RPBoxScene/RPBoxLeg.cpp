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
#include <Pack/RPUtility/RP_DEBUG_STUB_7.h>

//! Set in the hit flags of a part that touches the floor
static const u32 HIT_FLOOR = 1 << 12;

/**
 * @brief Settings of the legs
 * @details Nothing in this unit reads the values from unk2C on.
 */
struct RPBoxLegParam {
    f32 heelY;             // at 0x0
    f32 heelRadius;        // at 0x4
    f32 soleY;             // at 0x8
    f32 soleRadius;        // at 0xC
    f32 toeY;              // at 0x10
    f32 toeZ;              // at 0x14
    f32 toeRadius;         // at 0x18
    nw4r::math::_VEC3 unk1C; // at 0x1C
    f32 kneeOut;           // at 0x28, turn of the knee to the outside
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

//! Range of the tilt of the body
const nw4r::math::_VEC3 sTiltMin = {0.0f, 0.0f, 0.0f};
const nw4r::math::_VEC3 sTiltMax = {0.8f, 0.2f, 0.8f};
//! Distance of the feet
const nw4r::math::_VEC3 sWidthMin = {1.5f, 1.0f, 2.0f};
const nw4r::math::_VEC3 sWidthMax = {2.5f, 2.0f, 3.0f};
//! How far the body can move before the leg takes a step
const nw4r::math::_VEC3 sStepMin = {2.0f, 3.0f, 1.0f};
const nw4r::math::_VEC3 sStepMax = {3.0f, 1.0f, 2.0f};
//! How far the foot points to the outside
const nw4r::math::_VEC3 sFootOut = {0.05f, 0.0f, 0.0f};
//! Offsets of the hip, the knee and the foot, each from the one before
const nw4r::math::_VEC3 sHipOffset = {0.75f, -0.625f, 0.0f};
const nw4r::math::_VEC3 sKneeOffset = {0.0f, -2.125f, 0.0f};
const nw4r::math::_VEC3 sFootOffset = {0.0f, -1.75f, 0.0f};
const f32 sSpringParam[] = {8.0f, 4.0f, 4.0f, 4.0f, 0.2f, 8.0f, 0.0f, 1.0f};

static RPBoxLegParam sParam;

//! Moves of a step: to the target, up and the tilt of the foot
static RPBoxCurve sStepCurve(0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f);
static RPBoxCurve sHeightCurve(0.0f, 0.0f, 6.0f, 1.0f, 0.0f, -6.0f);
static RPBoxCurve sToeCurve(0.0f, 0.0f, -3.0f, 1.0f, 0.0f, -8.0f);

static f32 sHipHeight = -sHipOffset.y;
static f32 sThighLength = nw4r::math::FSqrt(sKneeOffset.x * sKneeOffset.x +
                                            sKneeOffset.y * sKneeOffset.y +
                                            sKneeOffset.z * sKneeOffset.z);
static f32 sShinLength = nw4r::math::FSqrt(sFootOffset.x * sFootOffset.x +
                                           sFootOffset.y * sFootOffset.y +
                                           sFootOffset.z * sFootOffset.z);

/**
 * @brief Collider of one sphere of a rigid body
 * @details NOTE: The members are set before the virtual table, so they are in
 * a base class. Its own table is not in the game. In the original the table of
 * RPBoxLegCollider comes after the one of RPBoxLeg, here it comes first. A
 * destructor outside of the class and template forms do not change that.
 */
class RPBoxSphereCollider : public RPUtlCollider {
public:
    RPBoxSphereCollider(RPUtlRigidCollider* pRigid, RPBoxLeg* pLeg, u8 no)
        : mpRigid(pRigid), mpLeg(pLeg), mNo(no) {}
    // Implicit destructor, at 0x8

    virtual void OnSeparate(nw4r::math::VEC3* /* pDiff */,
                            nw4r::math::VEC3* /* pGap */) {} // at 0x14
    virtual int OnKclHit(RPUtlKclOwner* /* pOwner */,
                         RPUtlKclPrism* /* pPrism */,
                         nw4r::math::VEC3* /* pNormal */, f32 /* depth */) {
        return 0;
    } // at 0x18

protected:
    RPUtlRigidCollider* mpRigid; // at 0x60
    RPBoxLeg* mpLeg;             // at 0x64
    u8 mNo;                      // at 0x68
};

/**
 * @brief Collider of a leg
 */
class RPBoxLegCollider : public RPBoxSphereCollider {
public:
    RPBoxLegCollider(RPUtlRigidCollider* pRigid, RPBoxLeg* pLeg, u8 no)
        : RPBoxSphereCollider(pRigid, pLeg, no) {}
    // Implicit destructor, at 0x8

    virtual void VF_0xC();   // at 0xC
    virtual void ClearHit(); // at 0x10
    virtual void OnHit(RPUtlCollider* pOther, const RPUtlColliderHit* pHit,
                       f32 step); // at 0x1C
};

/**
 * @brief Gets an axis or the translation of a matrix
 */
inline void GetColumn(nw4r::math::VEC3* pOut, const nw4r::math::MTX34& rMtx,
                      int i) {
    pOut->x = rMtx.m[0][i];
    pOut->y = rMtx.m[1][i];
    pOut->z = rMtx.m[2][i];
}

/**
 * @brief Creates the colliders for the spheres of a leg
 */
void CreateColliders(RPUtlRigidCollider* pRigid, RPBoxLeg* pLeg);

void RPBoxLegCollider::OnHit(RPUtlCollider* /* pOther */,
                             const RPUtlColliderHit* pHit, f32 /* step */) {
    nw4r::math::VEC3 pos = mPos + *pHit->pPush;
}

void RPBoxLegCollider::ClearHit() {
    mState = EState_None;
    mPush.x = mPush.y = mPush.z = mPushOther.x = mPushOther.y = mPushOther.z =
        0.0f;
}

void RPBoxLegCollider::VF_0xC() {
    RPBoxColliderInfo* pInfo = new RPBoxColliderInfo;
    pInfo->kind = 0;
    pInfo->side = 1;
    pInfo->part = mNo;
    pInfo->pOwner = mpLeg;
    mpUserData = pInfo;
}

/**
 * @brief Gets the position of the hip
 */
void RPBoxLeg::GetHipPos(nw4r::math::VEC3* pPos) const {
    nw4r::math::VEC3 offset(sHipOffset);
    offset.x *= gRPBoxSideSigns[mSide];
    PSMTXMultVec(mpBoxer->unkE4->mWaistMtx.mMtx, offset, *pPos);
}

/**
 * @brief Calculates where the foot should be
 */
void RPBoxLeg::CalcTarget() {
    const RPBoxBody* pBody = mpBoxer->unkE4;
    nw4r::math::VEC3 side;
    GetColumn(&side, pBody->unk374, 0);
    nw4r::math::VEC3 pos;
    GetColumn(&pos, pBody->unk374, 3);

    f32 tiltX = RPBoxGetRatio(pBody->mTilt.x, sTiltMin.x, sTiltMax.x);
    f32 tiltZ = RPBoxGetRatio(pBody->mTilt.z, sTiltMin.z, sTiltMax.z);
    f32 stand = RPBoxGetRatio(pos.y,
                                   0.2f * mpBoxer->mpPosture->GetRigidHeight(),
                                   mpBoxer->mpPosture->GetRigidHeight());
    f32 widthX = RPBoxLerp(1.0f - stand, sWidthMin.x, sWidthMax.x);
    f32 widthZ = RPBoxLerp(tiltZ, sWidthMin.z, sWidthMax.z);

    mTarget.x = gRPBoxSideSigns[mSide] * side.x * widthX + pos.x;
    mTarget.y = mpBoxer->GetFloorHeight();
    mTarget.z = gRPBoxSideSigns[mSide] * side.z * widthZ + pos.z;
}

void RPBoxLeg::SetSupport(BOOL support) {
    if (support) {
        mLegFlags |= ELegFlag_Support;
        BlendOut(1, TRUE, 0.1f);
    } else {
        mLegFlags &= ~ELegFlag_Support;
        BlendIn(1, 1.0f);
    }
}

void RPBoxLeg::SetGetUpRatio(f32 ratio) {
    RPBoxBodyPart::SetBlendRatio(ratio);
    mThighMtx.mRatio = 0.0f;
    mShinMtx.mRatio = 0.0f;
    mLegFlags &= ~ELegFlag_Blend;
}

void RPBoxLeg::SetBlendRatio(f32 ratio) {
    RPBoxBodyPart::SetBlendRatio(ratio);
    mThighMtx.mRatio = ratio;
    mShinMtx.mRatio = ratio;

    if (ratio > 0.0f) {
        mLegFlags |= ELegFlag_Blend;
    } else {
        mLegFlags &= ~ELegFlag_Blend;
    }
}

BOOL RPBoxLeg::IsCollide() {
    return (mLegFlags & ELegFlag_Blend) != 0;
}

void RPBoxLeg::SetHitFlag(u32 flag) {
    RPBoxBodyPart::SetHitFlag(flag);
}

/**
 * @brief Gets a position beside the hip, where a leg that hangs should be
 */
void RPBoxLeg::GetSpringPos(nw4r::math::VEC3* pPos) const {
    pPos->x += 0.8f;
    pPos->x *= gRPBoxSideSigns[mSide];
    PSMTXMultVec(mpBoxer->unkE4->mWaistMtx.mMtx, *pPos, *pPos);
}

void RPBoxLeg::CalcMtx() {
    RPBoxBodyPart::CalcMtx();

    mPos.x = mMtx._03;
    mPos.y = mMtx._13;
    mPos.z = mMtx._23;
    CalcJointMtx();
    nw4r::math::VEC3Sub(&mMove, &mPos, &mLastPos);

    if (unk13C & HIT_FLOOR) {
        if (!(mLegFlags & ELegFlag_Floor)) {
            mPush = 2.5f * nw4r::math::VEC3Len(&mMove);
            if (mPush < 0.0f) {
                mPush = 0.0f;
            } else if (mPush > 1.0f) {
                mPush = 1.0f;
            }
        } else {
            mPush = 0.0f;
        }
        mLegFlags |= ELegFlag_Floor;
    } else {
        mLegFlags &= ~ELegFlag_Floor;
        mPush = 0.0f;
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
    PSMTXMultVec(mpBoxer->unkE4->mWaistMtx.mMtx, offset, hip);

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

void RPBoxLeg::ApplyCollision() {
    nw4r::math::VEC3 push;

    if (mpRigid->CalcPush(&push)) {
        Push(push, 0.01f, 0.1f, 1.0f);
        f32 length = nw4r::math::VEC3Len(&push);
        mPush = mPush > length ? mPush : length;
    }

    if (SetFoot(&unk140->mPos)) {
        mLegFlags |= ELegFlag_HitOver;
    }

    mMtx._03 = unk140->mPos.x;
    mMtx._13 = unk140->mPos.y;
    mMtx._23 = unk140->mPos.z;
    mPos.x = unk140->mPos.x;
    mPos.y = unk140->mPos.y;
    mPos.z = unk140->mPos.z;
}

void RPBoxLeg::CalcJointMtx() {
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

    nw4r::math::VEC3 thigh;
    nw4r::math::VEC3Sub(&thigh, &hip, &knee);
    nw4r::math::VEC3Normalize(&thigh, &thigh);
    RPBoxMtxSetAxes(&mThighMtx.mFrom, &side, &thigh, NULL);
    RPUtlDohMath::MTX34Normalize(&mThighMtx.mFrom, &mThighMtx.mFrom,
                                 static_cast<RPUtlDohMath::AxisOrder>(3));

    nw4r::math::VEC3 shin;
    nw4r::math::VEC3Sub(&shin, &knee, &mPos);
    nw4r::math::VEC3Normalize(&shin, &shin);
    RPBoxMtxSetAxes(&mShinMtx.mFrom, &side, &shin, NULL);
    RPUtlDohMath::MTX34Normalize(&mShinMtx.mFrom, &mShinMtx.mFrom,
                                 static_cast<RPUtlDohMath::AxisOrder>(3));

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

// NOTE: The instructions are right except for the two curves of EState_Step,
// see RPBoxCurve::Calc. Those also change the registers in other places. The
// order of the curves, locals for the ratio and other orders of the sums were
// tried.
void RPBoxLeg::CalcPose() {
    CalcTarget();

    nw4r::math::MTX34 mtx;

    // Direction of the knee
    nw4r::math::VEC3 bodyX;
    nw4r::math::VEC3 bodyZ;
    RPBoxMtxGetAxes(&mpBoxer->unkE4->unk3A4, &bodyX, NULL, &bodyZ);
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

    // Direction of the foot
    nw4r::math::VEC3 baseX;
    nw4r::math::VEC3 baseY;
    nw4r::math::VEC3 baseZ;
    RPBoxMtxGetAxes(&mpBoxer->mpPosture->unk34, &baseX, &baseY, &baseZ);

    nw4r::math::VEC3 front = mKneeDir;
    RPBoxVec3Lerp(&mFront, 0.1f * RP_DEBUG_STUB_7::GetStep(), mFront, front);
    nw4r::math::VEC3Normalize(&mFront, &mFront);

    nw4r::math::VEC3 shin;
    GetColumn(&shin, mShinMtx.mMtx, 1);
    f32 tilt = 0.2f * nw4r::math::VEC3Dot(&shin, &baseX);
    baseY.x = baseX.x * tilt + baseY.x;
    baseY.y = baseX.y * tilt + baseY.y;
    baseY.z = baseX.z * tilt + baseY.z;
    nw4r::math::VEC3Normalize(&baseY, &baseY);
    RPBoxVec3Lerp(&mUp, 0.1f * RP_DEBUG_STUB_7::GetStep(), mUp, baseY);
    nw4r::math::VEC3Normalize(&mUp, &mUp);

    RPBoxMtxSetAxes(&mtx, NULL, &mUp, &mFront);
    RPUtlDohMath::MTX34Normalize(&mtx, &mtx,
                                 static_cast<RPUtlDohMath::AxisOrder>(2));

    nw4r::math::VEC3 footX;
    nw4r::math::VEC3 footZ;
    RPBoxMtxGetAxes(&mtx, &footX, NULL, &footZ);
    RPBoxVec3Lerp(&footZ, gRPBoxSideSigns[mSide] * sFootOut.x, footZ, footX);
    nw4r::math::VEC3Normalize(&footZ, &footZ);
    RPBoxMtxSetAxes(&mtx, NULL, &mUp, &footZ);
    RPUtlDohMath::MTX34Normalize(&mtx, &mtx,
                                 static_cast<RPUtlDohMath::AxisOrder>(2));

    if (!(mLegFlags & ELegFlag_Support)) {
        mStateMgr.ChangeState(EState_Free);
    } else if (mStateMgr.GetState() == EState_Free) {
        mStateMgr.ChangeState(EState_Fall);
    }

    mLegFlags |= ELegFlag_CanStep;
    mStateMgr.Calc(RP_DEBUG_STUB_7::GetStep());

    f32 frame = mStateMgr.GetFrame();
    BOOL land = FALSE;
    UpdateSpheres();

    switch (mStateMgr.GetState()) {
    case EState_Stand: {
        if (mLegFlags & ELegFlag_Blend) {
            break;
        }

        BOOL canStep =
            (mpBoxer->mpLegs[mSide == 0]->mLegFlags & ELegFlag_CanStep) != 0;
        BOOL step = FALSE;

        nw4r::math::VEC3 diff;
        GetHipPos(&diff);
        nw4r::math::VEC3Sub(&diff, &mPos, &diff);

        nw4r::math::VEC3 move(mPos.x - mStandPos.x, mPos.y - mStandPos.y,
                              mPos.z - mStandPos.z);
        f32 distance = nw4r::math::FSqrt(move.x * move.x + move.z * move.z);

        if (move.y >= 2.0f && !(mHitFlags & HIT_FLOOR)) {
            mStateMgr.ChangeState(EState_Fall);
        } else if (distance >= 0.2f) {
            step = TRUE;
        } else {
            mPos = mStandPos;
            nw4r::math::VEC3 rest(mTarget.x - mPos.x, mTarget.y - mPos.y,
                                  mTarget.z - mPos.z);

            if (nw4r::math::VEC3Len(&rest) > 0.0f) {
                const RPBoxBody* pBody = mpBoxer->unkE4;
                nw4r::math::VEC3 axisX;
                nw4r::math::VEC3 axisY;
                nw4r::math::VEC3 axisZ;
                RPBoxMtxGetAxes(&pBody->unk374, &axisX, &axisY, &axisZ);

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
            mStepStart = mPos;
            nw4r::math::VEC3 way(mTarget.x - mPos.x, mTarget.y - mPos.y,
                                 mTarget.z - mPos.z);
            f32 length = nw4r::math::VEC3Len(&way);
            f32 ratio = RPBoxGetRatio(length, 0.01f, 10.0f);

            mStateMgr.ChangeState(EState_Step);
            mLegFlags &= ~ELegFlag_CanStep;
            mStepSpeed = RPBoxLerp(ratio, 0.1f, 0.7f) / length;
            mStepHeight = RPBoxLerp(ratio, 1.2f, 2.1f);
            mStepToe = RPBoxLerp(ratio, 0.2f, 1.4f);
        }
        break;
    }

    case EState_Step: {
        if (frame == 0.0f) {
            unk194 = 0.0f;
            mStepRatio = 0.0f;
            mToe = 0.0f;
        }

        mStepRatio += mStepSpeed * RP_DEBUG_STUB_7::GetStep();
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
            mToe = 0.0f;
        }

        f32 ratio = sStepCurve.Get(mStepRatio);
        f32 height = sHeightCurve.Get(mStepRatio);
        mPos.x = RPBoxLerp(ratio, mStepStart.x, mTarget.x);
        mPos.z = RPBoxLerp(ratio, mStepStart.z, mTarget.z);
        mPos.y = mStepHeight * height +
                 RPBoxLerp(height, mStepStart.y, mTarget.y);
        mToe = mStepToe * sToeCurve.Get(mStepRatio);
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

    if (land) {
        mStandPos = mPos;
        mStandToe = mpRigid->GetSpherePos(2);
        mStandPos.y = mStandToe.y = mpBoxer->GetFloorHeight();
        mStateMgr.ChangeState(EState_Stand);
        BlendOut(1, TRUE, 0.01f);
    }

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

    const RPBoxBoxer* pBoxer = mpBoxer;
    Move(&mtx, pBoxer->GetLegLinRate(), pBoxer->GetLegAngRate());
    C_QUATMtx(unk140->mRot, mtx);

    mPos.x = unk140->mPos.x;
    mPos.y = unk140->mPos.y;
    mPos.z = unk140->mPos.z;
    if (mStateMgr.GetState() == EState_Stand) {
        mStandPos.x = mPos.x;
        mStandPos.z = mPos.z;
    }

    UpdateSpheres();
}

void RPBoxLeg::CalcSpring() {
    if (mLegFlags & ELegFlag_Support) {
        return;
    }

    nw4r::math::VEC3 pos(sHipOffset);
    GetSpringPos(&pos);

    f32 length = sThighLength + sShinLength;
    const nw4r::math::MTX34& rMtx = mpBoxer->unkE4->unk3A4;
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
    PSMTXInverse(mpBoxer->unkE4->mMtx, inv);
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
    unk140->mForce.y += accel * unk140->mMass;
}

void RPBoxLeg::VF_0x1C() {
    RPBoxBodyPart::VF_0x1C();
    mPush = 0.0f;
}

void RPBoxLeg::Calc() {
    RPBoxBodyPart::Calc();
}

void RPBoxLeg::VF_0x14() {
    Reset();
    mLegFlags &= ~ELegFlag_Blend;
}

void RPBoxLeg::Reset() {
    RPBoxBodyPart::Reset();
    mpRigid->init();
    mpRigid->setBoxInertia(0.5f, 1.0f, 0.5f, 1.0f);

    for (int i = 0; i < 3; i++) {
        nw4r::math::VEC3 pos(0.0f, 0.0f, 0.0f);
        f32 radius = 0.0f;

        switch (i) {
        case 0: {
            pos.y = sParam.heelY;
            radius = sParam.heelRadius;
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

    nw4r::math::VEC3 front;
    front.x = mpBoxer->mMtx._02;
    front.y = mpBoxer->mMtx._12;
    front.z = mpBoxer->mMtx._22;

    mStepRatio = 0.0f;
    mStepHeight = 0.0f;
    unk194 = 0.0f;
    mStepToe = 0.0f;
    mToe = 0.0f;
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

    mStateMgr.Stop();
    mStateMgr.Reset(EState_Stand);
    mStandToe.z = mPos.z + 1.0f;
    nw4r::math::VEC3Sub(&unk208, &mStandToe, &mStandPos);
    nw4r::math::VEC3Normalize(&unk214, &unk208);

    mpSpring->Reset();
    mpSpring->SetRestLength(0.0f);
    mpSpring->SetRate(1, 0.2f);
    mPush = 0.0f;
    mLegFlags = 0;
    SetSupport(TRUE);
}

void RPBoxLeg::LoadResource() {
    RPBoxBodyPart::LoadResource();

    mpRigid = new RPUtlRigidCollider(3);
    unk140 = mpRigid;
    CreateColliders(mpRigid, this);
    mpSpring = new RPBoxSpring(unk140, mpBoxer->unkE4->unk140);

    nw4r::math::_VEC3 zero = {0.0f, 0.0f, 0.0f};
    sParam.heelY = 1.5f;
    sParam.heelRadius = 0.8f;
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

void CreateColliders(RPUtlRigidCollider* pRigid, RPBoxLeg* pLeg) {
    for (int i = 0; i < pRigid->mSphereNum; i++) {
        pRigid->mpSpheres[i].pCollider = new RPBoxLegCollider(pRigid, pLeg, i);
        pRigid->mpSpheres[i].pCollider->mpUserData =
            reinterpret_cast<void*>(i);
        pRigid->mpSpheres[i].pCollider->VF_0xC();
        pRigid->SetSphere(static_cast<u8>(i),
                          nw4r::math::VEC3(0.0f, 0.0f, 0.0f), 0.0f);
    }
}

RPBoxLeg::RPBoxLeg(RPBoxBoxer* pBoxer, int side)
    : RPBoxBodyPart(pBoxer), mSide(side), mpRigid(NULL) {}

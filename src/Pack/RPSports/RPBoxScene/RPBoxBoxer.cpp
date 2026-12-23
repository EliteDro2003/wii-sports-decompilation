#include <Pack/RPSports/RPBoxScene/RPBoxArm.h>
#include <Pack/RPSports/RPBoxScene/RPBoxAvoid.h>
#include <Pack/RPSports/RPBoxScene/RPBoxBallManager.h>
#include <Pack/RPSports/RPBoxScene/RPBoxBlendMgr.h>
#include <Pack/RPSports/RPBoxScene/RPBoxBodyPart.h>
#include <Pack/RPSports/RPBoxScene/RPBoxBoxer.h>
#include <Pack/RPSports/RPBoxScene/RPBoxCameraNormal.h>
#include <Pack/RPSports/RPBoxScene/RPBoxCombination.h>
#include <Pack/RPSports/RPBoxScene/RPBoxCondition.h>
#include <Pack/RPSports/RPBoxScene/RPBoxCtrl.h>
#include <Pack/RPSports/RPBoxScene/RPBoxCurve.h>
#include <Pack/RPSports/RPBoxScene/RPBoxDirector.h>
#include <Pack/RPSports/RPBoxScene/RPBoxEffect.h>
#include <Pack/RPSports/RPBoxScene/RPBoxField.h>
#include <Pack/RPSports/RPBoxScene/RPBoxGlove.h>
#include <Pack/RPSports/RPBoxScene/RPBoxLeg.h>
#include <Pack/RPSports/RPBoxScene/RPBoxMain.h>
#include <Pack/RPSports/RPBoxScene/RPBoxMtxBlendParts.h>
#include <Pack/RPSports/RPBoxScene/RPBoxObjManager.h>
#include <Pack/RPSports/RPBoxScene/RPBoxPosition.h>
#include <Pack/RPSports/RPBoxScene/RPBoxPosture.h>
#include <Pack/RPSports/RPBoxScene/RPBoxPunchHit.h>
#include <Pack/RPSports/RPBoxScene/RPBoxSandbag.h>
#include <Pack/RPSports/RPBoxScene/RPBoxScene.h>
#include <Pack/RPSports/RPBoxScene/RPBoxSpring.h>
#include <Pack/RPSports/RPBoxScene/RPBoxStamina.h>
#include <Pack/RPSports/RPBoxScene/RPBoxUtl.h>
#include <Pack/RPSports/RPBoxScene/RPBoxWeave.h>
#include <Pack/RPSports/RPBoxScene/RPBox_803048BC.h>
#include <Pack/RPUtility/RPUtlDohMath.h>
#include <Pack/RPUtility/RPUtlRandom.h>
#include <Pack/RPUtility/RPUtlRigidCollider.h>
#include <Pack/RPUtility/RP_DEBUG_STUB_7.h>

//! How much of the velocity an arm keeps each frame: linear, angular (guess)
static const f32 sRates[] = {0.985f, 0.95f};
//! Same, for slow motion (guess)
static const f32 sSlowRates[] = {0.988f, 0.96f};
//! How an arm reacts to the push of a collision: restitution, friction
static const f32 sPushParam[] = {0.01f, 0.8f};
const s8 gRPBoxSideSigns[] = {1, -1};

inline RPBoxArm* RPBoxArm::GetOther() const {
    return mpBoxer->mpArms[mSide == 0];
}

/**
 * @brief Rotates a vector by a quaternion (q * v * q^-1)
 */
inline void RotateVec(nw4r::math::VEC3* pOut, const nw4r::math::QUAT& rQuat,
                      const nw4r::math::VEC3& rVec) {
    nw4r::math::QUAT t;
    t.x = rQuat.y * rVec.z - rQuat.z * rVec.y + rQuat.w * rVec.x;
    t.y = -rQuat.x * rVec.z + rQuat.z * rVec.x + rQuat.w * rVec.y;
    t.z = rQuat.x * rVec.y - rQuat.y * rVec.x + rQuat.w * rVec.z;
    t.w = -rQuat.x * rVec.x - rQuat.y * rVec.y - rQuat.z * rVec.z;

    // Multiply by the conjugate
    pOut->x = t.x * rQuat.w + t.y * -rQuat.z - t.z * -rQuat.y + t.w * -rQuat.x;
    pOut->y = -t.x * -rQuat.z + t.y * rQuat.w + t.z * -rQuat.x + t.w * -rQuat.y;
    pOut->z = t.x * -rQuat.y - t.y * -rQuat.x + t.z * rQuat.w + t.w * -rQuat.z;
}

/**
 * @brief Gets an axis of a matrix
 */
inline void GetAxis(nw4r::math::VEC3* pAxis, const nw4r::math::MTX34& rMtx,
                    int i) {
    if (pAxis != NULL) {
        pAxis->x = rMtx.m[0][i];
        pAxis->y = rMtx.m[1][i];
        pAxis->z = rMtx.m[2][i];
    }
}

/**
 * @brief Sets an axis of a matrix
 */
inline void SetAxis(nw4r::math::MTX34* pMtx, int i,
                    const nw4r::math::VEC3* pAxis) {
    if (pAxis != NULL) {
        pMtx->m[0][i] = pAxis->x;
        pMtx->m[1][i] = pAxis->y;
        pMtx->m[2][i] = pAxis->z;
    }
}

/**
 * @brief Raises a value to the fourth power
 */
inline f32 Pow4(f32 x) {
    return x * (x * (x * x));
}

/**
 * @brief Blends two poses
 *
 * @param[out] pOut Blended pose
 * @param pFrom Pose at zero
 * @param pTo Pose at one
 * @param posRatio Blend ratio of the position
 * @param rotRatio Blend ratio of the rotation
 */
void RPBoxLerpPose(RPBoxPose* pOut, const RPBoxPose* pFrom,
                   const RPBoxPose* pTo, f32 posRatio, f32 rotRatio);

/******************************************************************************
 *
 * RPBoxBoxer
 *
 ******************************************************************************/

//! Limits of the guard pose of a player
static const RPBoxGuardParam sGuardParam = {
    {3.0f, 3.0f, 3.5f},       {-5.4f, 0.0f, 0.0f},
    {1.5f, 3.0f, 0.0f},       {4.5f, 3.0f, 0.0f},
    {-0.95f, 0.21f, -0.407f}, {-0.5f, -0.03f, 0.12f},
    {-0.164f, -0.33f, 0.419f}};

/**
 * @brief Settings of the rigid body of an arm
 */
struct RPBoxArmParam {
    f32 mass;
    nw4r::math::_VEC3 size;
    f32 spring;
    f32 damping;
    f32 angRate;
    f32 gravity;
};

RPBoxBoxer::RPBoxBoxer(int no)
    : mNo(no),
      unk18(false),
      mpGlove(NULL),
      mpCamera(NULL),
      mpPosture(NULL),
      unkC8(NULL),
      mpWeave(NULL),
      mpStamina(NULL),
      mpCondition(NULL),
      unkE0(NULL),
      unkE4(NULL) {
    if (mNo == 0) {
        unk18 = false;
    } else {
        unk18 = true;
    }
}

/**
 * @brief Sets a vector to a constant
 */
inline void SetVec(nw4r::math::VEC3* pVec, const nw4r::math::_VEC3& rValue) {
    pVec->x = rValue.x;
    pVec->y = rValue.y;
    pVec->z = rValue.z;
}

void RPBoxBoxer::VF_0xC() {
    unk1BC = 10;
    unk1BE = 10;
    unk1C0 = 2.0f;
    unk1C4 = 2.0f;
    unk1C8 = 0.5f;
    unk1CC = 0.1f;
    unk1D0 = 0.2f;
    unk1D4 = 0.2f;
    unk1D8 = 0.7f;
    unk1DC = 5.0f;
    unk1E0 = 10.0f;
    unk1EC = 0.01f;
    unk1F0 = 0.02f;
    unk1F4 = 0.005f;
    unk1F8 = 30;
    unk1FC = 0.5f;
    unk200 = 0.1f;
    unk204 = 5.0f;
    unk208 = 0.12f;
    unk20C = 0.15f;
    unk210 = 0.15f;
    unk214 = 0.0f;
    unk218 = 2.0f;

    RPBoxRigidParam armParam = {
        2.0f, {2.0f, 2.0f, 2.0f}, 4.0f, 6.0f, 0.1f, 0.3f};
    mArmParam = armParam;

    nw4r::math::_VEC3 v264 = {0.0f, 0.0f, 1.0f};
    SetVec(&unk264, v264);
    nw4r::math::_VEC3 v220 = {0.3f, 0.0f, 1.5f};
    SetVec(&unk220, v220);
    unk234 = 6.0f;
    unk238 = 1.0f;
    unk23C = -0.7f;
    unk240 = 0.1f;
    unk270 = 0.7f;
    unk274 = 0.8f;

    nw4r::math::_VEC3 v27C = {-0.6f, -0.27f, 0.2f};
    SetVec(&unk27C, v27C);
    nw4r::math::_VEC3 v288 = {0.0f, 1.0f, 0.0f};
    SetVec(&unk288, v288);
    nw4r::math::_VEC3 v294 = {0.0f, -1.0f, 0.0f};
    SetVec(&unk294, v294);
    nw4r::math::_VEC3 v2A0 = {0.88f, -1.0f, 3.79f};
    SetVec(&unk2A0, v2A0);
    nw4r::math::_VEC3 v2AC = {1.43f, -1.0f, 3.25f};
    SetVec(&unk2AC, v2AC);
    nw4r::math::_VEC3 v2B8 = {3.0f, 1.8f, 100.0f};
    SetVec(&unk2B8, v2B8);
    nw4r::math::_VEC3 v2C4 = {0.0f, 0.0f, 0.0f};
    SetVec(&unk2C4, v2C4);
    unk2D0 = 0.3f;
    unk2D4 = -0.1f;

    nw4r::math::_VEC3 v2D8 = {0.0f, -0.5f, 0.0f};
    SetVec(&unk2D8, v2D8);
    nw4r::math::_VEC3 v2E4 = {-0.8f, -0.8f, 0.0f};
    SetVec(&unk2E4, v2E4);
    nw4r::math::_VEC3 v2F0 = {1.0f, 0.0f, 0.0f};
    SetVec(&unk2F0, v2F0);
    unk2FC = 0.05f;
    unk300 = 0.05f;
    unk304 = 0.05f;
    unk308 = 0.05f;
    unk30C = 0.0f;
    unk310 = 0.2f;
    unk314 = 0.2f;

    nw4r::math::_VEC3 v318 = {-0.325f, 0.288f, 0.13f};
    SetVec(&unk318, v318);
    nw4r::math::_VEC3 v324 = {-0.2646f, -0.1f, 0.1914f};
    SetVec(&unk324, v324);
    unk330 = 2.0f;
    unk334 = 1.0f;
    unk338 = 0.5f;

    nw4r::math::_VEC3 v33C = {-2.0f, -6.0f, -2.0f};
    SetVec(&unk33C, v33C);
    unk348 = 0.015f;
    unk34C = 0.1f;
    unk350 = 0.1f;
    unk354 = 0.01f;
    unk358 = 0.8f;
    unk35C = 2.5f;
    unk360 = 3.0f;

    nw4r::math::_VEC3 v384 = {-1.4f, 0.6f, -0.6f};
    SetVec(&unk384, v384);
    nw4r::math::_VEC3 v390 = {0.08f, 0.21f, -0.4f};
    SetVec(&unk390, v390);
    unk374 = 80;
    unk378 = 1.5f;
    unk37C = 1.5f;
    unk39C = 3.0f;
    unk380 = 1.0f;
    unk370 = 0.01f;
    unk364 = 0.5f;
    unk368 = 1.0f;
    unk36C = 0.6f;
    unk3B8 = 0.5f;
    unk3BC = 2.0f;
    unk3C0 = 0.1f;
    unk3A0 = 0.5f;
    unk3A4 = 1.0f;
    unk3A8 = 0.6f;
    unk3AC = 4;
    unk3B0 = 2.0f;
    unk3B4 = 8.0f;

    mpCtrl = new RPBoxCtrl(this);
    mpPosture = new RPBoxPosture(this);
    mpWeave = new RPBoxWeave();
    unkC8 = new RPBox_803048BC();
    mpAvoid = new RPBoxAvoid();
    mpStamina = new RPBoxStamina();
    mpCondition = new RPBoxCondition();
    mpCombination = new RPBoxCombination();

    unkE4 = new RPBoxBody(this);
    unkE4->LoadResource();
    unkE0 = new RPBoxHead(this);
    unkE0->LoadResource();

    for (int i = 0; i < 2; i++) {
        mpArms[i] = new RPBoxArm(this, i);
        mpArms[i]->LoadResource();
    }
    for (int i = 0; i < 2; i++) {
        mpLegs[i] = new RPBoxLeg(this, i);
        mpLegs[i]->LoadResource();
    }

    mpGlove = new RPBoxGlove(this);
    mpGlove->LoadResource();
    mpBlendMgr = new RPBoxBlendMgr(this);
    mpEffect = new RPBoxEffect(this);
    mpCamera = new RPBoxCameraNormal(this);
}

void RPBoxBoxer::VF_0x10() {
    mpGlove->CreateModel();
    mpEffect->LoadResource();
}

inline void RPBoxBoxer::CalcMatrix(const nw4r::math::MTX34* pMtx) {
    mpPosture->CalcFeet();
    PSMTXConcat(*pMtx, mpPosture->unk4, mMtx);
    PSMTXInverse(mMtx, mInvMtx);
}

inline void RPBoxBoxer::SetPosition(const nw4r::math::MTX34* pMtx) {
    CalcMatrix(pMtx);
    mpPosture->Restart();

    unkE4->VF_0x14();
    for (int i = 0; i < 2; i++) {
        mpArms[i]->VF_0x14();
    }
    unkE0->VF_0x14();
    for (int i = 0; i < 2; i++) {
        mpLegs[i]->VF_0x14();
    }
}

void RPBoxBoxer::VF_0x14() {
    mView3D = mView2D = -1;
    mIsPlayer = false;
    mpOpponent = NULL;
    mpBallManager = NULL;
    mpSandbag = NULL;

    for (int i = 0; i < 2; i++) {
        mInputs[i].flags = 0;
        mInputs[i].tilt.x = 0.0f;
        mInputs[i].tilt.y = -1.0f;
        mInputs[i].tilt.z = 0.0f;
    }

    mpCondition->Reset();
    mpCtrl->Reset();
    mpPosture->Reset();
    mpCamera->Reset();
    PSMTXIdentity(mMtx);
    PSMTXIdentity(mInvMtx);

    mActionMgr.Reset(EAction_1);
    mStateMgr.Reset(static_cast<EMode>(0));
    unk94.Reset(EBlend_0);
    unk70 = 1;

    unkE4->Reset();
    for (int i = 0; i < 2; i++) {
        mpArms[i]->Reset();
    }
    unkE0->Reset();
    for (int i = 0; i < 2; i++) {
        mpLegs[i]->Reset();
    }

    SetPosition(&RPUtlDohMath::MTX34_IDENT);

    unk3D8 = 0;
    unk110 = 0.0f;
    unk114 = 0.0f;
    mpEffect->Reset();
    Restart();

    mPunchNo = 0;
    mGuardParam = sGuardParam;
    unk3E2 = 0;
    unk3E3 = 10;
    unk3C4 = 0.0f;
}

void RPBoxBoxer::ResetLate() {
    mpCtrl->Reset();
    mpGlove->Reset();
}

void RPBoxBoxer::Restart() {
    mpCtrl->Restart();
    mpCondition->Recover();
    mpStamina->Reset();
    mpWeave->Reset();
    unkC8->Reset();
    mpBlendMgr->Reset();
    mpAvoid->Reset();
    mpCombination->LoadResource();

    CalcCollision2();

    unk3E0 = 0;
    unk118 = 0.0f;
    unk1AC = RPUtlDohMath::VEC3_ZERO;
    unk1B8 = 0.0f;
    mpHitBy = NULL;
    unk108 = unk10C = 0.0f;
    unk3CC = 0.0f;
    unk3D0 = 0.0f;
    unk3D4 = 0;
    unk3DC = 0.0f;
    PSMTXIdentity(unk17C);
}

void RPBoxBoxer::CalcCollision2() {
    for (int i = 0; i < 2; i++) {
        mpArms[i]->ClearHit();
    }
    for (int i = 0; i < 2; i++) {
        mpLegs[i]->ClearHit();
    }
    unkE4->ClearHit();
    unkE0->ClearHit();
}

//! Center of the collider of the head
static const Vec sHeadPos = {0.0f, 0.0f, -2.0f};

void RPBoxBoxer::CalcCollision() {
    mpAvoid->mEnable = IsAction(5);

    if (mpOpponent != NULL) {
        nw4r::math::VEC3 pos;
        PSMTXMultVec(unkE0->mMtx, &sHeadPos, pos);
        mpAvoid->Calc(&pos, &mMtx, &mInvMtx, mpOpponent->IsAction(14));
        unk3E2 |= mpAvoid->IsStart();
    }

    CalcBlend();
    mpPosture->CalcRigid();

    for (int i = 0; i < 2; i++) {
        mpArms[i]->CalcSpring();
    }
    unkE4->CalcSpring();
    unkE0->CalcSpring();
    for (int i = 0; i < 2; i++) {
        mpLegs[i]->CalcSpring();
    }

    for (int i = 0; i < 2; i++) {
        mpArms[i]->CalcPose();
    }
    unkE4->CalcPose();
    unkE0->CalcPose();
    for (int i = 0; i < 2; i++) {
        mpLegs[i]->CalcPose();
    }
}

void RPBoxBoxer::ApplyCollision() {
    for (int i = 0; i < 2; i++) {
        mpArms[i]->ApplyCollision();
    }
    for (int i = 0; i < 2; i++) {
        mpLegs[i]->ApplyCollision();
    }
    unkE0->ApplyCollision();
    unkE4->ApplyCollision();
}

/******************************************************************************
 *
 * RPBoxBodyPart
 *
 ******************************************************************************/

RPBoxBodyPart::RPBoxBodyPart(RPBoxBoxer* pBoxer)
    : mpBoxer(pBoxer), unk140(NULL) {}

void RPBoxBodyPart::LoadResource() {}

void RPBoxBodyPart::Reset() {
    mComplementer.Reset();
    PSMTXIdentity(mMtx);
    unk4C = 0.0f;

    mShakeMgr.Reset(EShake_None);
    mBlendMgr.Reset(EBlend_Out);

    mHitFlags = 0;
    mFlags = 0;
    unk48 = unk50 = mShake = 0.0f;
    unk54 = 1.0f;
    unkFC = RPUtlDohMath::VEC3_ZERO;
    unk5C = 8;
}

void RPBoxBodyPart::VF_0x14() {}

void RPBoxBodyPart::Calc() {
    mShakeMgr.Calc(RP_DEBUG_STUB_7::GetFrameStep());

    f32 frame = mShakeMgr.GetFrame();

    switch (mShakeMgr.GetState()) {
    case EShake_None: {
        break;
    }

    case EShake_Start: {
        // The original rounds the ratio, so it seems to be a double
        f64 ratio = RPBoxGetRatio(frame, 0.0f, 10.0f);
        f32 t = ratio;
        f32 square = t * t;
        mShake = 1.0f - t * (t * square);
        if (mShake <= 0.0f) {
            mShake = 0.0f;
            mShakeMgr.ChangeState(EShake_End);
        }
        break;
    }

    case EShake_End: {
        mShakeMgr.ChangeState(EShake_None);
        break;
    }
    }
}

void RPBoxBodyPart::VF_0x1C() {
    unk13C = 0;
    mFlags &= ~(EFlag_Hit | EFlag_3);
    mFlags &= ~EFlag_5;
}

void RPBoxBodyPart::CalcPose() {
    mFlags &= ~(EFlag_0 | EFlag_1);
    mFlags |= EFlag_1;
    mBlendMgr.Calc();

    f32 frame = mBlendMgr.GetFrame();
    switch (mBlendMgr.GetState()) {
    case EBlend_Out: {
        unk4C -= unk48 * RP_DEBUG_STUB_7::GetStep();
        if (unk4C <= 0.0f) {
            unk4C = 0.0f;
        }
        unk50 = -(unk4C - 2.0f) * unk4C;
        break;
    }

    case EBlend_In: {
        unk4C += unk48 * RP_DEBUG_STUB_7::GetStep();
        if (unk4C >= 1.0f) {
            unk4C = 1.0f;
        }
        unk50 = unk4C * unk4C;
        break;
    }
    }
}

void RPBoxBodyPart::Move(const nw4r::math::MTX34* pTarget, f32 linRate,
                         f32 angRate) {
    Integrate(linRate, angRate);
    Follow(pTarget);
}

void RPBoxBodyPart::CalcMtx() {
    nw4r::math::VEC3 offset;
    nw4r::math::VEC3TransformNormal(&offset, &mMtx, &unk140->mCenterOffset);

    mMtx._03 = offset.x + unk140->mPos.x;
    mMtx._13 = offset.y + unk140->mPos.y;
    mMtx._23 = offset.z + unk140->mPos.z;
}

void RPBoxBodyPart::ClearHit() {
    mHitFlags = 0;
}

void RPBoxBodyPart::SetHitFlag(u32 flag) {
    mHitFlags |= flag;
    unk13C |= flag;
}

void RPBoxBodyPart::Integrate(f32 linRate, f32 angRate) {
    f32 rate = 1.0f;

    unk140->mVel.x *= linRate;
    unk140->mVel.y *= linRate;
    unk140->mVel.z *= linRate;
    unk140->mAngMomentum.x *= angRate;
    unk140->mAngMomentum.y *= angRate;
    unk140->mAngMomentum.z *= angRate;
    unk140->integrateImpulse(rate * RP_DEBUG_STUB_7::GetStep());
}

// NOTE: The rotation of the center uses one more saved register in the original.
void RPBoxBodyPart::Follow(const nw4r::math::MTX34* pTarget) {
    PSMTXCopy(*pTarget, mComplementer.mFrom);
    mComplementer.Calc();

    const nw4r::math::MTX34& rMtx = mComplementer.mMtx;
    nw4r::math::VEC3 pos;
    nw4r::math::VEC3 offset;
    nw4r::math::VEC3TransformNormal(&offset, &rMtx, &unk140->mCenterOffset);

    pos.x = rMtx._03 - offset.x;
    pos.y = rMtx._13 - offset.y;
    pos.z = rMtx._23 - offset.z;
    nw4r::math::QUAT quat;
    C_QUATMtx(quat, rMtx);

    if (0.0f == unk50) {
        unk140->mPos = pos;
        unk140->mVel = unk140->mAngMomentum = RPUtlDohMath::VEC3_ZERO;
        unk140->mRot = quat;
        PSMTXCopy(rMtx, mMtx);
    } else {
        C_QUATSlerp(quat, unk140->mRot, quat, unk50);
        PSMTXQuat(mMtx, quat);
        RPBoxVec3Lerp(&pos, unk50, pos, unk140->mPos);

        nw4r::math::VEC3 center;
        RotateVec(&center, quat, unk140->mCenterOffset);
        mMtx._03 = pos.x + center.x;
        mMtx._13 = pos.y + center.y;
        mMtx._23 = pos.z + center.z;

        unk140->mRot = quat;
        unk140->mPos = pos;
    }
}

void RPBoxBodyPart::Push(const nw4r::math::VEC3& rNormal, f32 restitution,
                         f32 friction, f32 depth) {
    unk140->collideVelocity(rNormal, restitution, friction, depth);
}

void RPBoxBodyPart::BlendIn(int level, f32 speed) {
    if (level <= unk5C) {
        unk5C = level;
    }
    unk48 = speed;
    mBlendMgr.ChangeState(EBlend_In);
}

void RPBoxBodyPart::BlendOut(int level, BOOL force, f32 speed) {
    if (unk5C == level || force) {
        mBlendMgr.ChangeState(EBlend_Out);
        unk5C = LEVEL_NONE;
        unk48 = speed;
    }
}

BOOL RPBoxBodyPart::IsState(int state) {
    switch (state) {
    case 0: {
        return (mFlags & EFlag_Hit) != 0;
    }

    default: {
        return FALSE;
    }
    }
}

/******************************************************************************
 *
 * RPBoxArm
 *
 ******************************************************************************/

/**
 * @brief Collider of an arm
 */
class RPBoxArmCollider : public RPUtlCollider {
public:
    RPBoxArmCollider(RPBoxArm* pArm) : mpArm(pArm) {}
    // Implicit destructor, at 0x8

    virtual void VF_0xC();
    virtual void OnHit(RPUtlCollider* pOther, RPUtlColliderHit* pHit,
                       f32 step);

private:
    RPBoxArm* mpArm; // at 0x60
    f32 mSpeed;      // at 0x64
};

RPBoxArm::RPBoxArm(RPBoxBoxer* pBoxer, int side)
    : RPBoxBodyPart(pBoxer), mSide(side), mPunch(side != 0), mpBlendLoop(NULL),
      mpBlendArm(NULL) {
    mpPosHistory = new RPUtlRingBuffer<nw4r::math::VEC3>(20);
    mpTiltHistory = new RPUtlRingBuffer<nw4r::math::VEC3>(20);
}

void RPBoxArm::LoadResource() {
    unk140 = new RPUtlRigid();
    unk140->init();

    mpCollider = new RPBoxArmCollider(this);
    mpCollider->VF_0xC();

    mpBlendLoop = new RPBoxMtxBlendLoop();
    mpBlendLoop->LoadResource();

    if (mpBoxer->GetNo() == 2) {
        mpBlendArm = new RPBoxMtxBlendArm();
        mpBlendArm->LoadResource();
    }

    mpSpring = new RPBoxSpring(unk140, mpBoxer->unkE4->unk140);
}

void RPBoxArm::Reset() {
    VF_0x14();
}

void RPBoxArm::VF_0x14() {
    RPBoxBoxer* pBoxer = mpBoxer;

    RPBoxBodyPart::Reset();

    unk140->init();
    unk140->setMass(pBoxer->mArmParam.mass);
    unk140->setBoxInertia(pBoxer->mArmParam.size.x, pBoxer->mArmParam.size.y,
                          pBoxer->mArmParam.size.z, 1.0f);

    mTilt = mSmoothTilt = mAngle = unk45C = RPUtlDohMath::VEC3_ZERO;
    mShoulderPos = RPUtlDohMath::VEC3_ZERO;
    mTargets[0] = RPUtlDohMath::VEC3_ZERO;
    mTargets[1] = RPUtlDohMath::VEC3_ZERO;
    mTargets[2] = RPUtlDohMath::VEC3_ZERO;
    PSMTXIdentity(mMtx);

    mActionMgr.Reset(EAction_Guard);
    mTiltMgr.Reset(ETilt_Free);
    unk514.Reset(static_cast<EUnk514>(0));
    unk534 = 0.0f;
    mFixedRatio = 0.0f;
    mFixedTilt = RPUtlDohMath::VEC3_ZERO;

    mPunch.Reset();

    unk474 = RPUtlDohMath::AXIS_ZP;
    unk480 = RPUtlDohMath::VEC3_ZERO;
    unk4A4 = RPUtlDohMath::VEC3_ZERO;

    mpSpring->SetOffset(0, nw4r::math::VEC3(0.0f, 0.0f,
                                            -1.0f - pBoxer->unk334));
    mpSpring->Reset();

    mElbowDir = RPUtlDohMath::AXIS_XP;
    mElbowPos = RPUtlDohMath::VEC3_ZERO;

    mpBlendLoop->Reset();
    if (mpBlendArm != NULL) {
        mpBlendArm->Reset();
    }

    mFlags2 = 0;
    mPosRate = mRotRate = 1.0f;
    mLowerMtx.Reset();
    mUpperMtx.Reset();
    mTouchSide = 0;
    mTouchRight = 0.0f;

    mpPosHistory->clear();
    mpTiltHistory->clear();

    mPunchNo = -1;
    unk2AC = 1.5f;
    unk2A0 = mGuardPose.pos = mLocalPose.pos = mStartPose.pos =
        mTargetPose.pos = mPose.pos = RPUtlDohMath::VEC3_ZERO;
    PSMTXIdentity(mGuardPose.mtx);
    PSMTXIdentity(mLocalPose.mtx);
    PSMTXIdentity(mStartPose.mtx);
    PSMTXIdentity(mTargetPose.mtx);
    PSMTXIdentity(mPose.mtx);

    mPosRatio = mRotRatio = mPunchRatio = unk164 = 0.0f;
    mPunchMgr.Reset(EPunch_Guard);
}

/**
 * @brief Keeps a value between -1 and 1
 */
inline void ClampUnit(f32* pValue) {
    if (*pValue < -1.0f) {
        *pValue = -1.0f;
    } else if (*pValue > 1.0f) {
        *pValue = 1.0f;
    }
}

// NOTE: Close, but not matching. What is left are registers (isFree and what
// follows it), how the side of the main hand is tested, and two reloads of
// mFlags2 and unk3CC.
void RPBoxArm::Calc() {
    RPBoxWeave* pWeave;
    RPBoxBoxer* pBoxer = mpBoxer;
    RPBoxArmInput input = pBoxer->mInputs[mSide];

    RPBoxBodyPart::Calc();

    switch (mpBoxer->unk70) {
    case 2: {
        input.flags = 0;
        break;
    }

    case 4: {
        input.flags = 0;
        input.tilt.x = input.tilt.y = input.tilt.z = 0.0f;
        break;
    }

    case 0:
    case 1:
    case 3: {
        break;
    }
    }

    mFlags2 &= ~(EFlag2_18 | EFlag2_19 | EFlag2_20 | EFlag2_21);

    pWeave = mpBoxer->mpWeave;
    mpTiltHistory->get(8);

    mFlags2 |= EFlag2_20;
    if (mSmoothTilt.y <= pBoxer->unk2E4.y &&
        -gRPBoxSideSigns[mSide] * mSmoothTilt.x >= pBoxer->unk2E4.x) {
        mFlags2 |= EFlag2_19 | EFlag2_21;
        mFlags2 &= ~EFlag2_20;
    }

    switch (mpBoxer->mActionMgr.GetState()) {
    case 4: {
        if (0.0f == mpBoxer->mActionMgr.GetFrame()) {
            mPunchMgr.Reset(EPunch_Guard);
            mPunch.Cancel();
        }
        break;
    }

    case 10: {
        if (mActionMgr.GetState() != EAction_8 &&
            mActionMgr.GetState() != EAction_9) {
            mActionMgr.ChangeState(EAction_9);
            mPunchMgr.ChangeState(EPunch_14);
        }
        break;
    }

    case 2: {
        break;
    }
    }

    mTiltMgr.Calc(RP_DEBUG_STUB_7::GetFrameStep());
    f32 frame = mTiltMgr.GetFrame();

    switch (mTiltMgr.GetState()) {
    case ETilt_Free: {
        if (0.0f == frame) {
            mFixedRatio = 0.0f;
            mFixedTilt = RPUtlDohMath::VEC3_ZERO;
        }
        mPosRate = mRotRate = 1.0f;
        break;
    }

    case ETilt_1: {
        if (0.0f == frame) {
            mFixedRatio = 1.0f;
            mFixedTilt.x = gRPBoxSideSigns[mSide];
            mFixedTilt.y = 0.0f;
            mFixedTilt.z = 0.0f;
        }
        break;
    }

    case ETilt_2: {
        if (0.0f == frame) {
            mFixedRatio = 1.0f;
            mFixedTilt.x = gRPBoxSideSigns[mSide];
            mFixedTilt.y = 0.0f;
            mFixedTilt.z = 0.0f;
        }
        mPosRate = mRotRate = 1.0f;
        if (mpBoxer->mActionMgr.GetState() != 2) {
            mTiltMgr.ChangeState(ETilt_Free);
        }
        break;
    }
    }

    if (mPunchMgr.GetState() == EPunch_8) {
        mRotRate = pBoxer->unk378;
        mPosRate = pBoxer->unk37C;
    } else if (mPunchMgr.GetState() == EPunch_7) {
    } else if (mPunchMgr.GetState() == EPunch_13) {
        mRotRate = pBoxer->unk3B0;
        mPosRate = pBoxer->unk3B4;
    } else if (mActionMgr.GetState() == EAction_Punch) {
        mPosRate = pBoxer->unk240;
    }

    CalcTargets(mTargets);

    if (input.flags & RPBoxArmInput::EFlag_Punch) {
        if (IsState(EIs_CanPunch)) {
            int kind;
            BOOL isFree = TRUE;
            if (mpBoxer->unk70 != 1 &&
                mPunch.mStateMgr.GetState() == RPBoxPunch::EState_Wait) {
                isFree = FALSE;
            }

            if (isFree) {
                kind = 5;
            } else if (input.flags & RPBoxArmInput::EFlag_CloseA) {
                kind = 4;
                if (mFlags2 & EFlag2_19) {
                    kind = 3;
                }
            } else if (input.flags & RPBoxArmInput::EFlag_CloseB) {
                if (mFlags2 & EFlag2_20) {
                    kind = 4;
                } else {
                    kind = 3;
                }
            } else {
                kind = 1;
                if (mFlags2 & EFlag2_21) {
                    kind = 2;
                }
            }

            f32 one = 1.0f;
            u16 combo = mpBoxer->mpCombination->GetCount();
            f32 ratio = mpBoxer->mpCombination->GetTimeRatio();
            if (combo != 0 && mSide == mpBoxer->mpCombination->GetSide()) {
                combo = 0;
                ratio = 0.0f;
            }

            if (!isFree) {
                RPBoxVec3Lerp(&mTargetPose.pos, ratio, mTargets[0],
                              mTargets[1]);
            } else {
                mTargetPose.pos = mTargets[2];
            }

            mPunch.Start(kind, &mSmoothTilt, &mGuardPos, &mTargetPose,
                         &mpBoxer->mMtx, mSide == mpBoxer->GetMainSide(),
                         combo, input.power, one, mpBoxer->unk108);
            mActionMgr.ChangeState(EAction_Punch);
            mpBoxer->mpStamina->Consume(RPBoxStamina::EAction_0,
                                        mPunch.GetPower());
        } else if (mActionMgr.GetState() == EAction_Punch) {
            mpBoxer->mpStamina->Consume(RPBoxStamina::EAction_1,
                                        mPunch.GetPower());
        }
    }

    if (input.flags & RPBoxArmInput::EFlag_Special) {
        if (mActionMgr.GetState() == EAction_9) {
            mActionMgr.ChangeState(EAction_8);
        }
    }

    if (IsState(EIs_7) && mActionMgr.GetState() == EAction_Guard) {
        mActionMgr.ChangeState(EAction_5);
    }

    nw4r::math::VEC3 tilt(input.tilt.x, input.tilt.z, input.tilt.z);
    tilt.x = RPBoxLerp(mFixedRatio, tilt.x, mFixedTilt.x);
    tilt.y = RPBoxLerp(mFixedRatio, tilt.y, mFixedTilt.y);
    tilt.z = RPBoxLerp(mFixedRatio, tilt.z, mFixedTilt.z);

    f32 rate = input.flags & RPBoxArmInput::EFlag_8 ? 1.0f : 0.0f;
    if (mpBoxer->unk3CC != 0.0f) {
        rate = 0.0f;
    }
    mpBoxer->mpWeave->SetTilt(mSide, &tilt, &input.tilt, rate);

    mTilt = tilt;
    mTilt.y = RPBoxLerp(RPBoxGetRatio(tilt.y, -0.8f, 1.0f), -1.0f, 1.0f);
    mAngle = mTilt;
    ClampUnit(&mTilt.x);
    ClampUnit(&mTilt.z);
    ClampUnit(&mAngle.x);
    ClampUnit(&mAngle.y);
    ClampUnit(&mAngle.z);

    if (IsFlag2(EFlag2_2)) {
        mActionMgr.ChangeState(EAction_7);
        mFlags2 &= ~EFlag2_2;
    }
    mFlags2 &= ~EFlag2_4;

    nw4r::math::VEC3 shoulder = mpBoxer->mGuardParam.shoulder;
    mShoulderPos = shoulder;
    mShoulderPos.x = gRPBoxSideSigns[mSide] * shoulder.x +
                     pWeave->unk44.z * pBoxer->unk264.z;
    mShoulderPos.z += pWeave->unk44.x * pBoxer->unk264.x +
                      pWeave->unk44.y * pBoxer->unk264.y;

    RPBoxPosture* pPosture = mpBoxer->mpPosture;
    nw4r::math::VEC3Add(&mShoulderPos, &mShoulderPos, &pPosture->unk20C);
    PSMTXMultVec(pPosture->unk34, mShoulderPos, mShoulderPos);

    RPBoxPose pose;
    CalcGuardPose(&pose);
    RPBoxLerpPose(&mLocalPose, &mLocalPose, &pose,
                  mPosRate * (pBoxer->unk208 * RP_DEBUG_STUB_7::GetFrameStep()),
                  mRotRate *
                      (pBoxer->unk20C * RP_DEBUG_STUB_7::GetFrameStep()));

    nw4r::math::MTX34Mult(&mGuardPose.mtx, &mpBoxer->mpPosture->unk34,
                          &mLocalPose.mtx);
    nw4r::math::VEC3Add(&mGuardPose.pos, &mShoulderPos, &mLocalPose.pos);

    RPBoxVec3Lerp(&mSmoothTilt, pBoxer->unk210, mSmoothTilt, mTilt);
    CalcGuardPos(&mGuardPos, &mSmoothTilt);
    nw4r::math::VEC3Add(&mGuardPos, &mShoulderPos, &mGuardPos);
}

void RPBoxArm::VF_0x1C() {
    RPBoxBoxer* pBoxer = mpBoxer;
    f32 ratio = 0.0f;

    unk13C = 0;
    mFlags &= ~(EFlag_Hit | EFlag_3);
    mFlags &= ~EFlag_5;
    mActionMgr.Calc(RP_DEBUG_STUB_7::GetFrameStep());

    f32 frame = mActionMgr.GetFrame();

    switch (mActionMgr.GetState()) {
    case 0: {
        break;
    }

    case EAction_Guard: {
        if (0.0f == frame) {
            mpBoxer->unkE4->unk414.ChangeState(
                static_cast<RPBoxBody::EState>(0));
        }

        mFlags2 |= EFlag2_14 | EFlag2_4;
        mFlags2 &= ~(EFlag2_15 | EFlag2_16);

        if (mpBoxer->mpStamina->IsTired()) {
            mActionMgr.ChangeState(EAction_Tired);
        }
        break;
    }

    case EAction_Punch: {
        if (0.0f == frame) {
            mpBoxer->unkE4->unk414.ChangeState(
                static_cast<RPBoxBody::EState>(1));
            unk164 = 0.0f;
            mPunchNo = mpBoxer->mPunchNo;

            RPBoxBoxer* pOwner = mpBoxer;
            const RPBoxDirector::Actions& rActions =
                RPBoxScene::GetInstance()->GetDirector()->GetActions();
            if (rActions.action2 & 1 << pOwner->unk18) {
                if (pOwner->mpOpponent->IsAction(39)) {
                    RPBoxBoxer* pOpponent = mpBoxer->mpOpponent;
                    f32 power = pOpponent->GetHitArm()->mPunch.GetPower();
                    mPunch.mFlags |=
                        RPBoxPunch::EFlag_7 | RPBoxPunch::EFlag_3;
                    mPunch.unkE0 = power;
                }
            }
        }

        if (mPunchMgr.GetState() == EPunch_Go) {
            if (mPunch.mFlags & RPBoxPunch::EFlag_7) {
                mTargetPose.pos = mTargets[1];
            }
            mPunch.CalcTarget(&mTargetPose.mtx);
        }
        break;
    }

    case EAction_Tired: {
        if (0.0f == frame) {
            mPunchMgr.ChangeState(EPunch_9);
        }
        if (mpBoxer->mpStamina->GetState() == RPBoxStamina::EState_Normal) {
            mPunchMgr.ChangeState(EPunch_10);
        }
        break;
    }

    case EAction_5: {
        if (!IsState(EIs_7)) {
            mActionMgr.ChangeState(EAction_Guard);
        } else if (GetOther()->GetAction() == EAction_5) {
            mActionMgr.ChangeState(EAction_4);
        }

        if (mpBoxer->mpStamina->IsTired()) {
            mActionMgr.ChangeState(EAction_Tired);
        }
        break;
    }

    case EAction_4: {
        if (0.0f == frame) {
            mPunchRatio = 0.0f;
            mPunchMgr.ChangeState(EPunch_TiredIn);
        }
        ratio = mPunchRatio;
        break;
    }

    case EAction_6: {
        if (0.0f == frame) {
            mPunchMgr.ChangeState(EPunch_9);
        }
        break;
    }

    case EAction_7: {
        if (0.0f == frame) {
            mPunchRatio = 1.0f;
            mPunchMgr.ChangeState(EPunch_9);
            mTargetPose = mPose;
        }
        break;
    }

    case EAction_8: {
        if (0.0f == frame) {
            mPunchMgr.ChangeState(EPunch_12);
        }
        break;
    }

    case EAction_9: {
        break;
    }
    }

    mStartPose = mGuardPose;

    mpPosHistory->push(&mStartPose.pos);
    mpTiltHistory->push(&mTilt);

    mpBlendLoop->CalcLoop(this);
    nw4r::math::MTX34Mult(&mStartPose.mtx, &mStartPose.mtx,
                          &mpBlendLoop->GetMtx());

    if (mpBlendArm != NULL) {
        mpBlendArm->CalcArm(this);
        nw4r::math::MTX34Mult(&mStartPose.mtx, &mStartPose.mtx,
                              &mpBlendArm->GetMtx());
    }

    mFlags2 &= ~EFlag2_3;
    mFlags2 &= ~EFlag2_1;
    mFlags2 &= ~(EFlag2_5 | EFlag2_6 | EFlag2_7 | EFlag2_8);
    mFlags2 &= ~EFlag2_11;
    mFlags2 &= ~EFlag2_17;
    mFlags2 &= ~EFlag2_13;
    mFlags2 &= ~(EFlag2_23 | EFlag2_24 | EFlag2_25);

    unk2AC = RPBoxLerp(ratio, 1.0f, pBoxer->unk330);
}

void RPBoxArm::AddGravity(f32 accel) {
    BOOL isTired = FALSE;
    if (mpBoxer->IsAction(8) || IsState(EIs_Tired)) {
        isTired = TRUE;
    }

    f32 rate = isTired ? 1.0f : mpBoxer->mArmParam.gravity;
    unk140->mForce.y += rate * (accel * unk140->mMass);
}

void RPBoxArm::ClearHit() {
    mHitFlags = 0;
    mpCollider->ClearHit();
}

//! End of the spring on the body, for the right side (guess)
static const nw4r::math::_VEC3 sSpringOffset = {0.0f, 2.75f, 0.0f};

void RPBoxArm::CalcSpring() {
    nw4r::math::VEC3 offset(2.0f * gRPBoxSideSigns[mSide], sSpringOffset.y,
                            0.0f);
    PSMTXMultVec(mpBoxer->unkE4->unk1A8, offset, offset);
    mpSpring->SetOffset(1, offset);

    RPBoxBoxer* pBoxer = mpBoxer;
    f32 length = mBlendMgr.GetState() == EBlend_In ? pBoxer->unk218
                                                   : mpSpring->GetLength();
    mpSpring->SetRestLength(
        RPBoxLerp(pBoxer->unk238 * RP_DEBUG_STUB_7::GetStep(),
                  mpSpring->GetLength(), length));
    mpSpring->Calc(pBoxer->mArmParam.spring, pBoxer->mArmParam.damping,
                   pBoxer->mArmParam.spring, pBoxer->mArmParam.damping, 1.0f,
                   pBoxer->mArmParam.angRate);
}

/**
 * @brief Moves the arm down or up when the boxer is tired
 */
inline void RPBoxArm::CalcTiredRatio() {
    f32 step = RP_DEBUG_STUB_7::GetStep();
    RPBoxBoxer* pBoxer = mpBoxer;

    if (mPunchMgr.GetState() == EPunch_TiredIn) {
        mPunchRatio += pBoxer->unk310 * step;
    } else if (mPunchMgr.GetState() == EPunch_TiredOut) {
        mPunchRatio -= pBoxer->unk314 * step;
    }

    if (mPunchRatio < 0.0f) {
        mPunchRatio = 0.0f;
    } else if (mPunchRatio > 1.0f) {
        mPunchRatio = 1.0f;
    }

    mPosRatio = mPunchRatio;
    mRotRatio = mPunchRatio * mPunchRatio;
}

// NOTE: Only the way the other arm is read differs, in two places: the original
// adds the offset of mpArms before the index.
void RPBoxArm::CalcPose() {
    RPBoxBoxer* pBoxer = mpBoxer;
    mPunch.Calc();

    if (mPunch.mStateMgr.GetState() == RPBoxPunch::EState_Go &&
        mPunchMgr.GetState() == EPunch_Guard) {
        mPunchMgr.ChangeState(EPunch_Go);
    } else if (mPunch.mStateMgr.GetState() == RPBoxPunch::EState_Hit &&
               mPunchMgr.GetState() == EPunch_Go) {
        mPunchMgr.ChangeState(EPunch_Hit);
    }

    EPunch punch = mPunchMgr.GetState();
    if (punch == EPunch_Hit || punch == EPunch_Back) {
        RPBoxArm* pOther = mpBoxer->GetArm(mSide == 0);
        if (pOther->mPunchMgr.GetState() == EPunch_Go &&
            0.0f == pOther->mPunchMgr.GetFrame()) {
            mPunch.ClearHitStop();
        }
    }

    mPunchMgr.Calc(RP_DEBUG_STUB_7::GetFrameStep());
    f32 frame = mPunchMgr.GetFrame();

    switch (mPunchMgr.GetState()) {
    case EPunch_Guard: {
        if (0.0f == frame) {
            mPunchRatio = mPosRatio = mRotRatio = 0.0f;
            mActionMgr.ChangeState(EAction_Guard);
            mFlags2 &= ~EFlag2_22;
        }
        break;
    }

    case EPunch_Go: {
        mPunch.CalcRatio(&mPunchRatio, &mPosRatio, &mRotRatio, -1.0f);

        f32 ratio = mPunchRatio;
        f32 max = mPunch.mHitRatioMax;
        if (ratio >= max) {
            mPunchRatio = max;
            mPunch.mResult = RPBoxPunch::EResult_None;
            mPunch.mStateMgr.ChangeState(RPBoxPunch::EState_Hit);
            mFlags2 |= EFlag2_1;
        } else if (GetOther()->IsState(EIs_PunchStart) ||
                   (!RPBoxScene::GetInstance()->GetDirector()->IsFlag(1 << 1) &&
                    mpBoxer->mActionMgr.GetState() == 2) ||
                   mpBoxer->unk70 == 2) {
            mPunch.mResult = RPBoxPunch::EResult_None;
            mPunch.mStateMgr.ChangeState(RPBoxPunch::EState_Hit);
            mFlags2 |= EFlag2_22;
        }
        break;
    }

    case EPunch_Hit: {
        if (0.0f == frame) {
            mFlags2 &= ~EFlag2_14;
        }
        CalcPunchHit();
        if (mPunch.mStateMgr.GetState() == RPBoxPunch::EState_Back) {
            mPunchMgr.ChangeState(EPunch_Back);
        }
        break;
    }

    case EPunch_Back: {
        if (mPunch.mResult != RPBoxPunch::EResult_Ball) {
            mFlags2 |= EFlag2_14 | EFlag2_15;
        }

        if (mPunchMgr.GetStep() == 0) {
            mPunch.CalcRatio(&mPunchRatio, &mPosRatio, &mRotRatio, -1.0f);
            if (mPunchRatio <= 0.0f) {
                mPunchMgr.SetStep(1);
            }
        }

        if (mPunchMgr.GetStep() == 1) {
            RPBoxArm* pOther = mpBoxer->GetArm(mSide == 0);
            if (mPunchNo < pOther->mPunchNo ||
                (mPunchNo > pOther->mPunchNo &&
                 pOther->mActionMgr.GetState() == EAction_Guard)) {
                mPunchMgr.ChangeState(EPunch_Guard);
                mPunchRatio = 0.0f;
                mPunch.Cancel();
            }
        }
        break;
    }

    case EPunch_TiredIn: {
        CalcTiredRatio();
        if (mPunchRatio >= 1.0f) {
            mPunchRatio = 1.0f;
            mPunchMgr.ChangeState(EPunch_Tired);
        }
        break;
    }

    case EPunch_Tired: {
        break;
    }

    case EPunch_TiredOut: {
        CalcTiredRatio();
        if (mPunchRatio <= 0.0f) {
            mPunchRatio = 0.0f;
            mPunchMgr.ChangeState(EPunch_Guard);
        }
        break;
    }

    case EPunch_7:
    case EPunch_8: {
        if (0.0f == frame) {
            mpBoxer->mpCombination->Reset();
            mFlags2 |= EFlag2_23;
        } else if (frame >= pBoxer->unk374) {
            mPunchMgr.ChangeState(EPunch_Guard);
        }
        break;
    }

    case EPunch_9: {
        BlendIn(2, 1.0f);
        break;
    }

    case EPunch_10: {
        BlendOut(2, FALSE, 0.01f);
        mPunchMgr.ChangeState(EPunch_Guard);
        break;
    }

    case EPunch_13: {
        if (0.0f == frame) {
            mActionMgr.ChangeState(EAction_9);
        } else if (frame >= pBoxer->unk3AC) {
            mPunchMgr.ChangeState(EPunch_14);
        }
        break;
    }

    case EPunch_11:
    case EPunch_12:
    case EPunch_14: {
        break;
    }
    }

    nw4r::math::VEC3 last = mPose.pos;
    RPBoxLerpPose(&mPose, &mStartPose, &mTargetPose, mPosRatio, mRotRatio);
    nw4r::math::VEC3Add(&mPose.pos, &mPunch.mOffset, &mPose.pos);
    mPose.mtx._03 = mPose.pos.x;
    mPose.mtx._13 = mPose.pos.y;
    mPose.mtx._23 = mPose.pos.z;

    if (mPunchMgr.GetState() == EPunch_Go ||
        mPunchMgr.GetState() == EPunch_Back) {
        nw4r::math::VEC3 dir;
        nw4r::math::VEC3Sub(&dir, &mPose.pos, &last);
        f32 length = PSVECMag(dir);
        if (length > 0.0f) {
            nw4r::math::VEC3Scale(
                &dir, &dir,
                (mPunchMgr.GetState() != EPunch_Back ? 1.0f : -1.0f) / length);
            mPunch.mDir = dir;
        }
    }

    RPBoxBodyPart::CalcPose();

    // @bug Both rates start from the linear one of the normal speed
    Move(&mPose.mtx,
         RPBoxLerp(RP_DEBUG_STUB_7::GetFrameStep(), sSlowRates[0],
                   sRates[0]),
         RPBoxLerp(RP_DEBUG_STUB_7::GetFrameStep(), sSlowRates[0],
                   sRates[1]));
    SetColliderKind(0);

    RPBoxBoxer* pOwner = mpBoxer;
    nw4r::math::VEC3 z;
    nw4r::math::VEC3 x;
    GetAxis(&x, mMtx, 0);
    GetAxis(&z, mMtx, 2);

    f32 offsetX = pOwner->unk220.x * gRPBoxSideSigns[mSide];
    f32 offsetZ = pOwner->unk220.z;
    nw4r::math::VEC3 pos;
    pos.x = x.x * offsetX + unk140->mPos.x;
    pos.y = x.y * offsetX + unk140->mPos.y;
    pos.z = x.z * offsetX + unk140->mPos.z;
    pos.x += z.x * offsetZ;
    pos.y += z.y * offsetZ;
    pos.z += z.z * offsetZ;
    mpCollider->SetPos(pos);
}

void RPBoxArm::CalcPunchHit() {
    f32 frame = mPunchMgr.GetFrame();

    if (0.0f == frame) {
        switch (mPunch.mResult) {
        case RPBoxPunch::EResult_None: {
            mpBoxer->mpStamina->Consume(RPBoxStamina::EAction_2,
                                        mPunch.GetPower());
            break;
        }

        case RPBoxPunch::EResult_Glove: {
            if (mpBoxer->mpStamina->IsEmpty()) {
                mFlags2 |= EFlag2_13;
                mPunch.SetTired();
            }
            mpBoxer->mpStamina->Consume(RPBoxStamina::EAction_Punch,
                                        mPunch.GetPower());
            break;
        }

        case RPBoxPunch::EResult_Ball: {
            mpBoxer->mpStamina->Consume(RPBoxStamina::EAction_3,
                                        mPunch.GetPower());
            mFlags2 |= EFlag2_16;
            break;
        }

        case RPBoxPunch::EResult_Head:
        case RPBoxPunch::EResult_Body: {
            mpBoxer->mpStamina->Consume(RPBoxStamina::EAction_4,
                                        mPunch.GetPower());
            break;
        }

        case RPBoxPunch::EResult_Block:
        case RPBoxPunch::EResult_Cross:
        case RPBoxPunch::EResult_7:
        case RPBoxPunch::EResult_8:
        case RPBoxPunch::EResult_Sandbag:
        case RPBoxPunch::EResult_10: {
            break;
        }
        }

        if (mPunch.mResult == RPBoxPunch::EResult_Body ||
            mPunch.mResult == RPBoxPunch::EResult_Head ||
            mPunch.mResult == RPBoxPunch::EResult_Sandbag ||
            mPunch.mResult == RPBoxPunch::EResult_7) {
            mpBoxer->mpCombination->Add(mSide != 0);
        } else {
            mpBoxer->mpCombination->Reset();
        }
    }

    if (frame >= mPunch.GetHitFrame() &&
        mPunch.mResult != RPBoxPunch::EResult_Ball) {
        mFlags2 |= EFlag2_14 | EFlag2_15;
    }

    mPunch.CalcRatio(&mPunchRatio, &mPosRatio, &mRotRatio, -1.0f);
}

// NOTE: Only the order of the loads of sPushParam differs.
void RPBoxArm::ApplyCollision() {
    if (mpCollider->mState != RPUtlCollider::EState_Hit) {
        return;
    }

    nw4r::math::VEC3 push;
    mpCollider->GetPush(&push);
    unk140->collideVelocity(push, sPushParam[0], sPushParam[1],
                            1.0f);

    if (mPunchMgr.GetState() == EPunch_Hit &&
        mPunch.mResult != RPBoxPunch::EResult_None &&
        mPunch.mResult != RPBoxPunch::EResult_Ball) {
        nw4r::math::VEC3Add(&mTargetPose.pos, &push, &mTargetPose.pos);
    }
}

// NOTE: Only two registers of the first blend differ.
void RPBoxArm::CalcMtx() {
    RPBoxBoxer* pBoxer = mpBoxer;
    RPBoxBodyPart::CalcMtx();

    mFlags2 &= ~(EFlag2_7 | EFlag2_8 | EFlag2_9 | EFlag2_10);
    mPunch.ApplyHit();

    if (mPunch.mFlags & RPBoxPunch::EFlag_HitEnd) {
        mFlags2 |= EFlag2_9;
    }

    if (IsFlag2(EFlag2_5)) {
        if (mPunch.unk114 == 3) {
            mFlags2 |= EFlag2_10;
        }
        if (mPunch.unk114 == 4) {
            if (mPunch.mFlags & RPBoxPunch::EFlag_7) {
                mFlags2 |= EFlag2_8;
            } else {
                mFlags2 |= EFlag2_7;
            }
        }
    }

    nw4r::math::VEC3 diff;
    nw4r::math::VEC3Sub(&diff, &mStartPose.pos, &unk140->mPos);
    if (PSVECMag(diff) <= pBoxer->unk234) {
        mFlags2 |= EFlag2_12;
    } else {
        mFlags2 &= ~EFlag2_12;
    }

    mUpperMtx.mRatio = mLowerMtx.mRatio =
        RPBoxLerp(unk4C, GetBlendRatio(), 0.0f);

    const nw4r::math::MTX34& rBodyMtx = mpBoxer->unkE4->mMtx;
    nw4r::math::VEC3 elbow;
    nw4r::math::VEC3 bend;
    bend.x = rBodyMtx._01;
    bend.y = rBodyMtx._11;
    bend.z = rBodyMtx._21;
    bend.x *= -1.0f;
    bend.y *= -1.0f;
    bend.z *= -1.0f;

    RPUtlDohMath::GetMidPoint(&elbow, NULL, bend, mpSpring->GetPosition(1),
                              unk140->mPos, pBoxer->unk35C, pBoxer->unk360);

    nw4r::math::VEC3 lowerDir;
    nw4r::math::VEC3 upperDir;
    nw4r::math::VEC3Sub(&upperDir, &elbow, &mpSpring->GetPosition(1));
    PSVECNormalize(upperDir, upperDir);
    nw4r::math::VEC3Sub(&lowerDir, &unk140->mPos, &elbow);
    PSVECNormalize(lowerDir, lowerDir);

    nw4r::math::VEC3 side;
    side.x = mMtx._00;
    side.y = mMtx._10;
    side.z = mMtx._20;

    SetAxis(&mUpperMtx.mFrom, 0, &upperDir);
    SetAxis(&mUpperMtx.mFrom, 1, &side);
    SetAxis(&mUpperMtx.mFrom, 2, &RPUtlDohMath::AXIS_ZP);
    RPUtlDohMath::MTX34Normalize(&mUpperMtx.mFrom, &mUpperMtx.mFrom,
                                 RPUtlDohMath::AxisOrder_XY);
    mUpperMtx.mFrom._03 = mpSpring->GetPosition(1).x;
    mUpperMtx.mFrom._13 = mpSpring->GetPosition(1).y;
    mUpperMtx.mFrom._23 = mpSpring->GetPosition(1).z;
    mUpperMtx.Calc();

    SetAxis(&mLowerMtx.mFrom, 0, &lowerDir);
    SetAxis(&mLowerMtx.mFrom, 1, &side);
    SetAxis(&mLowerMtx.mFrom, 2, &RPUtlDohMath::AXIS_ZP);
    RPUtlDohMath::MTX34Normalize(&mLowerMtx.mFrom, &mLowerMtx.mFrom,
                                 RPUtlDohMath::AxisOrder_XY);
    mLowerMtx.mFrom._03 = elbow.x;
    mLowerMtx.mFrom._13 = elbow.y;
    mLowerMtx.mFrom._23 = elbow.z;
    mLowerMtx.Calc();

    nw4r::math::VEC3 back;
    back.x = mMtx._02;
    back.y = mMtx._12;
    back.z = mMtx._22;
    nw4r::math::VEC3 dir;
    nw4r::math::VEC3Sub(&dir, &elbow, &unk140->mPos);
    f32 length = PSVECMag(dir);

    if (length > 0.0f) {
        nw4r::math::VEC3Scale(&dir, &dir, 1.0f / length);
        back.x *= -1.0f;
        back.y *= -1.0f;
        back.z *= -1.0f;
        RPBoxVec3Lerp(&mElbowDir, pBoxer->unk338, back, dir);
        PSVECNormalize(mElbowDir, mElbowDir);

        f32 offset = pBoxer->unk334;
        mElbowPos.x = mElbowDir.x * offset + unk140->mPos.x;
        mElbowPos.y = mElbowDir.y * offset + unk140->mPos.y;
        mElbowPos.z = mElbowDir.z * offset + unk140->mPos.z;
    }
}

void RPBoxLerpPose(RPBoxPose* pOut, const RPBoxPose* pFrom,
                   const RPBoxPose* pTo, f32 posRatio, f32 rotRatio) {
    RPBoxVec3Lerp(&pOut->pos, posRatio, pFrom->pos, pTo->pos);

    nw4r::math::VEC3 axes[2];
    nw4r::math::VEC3 toAxes[2];
    GetAxis(&axes[0], pFrom->mtx, 1);
    GetAxis(&axes[1], pFrom->mtx, 2);
    GetAxis(&toAxes[0], pTo->mtx, 1);
    GetAxis(&toAxes[1], pTo->mtx, 2);

    RPBoxVec3Lerp(&axes[0], rotRatio, axes[0], toAxes[0]);
    PSVECNormalize(axes[0], axes[0]);
    RPBoxVec3Lerp(&axes[1], rotRatio, axes[1], toAxes[1]);
    PSVECNormalize(axes[1], axes[1]);

    SetAxis(&pOut->mtx, 1, &axes[0]);
    SetAxis(&pOut->mtx, 2, &axes[1]);
    RPUtlDohMath::MTX34Normalize(&pOut->mtx, &pOut->mtx,
                                 RPUtlDohMath::AxisOrder_ZY);

    pOut->mtx._03 = pOut->pos.x;
    pOut->mtx._13 = pOut->pos.y;
    pOut->mtx._23 = pOut->pos.z;
}

void RPBoxArm::SetHitFlag(u32 flag) {
    mHitFlags |= flag;
    unk13C |= flag;
}

// NOTE: Only the load of the vtable of pArm is one instruction too late.
void RPBoxArm::TouchArm(RPBoxArm* pArm) {
    u32 flag = 1 << 1;
    if (pArm->mSide == 0) {
        flag = 1 << 0;
    }

    if (pArm->IsState(EIs_Punch)) {
        if (mPunchMgr.GetState() == EPunch_Guard) {
            if (GetOther()->mPunchMgr.GetState() == EPunch_Guard &&
                mpBoxer->IsAction(34)) {
                mPunchMgr.ChangeState(EPunch_8);
            } else {
                mPunchMgr.ChangeState(EPunch_7);
            }
        } else if (mPunchMgr.GetState() == EPunch_12) {
            if (mFlags2 & EFlag2_24) {
                mPunchMgr.ChangeState(EPunch_13);
            }
        }
    }

    SetHitFlag(flag);
}

BOOL RPBoxArm::IsState(int state) {
    switch (state) {
    case EIs_PunchStart: {
        return mActionMgr.GetState() == EAction_Punch &&
               0.0f == mActionMgr.GetFrame();
    }

    case EIs_Punch: {
        return mPunchMgr.GetState() == EPunch_Go;
    }

    case EIs_Back: {
        return mPunchMgr.GetState() == EPunch_Back;
    }

    case EIs_CanPunch: {
        return mpBoxer->IsAction(31) &&
               mActionMgr.GetState() == EAction_Guard &&
               mPunchMgr.GetState() == EPunch_Guard && !mpBoxer->IsAction(1);
    }

    case EIs_CanGuardPunch: {
        return (mPunchMgr.GetState() == EPunch_Back ||
                mPunchMgr.GetState() == EPunch_Guard) &&
               mFlags2 & EFlag2_12;
    }

    case EIs_Tired: {
        return mPunchMgr.GetState() == EPunch_9;
    }

    case EIs_7: {
        return FALSE;
    }

    case EIs_9Start: {
        return mActionMgr.GetState() == EAction_9 &&
               0.0f == mActionMgr.GetFrame();
    }

    case EIs_14: {
        return mPunchMgr.GetState() == EPunch_14;
    }

    case EIs_12: {
        BOOL result = FALSE;
        if (mPunchMgr.IsStay(EPunch_12) && !(mFlags2 & EFlag2_24)) {
            result = TRUE;
        }
        return result;
    }

    default: {
        return RPBoxBodyPart::IsState(state);
    }
    }
}

BOOL RPBoxArm::IsCollide() {
    return mPunchMgr.GetState() != EPunch_Back;
}

f32 RPBoxArm::GetPunchFrame() const {
    if (mPunchMgr.GetState() == EPunch_Back) {
        return 2.0f + (1.0f - RPBoxLerp(mPunchRatio, 0.0f, mPunch.mHitRatio));
    }

    if (mPunch.unk108 > 0.0f) {
        f32 hitRatio = mPunch.mHitRatio;
        return hitRatio + RPBoxLerp(mPunch.unk108,
                                    mPunch.mHitRatioMax - hitRatio, 1.0f);
    }

    return mPunchRatio;
}

void RPBoxArm::Integrate(f32 linRate, f32 angRate) {
    f32 rate = 1.0f;

    unk140->mVel.x *= linRate;
    unk140->mVel.y *= linRate;
    unk140->mVel.z *= linRate;
    unk140->mAngMomentum.x *= angRate;
    unk140->mAngMomentum.y *= angRate;
    unk140->mAngMomentum.z *= angRate;
    unk140->integrateImpulse(rate * RP_DEBUG_STUB_7::GetStep());
}

void RPBoxArm::SetColliderKind(int kind) {
    switch (kind) {
    case 0: {
        f32 radius = 1.0f;
        int action = mActionMgr.GetState();
        if (action == EAction_8) {
            radius = 1.9f;
        } else if (action == EAction_Guard) {
            radius = (2.8f * Pow4(mpBoxer->unk10C) + 1.0f) * 0.5f;
        }
        mpCollider->SetRadius(radius);
        break;
    }

    case 1: {
        f32 radius =
            !(mpBoxer->mModeFlags & RPBoxBoxer::EFlag_7) ? 1.4f : 0.5f;
        int action = mActionMgr.GetState();
        if (action == EAction_8) {
            radius = 2.1f;
        }
        mpCollider->SetRadius(radius);
        break;
    }
    }
}

f32 RPBoxArm::GetBlendArmRatio() const {
    return mpBlendArm->GetRatio();
}

void RPBoxArmCollider::VF_0xC() {
    RPBoxColliderInfo* pInfo = new RPBoxColliderInfo;
    pInfo->kind = 0;
    pInfo->no = mpArm->mpBoxer->unk18;
    pInfo->side = 0;
    pInfo->part = mpArm->GetSide();
    pInfo->pOwner = mpArm;
    mpUserData = pInfo;
    mSpeed = 0.0f;
}

#include <Pack/RPSports/RPBoxScene/RPBoxArm.h>
#include <Pack/RPSports/RPBoxScene/RPBoxBlendMgr.h>
#include <Pack/RPSports/RPBoxScene/RPBoxBodyPart.h>
#include <Pack/RPSports/RPBoxScene/RPBoxBoxer.h>
#include <Pack/RPSports/RPBoxScene/RPBoxCombination.h>
#include <Pack/RPSports/RPBoxScene/RPBoxCurve.h>
#include <Pack/RPSports/RPBoxScene/RPBoxDirector.h>
#include <Pack/RPSports/RPBoxScene/RPBoxLeg.h>
#include <Pack/RPSports/RPBoxScene/RPBoxMtxBlendParts.h>
#include <Pack/RPSports/RPBoxScene/RPBoxPosture.h>
#include <Pack/RPSports/RPBoxScene/RPBoxPunchHit.h>
#include <Pack/RPSports/RPBoxScene/RPBoxSandbag.h>
#include <Pack/RPSports/RPBoxScene/RPBoxScene.h>
#include <Pack/RPSports/RPBoxScene/RPBoxSpring.h>
#include <Pack/RPSports/RPBoxScene/RPBoxStamina.h>
#include <Pack/RPSports/RPBoxScene/RPBoxUtl.h>
#include <Pack/RPSports/RPBoxScene/RPBoxWeave.h>
#include <Pack/RPUtility/RPUtlDohMath.h>
#include <Pack/RPUtility/RPUtlRandom.h>
#include <Pack/RPUtility/RPUtlRigidCollider.h>
#include <Pack/RPUtility/RP_DEBUG_STUB_7.h>

const s8 gRPBoxSideSigns[] = {1, -1};

inline RPBoxArm* RPBoxArm::GetOther() const {
    return mpBoxer->mpArms[mSide == 0];
}

/**
 * @brief Raises a value to the third power
 */
inline f32 Pow3(f32 x) {
    return x * (x * x);
}

inline f32 GetShake(f32 frame) {
    f32 ratio = RPBoxGetRatio(frame, 0.0f, 10.0f);
    return 1.0f - ratio * (ratio * ratio);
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
        f32 ratio = RPBoxGetRatio(frame, 0.0f, 10.0f);
        mShake = 1.0f - ratio * (ratio * ratio);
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
    unk140->setMass(pBoxer->unk244);
    unk140->setBoxInertia(pBoxer->unk248.x, pBoxer->unk248.y,
                          pBoxer->unk248.z, 1.0f);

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

    f32 rate = isTired ? 1.0f : mpBoxer->unk260;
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
    mpSpring->Calc(pBoxer->unk254, pBoxer->unk258, pBoxer->unk254,
                   pBoxer->unk258, 1.0f, pBoxer->unk25C);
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

//! How an arm reacts to the push of a collision
static const f32 sPushParam[] = {0.01f, 0.8f}; // restitution, friction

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

void RPBoxArm::SetHitFlag(u32 flag) {
    mHitFlags |= flag;
    unk13C |= flag;
}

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

/**
 * @brief Raises a value to the fourth power
 */
inline f32 Pow4(f32 x) {
    return x * (x * (x * x));
}

void RPBoxArm::SetColliderKind(int kind) {
    switch (kind) {
    case 0: {
        f32 radius = 1.0f;
        if (mActionMgr.GetState() == EAction_8) {
            radius = 1.9f;
        } else if (mActionMgr.GetState() == EAction_Guard) {
            radius = (2.8f * Pow4(mpBoxer->unk10C) + 1.0f) * 0.5f;
        }
        mpCollider->SetRadius(radius);
        break;
    }

    case 1: {
        f32 radius =
            !(mpBoxer->mModeFlags & RPBoxBoxer::EFlag_7) ? 1.4f : 0.5f;
        if (mActionMgr.GetState() == EAction_8) {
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

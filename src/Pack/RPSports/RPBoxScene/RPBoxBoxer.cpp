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

const s8 gRPBoxSideSigns[] = {-1, 1};

inline RPBoxArm* RPBoxArm::GetOther() const {
    return mpBoxer->mpArms[mSide == 0];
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

BOOL RPBoxArm::IsCollide() {
    return mPunchMgr.GetState() != EPunch_Back;
}

void RPBoxArm::SetHitFlag(u32 flag) {
    mHitFlags |= flag;
    unk13C |= flag;
}

void RPBoxArm::ClearHit() {
    mHitFlags = 0;
    mpCollider->ClearHit();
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

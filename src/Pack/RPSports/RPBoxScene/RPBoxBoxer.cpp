#include <Pack/RPSports/RPBoxScene/RPBoxBoxer.h>

#include <Pack/RPGraphics/RPGrpRenderer.h>
#include <Pack/RPSports/RPBoxScene/RPBoxArm.h>
#include <Pack/RPSports/RPBoxScene/RPBoxAvoid.h>
#include <Pack/RPSports/RPBoxScene/RPBoxBallManager.h>
#include <Pack/RPSports/RPBoxScene/RPBoxBlendMgr.h>
#include <Pack/RPSports/RPBoxScene/RPBoxBodyPart.h>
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
#include <Pack/RPSports/RPBoxScene/RPBoxReplay.h>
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

#include <egg/core.h>

#include <nw4r/ut.h>

//! How much of the velocity an arm keeps each frame: linear, angular (guess)
static const f32 sRates[] = {0.985f, 0.95f};
//! Same, for slow motion (guess)
static const f32 sSlowRates[] = {0.988f, 0.96f};
//! How an arm reacts to the push of a collision: restitution, friction
static const f32 sPushParam[] = {0.01f, 0.8f};

// NOTE: The order of these is the one of the original .rodata
//! End of the spring on the body, for the right side (guess)
static const nw4r::math::_VEC3 sSpringOffset = {0.0f, 2.75f, 0.0f};
//! Reaction to an arm: restitution, linear and angular friction, spin
static const f32 sArmHitParam[] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
//! Same, for the floor
static const f32 sFloorHitParam[] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
//! Center of the collider of the head
static const Vec sHeadPos = {0.0f, 0.0f, -2.0f};
//! Limits of the guard pose of a player
static const RPBoxGuardParam sGuardParam = {
    {3.0f, 3.0f, 3.5f},       {-5.4f, 0.0f, 0.0f},
    {1.5f, 3.0f, 0.0f},       {4.5f, 3.0f, 0.0f},
    {-0.95f, 0.21f, -0.407f}, {-0.5f, -0.03f, 0.12f},
    {-0.164f, -0.33f, 0.419f}};
//! Limits of the guard pose of the trainer with the mitts
static const RPBoxGuardParam sMittGuardParam = {
    {2.0f, 3.5f, 3.0f},      {0.0f, 0.0f, 0.0f},  {0.0f, 1.5f, 0.0f},
    {0.0f, 0.0f, 0.0f},      {-0.54f, 0.5f, -0.346f}, {-0.6f, 0.5f, 0.0f},
    {-0.54f, 0.5f, 0.127f}};
//! Another guard pose. The original has it too, and never uses it
static const RPBoxGuardParam sUnusedGuardParam = {
    {2.0f, 3.0f, 3.0f},       {-5.4f, 0.0f, 0.0f},
    {1.0f, 3.4f, 0.0f},       {3.5f, 3.0f, 0.0f},
    {-1.0f, 0.079f, -0.407f}, {-0.61f, 0.03f, 0.127f},
    {-0.103f, 0.066f, 0.261f}};
//! Distance to the side at the end of a punch that leans: of the arm on the
//! side that the boxer leans to, and of the other arm
// NOTE: The third value is not used, but the original has it.
static const f32 sLeanReach[] = {4.0f, 7.0f, 0.0f};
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

RPBoxBoxer::~RPBoxBoxer() {}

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
    mpGlove->Stub_802E58DC();
    mpBlendMgr = new RPBoxBlendMgr(this);
    mpEffect = new RPBoxEffect(this);
    mpCamera = new RPBoxCameraNormal(this);
}

void RPBoxBoxer::VF_0x10() {
    mpGlove->LoadResource();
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

/**
 * @brief Changes a rate per frame into the rate for this frame (guess)
 */
inline f32 GetStepRate(f32 rate) {
    f32 stepRate = rate * RP_DEBUG_STUB_7::GetFrameStep();
    return stepRate;
}

/**
 * @brief Moves a value towards a target (guess)
 */
inline void ApproachValue(f32* pValue, f32 target, f32 rate) {
    rate = GetStepRate(rate);
    *pValue = RPBoxLerp(rate, *pValue, target);
}

void RPBoxBoxer::VF_0x18() {
    if (RPBoxScene::GetInstance()->GetReplay()->IsPlay()) {
        return;
    }

    if (unk3E3 == 1) {
        int channel = mpCtrl->GetChannel();
        if (channel != -1) {
            EGG::CoreController* pCtrl =
                EGG::CoreControllerMgr::instance()->getNthController(channel);
            if (pCtrl->getReadLength() > 0 &&
                pCtrl->getCoreStatus(0)->getHold() & WPAD_BUTTON_1 &&
                RPBoxScene::GetInstance()->GetMain()->IsDefeatChampion(
                    static_cast<u8>(channel))) {
                mModeFlags |= EFlag_Champion;
            }
        }
    }
    if (unk3E3 != 0) {
        unk3E3--;
    }

    RPBoxPosition* pPosition =
        RPBoxScene::GetInstance()->GetObjManager()->GetPosition();
    if (pPosition->IsLastFlag(RPBoxPosition::EFlag_Set)) {
        SetPosition(pPosition->GetMtx(unk18));
    }

    mpCtrl->Calc();
    CalcMode();
    CalcAction();
    CalcGuardParam();

    if (mpArms[0]->mPunchNo > mpArms[1]->mPunchNo) {
        unk3D4 = 0;
    } else {
        unk3D4 = 1;
    }
    unk3CC = GetHitArm()->GetPunchFrame();
    unk3D0 = GetHitArm()->mPunch.unk108;

    if (0.0f == unk3CC) {
        unk3DC += RP_DEBUG_STUB_7::GetFrameStep();
    } else {
        unk3DC = 0.0f;
    }

    if (unk3CC > 0.0f && GetHitArm()->mPunch.mKind != 5) {
        unk118 = 0.0f;
    } else {
        unk118 =
            RPBoxLerp(0.05f * RP_DEBUG_STUB_7::GetFrameStep(), unk118, 1.0f);
    }

    if (IsAction(17)) {
        if (GetHitArm()->mPunch.GetResult() == RPBoxPunch::EResult_Head ||
            GetHitArm()->mPunch.GetResult() == RPBoxPunch::EResult_Body) {
            unk3C4 += 0.3f;
        }
    } else if (IsAction(18)) {
        unk3C4 -= 0.6f;
    } else if (IsAction(27)) {
        unk3C4 -= 0.2f;
    } else {
        ApproachValue(&unk3C4, 0.0f, 0.01f);
    }
    if (unk3C4 < -1.0f) {
        unk3C4 = -1.0f;
    } else if (unk3C4 > 1.0f) {
        unk3C4 = 1.0f;
    }

    unkC8->Calc(this);
    CalcMatrix(
        RPBoxScene::GetInstance()->GetObjManager()->GetPosition()->GetMtx(
            unk18));
    mpCombination->Calc();

    if (unkE4->IsState(0)) {
        unk1AC = unkE4->unkFC;
    } else if (unkE0->IsState(0)) {
        unk1AC = unkE0->unkFC;
    }

    for (int i = 0; i < 2; i++) {
        mpArms[i]->Calc();
    }

    RPBoxWeave::EMode mode = RPBoxWeave::EMode_Normal;
    switch (mActionMgr.GetState()) {
    case EAction_1: {
        // NOTE: A guess. The original tests for this and does nothing, so the
        // body is empty to give the same branch.
        if (0.0f == mActionMgr.GetFrame()) {
        }
        break;
    }

    case EAction_10: {
        mode = RPBoxWeave::EMode_3;
        break;
    }

    case EAction_Down: {
        mode = RPBoxWeave::EMode_2;
        break;
    }

    case EAction_6:
    case EAction_7:
    case EAction_8: {
        mode = RPBoxWeave::EMode_4;
        break;
    }
    }
    mpWeave->Calc(mode, unk118);

    for (int i = 0; i < 2; i++) {
        mpPosture->RaiseHeight(mpLegs[i]->mToe);
    }
    mpPosture->Calc();

    unkE4->Calc();
    unkE0->Calc();
    for (int i = 0; i < 2; i++) {
        mpLegs[i]->Calc();
    }

    mpHitBy = NULL;
    mpEffect->CalcRing();
}

// Set by RPBoxObjManager
extern f32 gRPBoxScale;

void RPBoxBoxer::VF_0x1C() {
    if (RPBoxScene::GetInstance()->GetReplay()->IsPlay()) {
        return;
    }

    mpBlendMgr->Calc();
    mpGlove->CalcMotion();

    unkE4->VF_0x1C();
    for (int i = 0; i < 2; i++) {
        if (mpArms[i]->mActionMgr.GetNextState() == RPBoxArm::EAction_Punch) {
            mPunchNo++;
            mpCombination->Clear(i);
        }
        mpArms[i]->VF_0x1C();
    }
    unkE0->VF_0x1C();
    for (int i = 0; i < 2; i++) {
        mpLegs[i]->VF_0x1C();
    }

    f32 accel = -gRPBoxScale;
    for (int i = 0; i < 2; i++) {
        mpArms[i]->AddGravity(accel);
    }
    for (int i = 0; i < 2; i++) {
        mpLegs[i]->AddGravity(accel);
    }
    unkE4->AddGravity(accel);
    unkE0->AddGravity(accel);

    unk3E2 = false;
}

/**
 * @brief Moves a point along a direction onto a plane
 */
inline void ProjectOnPlane(nw4r::math::VEC3* pVec,
                           const nw4r::math::VEC3& rNormal, f32 dist) {
    f32 dot = nw4r::math::VEC3Dot(&rNormal, pVec) - dist;
    pVec->x -= dot * rNormal.x;
    pVec->y -= dot * rNormal.y;
    pVec->z -= dot * rNormal.z;
}

/**
 * @brief Gets the closest point of a plane
 */
inline void ProjectOnPlane(nw4r::math::VEC3* pOut,
                           const nw4r::math::VEC3& rNormal, f32 dist,
                           const nw4r::math::VEC3& rVec) {
    f32 dot = nw4r::math::VEC3Dot(&rNormal, &rVec) - dist;
    pOut->x = rVec.x - dot * rNormal.x;
    pOut->y = rVec.y - dot * rNormal.y;
    pOut->z = rVec.z - dot * rNormal.z;
}

void RPBoxBoxer::VF_0x20() {
    if (RPBoxScene::GetInstance()->GetReplay()->IsPlay()) {
        return;
    }

    mpPosture->CalcMtx();
    unkE4->CalcMtx();
    for (int i = 0; i < 2; i++) {
        mpArms[i]->CalcMtx();
    }
    unkE0->CalcMtx();
    for (int i = 0; i < 2; i++) {
        mpLegs[i]->CalcMtx();
    }

    nw4r::math::VEC3 diff;
    nw4r::math::VEC3 axisZ;
    nw4r::math::VEC3 axisY;
    nw4r::math::VEC3Sub(&diff, &mpArms[0]->unk140->mPos,
                        &mpArms[1]->unk140->mPos);
    RPBoxMtxGetAxes(&mMtx, NULL, &axisY, &axisZ);
    ProjectOnPlane(&diff, axisZ, 0.0f);

    unk108 = 1.0f - RPBoxGetRatio(PSVECMag(diff), unk1DC, unk1E0);
    f32 height = nw4r::math::FAbs(nw4r::math::VEC3Dot(&axisY, &diff));
    unk10C = unk108 * (1.0f - RPBoxGetRatio(height, 0.5f, unk1DC));

    mpStamina->Calc(IsAction(32),
                    !(RPBoxScene::GetInstance()->GetDirector()->mStatus &
                      RPBoxDirector::EStatus_0));
    mpCamera->SetFollow(unkE4->unk410);
    mpCamera->Calc();
    mpGlove->Calc();
    mpEffect->Calc();
    mpCtrl->CalcRumble();

    if (mpBallManager != NULL && mNo == 2) {
        for (int i = 0; i < 2; i++) {
            mpBallManager->SetHandMtx(i, mpArms[i]->mMtx);
        }
        mpBallManager->mPlayerX = mpOpponent->mpWeave->mLean.x;
    }

    CalcLook();
}

void RPBoxBoxer::VF_0x24() {
    mpEffect->Exit();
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

void RPBoxBoxer::CollideBoxer(RPBoxBoxer* pBoxer, BOOL first) {
    RPUtlCollider* pHeadCollider;
    RPBoxHead* pHead = pBoxer->unkE0;

    for (int i = 0; i < 2; i++) {
        RPBoxArm* pArm = mpArms[i];
        if (!pArm->IsCollide()) {
            continue;
        }

        pArm->SetColliderKind(0);
        u32 flag = pArm->GetSideFlag();
        RPUtlCollider* pCollider = pArm->GetCollider();

        if (first) {
            for (int j = 0; j < 2; j++) {
                RPBoxArm* pOther = pBoxer->mpArms[j];
                if (pOther->IsCollide()) {
                    pOther->SetColliderKind(0);
                    if (RPUtlCollider::Collide(pCollider, pOther->mpCollider,
                                               0.5f) == 1) {
                        pArm->TouchArm(pOther);
                        pOther->TouchArm(pArm);
                    }
                }
            }
        }

        if (pBoxer->mpAvoid->mStateMgr.GetState() == RPBoxAvoid::EState_3 &&
            pArm->mPunch.mResult == 0) {
            if (RPUtlCollider::Collide(pCollider, pBoxer->mpAvoid->mpCollider,
                                       0.0f) == 1) {
                mpArms[i]->SetHitFlag(8);
            }
        }

        pHeadCollider = pHead->mpCollider;
        if (pArm->mPunch.mResult == 0) {
            pHead->SetColliderKind(2);
            if (RPUtlCollider::Collide(pCollider, pHeadCollider, 1.0f) == 1) {
                mpArms[i]->SetHitFlag(4);
                pHead->SetHitFlag(flag);
            }
        }
        pHead->SetColliderKind(0);
        RPUtlCollider::Collide(pHeadCollider, pCollider, 0.0f);

        if (pArm->mPunch.mResult == 0) {
            for (int j = 0; j < 2; j++) {
                if (RPUtlCollider::Collide(pCollider,
                                           pBoxer->unkE4->mpColliders[j],
                                           1.0f) == 1) {
                    mpArms[i]->SetHitFlag(0x10);
                    pBoxer->unkE4->SetHitFlag(flag);
                }
            }
        }
        pBoxer->unkE4->mpRigid->Collide(pCollider, 0.0f);
    }
}

void RPBoxBoxer::CollideField(RPBoxField* pField) {
    mpArms[1]->SetColliderKind(1);
    mpArms[0]->SetColliderKind(1);
    unkE0->SetColliderKind(0);
    pField->CollideBoxer(this);
}

void RPBoxBoxer::CollideSelf() {
    unkE0->SetColliderKind(0);
    RPUtlCollider* pHeadCollider = unkE0->mpCollider;
    mpArms[1]->SetColliderKind(1);
    mpArms[0]->SetColliderKind(1);

    if (mpAvoid->mStateMgr.GetState() == RPBoxAvoid::EState_Avoid &&
        RPUtlCollider::Collide(pHeadCollider, mpAvoid->mpCollider, 0.0f) !=
            1) {
        mpAvoid->mStateMgr.ChangeState(RPBoxAvoid::EState_3);
    }

    if (0.0f == unk3CC) {
        RPUtlCollider::Collide(mpArms[1]->mpCollider, mpArms[0]->mpCollider,
                               0.5f);
    }
    mpLegs[1]->mpRigid->Collide(mpLegs[0]->mpRigid, 0.5f);

    for (int i = 0; i < 2; i++) {
        RPUtlCollider* pCollider = mpArms[i]->mpCollider;
        unkE4->mpRigid->Collide(pCollider, 0.0f);
        RPUtlCollider::Collide(pHeadCollider, pCollider, 0.0f);
        for (int j = 0; j < 2; j++) {
            mpLegs[j]->mpRigid->Collide(pCollider, 0.0f);
        }
    }
    for (int i = 0; i < 2; i++) {
        unkE4->mpRigid->Collide(mpLegs[i]->mpRigid, 0.0f);
        mpLegs[i]->mpRigid->Collide(pHeadCollider, 1.0f);
    }

    unkE0->SetColliderKind(1);
    unkE4->mpRigid->Collide(unkE0->mpCollider, 0.0f);
}

f32 RPBoxBoxer::GetLegRatio() const {
    return mpLegs[0]->GetRatio() * mpLegs[1]->GetRatio();
}

void RPBoxBoxer::CalcMode() {
    mStateMgr.Calc(RP_DEBUG_STUB_7::GetFrameStep());

    f32 frame = mStateMgr.GetFrame();
    switch (mStateMgr.GetState()) {
    case EMode_1: {
        if (0.0f == frame) {
            mActionMgr.Reset(EAction_14);
        } else if (mpBlendMgr->IsEnd()) {
            mActionMgr.Reset(EAction_6);
            unk70 = 3;
        }
        break;
    }

    case EMode_2: {
        if (0.0f == frame) {
            mActionMgr.Reset(EAction_6);
            unk70 = 2;
            Restart();
        } else {
            u32 flags = RPBoxScene::GetInstance()
                            ->GetObjManager()
                            ->GetPosition()
                            ->GetLastFlags();
            if (flags & RPBoxPosition::EFlag_IntroStart) {
                mpBlendMgr->Start(RPBoxBlendMgr::EMotion_10);
            } else if (flags & RPBoxPosition::EFlag_IntroLate) {
                mpBlendMgr->Start(RPBoxBlendMgr::EMotion_12);
            }
        }
        break;
    }

    case EMode_3: {
        if (0.0f == frame) {
            unk70 = 1;
            mpBlendMgr->Start(RPBoxBlendMgr::EMotion_12);
            mActionMgr.ChangeState(EAction_1);
        }
        break;
    }

    case EMode_4:
    case EMode_5: {
        if (0.0f == frame) {
            if (mStateMgr.GetState() == EMode_4) {
                mpBlendMgr->Start(RPBoxBlendMgr::EMotion_12);
                mActionMgr.ChangeState(EAction_1);
                unk70 = 0;
            } else if (mActionMgr.GetState() == EAction_Down) {
                unk70 = 2;
            } else {
                unk70 = 1;
            }
        }
        mpCondition->Calc(RPBoxScene::GetInstance()->GetMain()->mDownFrame);
        break;
    }

    case EMode_6: {
        if (0.0f == frame) {
            unk70 = 1;
        }
        break;
    }

    case EMode_7: {
        if (0.0f == frame) {
            unk70 = 2;
            mActionMgr.Reset(EAction_9);
            mpBlendMgr->Start(RPBoxBlendMgr::EMotion_12);
        }
        break;
    }

    case EMode_Win:
    case EMode_Lose: {
        if (0.0f == frame) {
            if (mStateMgr.GetPrevState() == EMode_7) {
                mpBlendMgr->Start(RPBoxBlendMgr::EMotion_13);
            } else {
                mActionMgr.Reset(EAction_14);
            }
            unk70 = 3;
        } else if (mpBlendMgr->IsEnd()) {
            mActionMgr.ChangeState(EAction_6);
            mpBlendMgr->Start(RPBoxBlendMgr::EMotion_13);
        }
        break;
    }

    case EMode_Mitt: {
        if (0.0f == frame) {
            unk70 = 5;
            mActionMgr.ChangeState(EAction_10);
            mpBlendMgr->Start(RPBoxBlendMgr::EMotion_12);
        }
        break;
    }

    case EMode_Ball:
    case EMode_Sandbag: {
        if (0.0f == frame) {
            unk70 = 2;
            mActionMgr.Reset(mStateMgr.GetState() == EMode_Ball ? EAction_11
                                                                : EAction_12);
        }
        break;
    }

    case EMode_TrainingEnd: {
        if (0.0f == frame) {
            unk70 = 1;
        }
        break;
    }

    case EMode_Hide: {
        if (0.0f == frame) {
            unk70 = 2;
            mActionMgr.Reset(EAction_13);
        }
        break;
    }
    }
}

void RPBoxBoxer::CalcAction() {
    BOOL isBlendEnd = TRUE;
    mActionMgr.Calc(RP_DEBUG_STUB_7::GetFrameStep());

    f32 frame = mActionMgr.GetFrame();
    if (0.0f == frame) {
        unkE0->mFlags &= ~RPBoxBodyPart::EFlag_Floor;
        unkE4->mFlags &= ~RPBoxBodyPart::EFlag_Floor;
        mpArms[0]->mFlags &= ~RPBoxBodyPart::EFlag_Floor;
        mpArms[1]->mFlags &= ~RPBoxBodyPart::EFlag_Floor;
        unkE0->mFlags &= ~RPBoxBodyPart::EFlag_FloorStay;
        unkE4->mFlags &= ~RPBoxBodyPart::EFlag_FloorStay;
        mpArms[0]->mFlags &= ~RPBoxBodyPart::EFlag_FloorStay;
        mpArms[1]->mFlags &= ~RPBoxBodyPart::EFlag_FloorStay;
    }

    if ((mActionMgr.GetState() == EAction_1 ||
         mActionMgr.GetState() == EAction_6) &&
        IsAction(16) && GetHitArm()->mPunch.mKind != 5) {
        mpBlendMgr->Start(RPBoxBlendMgr::EMotion_8);
    }

    switch (mActionMgr.GetState()) {
    case EAction_1:
    case EAction_6: {
        EAction prev = mActionMgr.GetPrevState();
        if (prev == EAction_Hit || prev == EAction_Down ||
            prev == EAction_GetUp) {
            isBlendEnd = FALSE;
        }

        if (IsAction(28)) {
            mpStamina->Consume(RPBoxStamina::EAction_7, -1.0f);
        } else if (IsAction(29)) {
            mpStamina->Consume(RPBoxStamina::EAction_Rest, -1.0f);
        }
        break;
    }

    case EAction_Hit: {
        isBlendEnd = FALSE;
        if (0.0f == frame) {
            mpBlendMgr->Start(RPBoxBlendMgr::EMotion_12);
            mpCombination->Reset();
        }

        if (mpCondition->GetState() == RPBoxCondition::EState_Down) {
            mActionMgr.ChangeState(EAction_Down);
            break;
        }

        f32 rate = RPBoxLerp(mpCondition->GetDownRatio(), unk1FC, unk200);
        f32 armRate = unk204 * rate;
        if (frame >= unk3E0 * rate && (unk94.GetState() == EBlend_Hit ||
                                       unk94.GetState() == EBlend_6)) {
            unk94.ChangeState(EBlend_5);
        }
        if (frame >= unk3E0 * armRate && unk94.GetState() == EBlend_Hit) {
            unk94.ChangeState(EBlend_6);
        }
        if (frame >= unk3E0) {
            if (mActionMgr.GetPrevState() == EAction_10) {
                mActionMgr.ChangeState(EAction_10);
            } else {
                unk94.ChangeState(EBlend_5);
                mActionMgr.ChangeState(EAction_1);
            }
        }
        break;
    }

    case EAction_Down: {
        if (0.0f == frame) {
            mpBlendMgr->Start(RPBoxBlendMgr::EMotion_12);
            mpPosture->Fall(mpCondition->mDizzy);
            unk94.ChangeState(EBlend_2);
            unk70 = 4;
        }
        if (mpCondition->GetState() == RPBoxCondition::EState_GetUp) {
            mActionMgr.ChangeState(EAction_GetUp);
        }
        isBlendEnd = FALSE;
        break;
    }

    case EAction_GetUp: {
        if (0.0f == frame) {
            unk94.ChangeState(EBlend_3);
            mpPosture->GetUp(1.0f);
        }
        if (IsAction(12)) {
            unk94.ChangeState(EBlend_5);
            mpLegs[0]->SetSupport(TRUE);
            mpLegs[1]->SetSupport(TRUE);
            mActionMgr.ChangeState(EAction_1);
            mpCondition->Restart();
            mpPosture->Stand();
        }
        isBlendEnd = FALSE;
        break;
    }

    case EAction_9: {
        if (0.0f == frame) {
            mpBlendMgr->Start(RPBoxBlendMgr::EMotion_5);
        }
        break;
    }

    case EAction_10: {
        // NOTE: A guess. The original tests for this and does nothing, so the
        // body is empty to give the same branch.
        if (0.0f == frame) {
        }
        break;
    }

    case EAction_11: {
        if (0.0f == frame || mpBallManager->mIsMotionChange) {
            mpBlendMgr->Start(RPBoxBlendMgr::EMotion_6);
        }
        break;
    }

    case EAction_12: {
        if (0.0f == frame || mpSandbag->IsGuideChange()) {
            mpBlendMgr->Start(RPBoxBlendMgr::EMotion_7);
        }
        break;
    }

    case EAction_13: {
        if (0.0f == frame) {
            mpBlendMgr->Start(RPBoxBlendMgr::EMotion_9);
        }
        break;
    }

    case EAction_14: {
        if (0.0f == frame) {
            mpBlendMgr->Start(RPBoxBlendMgr::EMotion_11);
        }
        break;
    }
    }

    if (0.0f == frame && isBlendEnd) {
        unk94.ChangeState(EBlend_7);
    }
}

/**
 * @brief Moves a vector towards another one
 */
inline void MoveTo(nw4r::math::_VEC3* pVec, f32 ratio,
                   const nw4r::math::_VEC3& rTo) {
    nw4r::math::VEC3* pFrom = static_cast<nw4r::math::VEC3*>(pVec);
    RPBoxVec3Lerp(pFrom, ratio, *pFrom,
                  static_cast<const nw4r::math::VEC3&>(rTo));
}

/**
 * @brief Blends two angles in half turns over the shorter side
 */
inline f32 LerpTurn(f32 ratio, f32 from, f32 to) {
    f32 diff = RPBoxWrapTurn(to - from);
    return RPBoxWrapTurn(ratio * diff + from);
}

void RPBoxBoxer::CalcGuardParam() {
    const RPBoxGuardParam* pParam = &sGuardParam;
    if (mStateMgr.GetState() == EMode_Mitt && mNo == 2) {
        pParam = &sMittGuardParam;
    }

    f32 ratio = 0.1f;
    MoveTo(&mGuardParam.shoulder, ratio, pParam->shoulder);
    MoveTo(&mGuardParam.cross, ratio, pParam->cross);
    MoveTo(&mGuardParam.inside, ratio, pParam->inside);
    MoveTo(&mGuardParam.outside, ratio, pParam->outside);
    mGuardParam.maxAngle.x =
        LerpTurn(ratio, mGuardParam.maxAngle.x, pParam->maxAngle.x);
    mGuardParam.maxAngle.y =
        LerpTurn(ratio, mGuardParam.maxAngle.y, pParam->maxAngle.y);
    mGuardParam.maxAngle.z =
        LerpTurn(ratio, mGuardParam.maxAngle.z, pParam->maxAngle.z);
    mGuardParam.midAngle.x =
        LerpTurn(ratio, mGuardParam.midAngle.x, pParam->midAngle.x);
    mGuardParam.midAngle.y =
        LerpTurn(ratio, mGuardParam.midAngle.y, pParam->midAngle.y);
    mGuardParam.midAngle.z =
        LerpTurn(ratio, mGuardParam.midAngle.z, pParam->midAngle.z);
    mGuardParam.minAngle.x =
        LerpTurn(ratio, mGuardParam.minAngle.x, pParam->minAngle.x);
    mGuardParam.minAngle.y =
        LerpTurn(ratio, mGuardParam.minAngle.y, pParam->minAngle.y);
    mGuardParam.minAngle.z =
        LerpTurn(ratio, mGuardParam.minAngle.z, pParam->minAngle.z);
}

void RPBoxBoxer::CalcBlend() {
    unk94.Calc(RP_DEBUG_STUB_7::GetFrameStep());

    f32 frame = unk94.GetFrame();
    switch (unk94.GetState()) {
    case EBlend_Hit: {
        unkE0->BlendIn(3, 1.0f);
        unkE4->BlendIn(3, 1.0f);
        break;
    }

    case EBlend_2: {
        if (mpPosture->mFlags & RPBoxPosture::EFlag_0) {
            mpLegs[0]->SetSupport(FALSE);
            mpLegs[1]->SetSupport(FALSE);
        }
        if (mpPosture->mFlags & RPBoxPosture::EFlag_1) {
            unkE4->BlendIn(1, 1.0f);
        }
        if (mpPosture->mFlags & RPBoxPosture::EFlag_2) {
            unkE0->BlendIn(1, 1.0f);
        }
        if (mpPosture->mFlags & RPBoxPosture::EFlag_3) {
            mpArms[0]->BlendIn(1, 1.0f);
            mpArms[1]->BlendIn(1, 1.0f);
        } else {
            mpArms[0]->BlendOut(1, FALSE, unk1F4);
            mpArms[1]->BlendOut(1, FALSE, unk1F4);
        }
        break;
    }

    case EBlend_4: {
        if (0.0f == frame) {
            mpArms[0]->BlendOut(1, FALSE, unk1F4);
            mpArms[1]->BlendOut(1, FALSE, unk1F4);
        }
        break;
    }

    case EBlend_3: {
        if (!(mpPosture->mFlags & RPBoxPosture::EFlag_0)) {
            mpLegs[0]->SetSupport(TRUE);
            mpLegs[1]->SetSupport(TRUE);
        }
        if (!(mpPosture->mFlags & RPBoxPosture::EFlag_1)) {
            unkE4->BlendOut(1, FALSE, unk1F4);
        }
        if (!(mpPosture->mFlags & RPBoxPosture::EFlag_2)) {
            unkE0->BlendOut(1, FALSE, unk1F4);
        }
        if (!(mpPosture->mFlags & RPBoxPosture::EFlag_3)) {
            mpArms[0]->BlendOut(1, FALSE, unk1F4);
            mpArms[1]->BlendOut(1, FALSE, unk1F4);
        }
        break;
    }

    case EBlend_5: {
        f32 speed = RPBoxLerp(mpCondition->GetDownRatio(), unk1EC, unk1F0);
        unkE0->BlendOut(1, TRUE, speed);
        unkE4->BlendOut(1, TRUE, speed);
        mpArms[0]->BlendOut(1, TRUE, speed);
        mpArms[1]->BlendOut(1, TRUE, speed);
        mpLegs[0]->BlendOut(1, TRUE, speed);
        mpLegs[1]->BlendOut(1, TRUE, speed);
        mpLegs[0]->SetSupport(TRUE);
        mpLegs[1]->SetSupport(TRUE);
        unk94.ChangeState(EBlend_0);
        break;
    }

    case EBlend_6: {
        f32 speed = RPBoxLerp(mpCondition->GetDownRatio(), unk1EC, unk1F0);
        mpArms[0]->BlendOut(1, TRUE, speed);
        mpArms[1]->BlendOut(1, TRUE, speed);
        break;
    }

    case EBlend_7: {
        unkE0->ClearBlend();
        unkE4->ClearBlend();
        mpArms[0]->ClearBlend();
        mpArms[1]->ClearBlend();
        mpLegs[0]->ClearBlend();
        mpLegs[1]->ClearBlend();
        unk94.ChangeState(EBlend_0);
        break;
    }
    }
}

void RPBoxBoxer::CalcLook() {
    EMode mode = mStateMgr.GetState();
    if (mode == EMode_1 || mode == EMode_Win || mode == EMode_Lose) {
        unkE0->SetTarget(NULL);
        return;
    }

    if (mpOpponent != NULL) {
        nw4r::math::VEC3 pos;
        if (0.0f != mpWeave->unk8C) {
            if (mpWeave->unk8C > 0.0f) {
                RPBoxVec3Lerp(&pos, mpCombination->GetTimeRatio(),
                              mpArms[0]->mTargets[0], mpArms[0]->mTargets[1]);
            } else {
                RPBoxVec3Lerp(&pos, mpCombination->GetTimeRatio(),
                              mpArms[1]->mTargets[0], mpArms[1]->mTargets[1]);
            }
        } else if (unk3CC > 0.0f && GetHitArm()->mPunch.mKind != 5) {
            pos = GetHitArm()->mTargetPose.pos;
        } else {
            pos = mpOpponent->unkE0->unk140->mPos;
        }
        unkE0->SetTarget(&pos);
    } else if (mpSandbag != NULL) {
        nw4r::math::VEC3 pos;
        if (mpSandbag->GetBagPos(&pos)) {
            unkE0->SetTarget(&pos);
        } else {
            unkE0->SetTarget(NULL);
        }
    }
}

void RPBoxBoxer::ApplyReplay(f32 index) {
    mpGlove->ApplyReplay(index);
    mpGlove->Calc();
    mpEffect->Calc();
}

void RPBoxBoxer::StoreReplay(u16 index) {
    mpGlove->StoreReplay(index);
}

/**
 * @brief Gets how many frames of the game a number of steps takes (guess)
 */
inline f32 ToFrames(u32 num) {
    return num * RP_DEBUG_STUB_7::GetFrameStep();
}

void RPBoxBodyPart::VF_0x14() {}

bool RPBoxBoxer::IsAction(int action) const {
    switch (action) {
    case 0: {
        return mActionMgr.GetState() == EAction_1 ||
               mActionMgr.GetState() == EAction_6;
    }

    case 1: {
        return (mpArms[0]->mActionMgr.GetState() == RPBoxArm::EAction_Punch &&
                mpArms[0]->mPunch.mResult == RPBoxPunch::EResult_Ball) ||
               (mpArms[1]->mActionMgr.GetState() == RPBoxArm::EAction_Punch &&
                mpArms[1]->mPunch.mResult == RPBoxPunch::EResult_Ball);
    }

    case 2: {
        return mpOpponent != NULL && mpOpponent->IsAction(1);
    }

    case 3: {
        return ((mpArms[0]->mFlags2 & RPBoxArm::EFlag2_5) &&
                mpArms[0]->mPunch.mResult == RPBoxPunch::EResult_Ball) ||
               ((mpArms[1]->mFlags2 & RPBoxArm::EFlag2_5) &&
                mpArms[1]->mPunch.mResult == RPBoxPunch::EResult_Ball);
    }

    case 4: {
        return mpOpponent != NULL && mpOpponent->IsAction(3);
    }

    case 5: {
        return mActionMgr.GetState() == EAction_1 &&
               ToFrames(mActionMgr.GetFrame()) > 80.0f &&
               (mpArms[0]->mFlags2 & RPBoxArm::EFlag2_4) &&
               (mpArms[1]->mFlags2 & RPBoxArm::EFlag2_4) &&
               mpOpponent != NULL &&
               RPBoxScene::GetInstance()->GetDirector()->GetEvent() ==
                   RPBoxDirector::EEvent_None &&
               (RPBoxScene::GetInstance()->GetDirector()->mStatus &
                RPBoxDirector::EStatus_0) &&
               RPBoxScene::GetInstance()->GetDirector()->mActions.action30 == 0 &&
               (mModeFlags & EFlag_0);
    }

    case 6: {
        return unk3E2;
    }

    case 7: {
        return IsAction(8) && 0.0f == mActionMgr.GetFrame();
    }

    case 8: {
        return mActionMgr.GetState() == EAction_Down;
    }

    case 9: {
        return mpPosture->mStateMgr.GetState() == RPBoxPosture::EState_Down;
    }

    case 10: {
        return IsAction(11) && 0.0f == mActionMgr.GetFrame();
    }

    case 11: {
        return mActionMgr.GetState() == EAction_GetUp;
    }

    case 12: {
        RPBoxPosture* pPosture = mpPosture;
        return pPosture->mStateMgr.GetState() == RPBoxPosture::EState_Up &&
               mpEffect->IsRingWait();
    }

    case 13: {
        bool result = false;
        if ((unkE0->mFlags & RPBoxBodyPart::EFlag_Hit) ||
            (unkE4->mFlags & RPBoxBodyPart::EFlag_Hit)) {
            result = true;
        }
        return result;
    }

    case 14: {
        bool result = false;
        if (mpArms[0]->mActionMgr.GetState() == RPBoxArm::EAction_Punch ||
               mpArms[1]->mActionMgr.GetState() == RPBoxArm::EAction_Punch) {
            result = true;
        }
        return result;
    }

    case 15: {
        return mpArms[0]->IsState(RPBoxArm::EIs_Punch) ||
            mpArms[1]->IsState(RPBoxArm::EIs_Punch);
    }

    case 16: {
        return mpArms[0]->IsState(RPBoxArm::EIs_PunchStart) ||
            mpArms[1]->IsState(RPBoxArm::EIs_PunchStart);
    }

    case 17: {
        bool result = false;
        if ((mpArms[0]->mFlags2 & RPBoxArm::EFlag2_5) ||
            (mpArms[1]->mFlags2 & RPBoxArm::EFlag2_5)) {
            result = true;
        }
        return result;
    }

    case 18: {
        bool result = false;
        if ((mpArms[0]->mFlags2 & RPBoxArm::EFlag2_1) ||
            (mpArms[1]->mFlags2 & RPBoxArm::EFlag2_1)) {
            result = true;
        }
        return result;
    }

    case 19: {
        return IsAction(29) &&
               (0.0f == mpArms[0]->mActionMgr.GetFrame() ||
                0.0f == mpArms[1]->mActionMgr.GetFrame());
    }

    case 20: {
        bool result = false;
        if ((mpArms[0]->mFlags2 & RPBoxArm::EFlag2_7) ||
            (mpArms[1]->mFlags2 & RPBoxArm::EFlag2_7)) {
            result = true;
        }
        return result;
    }

    case 21: {
        bool result = false;
        if ((mpArms[0]->mFlags2 & RPBoxArm::EFlag2_8) ||
            (mpArms[1]->mFlags2 & RPBoxArm::EFlag2_8)) {
            result = true;
        }
        return result;
    }

    case 25: {
        bool result = false;
        if ((mpArms[0]->mFlags2 & RPBoxArm::EFlag2_10) ||
            (mpArms[1]->mFlags2 & RPBoxArm::EFlag2_10)) {
            result = true;
        }
        return result;
    }

    case 22: {
        bool result = false;
        if ((mpArms[0]->mFlags2 & RPBoxArm::EFlag2_9) ||
            (mpArms[1]->mFlags2 & RPBoxArm::EFlag2_9)) {
            result = true;
        }
        return result;
    }

    case 23: {
        return (mpArms[0]->mFlags2 &
                (RPBoxArm::EFlag2_9 | RPBoxArm::EFlag2_10)) ||
               (mpArms[0]->mFlags2 &
                (RPBoxArm::EFlag2_9 | RPBoxArm::EFlag2_7)) ||
               (mpArms[1]->mFlags2 &
                (RPBoxArm::EFlag2_9 | RPBoxArm::EFlag2_10)) ||
               (mpArms[1]->mFlags2 &
                (RPBoxArm::EFlag2_9 | RPBoxArm::EFlag2_7));
    }

    case 24: {
        bool result = false;
        if ((mpArms[0]->mFlags2 & RPBoxArm::EFlag2_11) ||
            (mpArms[1]->mFlags2 & RPBoxArm::EFlag2_11)) {
            result = true;
        }
        return result;
    }

    case 26: {
        bool result = false;
        if ((mpArms[0]->mFlags2 & RPBoxArm::EFlag2_13) ||
            (mpArms[1]->mFlags2 & RPBoxArm::EFlag2_13)) {
            result = true;
        }
        return result;
    }

    case 28: {
        bool result = false;
        if (mpArms[0]->mActionMgr.GetState() == RPBoxArm::EAction_Guard &&
            mpArms[1]->mActionMgr.GetState() == RPBoxArm::EAction_Guard) {
            result = true;
        }
        return result;
    }

    case 29: {
        bool result = false;
        if (mpArms[0]->mActionMgr.GetState() == RPBoxArm::EAction_Tired &&
            mpArms[1]->mActionMgr.GetState() == RPBoxArm::EAction_Tired) {
            result = true;
        }
        return result;
    }

    case 30: {
        bool result = false;
        if (mpArms[0]->mActionMgr.GetState() == RPBoxArm::EAction_Tired ||
            mpArms[1]->mActionMgr.GetState() == RPBoxArm::EAction_Tired) {
            result = true;
        }
        return result;
    }

    case 32: {
        return (mModeFlags & EFlag_2) && !IsAction(2) &&
               RPBoxScene::GetInstance()->GetDirector()->mStateMgr.mState !=
                   RPBoxDirector::EEvent_5 &&
               (RPBoxScene::GetInstance()->GetDirector()->mStatus &
                RPBoxDirector::EStatus_0);
    }

    case 33: {
        return (RPBoxScene::GetInstance()->GetDirector()->mStatus &
                RPBoxDirector::EStatus_0) &&
               (mModeFlags & EFlag_1);
    }

    case 31: {
        return !(RPBoxScene::GetInstance()->GetDirector()->mStatus &
                 RPBoxDirector::EStatus_Event1) &&
               (mModeFlags & EFlag_3);
    }

    case 34: {
        return unk108 < unk380;
    }

    case 35: {
        bool result = false;
        if ((unkE0->mFlags & RPBoxBodyPart::EFlag_HitBall) ||
            (unkE4->mFlags & RPBoxBodyPart::EFlag_HitBall) ||
            (mpArms[0]->mFlags & RPBoxBodyPart::EFlag_HitBall) ||
            (mpArms[1]->mFlags & RPBoxBodyPart::EFlag_HitBall) ||
            (mpLegs[0]->mFlags & RPBoxBodyPart::EFlag_HitBall) ||
            (mpLegs[1]->mFlags & RPBoxBodyPart::EFlag_HitBall)) {
            result = true;
        }
        return result;
    }

    case 27: {
        bool result = false;
        if ((mpArms[0]->mFlags2 & RPBoxArm::EFlag2_23) ||
            (mpArms[1]->mFlags2 & RPBoxArm::EFlag2_23)) {
            result = true;
        }
        return result;
    }

    case 36: {
        bool result = false;
        if ((unkE0->mFlags & RPBoxBodyPart::EFlag_FloorFirst) ||
            (unkE4->mFlags & RPBoxBodyPart::EFlag_FloorFirst) ||
            (mpArms[0]->mFlags & RPBoxBodyPart::EFlag_FloorFirst) ||
            (mpArms[1]->mFlags & RPBoxBodyPart::EFlag_FloorFirst)) {
            result = true;
        }
        return result;
    }

    case 37: {
        bool result = false;
        if ((mpArms[0]->mFlags2 & RPBoxArm::EFlag2_25) ||
            (mpArms[1]->mFlags2 & RPBoxArm::EFlag2_25)) {
            result = true;
        }
        return result;
    }

    case 38: {
        return 0.5f <= unk3CC && unk3CC < 2.0f &&
               mActionMgr.GetState() == EAction_1;
    }

    case 39: {
        return IsAction(1) && mActionMgr.GetState() == EAction_1;
    }

    default: {
        return false;
    }
    }
}

// NOTE: Which passes the empty cases name is a guess. The original needs some
// after RENDERPASS_SYSDRAW, a gap before RENDERPASS_SV, and some after it.
void RPBoxBoxer::UserDraw() const {
    if (!IsActive()) {
        return;
    }

    switch (RPGrpRenderer::GetDrawPass()) {
    case RPGrpRenderer::RENDERPASS_SYSDRAW: {
        mpGlove->UserDraw();
        mpEffect->UserDraw(RPGrpRenderer::GetCurrentViewID());
        break;
    }

    case RPGrpRenderer::RENDERPASS_DRAWBEFORE:
    case RPGrpRenderer::RENDERPASS_DRAW:
    case RPGrpRenderer::RENDERPASS_DRAWDONE:
    case RPGrpRenderer::RENDERPASS_DRAW2D: {
        break;
    }

    case RPGrpRenderer::RENDERPASS_SV: {
        return;
    }

    case RPGrpRenderer::RENDERPASS_EFFECT_2: {
        break;
    }
    }
}

void RPBoxBoxer::UserDraw2D() {}

BOOL RPBoxBoxer::IsOwnView() {
    return RPGrpRenderer::GetCurrentViewID() == mView3D;
}

BOOL RPBoxBoxer::IsXluSnap() {
    return RPBoxScene::GetInstance()->IsXluSnap() == TRUE;
}

BOOL RPBoxBoxer::IsHandVisible(int /* side */) const {
    return (mModeFlags & EFlag_4) || IsAction(29);
}

BOOL RPBoxBoxer::IsBodyVisible() {
    return !(mModeFlags & EFlag_8);
}

f32 RPBoxBoxer::GetFloorHeight() const {
    return mMtx._13;
}

f32 RPBoxBoxer::GetLegLinRate() const {
    return RPBoxLerp(RP_DEBUG_STUB_7::GetFrameStep(), sSlowRates[0],
                     sRates[0]);
}

f32 RPBoxBoxer::GetLegAngRate() const {
    // The original uses the first value of sSlowRates here too
    return RPBoxLerp(RP_DEBUG_STUB_7::GetFrameStep(), sSlowRates[0],
                     sRates[1]);
}

BOOL RPBoxBoxer::Hit(const RPBoxPunchHit* pPunch, f32 linRate, f32 angRate) {
    BOOL isDown = FALSE;
    f32 pushRate;
    f32 linScale = 1.0f;
    f32 angScale = 1.0f;
    f32 pushLinRate = 1.0f;
    f32 pushAngRate = 1.0f;

    // The original calculates this without using it
    f32 comboRate = 1.0f;
    for (int i = 0; i < pPunch->mCombo; i++) {
        comboRate *= unk1D8;
    }

    switch (mActionMgr.GetState()) {
    case EAction_10: {
        linScale *= unk1C8;
        angScale *= unk1CC;
        break;
    }

    case EAction_Hit: {
        linScale *= unk1D0;
        angScale *= unk1D4;
        break;
    }
    }

    f32 dizzy = 0.0f;
    switch (pPunch->mResult) {
    case RPBoxPunch::EResult_Head:
    case RPBoxPunch::EResult_Body:
    case RPBoxPunch::EResult_8: {
        f32 scale = pPunch->mResult == RPBoxPunch::EResult_Body ? 0.5f : 1.0f;
        pushRate = 1.0f;
        unk1B8 = pPunch->unk28 * pPunch->mPower;

        if (pPunch->GetDamage() > 0.0f) {
            mActionMgr.ChangeState(EAction_Hit);
            unk94.ChangeState(EBlend_Hit);
            unk3E0 = unk1F8;

            if (IsAction(33) &&
                (RPBoxScene::GetInstance()->GetDirector()->mStatus &
                 RPBoxDirector::EStatus_0)) {
                // The targets see the punch as an RPBoxPunchHit
                const RPBoxPunch* pOwner =
                    reinterpret_cast<const RPBoxPunch*>(pPunch);
                f32 damage = pPunch->GetDamage();
                isDown = mpCondition->Damage(
                    scale * (damage * pOwner->GetStaminaRate()),
                    damage * pOwner->GetStaminaRate());
            }
        }

        if (isDown && !RPBoxScene::GetInstance()->GetMain()->Stub_802CB9C4()) {
            dizzy = mpCondition->mDizzy;
        }

        f32 power = linRate * (4.0f * dizzy + linScale);
        mpHitBy->unk140->applyForceAt(pPunch->mPos, 0.0f,
                                      angRate * (angScale + dizzy),
                                      pPunch->mForce);
        f32 z = pPunch->mForce.z;
        f32 y = pPunch->mForce.y;
        f32 x = pPunch->mForce.x;
        mpHitBy->unk140->mForce.x += power * x;
        mpHitBy->unk140->mForce.y += power * y;
        mpHitBy->unk140->mForce.z += power * z;
        break;
    }

    case RPBoxPunch::EResult_Glove: {
        pushRate = unk364;
        pushLinRate = unk368;
        pushAngRate = unk36C;
        break;
    }

    case RPBoxPunch::EResult_Block: {
        pushRate = unk3B8;
        pushLinRate = unk3BC;
        pushAngRate = unk3C0;
        break;
    }

    case RPBoxPunch::EResult_7: {
        pushRate = unk3A0;
        pushLinRate = unk3A4;
        pushAngRate = unk3A8;
        break;
    }

    default: {
        pushRate = 0.0f;
        break;
    }
    }

    f32 push = pushRate * pPunch->GetDamage();
    if (push > 0.0f) {
        nw4r::math::VEC3 dir;
        nw4r::math::VEC3 pos;
        nw4r::math::VEC3TransformNormal(&dir, &mInvMtx, &pPunch->mDir);
        PSMTXMultVec(mInvMtx, pPunch->mPos, pos);
        mpPosture->Hit(push, pushLinRate * (4.0f * dizzy + linScale),
                       pushAngRate * angScale, &pos, &dir);
    }

    return isDown;
}

void RPBoxBoxer::GetTarget(nw4r::math::VEC3* pOffset,
                           const nw4r::math::VEC3& rPos,
                           const nw4r::math::VEC3& rDir) {
    f32 min = 0.0f;
    nw4r::math::VEC3 best;
    nw4r::math::VEC3 positions[3];

    positions[0] = unkE0->mpCollider->mPos;
    positions[1] = unkE4->mpColliders[0]->mPos;
    positions[2] = unkE4->mpColliders[1]->mPos;

    for (int i = 0; i < 3; i++) {
        nw4r::math::VEC3 diff = positions[i] - rPos;
        nw4r::math::VEC3 side;
        ProjectOnPlane(&side, rDir, 0.0f, diff);
        f32 length = nw4r::math::VEC3Len(&side);

        if (i == 0 || length < min) {
            min = length;
            best = diff;
        }
    }

    switch (mNo) {
    case 2: {
        f32 min = 100000.0f;
        for (int i = 0; i < 2; i++) {
            if (!mpArms[i]->IsState(RPBoxArm::EIs_12)) {
                continue;
            }

            nw4r::math::VEC3 diff = mpArms[i]->unk140->mPos - rPos;
            nw4r::math::VEC3 side;
            ProjectOnPlane(&side, rDir, 0.0f, diff);
            f32 length = nw4r::math::VEC3Len(&side);

            if (i == 0 || length < min) {
                min = length;
                best = diff;
            }
        }
        break;
    }

    case 0:
    case 1: {
        break;
    }
    }

    *pOffset = best;
}

/******************************************************************************
 *
 * RPBoxBodyPart
 *
 ******************************************************************************/

RPBoxBoxer::BodyPart::BodyPart(RPBoxBoxer* pBoxer)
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
    mFlags &= ~(EFlag_Hit | EFlag_HitBall);
    mFlags &= ~EFlag_FloorFirst;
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
/**
 * @brief Gets the position of the rigid body of a part
 */
inline const nw4r::math::VEC3& GetRigidPos(const RPBoxBodyPart* pPart) {
    return pPart->unk140->mPos;
}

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
        RPBoxVec3Lerp(&pos, unk50, pos, GetRigidPos(this));

        nw4r::math::VEC3 center;
        RPUtlRigid* pRigid = unk140;
        RotateVec(&center, quat, pRigid->mCenterOffset);
        mMtx._03 = pos.x + center.x;
        mMtx._13 = pos.y + center.y;
        mMtx._23 = pos.z + center.z;

        pRigid->mRot = quat;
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
    mBlendMgr.ChangeState(EBlend_In);
    unk48 = speed;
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
 * RPBoxHead
 *
 ******************************************************************************/

//! Guard position, from the tilt of the controller: up, down
static RPBoxCurve sGuardUpCurve(0.0f, 0.0f, 3.0f, 1.0f, 1.0f, 0.0f);
static RPBoxCurve sGuardDownCurve(0.0f, 0.0f, 3.0f, 1.0f, 1.0f, 0.0f);
//! End of a punch, from the tilt of the controller: up, down
static RPBoxCurve sPunchUpCurve(0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f);
static RPBoxCurve sPunchDownCurve(0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0.0f);
//! End of a punch, from the distance and from the lean to the side
static RPBoxCurve sPunchNearCurve(0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.5f);
static RPBoxCurve sPunchLeanCurve(0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f);
//! Movement of a nod
static RPBoxCurve sNodCurve(0.0f, 0.0f, 3.0f, 1.0f, 1.0f, 0.5f);

/**
 * @brief Rotates one direction towards another one
 *
 * @param[out] pQuat Rotation
 * @param rFrom Direction at zero
 * @param rTo Direction at one
 * @param rate Part of the angle to turn
 */
inline void MakeTurnQuat(nw4r::math::QUAT* pQuat,
                         const nw4r::math::VEC3& rFrom,
                         const nw4r::math::VEC3& rTo, f32 rate) {
    nw4r::math::VEC3 axis;
    PSVECCrossProduct(rFrom, rTo, axis);
    f32 length = PSVECMag(axis);

    if (length <= RPUtlDohMath::FLOAT_EPSILON) {
        pQuat->x = pQuat->y = pQuat->z = 0.0f;
        pQuat->w = 1.0f;
    } else {
        f32 angle = nw4r::math::Atan2Rad(length, nw4r::math::VEC3Dot(&rFrom, &rTo));
        f32 sin;
        f32 cos;
        nw4r::math::SinCosRad(&sin, &cos, 0.5f * (rate * angle));
        f32 scale = sin / length;
        pQuat->x = axis.x * scale;
        pQuat->y = axis.y * scale;
        pQuat->z = axis.z * scale;
        pQuat->w = cos;
    }
}

inline void RPBoxHead::Collider::SetKind(int kind) {
    mKind = kind;
    static_cast<RPBoxColliderInfo*>(mpUserData)->part =
        static_cast<u8>(kind);
}

RPBoxBoxer::Head::Head(RPBoxBoxer* pBoxer) : RPBoxBodyPart(pBoxer) {}

void RPBoxHead::LoadResource() {
    unk140 = new RPUtlRigid();
    unk140->init();

    mpSpring = new RPBoxSpring(unk140, mpBoxer->unkE4->unk140);

    mpCollider = new RPBoxHead::Collider(this);
    mpCollider->VF_0xC();

    RPBoxRigidParam param = {
        3.0f, {3.0f, 1.5f, 1.0f}, 10.0f, 10.0f, 0.06f, 0.1f};
    mParam = param;

    mRadius = 2.55f;
    mPunchRadius = 1.6f;
    mNeckHeight = 2.5f;
    mTurnRate = 0.1f;
    mNodLean = 0.15f;
    mNodBackRate = 0.05f;
    nw4r::math::_VEC3 nodMin = {0.1f, 0.0f, 0.2f};
    mNodMin.x = nodMin.x;
    mNodMin.y = nodMin.y;
    mNodMin.z = nodMin.z;
    nw4r::math::_VEC3 nodMax = {0.4f, 0.8f, 0.8f};
    mNodMax.x = nodMax.x;
    mNodMax.y = nodMax.y;
    mNodMax.z = nodMax.z;
    mNodFrameMin = 15;
    mNodFrameMax = 25;
}

void RPBoxHead::Reset() {
    RPBoxBodyPart::Reset();

    unk140->init();
    unk140->setMass(mParam.mass);
    unk140->setBoxInertia(mParam.size.x, mParam.size.y, mParam.size.z, 1.0f);
    unk140->mCenterOffset.y = -mRadius;
    mpSpring->Reset();

    PSMTXIdentity(mPoseMtx);
    PSMTXIdentity(unk20C);
    unk20C._13 = mNeckHeight;
    mTarget.x = mTarget.y = 0.0f;
    mTarget.z = 1000.0f;
    PSVECNormalize(mTarget, mFront);

    unk19C = 1.0f;
    mLookRate = 1.0f;
    mNod = mNodStart = mNodEnd = RPUtlDohMath::VEC3_ZERO;
    mNodFrame = -1.0f;
    mNodLength = 0;
    mLastPos = mMove = RPUtlDohMath::VEC3_ZERO;
    unk200 = RPUtlDohMath::VEC3_ZERO;
    mFront = RPUtlDohMath::AXIS_ZP;
}

void RPBoxHead::VF_0x14() {
    PSMTXCopy(mpBoxer->mMtx, mPoseMtx);
    const nw4r::math::MTX34& rMtx = mPoseMtx;
    mFront.x = rMtx._02;
    mFront.y = rMtx._12;
    mFront.z = rMtx._22;
}

void RPBoxHead::Calc() {
    RPBoxBodyPart::Calc();
}

/**
 * @brief Gets the sign of a value
 */
inline f32 GetSign(f32 value) {
    return value > 0.0f ? 1.0f : -1.0f;
}

void RPBoxHead::VF_0x1C() {
    RPBoxBodyPart::VF_0x1C();
    PSMTXIdentity(mPoseMtx);

    if (mpBoxer->IsAction(14)) {
        mNodFrame = -1.0f;
    }

    if (mNodFrame >= 0.0f) {
        mNodFrame += RP_DEBUG_STUB_7::GetFrameStep();
        if (mNodFrame >= mNodLength) {
            mNodFrame = -1.0f;
        } else {
            f32 ratio = sNodCurve.Get(mNodFrame / mNodLength);
            if (ratio < 0.0f) {
                ratio = 0.0f;
            } else if (ratio > 1.0f) {
                ratio = 1.0f;
            }
            mNod.x = RPBoxLerp(ratio, mNodStart.x, mNodEnd.x);
        }
    } else {
        mNod.x = RPBoxLerp(mNodBackRate * RP_DEBUG_STUB_7::GetFrameStep(),
                           mNod.x, 0.0f);

        f32 amount = 0.0f;
        RPBoxWeave* pWeave = mpBoxer->mpWeave;
        f32 move = nw4r::math::FAbs(pWeave->mMove.z);
        if (move > amount && nw4r::math::FAbs(pWeave->mLean.z) > mNodLean) {
            f32 max = pWeave->mMove.z < 0.0f ? mNodMax.x : mNodMax.y;
            f32 end = RPBoxLerp(move, mNodMin.x, max);
            mNodEnd.x = end * GetSign(pWeave->mMove.z);
            amount = nw4r::math::FAbs(pWeave->mMove.z);
        }

        if (amount > 0.0f) {
            mNodFrame = 0.0f;
            mNodLength = RPBoxLerp(amount, mNodFrameMin, mNodFrameMax);
            mNodStart = mNod;
        }
    }

    nw4r::math::VEC3 up;
    const nw4r::math::MTX34& rMtx = mpBoxer->unkE4->mMtx;
    up.x = rMtx._01;
    // Overwritten below, but the original only matches when all three are read
    up.y = rMtx._11;
    up.z = rMtx._21;
    up.x *= 0.8f;
    up.y = 1.0f;
    up.z = 0.0f;
    PSVECNormalize(up, up);
    mPoseMtx._01 = up.x;
    mPoseMtx._11 = up.y;
    mPoseMtx._21 = up.z;

    nw4r::math::VEC3 dir;
    nw4r::math::VEC3Sub(&dir, &mTarget, &unk140->mPos);
    f32 length = PSVECMag(dir);
    if (length > 0.0f) {
        f32 scale = 1.0f / length;
        dir.x *= scale;
        dir.y *= scale;
        dir.z *= scale;

        nw4r::math::VEC3 front;
        const nw4r::math::MTX34& rMtx = mpBoxer->mMtx;
        front.x = rMtx._02;
        front.y = rMtx._12;
        front.z = rMtx._22;

        nw4r::math::QUAT quat;
        MakeTurnQuat(&quat, front, dir, mLookRate);
        RotateVec(&dir, quat, front);

        nw4r::math::QUAT turn;
        MakeTurnQuat(&turn, mFront, dir,
                     unk19C * (mTurnRate * RP_DEBUG_STUB_7::GetFrameStep()));
        RotateVec(&mFront, turn, mFront);
    }

    const nw4r::math::VEC3& rFront = mFront;
    mPoseMtx._02 = rFront.x;
    mPoseMtx._12 = rFront.y;
    mPoseMtx._22 = rFront.z;
    RPUtlDohMath::MTX34Normalize(&mPoseMtx, &mPoseMtx,
                                 RPUtlDohMath::AxisOrder_ZY);

    nw4r::math::MTX34 nodMtx;
    PSMTXRotRad(nodMtx, 'x', NW4R_MATH_PI * mNod.x);
    PSMTXConcat(mPoseMtx, nodMtx, mPoseMtx);

    nw4r::math::MTX34 mtx;
    PSMTXIdentity(mtx);
    PSMTXConcat(mPoseMtx, mtx, mPoseMtx);

    nw4r::math::VEC3 neck(0.0f, mNeckHeight, 0.0f);
    PSMTXMultVec(mpBoxer->unkE4->unk1A8, neck, neck);
    mpSpring->SetOffset(1, neck);
}

void RPBoxHead::AddGravity(f32 accel) {
    f32 rate = mpBoxer->IsAction(8) ? 1.0f : mParam.gravity;
    unk140->mForce.y += rate * (accel * unk140->mMass);
}

void RPBoxHead::ClearHit() {
    mHitFlags = 0;
    mpCollider->ClearHit();
}

void RPBoxHead::CalcSpring() {
    mpSpring->Calc(mParam.spring, mParam.damping, mParam.spring,
                   mParam.damping, 1.0f, mParam.angRate);
}

void RPBoxHead::CalcPose() {
    RPBoxBodyPart::CalcPose();

    nw4r::math::MTX34 mtx;
    PSMTXCopy(mPoseMtx, mtx);
    nw4r::math::VEC3 neck(0.0f, mNeckHeight, 0.0f);
    PSMTXMultVec(mpBoxer->unkE4->mUpperMtx.mMtx, neck, neck);
    mtx._03 = neck.x;
    mtx._13 = neck.y;
    mtx._23 = neck.z;

    // @bug Both rates start from the linear one of the normal speed
    Move(&mtx,
         RPBoxLerp(RP_DEBUG_STUB_7::GetFrameStep(), sSlowRates[0], sRates[0]),
         RPBoxLerp(RP_DEBUG_STUB_7::GetFrameStep(), sSlowRates[0],
                   sRates[1]));
    RPBoxMtxLimit(&mMtx, &mpBoxer->unkE4->mUpperMtx.mMtx, 0.8f, 0.4f);
    C_QUATMtx(unk140->mRot, mMtx);

    nw4r::math::VEC3 offset;
    nw4r::math::VEC3TransformNormal(&offset, &mMtx, &unk140->mCenterOffset);
    unk140->mPos.x = mMtx._03 - offset.x;
    unk140->mPos.y = mMtx._13 - offset.y;
    unk140->mPos.z = mMtx._23 - offset.z;
    mpCollider->SetPos(unk140->mPos);
}

void RPBoxHead::ApplyCollision() {
    if (mpCollider->mState != RPUtlCollider::EState_Hit) {
        return;
    }

    nw4r::math::VEC3 push;
    mpCollider->GetPush(&push);
    Push(push, sPushParam[0], sPushParam[1], 1.0f);
}

void RPBoxHead::CalcMtx() {
    RPBoxBodyPart::CalcMtx();

    nw4r::math::VEC3 move;
    nw4r::math::VEC3 lastMove;
    nw4r::math::VEC3Sub(&move, &unk140->mPos, &mLastPos);
    f32 length = PSVECMag(move);
    f32 lastLength = PSVECMag(mMove);
    if (length > 0.0f) {
        nw4r::math::VEC3Scale(&move, &move, 1.0f / length);
    }
    if (lastLength > 0.0f) {
        nw4r::math::VEC3Scale(&lastMove, &mMove, 1.0f / lastLength);
    }

    f32 rate = 0.1f * RP_DEBUG_STUB_7::GetFrameStep();
    f32 newLength = RPBoxLerp(rate, lastLength, length);
    RPBoxVec3Lerp(&mMove, rate, lastMove, move);

    length = PSVECMag(mMove);
    if (length > 0.0f) {
        nw4r::math::VEC3Scale(&mMove, &mMove, newLength / length);
    }
    mLastPos = unk140->mPos;
}

void RPBoxHead::SetHitFlag(u32 flag) {
    mHitFlags |= flag;
    unk13C |= flag;
}

void RPBoxHead::SetColliderKind(int kind) {
    switch (kind) {
    case 0: {
        mpCollider->SetRadius(mRadius);
        break;
    }

    case 2: {
        mpCollider->SetRadius(mPunchRadius);
        break;
    }

    case 1: {
        mpCollider->SetRadius(0.6f * mRadius);
        break;
    }
    }

    mpCollider->SetKind(kind);
}

BOOL RPBoxHead::IsState(int state) {
    return RPBoxBodyPart::IsState(state);
}

void RPBoxHead::Collider::VF_0xC() {
    mKind = 0;
    RPBoxColliderInfo* pInfo = new RPBoxColliderInfo;
    pInfo->kind = 0;
    pInfo->no = mpHead->mpBoxer->unk18;
    pInfo->side = 2;
    pInfo->part = static_cast<u8>(mKind);
    pInfo->pOwner = mpHead;
    mpUserData = pInfo;
}

/**
 * @brief Pushes a part away from a contact
 */
inline void CollidePart(RPBoxBodyPart* pPart, const RPUtlColliderHit* pHit,
                        const nw4r::math::VEC3& rPos, f32 step,
                        const f32* pParam) {
    nw4r::math::VEC3 normal;
    nw4r::math::VEC3Scale(&normal, &pHit->normal, step > 0.0f ? 1.0f : -1.0f);
    pPart->unk140->collide(normal, rPos, pParam[0], pParam[1], pParam[2],
                           pParam[3], pParam[4]);
}

/**
 * @brief Called when a part touches the floor
 */
inline void TouchFloor(RPBoxBodyPart* pPart, const RPUtlColliderHit* pHit,
                       const nw4r::math::VEC3& rPos, f32 step) {
    CollidePart(pPart, pHit, rPos, step, sFloorHitParam);

    if (pPart->mpBoxer->mActionMgr.GetState() != 4) {
        return;
    }

    if (pPart->GetKind() == RPBoxBodyPart::EKind_Body &&
        pPart->mpBoxer->mpPosture->mStateMgr.GetState() ==
            RPBoxPosture::EState_Down) {
        pPart->mFlags |= RPBoxBodyPart::EFlag_FloorStay;
    }

    if (!(pPart->mFlags & RPBoxBodyPart::EFlag_Floor)) {
        if ((pPart->GetKind() == RPBoxBodyPart::EKind_Body ||
             pPart->GetKind() == RPBoxBodyPart::EKind_Head) &&
            !(pPart->mpBoxer->unkE0->mFlags & RPBoxBodyPart::EFlag_Floor) &&
            !(pPart->mpBoxer->unkE4->mFlags & RPBoxBodyPart::EFlag_Floor)) {
            pPart->mFlags |= RPBoxBodyPart::EFlag_FloorFirst;
            pPart->mpBoxer->unkE0->mFlags |= RPBoxBodyPart::EFlag_Floor;
            pPart->mpBoxer->unkE4->mFlags |= RPBoxBodyPart::EFlag_Floor;
        }
        pPart->mFlags |= RPBoxBodyPart::EFlag_Floor;
    }
}

void RPBoxHead::Collider::OnHit(RPUtlCollider* pOther,
                              const RPUtlColliderHit* pHit, f32 step) {
    const RPBoxColliderInfo* pInfo =
        static_cast<const RPBoxColliderInfo*>(pOther->mpUserData);
    nw4r::math::VEC3 pos;
    nw4r::math::VEC3Add(&pos, &mPos, pHit->pPush);

    switch (pInfo->kind) {
    case RPBoxColliderInfo::EKind_Ball: {
        break;
    }

    case RPBoxColliderInfo::EKind_Arm: {
        if (pInfo->side <= 3) {
            CollidePart(mpHead, pHit, pos, step, sArmHitParam);
        }
        break;
    }

    case RPBoxColliderInfo::EKind_Body: {
        TouchFloor(mpHead, pHit, pos, step);
        break;
    }

    }
}

/******************************************************************************
 *
 * RPBoxBody
 *
 ******************************************************************************/

inline RPBoxBody::Collider::Collider(RPBoxBody* pBody, u8 no) {
    RPBoxColliderInfo* pInfo = new RPBoxColliderInfo;
    pInfo->kind = 0;
    pInfo->no = pBody->mpBoxer->unk18;
    pInfo->side = 4;
    pInfo->part = no;
    pInfo->pOwner = pBody;
    mpUserData = pInfo;
}

//! Direction of the main hand along the X axis, right and left
static const s8 sHandSigns[] = {1, -1};

//! Tilt of the hips, from the angle of the boxer: forwards, backwards
static RPBoxCurve sHipFrontCurve(0.0f, 0.0f, 4.0f, 1.0f, 1.0f, -4.0f);
static RPBoxCurve sHipBackCurve(0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0.0f);
static RPBoxCurve sHipTurnCurve(0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f);
static RPBoxCurve sHipSideCurve(0.0f, 0.0f, 4.0f, 1.0f, 1.0f, -4.0f);

/**
 * @brief Tests whether the left hand is the main hand
 */
inline bool IsLeftHand(const RPBoxBoxer* pBoxer) {
    return pBoxer->mModeFlags & RPBoxBoxer::EFlag_LeftHand;
}

/**
 * @brief Gets how far the boxer turned at the start, in half turns
 */
inline f32 GetStartTurn(const RPBoxBoxer* pBoxer) {
    if (pBoxer->unk70 == 0) {
        return 0.25f *
               RPBoxGetRatio(pBoxer->mActionMgr.GetFrame(), 0.0f, 30.0f) *
               sHandSigns[IsLeftHand(pBoxer) ^ 1];
    }
    return 0.0f;
}

RPBoxBoxer::Body::Body(RPBoxBoxer* pBoxer) : RPBoxBodyPart(pBoxer) {}

void RPBoxBody::LoadResource() {
    nw4r::math::_VEC3 lean = {0.5f, 2.0f, 0.5f};
    unk43C.x = lean.x;
    unk43C.y = lean.y;
    unk43C.z = lean.z;
    unk448 = 1.0f;
    unk44C = -0.3f;
    mHipRate = 0.1f;
    unk450 = 0.5f;
    unk454 = 2.0f;
    unk458 = 0.6f;
    nw4r::math::_VEC3 tilt = {-0.8f, 0.0f, 0.6f};
    unk468.x = tilt.x;
    unk468.y = tilt.y;
    unk468.z = tilt.z;
    mChestRate = 0.15f;
    unk47C = 1.0f;
    unk480 = 0.2f;
    unk484 = 0.005f;
    unk488 = 0.9f;
    unk48C = 0.93f;
    unk490 = 0.01f;
    mUpperRadius = 1.6f;
    mLowerRadius = 1.6f;
    unk49C = 1.2f;
    mUpperX = 0.2f;
    mLowerX = 0.5f;
    mUpperY = 0.69f;
    mLowerY = 0.0f;
    unk4B0 = -0.5f;
    mColliderRadius = 1.3f;
    mChestY = 0.88f;
    mHipY = 0.64f;
    unk4C0 = 0.7f;
    unk4C4 = 10;
    unk4C8 = 0.08f;
    unk4CC = 0.12f;
    unk4D0 = 0.1f;
    RPBoxRigidParam param = {
        2.0f, {2.0f, 3.0f, 1.5f}, 4.0f, 8.0f, 0.1f, 0.1f};
    mParam = param;

    unk140 = mpRigid = new RPUtlRigidCollider(SPHERE_MAX);
    mpRigid->CreateColliders<RPBoxBody::Sphere>(this);

    for (int i = 0; i < COLLIDER_MAX; i++) {
        mpColliders[i] = new RPBoxBody::Collider(this, i);
        mpColliders[i]->VF_0xC();
    }

    mpBlendHit = new RPBoxMtxBlendHit();
    mpBlendHit->LoadResource();
}

void RPBoxBody::Reset() {
    RPBoxBodyPart::Reset();

    mWaistMtx.Reset();
    mUpperMtx.Reset();
    PSMTXIdentity(mHipMtx);
    PSMTXIdentity(mPoseMtx);
    PSMTXIdentity(unk3A4);
    PSMTXIdentity(unk374);
    PSMTXIdentity(unk1A8);
    PSMTXIdentity(mChestMtx);
    PSMTXIdentity(unk2A4);
    PSMTXIdentity(mLastMtx);

    mChestMtx._13 = 1.75f;
    unk434 = 1.0f;
    unk414.Reset(EState_Guard);

    for (int i = 0; i < SPHERE_MAX; i++) {
        nw4r::math::VEC3 pos(0.0f, 0.0f, 0.0f);
        f32 radius = 0.0f;
        switch (i) {
        case 0: {
            pos.x = mUpperX;
            pos.y = mUpperY;
            radius = mUpperRadius;
            break;
        }

        case 1: {
            pos.x = -mUpperX;
            pos.y = mUpperY;
            radius = mUpperRadius;
            break;
        }

        case 2: {
            pos.x = mLowerX;
            pos.y = mLowerY;
            radius = mLowerRadius;
            break;
        }

        case 3: {
            pos.x = -mLowerX;
            pos.y = mLowerY;
            radius = mLowerRadius;
            break;
        }
        }
        mpRigid->SetSphere(static_cast<u8>(i), pos, radius);
    }

    mpRigid->init();
    unk140->setMass(mParam.mass);
    unk140->setBoxInertia(mParam.size.x, mParam.size.y, mParam.size.z, 1.0f);

    // The original has these constants too, and never uses them
    nw4r::math::VEC3 center(0.0f, 3.2f, 0.0f);
    nw4r::math::VEC3 size(2.5f, 1.0f, 1.0f);
    unk438 = 0.0f;
    unk410 = 1.0f;
    mTilt = RPUtlDohMath::VEC3_ZERO;
    mpBlendHit->Reset();
}

void RPBoxBody::Calc() {
    RPBoxBodyPart::Calc();

    unk414.Calc(RP_DEBUG_STUB_7::GetFrameStep());
    f32 frame = unk414.GetFrame();

    switch (unk414.GetState()) {
    case EState_Guard: {
        if (frame >= unk4C4) {
            unk410 += unk4C8 * RP_DEBUG_STUB_7::GetFrameStep();
            if (unk410 >= 1.0f) {
                unk410 = 1.0f;
            }
        }
        break;
    }

    case EState_Punch: {
        unk410 -= unk4CC * RP_DEBUG_STUB_7::GetFrameStep();
        if (unk410 <= unk4D0) {
            unk410 = unk4D0;
        }
        break;
    }
    }

    nw4r::math::MTX34 hipMtx;
    nw4r::math::MTX34 turnMtx;
    nw4r::math::MTX34 invMtx;
    nw4r::math::MTX34 chestMtx;
    RPBoxWeave* pWeave = mpBoxer->mpWeave;
    nw4r::math::VEC3 angle(pWeave->unk44.x, GetSign(pWeave->unk44.y) * sHipTurnCurve.Get(nw4r::math::FAbs(pWeave->unk44.y)), GetSign(pWeave->unk44.z) * sHipSideCurve.Get(nw4r::math::FAbs(pWeave->unk44.z)));
    nw4r::math::VEC3 up;
    nw4r::math::VEC3 front;
    nw4r::math::VEC3 axisX;
    nw4r::math::VEC3 axisY;
    nw4r::math::VEC3 axisZ;

    if (angle.x > 0.0f) {
        angle.x = sHipFrontCurve.Get(angle.x);
    } else {
        angle.x = -sHipBackCurve.Get(-angle.x);
    }

    up.x = unk458 * angle.z;
    up.y = 1.0f;
    up.z = -unk450 * angle.x;
    PSVECNormalize(up, up);

    front.x = unk454 * angle.y;
    front.y = 0.0f;
    front.z = 1.0f;
    PSVECNormalize(front, front);

    hipMtx._03 = hipMtx._13 = hipMtx._23 = 0.0f;
    SetAxis(&hipMtx, 0, &RPUtlDohMath::AXIS_XP);
    SetAxis(&hipMtx, 1, &up);
    SetAxis(&hipMtx, 2, &front);
    RPUtlDohMath::MTX34Normalize(&hipMtx, &hipMtx, RPUtlDohMath::AxisOrder_YZ);

    PSMTXRotRad(turnMtx, 'y', NW4R_MATH_PI * GetStartTurn(mpBoxer));
    turnMtx._03 = 0.0f;
    turnMtx._13 = 0.0f;
    turnMtx._23 = 0.25f;

    RPBoxMtxLerpRot(&mHipMtx, mHipRate * RP_DEBUG_STUB_7::GetFrameStep(),
                    &mHipMtx, &hipMtx);
    PSMTXConcat(mHipMtx, turnMtx, mPoseMtx);

    PSMTXInverse(mpBoxer->mpPosture->mMoveMtx, invMtx);
    GetAxis(&axisX, invMtx, 0);
    GetAxis(&axisY, invMtx, 1);
    GetAxis(&axisZ, invMtx, 2);

    nw4r::math::VEC3 chestUp(0.0f, 1.0f, 0.0f);
    nw4r::math::VEC3 chestFront(0.0f, 0.0f, 1.0f);

    f32 side = unk468.z * pWeave->unk44.z;
    chestUp.x += axisX.x * side;
    chestUp.y += axisX.y * side;
    chestUp.z += axisX.z * side;
    f32 tilt = unk468.x * pWeave->unk44.x;
    chestUp.x += axisZ.x * tilt;
    chestUp.y += axisZ.y * tilt;
    chestUp.z += axisZ.z * tilt;
    f32 turn = unk468.y * pWeave->unk44.y;
    chestFront.x += axisX.x * turn;
    chestFront.y += axisX.y * turn;
    chestFront.z += axisX.z * turn;
    PSVECNormalize(chestUp, chestUp);
    PSVECNormalize(chestFront, chestFront);

    SetAxis(&chestMtx, 1, &chestUp);
    SetAxis(&chestMtx, 2, &chestFront);
    RPUtlDohMath::MTX34Normalize(&chestMtx, &chestMtx,
                                 RPUtlDohMath::AxisOrder_YZ);
    RPBoxMtxLerpRot(&mChestMtx, mChestRate * RP_DEBUG_STUB_7::GetFrameStep(),
                    &mChestMtx, &chestMtx);
    PSMTXCopy(mChestMtx, unk1A8);

    for (int i = 0; i <= 1; i++) {
        nw4r::math::VEC3 pos(0.0f, 0.0f, 0.0f);
        switch (i) {
        case 0: {
            pos.x = mUpperX;
            pos.y = mUpperY;
            break;
        }

        case 1: {
            pos.x = -mUpperX;
            pos.y = mUpperY;
            break;
        }
        }
        PSMTXMultVec(unk1A8, pos, pos);
        mpRigid->SetSpherePos(i, pos);
    }
}

void RPBoxBody::VF_0x1C() {
    RPBoxBodyPart::VF_0x1C();
}

void RPBoxBody::AddGravity(f32 accel) {
    mpRigid->mForce.y += accel * mpRigid->mMass;
}

void RPBoxBody::ClearHit() {
    mHitFlags = 0;
    mpRigid->ClearHits();
    for (int i = 0; i < COLLIDER_MAX; i++) {
        mpColliders[i]->ClearHit();
    }
}

void RPBoxBody::CalcSpring() {}

inline void RPBoxBody::CalcColliders() {
    for (int i = 0; i < COLLIDER_MAX; i++) {
        nw4r::math::VEC3 center(0.0f, i == 0 ? mChestY : mHipY, 0.0f);
        if (i == 0) {
            PSMTXMultVec(unk1A8, center, center);
        }
        PSMTXMultVec(mMtx, center, center);
        mpColliders[i]->SetPos(center);
        mpColliders[i]->SetRadius(mColliderRadius);
    }
}

void RPBoxBody::CalcPose() {
    RPBoxBodyPart::CalcPose();

    nw4r::math::MTX34 mtx;
    PSMTXConcat(mpBoxer->mpPosture->unk34, mPoseMtx, mtx);

    RPBoxPosture* pPosture = mpBoxer->mpPosture;
    nw4r::math::VEC3 pos;
    pos.x = pPosture->unk34._03;
    pos.y = pPosture->unk34._13;
    pos.z = pPosture->unk34._23;
    RPBoxVec3Lerp(&unk140->mPos, pPosture->mStandRatio, unk140->mPos, pos);

    // @bug Both rates start from the linear one of the normal speed
    Move(&mtx,
         RPBoxLerp(RP_DEBUG_STUB_7::GetFrameStep(), sSlowRates[0], sRates[0]),
         RPBoxLerp(RP_DEBUG_STUB_7::GetFrameStep(), sSlowRates[0],
                   sRates[1]));
    RPBoxMtxLimit(&mMtx, &mpBoxer->mpPosture->unk34, 0.9f, -1.0f);
    C_QUATMtx(unk140->mRot, mMtx);

    if (mFlags & EFlag_FloorStay) {
        nw4r::math::VEC3 last;
        last.x = mLastMtx._03;
        last.y = mLastMtx._13;
        last.z = mLastMtx._23;
        unk140->mPos.x = last.x;
        unk140->mPos.z = last.z;
    }

    PSMTXConcat(mMtx, unk1A8, mUpperMtx.mFrom);
    mUpperMtx.mRatio = GetMotionRatio();
    mUpperMtx.Calc();
    CalcWaist();
    CalcFront();

    mpRigid->UpdateSpheres(mMtx);
    CalcColliders();
}

void RPBoxBody::ApplyCollision() {
    nw4r::math::VEC3 push;
    if (mpRigid->CalcPush(&push)) {
        Push(push, sPushParam[0], sPushParam[1], 1.0f);
    }
}

void RPBoxBody::CalcMtx() {
    RPBoxBodyPart::CalcMtx();

    if (!(mFlags & EFlag_FloorStay)) {
        PSMTXCopy(mMtx, mLastMtx);
    }

    PSMTXConcat(mMtx, unk1A8, mUpperMtx.mFrom);
    mUpperMtx.mRatio = GetMotionRatio();
    mUpperMtx.Calc();
    CalcWaist();
    CalcFront();
}

void RPBoxBody::CalcWaist() {
    const nw4r::math::VEC3& rPos0 = GetRigidPos(mpBoxer->mpLegs[0]);
    const nw4r::math::VEC3& rPos1 = GetRigidPos(mpBoxer->mpLegs[1]);

    nw4r::math::VEC3 axisX;
    nw4r::math::VEC3 axisY;
    GetAxis(&axisX, mMtx, 0);
    GetAxis(&axisY, mMtx, 1);

    nw4r::math::VEC3 side;
    nw4r::math::VEC3Sub(&side, &rPos0, &rPos1);
    f32 length = PSVECMag(side);
    if (length > 0.0f) {
        nw4r::math::VEC3Scale(&side, &side, 1.0f / length);

        nw4r::math::VEC3 up;
        nw4r::math::VEC3 center;
        nw4r::math::VEC3Add(&center, &rPos0, &rPos1);
        nw4r::math::VEC3Scale(&center, &center, 0.5f);
        nw4r::math::VEC3Sub(&up, &unk140->mPos, &center);
        length = PSVECMag(up);
        if (length > 0.0f) {
            nw4r::math::VEC3Scale(&up, &up, 1.0f / length);
            RPBoxVec3Lerp(&axisX, 0.5f, axisX, side);
            RPBoxVec3Lerp(&axisY, 0.5f, axisY, up);
            PSVECNormalize(axisX, axisX);
            PSVECNormalize(axisY, axisY);
            SetAxis(&mWaistMtx.mFrom, 0, &axisX);
            SetAxis(&mWaistMtx.mFrom, 1, &axisY);
            RPUtlDohMath::MTX34Normalize(&mWaistMtx.mFrom, &mWaistMtx.mFrom,
                                         RPUtlDohMath::AxisOrder_XY);
        }
    }

    RPBoxMtxLimit(&mWaistMtx.mFrom, &mMtx, 0.5f, 0.8f);
    mWaistMtx.mFrom._03 = unk140->mPos.x;
    mWaistMtx.mFrom._13 = unk140->mPos.y;
    mWaistMtx.mFrom._23 = unk140->mPos.z;
    mWaistMtx.mRatio = GetMotionRatio();
    mWaistMtx.Calc();
}

/**
 * @brief Moves a point onto a plane
 *
 * @param[in,out] pPos Point
 * @param rNormal Normal of the plane
 * @param dist Distance of the plane from the origin
 */
inline void ProjectPlane(nw4r::math::VEC3* pPos,
                         const nw4r::math::VEC3& rNormal, f32 dist) {
    f32 depth = nw4r::math::VEC3Dot(&rNormal, pPos) - dist;
    pPos->x -= depth * rNormal.x;
    pPos->y -= depth * rNormal.y;
    pPos->z -= depth * rNormal.z;
}

void RPBoxBody::CalcFront() {
    nw4r::math::MTX34 mtx;
    nw4r::math::MTX34 invMtx;
    nw4r::math::MTX34 turnMtx;
    nw4r::math::VEC3 pos;
    nw4r::math::VEC3 axisX;
    nw4r::math::VEC3 axisY;
    nw4r::math::VEC3 axisZ;
    GetAxis(&axisX, mMtx, 0);
    GetAxis(&axisY, mMtx, 1);
    GetAxis(&axisZ, mMtx, 2);
    PSMTXInverse(mMtx, invMtx);

    RPBoxBoxer* pBoxer = mpBoxer;
    nw4r::math::VEC3 boxerX;
    nw4r::math::VEC3 boxerY;
    nw4r::math::VEC3 boxerZ;
    GetAxis(&boxerX, pBoxer->mMtx, 0);
    GetAxis(&boxerY, pBoxer->mMtx, 1);
    GetAxis(&boxerZ, pBoxer->mMtx, 2);

    PSMTXRotAxisRad(turnMtx, boxerY,
                    unk44C * (NW4R_MATH_PI * GetStartTurn(mpBoxer)));

    nw4r::math::VEC3 local;
    nw4r::math::VEC3TransformNormal(&local, &mpBoxer->mInvMtx, &axisY);
    mTilt.x = axisY.x;
    mTilt.z = axisY.z;

    ProjectPlane(&axisX, boxerY, 0.0f);
    PSVECMag(axisX);
    PSVECNormalize(axisX, axisX);
    RPBoxVec3Lerp(&axisX, 0.5f, axisX, boxerX);
    f32 length = PSVECMag(axisX);
    if (length > 0.0f) {
        nw4r::math::VEC3Scale(&axisX, &axisX, 1.0f / length);
        ProjectPlane(&axisZ, boxerY, 0.0f);
        length = PSVECMag(axisZ);
        if (length > 0.0f) {
            nw4r::math::VEC3Scale(&axisZ, &axisZ, 1.0f / length);
            SetAxis(&mtx, 0, &axisX);
            SetAxis(&mtx, 1, &boxerY);
            SetAxis(&mtx, 2, &axisZ);

            nw4r::math::VEC3 up;
            up.x = mMtx._01;
            up.y = mMtx._11;
            up.z = mMtx._21;
            nw4r::math::VEC3 waistUp;
            waistUp.x = mpBoxer->unkE4->mWaistMtx.mMtx._01;
            waistUp.y = mpBoxer->unkE4->mWaistMtx.mMtx._11;
            waistUp.z = mpBoxer->unkE4->mWaistMtx.mMtx._21;
            nw4r::math::VEC3 bodyUp;
            bodyUp.x = mpBoxer->unkE4->mMtx._01;
            bodyUp.y = mpBoxer->unkE4->mMtx._11;
            bodyUp.z = mpBoxer->unkE4->mMtx._21;
            RPBoxVec3Lerp(&up, 0.8f, bodyUp, waistUp);
            PSVECNormalize(up, up);

            SetAxis(&unk3A4, 0, &axisX);
            SetAxis(&unk3A4, 1, &up);
            RPUtlDohMath::MTX34Normalize(&unk3A4, &unk3A4,
                                         RPUtlDohMath::AxisOrder_YX);
        }
    }

    PSMTXConcat(mtx, turnMtx, mtx);

    RPBoxWeave* pWeave = mpBoxer->mpWeave;
    const nw4r::math::VEC3& rPos = GetRigidPos(this);
    f32 height = unk43C.y;
    pos.x = axisY.x * height + rPos.x;
    pos.y = axisY.y * height + rPos.y;
    pos.z = axisY.z * height + rPos.z;
    f32 leanX = unk43C.x * pWeave->mLean.x;
    pos.x += boxerX.x * leanX;
    pos.y += boxerX.y * leanX;
    pos.z += boxerX.z * leanX;
    f32 leanZ = unk43C.z * pWeave->mLean.z;
    pos.x += boxerZ.x * leanZ;
    pos.y += boxerZ.y * leanZ;
    pos.z += boxerZ.z * leanZ;
    mtx._03 = pos.x;
    mtx._13 = pos.y;
    mtx._23 = pos.z;
    unk374 = mtx;

    mTilt.y = 0.0f;
    unk3A4._03 = unk140->mPos.x;
    unk3A4._13 = unk140->mPos.y;
    unk3A4._23 = unk140->mPos.z;
}

void RPBoxBody::SetHitFlag(u32 flag) {
    mHitFlags |= flag;
    unk13C |= flag;
}

BOOL RPBoxBody::IsState(int state) {
    return RPBoxBodyPart::IsState(state);
}

void RPBoxBody::Sphere::VF_0xC() {
    RPBoxColliderInfo* pInfo = new RPBoxColliderInfo;
    pInfo->kind = 0;
    pInfo->no = mpBody->mpBoxer->unk18;
    pInfo->side = 3;
    pInfo->part = mNo;
    pInfo->pOwner = mpBody;
    mpUserData = pInfo;
}

void RPBoxBody::Sphere::ClearHit() {
    mState = EState_None;
    mPush.x = mPush.y = mPush.z = mPushOther.x = mPushOther.y = mPushOther.z =
        0.0f;
}

void RPBoxBody::Sphere::OnHit(RPUtlCollider* pOther, const RPUtlColliderHit* pHit,
                            f32 step) {
    const RPBoxColliderInfo* pInfo =
        static_cast<const RPBoxColliderInfo*>(pOther->mpUserData);
    nw4r::math::VEC3 pos;
    nw4r::math::VEC3Add(&pos, &mPos, pHit->pPush);

    switch (pInfo->kind) {
    case RPBoxColliderInfo::EKind_Arm: {
        if (pInfo->side <= 3) {
            CollidePart(mpBody, pHit, pos, step, sArmHitParam);
        }
        break;
    }

    case RPBoxColliderInfo::EKind_Body: {
        TouchFloor(mpBody, pHit, pos, step);
        break;
    }
    }
}

void RPBoxBody::Collider::OnHit(RPUtlCollider* /* pOther */,
                              const RPUtlColliderHit* pHit, f32 /* step */) {
    nw4r::math::VEC3 pos;
    nw4r::math::VEC3Add(&pos, &mPos, pHit->pPush);
}

/******************************************************************************
 *
 * RPBoxArm
 *
 ******************************************************************************/

RPBoxBoxer::Arm::Arm(RPBoxBoxer* pBoxer, int side)
    : RPBoxBodyPart(pBoxer), mSide(static_cast<ESide>(side)), mPunch(side != 0), mpBlendLoop(NULL),
      mpBlendArm(NULL) {
    mpPosHistory = new RPUtlRingBuffer<nw4r::math::VEC3>(20);
    mpTiltHistory = new RPUtlRingBuffer<nw4r::math::VEC3>(20);
}

void RPBoxArm::LoadResource() {
    // NOTE: A guess. The original has these constants here and never uses them
    nw4r::math::_VEC3 offset = {-0.5f, -1.0f, 3.0f};
    f32 damping = 6.0f;
    f32 spring = 4.0f;

    unk140 = new RPUtlRigid();
    unk140->init();

    mpCollider = new RPBoxArm::Collider(this);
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

// The sides that are compared here have to be enums (RPBoxSide): with int getters
// the side of the combination is loaded before the branch on combo, and the operands
// of the compare with the main side come out swapped. isFree has to come from an
// inline.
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
            BOOL isFree = IsFreePunch();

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
                         combo, input.power, one, mpBoxer->GetNearRatio());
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
    f32 punch = mpBoxer->unk3CC;
    if (0.0f != punch) {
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
        mFlags2 &= ~EFlag2_2;
        mActionMgr.ChangeState(EAction_7);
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
    mFlags &= ~(EFlag_Hit | EFlag_HitBall);
    mFlags &= ~EFlag_FloorFirst;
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
        RPBoxArm* pOther = mpBoxer->GetArmStep(mSide == 0);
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
            RPBoxArm* pOther = mpBoxer->GetArmStep(mSide == 0);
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
    nw4r::math::VEC3 pos;
    const nw4r::math::VEC3& rPos = GetRigidPos(this);
    pos.x = x.x * offsetX + rPos.x;
    pos.y = x.y * offsetX + rPos.y;
    pos.z = x.z * offsetX + rPos.z;
    f32 offsetZ = pOwner->unk220.z;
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

void RPBoxArm::ApplyCollision() {
    if (mpCollider->mState != RPUtlCollider::EState_Hit) {
        return;
    }

    nw4r::math::VEC3 push;
    mpCollider->GetPush(&push);
    Push(push, sPushParam[0], sPushParam[1], 1.0f);

    if (mPunchMgr.GetState() == EPunch_Hit &&
        mPunch.mResult != RPBoxPunch::EResult_None &&
        mPunch.mResult != RPBoxPunch::EResult_Ball) {
        nw4r::math::VEC3Add(&mTargetPose.pos, &push, &mTargetPose.pos);
    }
}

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

    mUpperMtx.mRatio = mLowerMtx.mRatio = GetMotionRatio();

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

void RPBoxArm::TouchArm(RPBoxArm* pArm) {
    u32 flag = pArm->GetSideFlag();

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
        BOOL result;
        BOOL isStay;
        isStay = result = FALSE;
        if (mPunchMgr.mState == EPunch_12 &&
            mPunchMgr.mNextState ==
                static_cast<EPunch>(RPBoxStateMgr<EPunch>::STATE_NONE)) {
            isStay = TRUE;
        }
        if (isStay && !(mFlags2 & EFlag2_24)) {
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

/**
 * @brief Subtracts two positions
 */
inline void Sub(nw4r::math::VEC3* pOut, const nw4r::math::VEC3& rA,
                const nw4r::math::VEC3& rB) {
    nw4r::math::VEC3Sub(pOut, &rA, &rB);
}

/**
 * @brief Moves a position along an axis
 */
inline void AddScaled(nw4r::math::VEC3* pPos, const nw4r::math::VEC3& rAxis,
                      f32 scale) {
    pPos->x += rAxis.x * scale;
    pPos->y += rAxis.y * scale;
    pPos->z += rAxis.z * scale;
}

/**
 * @brief Moves a point onto a plane, see ProjectPlane
 */
inline void GetPlanePoint(nw4r::math::VEC3* pOut, const nw4r::math::VEC3& rPos,
                          const nw4r::math::VEC3& rNormal, f32 dist) {
    f32 depth = nw4r::math::VEC3Dot(&rNormal, &rPos) - dist;
    pOut->x = rPos.x - depth * rNormal.x;
    pOut->y = rPos.y - depth * rNormal.y;
    pOut->z = rPos.z - depth * rNormal.z;
}

void RPBoxArm::CalcGuardPos(nw4r::math::VEC3* pPos,
                            const nw4r::math::VEC3* pTilt) const {
    RPBoxBoxer* pBoxer = mpBoxer;
    nw4r::math::VEC3 tilt = *pTilt;

    if (tilt.y > 0.0f) {
        tilt.y = sGuardUpCurve.Get(tilt.y);
    } else {
        tilt.y = -sGuardDownCurve.Get(-tilt.y);
    }
    if (tilt.y < -1.0f) {
        tilt.y = -1.0f;
    } else if (tilt.y > 1.0f) {
        tilt.y = 1.0f;
    }

    f32 lean = pBoxer->unk10C - pBoxer->unk270;
    if (lean < 0.0f) {
        lean = 0.0f;
    }
    tilt.x += gRPBoxSideSigns[mSide] * (-lean * pBoxer->unk274);
    if (tilt.x < -1.0f) {
        tilt.x = -1.0f;
    } else if (tilt.x > 1.0f) {
        tilt.x = 1.0f;
    }

    nw4r::math::VEC3 axisZ;
    nw4r::math::VEC3 axisX;
    nw4r::math::VEC3 axisY;
    RPBoxMtxGetAxes(&pBoxer->mpPosture->unk34, &axisX, &axisY, &axisZ);

    f32 shoulder = nw4r::math::VEC3Dot(&mShoulderPos, &axisZ);
    f32 depth;
    if (tilt.z > 0.0f) {
        depth = tilt.z *
                (2.5f +
                 (nw4r::math::VEC3Dot(&mpBoxer->unkE0->unk140->mPos, &axisZ) -
                  shoulder));
    } else {
        depth = tilt.z *
                (3.5f +
                 (nw4r::math::VEC3Dot(&mpBoxer->unkE4->unk140->mPos, &axisZ) -
                  shoulder));
        if (depth < 0.0f) {
            depth = 0.0f;
        }
    }

    const RPBoxGuardParam& rParam = pBoxer->mGuardParam;
    f32 tiltY = tilt.y;
    f32 bodyLean = mpBoxer->mpWeave->unk44.z;
    f32 limitY = tiltY > 0.0f ? rParam.outside.y : rParam.inside.y;
    f32 limitX = gRPBoxSideSigns[mSide] * tilt.x > 0.0f ? rParam.outside.x
                                                        : rParam.inside.x;
    nw4r::math::VEC3 limit(limitX, limitY, 0.0f);
    f32 cross = gRPBoxSideSigns[mSide] * bodyLean >= 0.0f ? rParam.cross.x : 0.0f;
    int punch = mPunchMgr.GetState();

    nw4r::math::VEC3Scale(pPos, &axisX, limit.x * tilt.x + bodyLean * cross);
    AddScaled(pPos, axisY, tiltY * limit.y);
    AddScaled(pPos, axisZ, depth);

    if (punch == EPunch_8 || punch == EPunch_7 || punch == EPunch_13) {
        // Follow the arm that touches this one, in the plane of the boxer
        nw4r::math::VEC3 diff;
        nw4r::math::VEC3 target;
        nw4r::math::VEC3 move;
        const nw4r::math::VEC3& rPos = GetRigidPos(this);
        const nw4r::math::VEC3& rOther =
            GetRigidPos(mpBoxer->mpOpponent->mpArms[mTouchSide]);
        nw4r::math::VEC3 front;
        front.x = mpBoxer->mMtx._02;
        front.y = mpBoxer->mMtx._12;
        front.z = mpBoxer->mMtx._22;
        Sub(&diff, rOther, rPos);
        ProjectPlane(&diff, front, 0.0f);

        nw4r::math::VEC3Add(&target, &rPos, &diff);
        nw4r::math::VEC3Sub(&target, &target, &mShoulderPos);
        nw4r::math::VEC3Sub(&move, &target, pPos);
        f32 length = PSVECMag(move);
        if (length > pBoxer->unk39C) {
            f32 scale = pBoxer->unk39C / length;
            pPos->x += move.x * scale;
            pPos->y += move.y * scale;
            pPos->z += move.z * scale;
        } else {
            *pPos = target;
        }
    }
}

void RPBoxArm::CalcGuardMtx(nw4r::math::MTX34* pMtx,
                            const nw4r::math::VEC3* pAngle) const {
    nw4r::math::VEC3 axisY;
    nw4r::math::VEC3 axisX;
    axisY.x = 0.0f;
    nw4r::math::SinCosRad(&axisY.z, &axisY.y, NW4R_MATH_PI * pAngle->x);

    s8 signX = gRPBoxSideSigns[mSide];
    axisX.z = 0.0f;
    nw4r::math::SinCosRad(&axisX.y, &axisX.x,
                          NW4R_MATH_PI * (pAngle->z * signX));
    PSVECNormalize(axisX, axisX);

    RPBoxMtxSetAxes(pMtx, &axisX, &axisY, &RPUtlDohMath::AXIS_ZP);
    RPUtlDohMath::MTX34Normalize(pMtx, pMtx, RPUtlDohMath::AxisOrder_YX);

    s8 signZ = gRPBoxSideSigns[mSide];
    pMtx->_03 = pMtx->_13 = pMtx->_23 = 0.0f;
    nw4r::math::MTX34 turnMtx;
    PSMTXRotRad(turnMtx, 'z', NW4R_MATH_PI * (signZ * pAngle->y));
    PSMTXConcat(*pMtx, turnMtx, *pMtx);
}

/**
 * @brief Interpolates between two turns, the short way round
 */
inline void LerpTurn(f32* pOut, f32 ratio, f32 from, f32 to) {
    *pOut = RPBoxWrapTurn(ratio * RPBoxWrapTurn(to - from) + from);
}

/**
 * @brief Adds two turns
 */
inline void AddTurn(f32* pTurn, const f32& add) {
    *pTurn = RPBoxWrapTurn(*pTurn + add);
}

void RPBoxArm::CalcGuardPose(RPBoxPose* pPose) const {
    RPBoxBoxer* pBoxer = mpBoxer;
    const RPBoxGuardParam& rParam = pBoxer->mGuardParam;
    nw4r::math::VEC3 ratio = mAngle;
    nw4r::math::VEC3 angle;

    if (ratio.y >= 0.0f) {
        LerpTurn(&angle.x, ratio.y, rParam.midAngle.x, rParam.maxAngle.x);
    } else {
        LerpTurn(&angle.x, -ratio.y, rParam.midAngle.x, rParam.minAngle.x);
    }

    f32 max = mSide == 0 ? rParam.maxAngle.z : rParam.minAngle.z;
    f32 min = mSide == 0 ? rParam.minAngle.z : rParam.maxAngle.z;
    if (ratio.x >= 0.0f) {
        LerpTurn(&angle.z, ratio.x, rParam.midAngle.z, max);
    } else {
        LerpTurn(&angle.z, -ratio.x, rParam.midAngle.z, min);
    }

    if (ratio.z >= 0.0f) {
        LerpTurn(&angle.y, ratio.z, rParam.midAngle.y, rParam.maxAngle.y);
    } else {
        LerpTurn(&angle.y, -ratio.z, rParam.midAngle.y, rParam.minAngle.y);
    }

    if (mPunchMgr.GetState() == EPunch_8) {
        const nw4r::math::VEC3& rTurn =
            mTouchRight * gRPBoxSideSigns[mSide] < 0.0f ? pBoxer->unk384
                                                        : pBoxer->unk390;
        AddTurn(&angle.x, rTurn.x);
        AddTurn(&angle.y, rTurn.y);
        AddTurn(&angle.z, rTurn.z);
    } else if (GetOther()->mActionMgr.GetState() == EAction_Punch) {
        angle = static_cast<const nw4r::math::_VEC3&>(pBoxer->unk27C);
    }

    f32 lean = mpBoxer->mpWeave->unk44.z;
    if ((lean < 0.0f && mSide == 1) || (lean > 0.0f && mSide == 0)) {
        angle.z *= RPBoxLerp(nw4r::math::FAbs(lean), 1.0f, pBoxer->unk23C);
    }
    CalcGuardMtx(&pPose->mtx, &angle);

    f32 height;
    if (mTilt.y <= -1.0f) {
        height = 0.0f;
    } else if (mTilt.y >= 1.0f) {
        height = 1.0f;
    } else {
        height = (mTilt.y - -1.0f) / 2.0f;
    }
    nw4r::math::VEC3 tilt(
        mTilt.x,
        RPBoxLerp(height, -1.0f,
                  RPBoxLerp(mpBoxer->mpStamina->GetSmoothSq(), pBoxer->unk214,
                            1.0f)),
        mTilt.z);
    CalcGuardPos(&pPose->pos, &tilt);
}

void RPBoxArm::CalcTargets(nw4r::math::VEC3* pTargets) const {
    RPBoxBoxer* pBoxer = mpBoxer;
    nw4r::math::VEC3 pos(mShoulderPos.x, mGuardPos.y, mGuardPos.z);

    nw4r::math::VEC3 axisX;
    nw4r::math::VEC3 axisY;
    nw4r::math::VEC3 axisZ;
    RPBoxMtxGetAxes(&pBoxer->mMtx, &axisX, &axisY, &axisZ);

    // The sign is not used. The local is needed again below for the front
    f32 value = gRPBoxSideSigns[mSide];
    nw4r::math::VEC3 dir;
    nw4r::math::VEC3 tilt(
        gRPBoxSideSigns[mSide] *
            RPBoxLerp(sPunchNearCurve.Get(1.0f - mpBoxer->unk108), -1.0f, 1.0f),
        mSmoothTilt.y, mSmoothTilt.z);

    RPBoxWeave* pWeave = mpBoxer->mpWeave;
    ESide leanSide =
        pWeave->mLean.x >= 0.0f ? RPBoxSide_Right : RPBoxSide_Left;
    f32 leanX = GetSign(pWeave->mLean.x) *
                sPunchLeanCurve.Get(nw4r::math::FAbs(pWeave->mLean.x));

    value = tilt.z * pBoxer->unk2B8.z + 100.0f;
    f32 height = tilt.y > 0.0f ? sPunchUpCurve.Get(tilt.y)
                               : -sPunchDownCurve.Get(-mTilt.y);
    nw4r::math::VEC3 offset(
        tilt.x * pBoxer->unk2B8.x +
            leanX * (mSide == leanSide ? sLeanReach[0] : sLeanReach[1]),
        pBoxer->unk2B8.y * height + pBoxer->unk2D0, value);

    dir.x = axisX.x * offset.x + axisY.x * offset.y + axisZ.x * offset.z;
    dir.y = axisX.y * offset.x + axisY.y * offset.y + axisZ.y * offset.z;
    dir.z = axisX.z * offset.x + axisY.z * offset.y + axisZ.z * offset.z;

    nw4r::math::VEC3 hitDir = dir;
    if (mpBoxer->unk70 != 3) {
        RPBoxHitTarget* pTarget = NULL;
        if (mpBoxer->mpOpponent != NULL) {
            pTarget = mpBoxer->mpOpponent;
        }
        if (pTarget != NULL) {
            pTarget->GetTarget(&hitDir, pos, axisZ);
        }
    }

    f32 reach = pBoxer->unk30C + mPunch.GetReach(0);
    if (mpBoxer->unk70 == 3) {
        reach *= 0.5f;
    }
    f32 depth = nw4r::math::VEC3Dot(&axisZ, &hitDir);
    if (depth > reach) {
        depth = reach;
    }

    for (int i = 0; i < 3; i++) {
        nw4r::math::VEC3 end;
        switch (i) {
        case 0: {
            GetPlanePoint(&end, dir, axisZ, depth);
            break;
        }

        case 1: {
            GetPlanePoint(&end, hitDir, axisZ, depth);
            break;
        }

        case 2: {
            GetPlanePoint(&end, dir, axisZ, pBoxer->unk30C + mPunch.GetReach(1));
            break;
        }
        }
        nw4r::math::VEC3Add(&pTargets[i], &pos, &end);
    }
}

f32 RPBoxArm::GetPunchFrame() const {
    if (mPunchMgr.GetState() == EPunch_Back) {
        return 2.0f + (1.0f - RPBoxLerp(mPunchRatio, 0.0f, mPunch.mHitRatio));
    }

    if (mPunch.GetStopRatio() > 0.0f) {
        f32 hitRatio = mPunch.GetHitRatio();
        return hitRatio + RPBoxLerp(mPunch.GetStopRatio(),
                                    mPunch.GetHitRatioMax() - hitRatio, 1.0f);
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

void RPBoxArm::Collider::VF_0xC() {
    RPBoxColliderInfo* pInfo = new RPBoxColliderInfo;
    pInfo->kind = 0;
    pInfo->no = mpArm->mpBoxer->unk18;
    pInfo->side = 0;
    pInfo->part = mpArm->GetSide();
    pInfo->pOwner = mpArm;
    mpUserData = pInfo;
    mSpeed = 0.0f;
}

/**
 * @brief Raises the damage of a punch by the power of the punch that it met
 */
inline void AddCounterPower(RPBoxPunch* pPunch, f32 power) {
    pPunch->mFlags |= RPBoxPunch::EFlag_3;
    pPunch->unkE0 = power;
}

// The partial results of the test for a punch come from the inline in it.
void RPBoxArm::Collider::OnHit(RPUtlCollider* pOther,
                               const RPUtlColliderHit* pHit, f32 step) {
    RPBoxArm* pOwnArm = mpArm;
    // NOTE: The pointer has to be const, which picks its register
    const RPBoxColliderInfo* const pOwn =
        static_cast<RPBoxColliderInfo*>(GetUserData());
    const RPBoxColliderInfo* pInfo =
        static_cast<RPBoxColliderInfo*>(pOther->GetUserData());
    nw4r::math::VEC3 pos;
    nw4r::math::VEC3Add(&pos, &mPos, pHit->pPush);

    bool isOther = (pInfo->kind == RPBoxColliderInfo::EKind_Arm &&
                    pInfo->no != pOwn->no) ||
                   pInfo->kind != RPBoxColliderInfo::EKind_Arm;
    bool isPunch = pOwnArm->IsPunch() && mpArm->mPunch.mResult == 0 &&
                   isOther && mpArm->mPunch.mKind != 5;

    nw4r::math::VEC3 normal;
    f32 speed = 0.0f;
    nw4r::math::VEC3Scale(&normal, &pHit->normal, step);
    f32 length = PSVECMag(normal);
    if (length > 0.0f) {
        nw4r::math::VEC3Scale(&normal, &normal, 1.0f / length);
    }

    if (isPunch && pInfo->side != 7) {
        // Only the front of the glove can hit
        nw4r::math::VEC3 dir;
        nw4r::math::VEC3 up;
        up.x = mpArm->mpBoxer->mMtx._01;
        up.y = mpArm->mpBoxer->mMtx._11;
        up.z = mpArm->mpBoxer->mMtx._21;
        GetPlanePoint(&dir, normal, up, 0.0f);
        length = PSVECMag(dir);
        if (length > 0.0f) {
            f32 cos = nw4r::math::VEC3Dot(&mpArm->mPunch.mDir, &dir) / length;
            speed = 1.0f - RPBoxGetRatio(cos, -1.0f, -0.1f);
        }
        if (speed <= 0.0f) {
            isPunch = false;
        }
    }

    RPBoxHitTarget* pTarget = NULL;
    int result = RPBoxPunch::EResult_None;

    switch (pInfo->kind) {
    case RPBoxColliderInfo::EKind_Arm: {
        RPBoxBodyPart* pPart = NULL;
        bool isStop = false;

        switch (pInfo->side) {
        case 0: {
            if (!isPunch) {
                break;
            }

            RPBoxArm* pArm = static_cast<RPBoxArm*>(pInfo->pOwner);
            switch (pArm->mActionMgr.GetState()) {
            case RPBoxArm::EAction_Guard: {
                if (pArm->GetOther()->mActionMgr.GetState() ==
                    RPBoxArm::EAction_Guard) {
                    result = RPBoxPunch::EResult_Glove;
                    pArm->mTouchSide = mpArm->mSide;
                    nw4r::math::VEC3 axisX;
                    axisX.x = pArm->mMtx._00;
                    axisX.y = pArm->mMtx._10;
                    axisX.z = pArm->mMtx._20;
                    pArm->mTouchRight = nw4r::math::VEC3Dot(&axisX, &normal);
                }
                break;
            }

            case RPBoxArm::EAction_Punch: {
                if (RPBoxScene::GetInstance()->GetDirector()->IsFlag(
                        RPBoxDirector::EStatus_2) &&
                    pArm->mPunchMgr.GetState() == RPBoxArm::EPunch_Go) {
                    result = RPBoxPunch::EResult_Block;
                }
                break;
            }

            case RPBoxArm::EAction_4: {
                result = RPBoxPunch::EResult_Cross;
                break;
            }

            case RPBoxArm::EAction_8:
            case RPBoxArm::EAction_9: {
                if (mpArm->mPunch.mResult == 0) {
                    if (pArm->IsState(8)) {
                        pArm->mFlags2 |= RPBoxArm::EFlag2_24;
                        result = RPBoxPunch::EResult_7;
                    } else {
                        pArm->mFlags2 |= RPBoxArm::EFlag2_25;
                        result = RPBoxPunch::EResult_8;
                    }
                }
                break;
            }
            }

            if (result != RPBoxPunch::EResult_None) {
                pPart = pArm;
                isStop = true;
            }
            break;
        }

        case 2: {
            if (isPunch) {
                pPart = static_cast<RPBoxBodyPart*>(pInfo->pOwner);
                if (pInfo->part == 2) {
                    isStop = true;
                } else {
                    result = RPBoxPunch::EResult_Head;
                }
            }
            break;
        }

        case 3: {
            if (isPunch) {
                pPart = static_cast<RPBoxBodyPart*>(pInfo->pOwner);
                result = RPBoxPunch::EResult_Body;
            }
            break;
        }

        case 4: {
            if (isPunch) {
                pPart = static_cast<RPBoxBodyPart*>(pInfo->pOwner);
                isStop = true;
            }
            break;
        }

        case 7: {
            if (isPunch) {
                pTarget = mpArm->mpBoxer->mpOpponent;
                result = RPBoxPunch::EResult_Ball;
                isStop = true;
            }
            break;
        }
        }

        if (pPart != NULL) {
            RPBoxBoxer* pBoxer = pPart->mpBoxer;

            if (isStop && pBoxer->mpHitBy == NULL) {
                pBoxer->mpHitBy = pPart;
                mSpeed = speed;

                if (!(mpArm->mPunch.mFlags & RPBoxPunch::EFlag_7)) {
                    f32 power = pBoxer->GetHitArm()->mPunch.GetPower();
                    if (pBoxer->IsAction(38)) {
                        AddCounterPower(&mpArm->mPunch, power);
                    }
                }

                if (result == RPBoxPunch::EResult_7 ||
                    result == RPBoxPunch::EResult_8) {
                    pTarget = pBoxer;
                }
            } else if (pBoxer->mpHitBy != NULL && pBoxer->mpHitBy == pPart) {
                pTarget = pBoxer;
                pPart->mFlags |= RPBoxBodyPart::EFlag_Hit;
            }
        }

        if (result == RPBoxPunch::EResult_None && pInfo->side <= 3) {
            CollidePart(mpArm, pHit, pos, step, sArmHitParam);
        }
        break;
    }

    case RPBoxColliderInfo::EKind_Body: {
        TouchFloor(mpArm, pHit, pos, step);
        break;
    }

    case RPBoxColliderInfo::EKind_Sandbag: {
        if (isPunch) {
            RPBoxSandbagBag* pBag =
                static_cast<RPBoxSandbagBag*>(pInfo->pOwner);
            RPBoxSandbagBag::sHitNo = pInfo->part;
            mSpeed = speed;
            if (pBag->IsAlive()) {
                pTarget = pBag;
                result = RPBoxPunch::EResult_Sandbag;
            }
        }
        break;
    }
    }

    if (pTarget != NULL && result != RPBoxPunch::EResult_None) {
        mpArm->mPunch.Hit(pTarget, result, &mPos, &pOther->mPos, mSpeed);
        mpArm->mFlags2 |= RPBoxArm::EFlag2_5;
        if (result != RPBoxPunch::EResult_Ball) {
            mpArm->mFlags2 |= RPBoxArm::EFlag2_6;
            if (result == RPBoxPunch::EResult_Block) {
                mpArm->mFlags2 |= RPBoxArm::EFlag2_11;
            }
        }
    }
}

/******************************************************************************
 *
 * RPBoxBlendMgr
 *
 ******************************************************************************/

//! Frame of the motion that shows the hit, for each kind of punch
static const u16 sHitFrames[] = {9, 19, 19, 19, 19, 9};
//! Another frame for each kind. The original has it too, and never uses it: it
//! takes the length from sHitFrames as well (maybe a bug)
static const u16 sEndFrames[] = {11, 21, 21, 21, 20, 11};

/**
 * @brief Moves a part to the motion, but never back to the simulation
 */
inline void LowerBlendRatio(RPBoxBodyPart* pPart, f32 ratio) {
    if (pPart->GetBlendRatio() > ratio) {
        pPart->SetBlendRatio(ratio);
    }
}

RPBoxBoxer::BlendMgr::BlendMgr(RPBoxBoxer* pBoxer) : mpBoxer(pBoxer) {}

// TODO: Only the registers of the boxer and the arm index in case EMotion_8
// differ. 100 forms tried, also with getters for the arm, its index and the kind
// of punch, and a search with match.py permute. Closest lead: the index in an
// ESide local and `RPBoxArm** p = mpBoxer->mpArms; p += side;` written here, not
// in GetArmStep. Then the boxer and the index are right, but p and mLength swap
// r7 and r8 (12 lines too). Two searches from that form found nothing. Getters for
// mLength and unk3CC change nothing there, or load mLength twice (40 lines).
// Later, about 5400 more forms: getters by value and by reference, free and member
// inlines for the arm, index types, and the locals declared at the top. None is below
// 12 lines. Only `ppArm += side` kept the addi of mpArms apart from the lwzx; the
// forms with [] or `mpArms + side` that ran folded it. With the pointer as a local of
// this function, mLength always got r7.
// Static inline getters that return a named local (for the hit arm, the array, the
// index, the kind of punch and mLength) give the same two codes, or load mLength
// twice (40 lines or more).
// Later, about 900 forms with the register of each value printed. The four values
// (boxer, index, pointer, mLength) need r5 to r8 in this order. mLength takes r7 as
// soon as it is coloured before the last of the other three: it is coloured after
// inline locals and after the shared load of mpBoxer, but before every named local
// of this function, at block or at function scope. So the ESide local gives the
// boxer and the index, and the pointer then comes too late. A wrapper class around
// mpArms folds the addi away, and other types for unk3D4 change nothing.
// Closest new lead: `int total = mLength; int length = total;` with total, not
// mLength, in the last RPBoxLerp, together with the ESide local and the pointer
// local. Then all four registers are right, but the two conversions of that
// RPBoxLerp swap their stack slots and hit moves from r5 to r7 (34 lines).
// With the sides typed as RPBoxSide (also unk3D4, an RPBoxSide local without a cast)
// the same codes come out. The two cases go together: mLength gets r8 only when hit
// is converted before it in that RPBoxLerp, and then hit is r7. A local for mLength
// in the case, at its start or next to the call, and a getter for it change nothing.
// Round 7, with tools/mwcc_trace.py: the original needs two things in this case.
// 1. The index must be a temporary of the arm inline, numbered above its pointer:
//    `Arm* GetArmStepE(RPBoxSide side)` with the same body as GetArmStep, called with
//    `static_cast<RPBoxSide>(mpBoxer->unk3D4)`. The conversion to the enumeration
//    keeps the parameter alive (an int parameter is folded into the load).
// 2. The first load of mpBoxer in the case must not be the shared temporary of the
//    optimizer, but a load of its own that the back end merges later: then the boxer
//    is numbered at the place of that statement, above the index.
// Both together match the function and the unit (SAFE), but 2 was only reached with
// a cast of `this` that does nothing:
// `f32 ratio = static_cast<BlendMgr*>(this)->mpBoxer->unk3CC;` (also const_cast, a
// C cast, or a local `BlendMgr& self = *this;`). Not committed for that reason.
// Forms that do NOT separate the load: getters (const or not, by value, pointer or
// reference), free and static inlines that take the manager or the boxer, a base
// class that holds mpBoxer, a qualified name, a reference to the boxer or to the
// member, an empty do-while or a label between the statements. A read through
// `const BlendMgr*` separates it, but the back end then keeps two loads.
void RPBoxBlendMgr::Calc() {
    mMotionMgr.Calc(RP_DEBUG_STUB_7::GetFrameStep());
    if (0.0f == mMotionMgr.GetFrame()) {
        if (mMotionMgr.GetState() == EMotion_None) {
            unk44 = 0;
            mStateMgr.Reset(EState_None);
        } else {
            mStateMgr.Reset(EState_Play);
        }
        mFrame = 0.0f;
        mSpeed = 1.0f;
        mLength = -1;
        mRatio = 0.0f;
    }
    mStateMgr.Calc(RP_DEBUG_STUB_7::GetFrameStep());

    BOOL isFixed = FALSE;
    int length = mLength;
    f32 frame = mStateMgr.GetFrame();

    switch (mMotionMgr.GetState()) {
    case EMotion_1:
    case EMotion_3: {
        u16 delay = 30;
        mFadeIn = 0;
        mFadeOut = 100;
        if (frame > delay) {
            mSpeed = 1.0f;
        } else {
            mSpeed = 0.0f;
        }
        length += delay;
        break;
    }

    case EMotion_2: {
        mSpeed = 0.0f;
        length = mFadeIn + 1;
        break;
    }

    case EMotion_5: {
        if (1.0f == frame) {
            mFrame = mLength * RPUtlRandom::getF32();
        }
        mFadeIn = 0;
        mFadeOut = -1;
        length = -1;
        break;
    }

    case EMotion_6: {
        length = -1;
        mFadeIn = 0;
        mFadeOut = -1;
        mSpeed = mpBoxer->mpBallManager->mSpeed;
        break;
    }

    case EMotion_7: {
        length = -1;
        mFadeOut = -1;
        mFadeIn = 0;
        mSpeed = 1.0f;
        break;
    }

    case EMotion_8: {
        isFixed = TRUE;
        f32 ratio = mpBoxer->unk3CC;
        int kind = mpBoxer->GetArmStep(mpBoxer->unk3D4)->mPunch.mKind;
        int hit = sHitFrames[kind];
        int rest = sHitFrames[kind] - hit;
        if (kind == 5) {
            ratio = 0.0f;
        }

        if (0.0f == ratio) {
            length = 0;
        } else {
            length = -1;
            if (ratio <= 1.0f) {
                // Not used, but the original calculates it too
                f32 start = RPBoxGetRatio(ratio, 0.0f, 1.0f);
                mFrame = ratio * hit;
            } else if (ratio < 2.0f) {
                mFrame = (ratio - 1.0f) * rest + hit;
            } else {
                mFrame = RPBoxLerp(ratio - 2.0f, hit, mLength);
            }

            if (ratio < 0.5f) {
                if (unk44 == EMotion_8) {
                    mRatio = 1.0f;
                } else {
                    mRatio = RPBoxGetRatio(ratio, 0.0f, 0.5f);
                }
            } else if (ratio >= 2.8f) {
                mRatio = 1.0f - RPBoxGetRatio(ratio, 2.8f, 3.0f);
            } else {
                mRatio = 1.0f;
            }
        }
        unk60 = ratio;
        break;
    }

    case EMotion_11: {
        mFadeIn = 0;
        mFadeOut = 9;
        length = 10;
        break;
    }

    case EMotion_12: {
        mFadeIn = 0;
        mFadeOut = 10;
        length = 10;
        mSpeed = 0.0f;
        break;
    }

    case EMotion_13: {
        mFadeIn = 0;
        mFadeOut = 60;
        length = 60;
        mSpeed = 0.0f;
        break;
    }

    case EMotion_9: {
        mFadeIn = mFadeOut = 0;
        length = -1;
        break;
    }

    case EMotion_10: {
        mFadeIn = 10;
        mSpeed = 1.0f;
        break;
    }
    }

    switch (mStateMgr.GetState()) {
    case EState_None: {
        break;
    }

    case EState_Play: {
        if (!isFixed) {
            mRatio = 1.0f;
            mFrame += mSpeed * RP_DEBUG_STUB_7::GetFrameStep();
            if (frame < mFadeIn && mFadeIn > 0) {
                mRatio = frame / mFadeIn;
            } else if (length != -1) {
                if (frame >= length) {
                    if (mFadeOut >= 0) {
                        mRatio = 0.0f;
                    }
                    mStateMgr.ChangeState(EState_End);
                } else if (frame >= length - mFadeOut && mFadeOut > 0) {
                    mRatio = (length - frame) / mFadeOut;
                }
            }
        } else if (length == 0) {
            mRatio = 0.0f;
            mStateMgr.ChangeState(EState_End);
        }
        break;
    }

    case EState_End: {
        mMotionMgr.ChangeState(EMotion_None);
        break;
    }
    }

    switch (mMotionMgr.GetState()) {
    case EMotion_1:
    case EMotion_3: {
        f32 ratio = mRatio;
        mpBoxer->mpPosture->SetBlendRatio(ratio);
        mpBoxer->unkE4->SetBlendRatio(ratio);
        mpBoxer->unkE0->SetBlendRatio(ratio);
        mpBoxer->mpArms[0]->SetBlendRatio(ratio);
        mpBoxer->mpArms[1]->SetBlendRatio(ratio);
        mpBoxer->mpLegs[0]->SetBlendRatio(ratio);
        mpBoxer->mpLegs[1]->SetBlendRatio(ratio);
        break;
    }

    case EMotion_2: {
        f32 ratio = mRatio;
        mpBoxer->mpArms[0]->SetBlendRatio(ratio);
        mpBoxer->mpArms[1]->SetBlendRatio(ratio);
        break;
    }

    case EMotion_5:
    case EMotion_6:
    case EMotion_7:
    case EMotion_9:
    case EMotion_11: {
        f32 ratio = mRatio;
        mpBoxer->unkE4->SetBlendRatio(ratio);
        mpBoxer->mpPosture->SetBlendRatio(ratio);
        mpBoxer->unkE0->SetBlendRatio(ratio);
        mpBoxer->mpArms[0]->SetBlendRatio(ratio);
        mpBoxer->mpArms[1]->SetBlendRatio(ratio);
        mpBoxer->mpLegs[0]->SetBlendRatio(ratio);
        mpBoxer->mpLegs[1]->SetBlendRatio(ratio);
        break;
    }

    case EMotion_8: {
        f32 ratio = mRatio;
        mpBoxer->mpPosture->SetBlendRatio(ratio);
        mpBoxer->unkE4->SetBlendRatio(ratio);
        mpBoxer->mpLegs[0]->SetGetUpRatio(ratio);
        mpBoxer->mpLegs[1]->SetGetUpRatio(ratio);
        break;
    }

    case EMotion_12:
    case EMotion_13: {
        f32 ratio = mRatio;
        LowerBlendRatio(mpBoxer->unkE4, ratio);
        if (mpBoxer->mpPosture->GetBlendRatio() > ratio) {
            mpBoxer->mpPosture->SetBlendRatio(ratio);
        }
        LowerBlendRatio(mpBoxer->unkE0, ratio);
        LowerBlendRatio(mpBoxer->mpArms[0], ratio);
        LowerBlendRatio(mpBoxer->mpArms[1], ratio);
        LowerBlendRatio(mpBoxer->mpLegs[0], ratio);
        LowerBlendRatio(mpBoxer->mpLegs[1], ratio);
        break;
    }

    case EMotion_10: {
        f32 ratio = mRatio;
        mpBoxer->mpPosture->SetBlendRatio(ratio);
        mpBoxer->mpLegs[0]->SetBlendRatio(ratio);
        mpBoxer->mpLegs[1]->SetBlendRatio(ratio);
        break;
    }
    }
}

void RPBoxBodyPart::SetBlendRatio(f32 ratio) {
    mComplementer.SetLerp(ratio);
}

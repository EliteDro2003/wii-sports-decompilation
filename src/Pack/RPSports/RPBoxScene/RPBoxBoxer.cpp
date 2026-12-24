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
      mSlot(false),
      mpGlove(NULL),
      mpCamera(NULL),
      mpPosture(NULL),
      unkC8(NULL),
      mpWeave(NULL),
      mpStamina(NULL),
      mpCondition(NULL),
      mpHead(NULL),
      mpBody(NULL) {
    if (mNo == 0) {
        mSlot = false;
    } else {
        mSlot = true;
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
    mMittLinScale = 0.5f;
    mMittAngScale = 0.1f;
    mRepeatLinScale = 0.2f;
    mRepeatAngScale = 0.2f;
    mComboRate = 0.7f;
    mGloveNearDist = 5.0f;
    mGloveFarDist = 10.0f;
    mRecoverSpeedMin = 0.01f;
    mRecoverSpeedMax = 0.02f;
    mFallBlendSpeed = 0.005f;
    mHitLength = 30;
    mRecoverTimeMax = 0.5f;
    mRecoverTimeMin = 0.1f;
    mArmRecoverScale = 5.0f;
    mGuardPosRate = 0.12f;
    mGuardRotRate = 0.15f;
    mTiltRate = 0.15f;
    mTiredGuardTilt = 0.0f;
    mFreeArmLength = 2.0f;

    RPBoxRigidParam armParam = {
        2.0f, {2.0f, 2.0f, 2.0f}, 4.0f, 6.0f, 0.1f, 0.3f};
    mArmParam = armParam;

    nw4r::math::_VEC3 v264 = {0.0f, 0.0f, 1.0f};
    SetVec(&mShoulderTurn, v264);
    nw4r::math::_VEC3 v220 = {0.3f, 0.0f, 1.5f};
    SetVec(&mGloveOffset, v220);
    mNearGuardDist = 6.0f;
    mArmLengthRate = 1.0f;
    mLeanTwistScale = -0.7f;
    mPunchPosRate = 0.1f;
    mGuardCloseMin = 0.7f;
    mGuardCloseShift = 0.8f;

    nw4r::math::_VEC3 v27C = {-0.6f, -0.27f, 0.2f};
    SetVec(&mOtherPunchAngle, v27C);
    nw4r::math::_VEC3 v288 = {0.0f, 1.0f, 0.0f};
    SetVec(&unk288, v288);
    nw4r::math::_VEC3 v294 = {0.0f, -1.0f, 0.0f};
    SetVec(&unk294, v294);
    nw4r::math::_VEC3 v2A0 = {0.88f, -1.0f, 3.79f};
    SetVec(&unk2A0, v2A0);
    nw4r::math::_VEC3 v2AC = {1.43f, -1.0f, 3.25f};
    SetVec(&unk2AC, v2AC);
    nw4r::math::_VEC3 v2B8 = {3.0f, 1.8f, 100.0f};
    SetVec(&mPunchRange, v2B8);
    nw4r::math::_VEC3 v2C4 = {0.0f, 0.0f, 0.0f};
    SetVec(&unk2C4, v2C4);
    mPunchHeight = 0.3f;
    unk2D4 = -0.1f;

    nw4r::math::_VEC3 v2D8 = {0.0f, -0.5f, 0.0f};
    SetVec(&unk2D8, v2D8);
    nw4r::math::_VEC3 v2E4 = {-0.8f, -0.8f, 0.0f};
    SetVec(&mLowGloveTilt, v2E4);
    nw4r::math::_VEC3 v2F0 = {1.0f, 0.0f, 0.0f};
    SetVec(&unk2F0, v2F0);
    unk2FC = 0.05f;
    unk300 = 0.05f;
    unk304 = 0.05f;
    unk308 = 0.05f;
    mExtraReach = 0.0f;
    mCrossInSpeed = 0.2f;
    mCrossOutSpeed = 0.2f;

    nw4r::math::_VEC3 v318 = {-0.325f, 0.288f, 0.13f};
    SetVec(&unk318, v318);
    nw4r::math::_VEC3 v324 = {-0.2646f, -0.1f, 0.1914f};
    SetVec(&unk324, v324);
    unk330 = 2.0f;
    mElbowOffset = 1.0f;
    mElbowDirRatio = 0.5f;

    nw4r::math::_VEC3 v33C = {-2.0f, -6.0f, -2.0f};
    SetVec(&unk33C, v33C);
    unk348 = 0.015f;
    unk34C = 0.1f;
    unk350 = 0.1f;
    unk354 = 0.01f;
    unk358 = 0.8f;
    mUpperArmLength = 2.5f;
    mLowerArmLength = 3.0f;

    nw4r::math::_VEC3 v384 = {-1.4f, 0.6f, -0.6f};
    SetVec(&mBlockTurnIn, v384);
    nw4r::math::_VEC3 v390 = {0.08f, 0.21f, -0.4f};
    SetVec(&mBlockTurnOut, v390);
    mBlockFrames = 80;
    mTurnBlockRotRate = 1.5f;
    mTurnBlockPosRate = 1.5f;
    mBlockFollowMax = 3.0f;
    mGlovesApartMax = 1.0f;
    unk370 = 0.01f;
    mGloveHitRate = 0.5f;
    mGloveHitLinRate = 1.0f;
    mGloveHitAngRate = 0.6f;
    mMeetRate = 0.5f;
    mMeetLinRate = 2.0f;
    mMeetAngRate = 0.1f;
    mMittHitRate = 0.5f;
    mMittHitLinRate = 1.0f;
    mMittHitAngRate = 0.6f;
    mMittHitFrames = 4;
    mMittHitRotRate = 2.0f;
    mMittHitPosRate = 8.0f;

    mpCtrl = new RPBoxCtrl(this);
    mpPosture = new RPBoxPosture(this);
    mpWeave = new RPBoxWeave();
    unkC8 = new RPBox_803048BC();
    mpAvoid = new RPBoxAvoid();
    mpStamina = new RPBoxStamina();
    mpCondition = new RPBoxCondition();
    mpCombination = new RPBoxCombination();

    mpBody = new RPBoxBody(this);
    mpBody->LoadResource();
    mpHead = new RPBoxHead(this);
    mpHead->LoadResource();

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

    mpBody->OnSetPosition();
    for (int i = 0; i < 2; i++) {
        mpArms[i]->OnSetPosition();
    }
    mpHead->OnSetPosition();
    for (int i = 0; i < 2; i++) {
        mpLegs[i]->OnSetPosition();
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
    mActionMgr.Reset(EAction_Fight);
    mStateMgr.Reset(static_cast<EMode>(0));
    mPhysicsMgr.Reset(EBlend_None);
    mControl = 1;

    mpBody->Reset();
    for (int i = 0; i < 2; i++) {
        mpArms[i]->Reset();
    }
    mpHead->Reset();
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
    mIsDodge = 0;
    mStartTimer = 10;
    mPush = 0.0f;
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

    ClearHits();

    mHitFrames = 0;
    mMoveRate = 0.0f;
    unk1AC = RPUtlDohMath::VEC3_ZERO;
    mHitPower = 0.0f;
    mpHitPart = NULL;
    mGloveNearRatio = mGuardRatio = 0.0f;
    mPunchProgress = 0.0f;
    mStopRatio = 0.0f;
    mPunchSide = 0;
    mNoPunchFrame = 0.0f;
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

    if (mStartTimer == 1) {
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
    if (mStartTimer != 0) {
        mStartTimer--;
    }

    RPBoxPosition* pPosition =
        RPBoxScene::GetInstance()->GetObjManager()->GetPosition();
    if (pPosition->IsLastFlag(RPBoxPosition::EFlag_Set)) {
        SetPosition(pPosition->GetMtx(mSlot));
    }

    mpCtrl->Calc();
    CalcMode();
    CalcAction();
    CalcGuardParam();

    if (mpArms[0]->mPunchNo > mpArms[1]->mPunchNo) {
        mPunchSide = 0;
    } else {
        mPunchSide = 1;
    }
    mPunchProgress = GetPunchArm()->GetPunchProgress();
    mStopRatio = GetPunchArm()->mPunch.unk108;

    if (0.0f == mPunchProgress) {
        mNoPunchFrame += RP_DEBUG_STUB_7::GetFrameStep();
    } else {
        mNoPunchFrame = 0.0f;
    }

    if (mPunchProgress > 0.0f && GetPunchArm()->mPunch.mKind != 5) {
        mMoveRate = 0.0f;
    } else {
        mMoveRate =
            RPBoxLerp(0.05f * RP_DEBUG_STUB_7::GetFrameStep(), mMoveRate, 1.0f);
    }

    if (IsAction(EBoxerIs_PunchResult)) {
        if (GetPunchArm()->mPunch.GetResult() == RPBoxPunch::EResult_Head ||
            GetPunchArm()->mPunch.GetResult() == RPBoxPunch::EResult_Body) {
            mPush += 0.3f;
        }
    } else if (IsAction(EBoxerIs_PunchMiss)) {
        mPush -= 0.6f;
    } else if (IsAction(EBoxerIs_Block)) {
        mPush -= 0.2f;
    } else {
        ApproachValue(&mPush, 0.0f, 0.01f);
    }
    if (mPush < -1.0f) {
        mPush = -1.0f;
    } else if (mPush > 1.0f) {
        mPush = 1.0f;
    }

    unkC8->Calc(this);
    CalcMatrix(
        RPBoxScene::GetInstance()->GetObjManager()->GetPosition()->GetMtx(
            mSlot));
    mpCombination->Calc();

    if (mpBody->IsState(0)) {
        unk1AC = mpBody->unkFC;
    } else if (mpHead->IsState(0)) {
        unk1AC = mpHead->unkFC;
    }

    for (int i = 0; i < 2; i++) {
        mpArms[i]->Calc();
    }

    RPBoxWeave::EMode mode = RPBoxWeave::EMode_Normal;
    switch (mActionMgr.GetState()) {
    case EAction_Fight: {
        // NOTE: A guess. The original tests for this and does nothing, so the
        // body is empty to give the same branch.
        if (0.0f == mActionMgr.GetFrame()) {
        }
        break;
    }

    case EAction_Mitt: {
        mode = RPBoxWeave::EMode_3;
        break;
    }

    case EAction_Down: {
        mode = RPBoxWeave::EMode_2;
        break;
    }

    case EAction_Stand:
    case EAction_7:
    case EAction_8: {
        mode = RPBoxWeave::EMode_4;
        break;
    }
    }
    mpWeave->Calc(mode, mMoveRate);

    for (int i = 0; i < 2; i++) {
        mpPosture->RaiseHeight(mpLegs[i]->mToe);
    }
    mpPosture->Calc();

    mpBody->Calc();
    mpHead->Calc();
    for (int i = 0; i < 2; i++) {
        mpLegs[i]->Calc();
    }

    mpHitPart = NULL;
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

    mpBody->PrepareFrame();
    for (int i = 0; i < 2; i++) {
        if (mpArms[i]->mActionMgr.GetNextState() == RPBoxArm::EAction_Punch) {
            mPunchNo++;
            mpCombination->Clear(i);
        }
        mpArms[i]->PrepareFrame();
    }
    mpHead->PrepareFrame();
    for (int i = 0; i < 2; i++) {
        mpLegs[i]->PrepareFrame();
    }

    f32 accel = -gRPBoxScale;
    for (int i = 0; i < 2; i++) {
        mpArms[i]->AddGravity(accel);
    }
    for (int i = 0; i < 2; i++) {
        mpLegs[i]->AddGravity(accel);
    }
    mpBody->AddGravity(accel);
    mpHead->AddGravity(accel);

    mIsDodge = false;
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
    mpBody->CalcMtx();
    for (int i = 0; i < 2; i++) {
        mpArms[i]->CalcMtx();
    }
    mpHead->CalcMtx();
    for (int i = 0; i < 2; i++) {
        mpLegs[i]->CalcMtx();
    }

    nw4r::math::VEC3 diff;
    nw4r::math::VEC3 axisZ;
    nw4r::math::VEC3 axisY;
    nw4r::math::VEC3Sub(&diff, &mpArms[0]->mpRigidBody->mPos,
                        &mpArms[1]->mpRigidBody->mPos);
    RPBoxMtxGetAxes(&mMtx, NULL, &axisY, &axisZ);
    ProjectOnPlane(&diff, axisZ, 0.0f);

    mGloveNearRatio = 1.0f - RPBoxGetRatio(PSVECMag(diff), mGloveNearDist, mGloveFarDist);
    f32 height = nw4r::math::FAbs(nw4r::math::VEC3Dot(&axisY, &diff));
    mGuardRatio = mGloveNearRatio * (1.0f - RPBoxGetRatio(height, 0.5f, mGloveNearDist));

    mpStamina->Calc(IsAction(EBoxerIs_UseStamina),
                    !(RPBoxScene::GetInstance()->GetDirector()->mStatus &
                      RPBoxDirector::EStatus_0));
    mpCamera->SetFollow(mpBody->mCameraFollow);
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

void RPBoxBoxer::ClearHits() {
    for (int i = 0; i < 2; i++) {
        mpArms[i]->ClearHit();
    }
    for (int i = 0; i < 2; i++) {
        mpLegs[i]->ClearHit();
    }
    mpBody->ClearHit();
    mpHead->ClearHit();
}

void RPBoxBoxer::CalcCollision() {
    mpAvoid->mEnable = IsAction(EBoxerIs_CanDodge);

    if (mpOpponent != NULL) {
        nw4r::math::VEC3 pos;
        PSMTXMultVec(mpHead->mMtx, &sHeadPos, pos);
        mpAvoid->Calc(&pos, &mMtx, &mInvMtx, mpOpponent->IsAction(EBoxerIs_Punch));
        mIsDodge |= mpAvoid->IsStart();
    }

    CalcBlend();
    mpPosture->CalcRigid();

    for (int i = 0; i < 2; i++) {
        mpArms[i]->CalcSpring();
    }
    mpBody->CalcSpring();
    mpHead->CalcSpring();
    for (int i = 0; i < 2; i++) {
        mpLegs[i]->CalcSpring();
    }

    for (int i = 0; i < 2; i++) {
        mpArms[i]->CalcPose();
    }
    mpBody->CalcPose();
    mpHead->CalcPose();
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
    mpHead->ApplyCollision();
    mpBody->ApplyCollision();
}

void RPBoxBoxer::CollideBoxer(RPBoxBoxer* pBoxer, BOOL first) {
    RPUtlCollider* pHeadCollider;
    RPBoxHead* pHead = pBoxer->mpHead;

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
                                           pBoxer->mpBody->mpColliders[j],
                                           1.0f) == 1) {
                    mpArms[i]->SetHitFlag(0x10);
                    pBoxer->mpBody->SetHitFlag(flag);
                }
            }
        }
        pBoxer->mpBody->mpRigid->Collide(pCollider, 0.0f);
    }
}

void RPBoxBoxer::CollideField(RPBoxField* pField) {
    mpArms[1]->SetColliderKind(1);
    mpArms[0]->SetColliderKind(1);
    mpHead->SetColliderKind(0);
    pField->CollideBoxer(this);
}

void RPBoxBoxer::CollideSelf() {
    mpHead->SetColliderKind(0);
    RPUtlCollider* pHeadCollider = mpHead->mpCollider;
    mpArms[1]->SetColliderKind(1);
    mpArms[0]->SetColliderKind(1);

    if (mpAvoid->mStateMgr.GetState() == RPBoxAvoid::EState_Avoid &&
        RPUtlCollider::Collide(pHeadCollider, mpAvoid->mpCollider, 0.0f) !=
            1) {
        mpAvoid->mStateMgr.ChangeState(RPBoxAvoid::EState_3);
    }

    if (0.0f == mPunchProgress) {
        RPUtlCollider::Collide(mpArms[1]->mpCollider, mpArms[0]->mpCollider,
                               0.5f);
    }
    mpLegs[1]->mpRigid->Collide(mpLegs[0]->mpRigid, 0.5f);

    for (int i = 0; i < 2; i++) {
        RPUtlCollider* pCollider = mpArms[i]->mpCollider;
        mpBody->mpRigid->Collide(pCollider, 0.0f);
        RPUtlCollider::Collide(pHeadCollider, pCollider, 0.0f);
        for (int j = 0; j < 2; j++) {
            mpLegs[j]->mpRigid->Collide(pCollider, 0.0f);
        }
    }
    for (int i = 0; i < 2; i++) {
        mpBody->mpRigid->Collide(mpLegs[i]->mpRigid, 0.0f);
        mpLegs[i]->mpRigid->Collide(pHeadCollider, 1.0f);
    }

    mpHead->SetColliderKind(1);
    mpBody->mpRigid->Collide(mpHead->mpCollider, 0.0f);
}

f32 RPBoxBoxer::GetLegRatio() const {
    return mpLegs[0]->GetRatio() * mpLegs[1]->GetRatio();
}

void RPBoxBoxer::CalcMode() {
    mStateMgr.Calc(RP_DEBUG_STUB_7::GetFrameStep());

    f32 frame = mStateMgr.GetFrame();
    switch (mStateMgr.GetState()) {
    case EMode_Intro: {
        if (0.0f == frame) {
            mActionMgr.Reset(EAction_Pose);
        } else if (mpBlendMgr->IsEnd()) {
            mActionMgr.Reset(EAction_Stand);
            mControl = 3;
        }
        break;
    }

    case EMode_RoundStart: {
        if (0.0f == frame) {
            mActionMgr.Reset(EAction_Stand);
            mControl = 2;
            Restart();
        } else {
            u32 flags = RPBoxScene::GetInstance()
                            ->GetObjManager()
                            ->GetPosition()
                            ->GetLastFlags();
            if (flags & RPBoxPosition::EFlag_IntroStart) {
                mpBlendMgr->Start(RPBoxBlendMgr::EMotion_Walk);
            } else if (flags & RPBoxPosition::EFlag_IntroLate) {
                mpBlendMgr->Start(RPBoxBlendMgr::EMotion_FadeOut);
            }
        }
        break;
    }

    case EMode_Ready: {
        if (0.0f == frame) {
            mControl = 1;
            mpBlendMgr->Start(RPBoxBlendMgr::EMotion_FadeOut);
            mActionMgr.ChangeState(EAction_Fight);
        }
        break;
    }

    case EMode_Fight:
    case EMode_Down: {
        if (0.0f == frame) {
            if (mStateMgr.GetState() == EMode_Fight) {
                mpBlendMgr->Start(RPBoxBlendMgr::EMotion_FadeOut);
                mActionMgr.ChangeState(EAction_Fight);
                mControl = 0;
            } else if (mActionMgr.GetState() == EAction_Down) {
                mControl = 2;
            } else {
                mControl = 1;
            }
        }
        mpCondition->Calc(RPBoxScene::GetInstance()->GetMain()->mDownFrame);
        break;
    }

    case EMode_RoundEnd: {
        if (0.0f == frame) {
            mControl = 1;
        }
        break;
    }

    case EMode_Judge: {
        if (0.0f == frame) {
            mControl = 2;
            mActionMgr.Reset(EAction_Idle);
            mpBlendMgr->Start(RPBoxBlendMgr::EMotion_FadeOut);
        }
        break;
    }

    case EMode_Win:
    case EMode_Lose: {
        if (0.0f == frame) {
            if (mStateMgr.GetPrevState() == EMode_Judge) {
                mpBlendMgr->Start(RPBoxBlendMgr::EMotion_FadeOutSlow);
            } else {
                mActionMgr.Reset(EAction_Pose);
            }
            mControl = 3;
        } else if (mpBlendMgr->IsEnd()) {
            mActionMgr.ChangeState(EAction_Stand);
            mpBlendMgr->Start(RPBoxBlendMgr::EMotion_FadeOutSlow);
        }
        break;
    }

    case EMode_Mitt: {
        if (0.0f == frame) {
            mControl = 5;
            mActionMgr.ChangeState(EAction_Mitt);
            mpBlendMgr->Start(RPBoxBlendMgr::EMotion_FadeOut);
        }
        break;
    }

    case EMode_Ball:
    case EMode_Sandbag: {
        if (0.0f == frame) {
            mControl = 2;
            mActionMgr.Reset(mStateMgr.GetState() == EMode_Ball ? EAction_Ball
                                                                : EAction_Sandbag);
        }
        break;
    }

    case EMode_TrainingEnd: {
        if (0.0f == frame) {
            mControl = 1;
        }
        break;
    }

    case EMode_TrainerWait: {
        if (0.0f == frame) {
            mControl = 2;
            mActionMgr.Reset(EAction_TrainerWait);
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
        mpHead->mFlags &= ~RPBoxBodyPart::EFlag_Floor;
        mpBody->mFlags &= ~RPBoxBodyPart::EFlag_Floor;
        mpArms[0]->mFlags &= ~RPBoxBodyPart::EFlag_Floor;
        mpArms[1]->mFlags &= ~RPBoxBodyPart::EFlag_Floor;
        mpHead->mFlags &= ~RPBoxBodyPart::EFlag_FloorStay;
        mpBody->mFlags &= ~RPBoxBodyPart::EFlag_FloorStay;
        mpArms[0]->mFlags &= ~RPBoxBodyPart::EFlag_FloorStay;
        mpArms[1]->mFlags &= ~RPBoxBodyPart::EFlag_FloorStay;
    }

    if ((mActionMgr.GetState() == EAction_Fight ||
         mActionMgr.GetState() == EAction_Stand) &&
        IsAction(EBoxerIs_PunchStart) && GetPunchArm()->mPunch.mKind != 5) {
        mpBlendMgr->Start(RPBoxBlendMgr::EMotion_Punch);
    }

    switch (mActionMgr.GetState()) {
    case EAction_Fight:
    case EAction_Stand: {
        EAction prev = mActionMgr.GetPrevState();
        if (prev == EAction_Hit || prev == EAction_Down ||
            prev == EAction_GetUp) {
            isBlendEnd = FALSE;
        }

        if (IsAction(EBoxerIs_Guard)) {
            mpStamina->Consume(RPBoxStamina::EAction_7, -1.0f);
        } else if (IsAction(EBoxerIs_Tired)) {
            mpStamina->Consume(RPBoxStamina::EAction_Rest, -1.0f);
        }
        break;
    }

    case EAction_Hit: {
        isBlendEnd = FALSE;
        if (0.0f == frame) {
            mpBlendMgr->Start(RPBoxBlendMgr::EMotion_FadeOut);
            mpCombination->Reset();
        }

        if (mpCondition->GetState() == RPBoxCondition::EState_Down) {
            mActionMgr.ChangeState(EAction_Down);
            break;
        }

        f32 rate = RPBoxLerp(mpCondition->GetDownRatio(), mRecoverTimeMax, mRecoverTimeMin);
        f32 armRate = mArmRecoverScale * rate;
        if (frame >= mHitFrames * rate && (mPhysicsMgr.GetState() == EBlend_Hit ||
                                       mPhysicsMgr.GetState() == EBlend_RecoverArms)) {
            mPhysicsMgr.ChangeState(EBlend_Recover);
        }
        if (frame >= mHitFrames * armRate && mPhysicsMgr.GetState() == EBlend_Hit) {
            mPhysicsMgr.ChangeState(EBlend_RecoverArms);
        }
        if (frame >= mHitFrames) {
            if (mActionMgr.GetPrevState() == EAction_Mitt) {
                mActionMgr.ChangeState(EAction_Mitt);
            } else {
                mPhysicsMgr.ChangeState(EBlend_Recover);
                mActionMgr.ChangeState(EAction_Fight);
            }
        }
        break;
    }

    case EAction_Down: {
        if (0.0f == frame) {
            mpBlendMgr->Start(RPBoxBlendMgr::EMotion_FadeOut);
            mpPosture->Fall(mpCondition->mDizzy);
            mPhysicsMgr.ChangeState(EBlend_Fall);
            mControl = 4;
        }
        if (mpCondition->GetState() == RPBoxCondition::EState_GetUp) {
            mActionMgr.ChangeState(EAction_GetUp);
        }
        isBlendEnd = FALSE;
        break;
    }

    case EAction_GetUp: {
        if (0.0f == frame) {
            mPhysicsMgr.ChangeState(EBlend_GetUp);
            mpPosture->GetUp(1.0f);
        }
        if (IsAction(EBoxerIs_GotUp)) {
            mPhysicsMgr.ChangeState(EBlend_Recover);
            mpLegs[0]->SetSupport(TRUE);
            mpLegs[1]->SetSupport(TRUE);
            mActionMgr.ChangeState(EAction_Fight);
            mpCondition->Restart();
            mpPosture->Stand();
        }
        isBlendEnd = FALSE;
        break;
    }

    case EAction_Idle: {
        if (0.0f == frame) {
            mpBlendMgr->Start(RPBoxBlendMgr::EMotion_Idle);
        }
        break;
    }

    case EAction_Mitt: {
        // NOTE: A guess. The original tests for this and does nothing, so the
        // body is empty to give the same branch.
        if (0.0f == frame) {
        }
        break;
    }

    case EAction_Ball: {
        if (0.0f == frame || mpBallManager->mIsMotionChange) {
            mpBlendMgr->Start(RPBoxBlendMgr::EMotion_Ball);
        }
        break;
    }

    case EAction_Sandbag: {
        if (0.0f == frame || mpSandbag->IsGuideChange()) {
            mpBlendMgr->Start(RPBoxBlendMgr::EMotion_Sandbag);
        }
        break;
    }

    case EAction_TrainerWait: {
        if (0.0f == frame) {
            mpBlendMgr->Start(RPBoxBlendMgr::EMotion_TrainerWait);
        }
        break;
    }

    case EAction_Pose: {
        if (0.0f == frame) {
            mpBlendMgr->Start(RPBoxBlendMgr::EMotion_Pose);
        }
        break;
    }
    }

    if (0.0f == frame && isBlendEnd) {
        mPhysicsMgr.ChangeState(EBlend_Clear);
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
    mPhysicsMgr.Calc(RP_DEBUG_STUB_7::GetFrameStep());

    f32 frame = mPhysicsMgr.GetFrame();
    switch (mPhysicsMgr.GetState()) {
    case EBlend_Hit: {
        mpHead->BlendIn(3, 1.0f);
        mpBody->BlendIn(3, 1.0f);
        break;
    }

    case EBlend_Fall: {
        if (mpPosture->mFlags & RPBoxPosture::EFlag_0) {
            mpLegs[0]->SetSupport(FALSE);
            mpLegs[1]->SetSupport(FALSE);
        }
        if (mpPosture->mFlags & RPBoxPosture::EFlag_1) {
            mpBody->BlendIn(1, 1.0f);
        }
        if (mpPosture->mFlags & RPBoxPosture::EFlag_2) {
            mpHead->BlendIn(1, 1.0f);
        }
        if (mpPosture->mFlags & RPBoxPosture::EFlag_3) {
            mpArms[0]->BlendIn(1, 1.0f);
            mpArms[1]->BlendIn(1, 1.0f);
        } else {
            mpArms[0]->BlendOut(1, FALSE, mFallBlendSpeed);
            mpArms[1]->BlendOut(1, FALSE, mFallBlendSpeed);
        }
        break;
    }

    case EBlend_4: {
        if (0.0f == frame) {
            mpArms[0]->BlendOut(1, FALSE, mFallBlendSpeed);
            mpArms[1]->BlendOut(1, FALSE, mFallBlendSpeed);
        }
        break;
    }

    case EBlend_GetUp: {
        if (!(mpPosture->mFlags & RPBoxPosture::EFlag_0)) {
            mpLegs[0]->SetSupport(TRUE);
            mpLegs[1]->SetSupport(TRUE);
        }
        if (!(mpPosture->mFlags & RPBoxPosture::EFlag_1)) {
            mpBody->BlendOut(1, FALSE, mFallBlendSpeed);
        }
        if (!(mpPosture->mFlags & RPBoxPosture::EFlag_2)) {
            mpHead->BlendOut(1, FALSE, mFallBlendSpeed);
        }
        if (!(mpPosture->mFlags & RPBoxPosture::EFlag_3)) {
            mpArms[0]->BlendOut(1, FALSE, mFallBlendSpeed);
            mpArms[1]->BlendOut(1, FALSE, mFallBlendSpeed);
        }
        break;
    }

    case EBlend_Recover: {
        f32 speed = RPBoxLerp(mpCondition->GetDownRatio(), mRecoverSpeedMin, mRecoverSpeedMax);
        mpHead->BlendOut(1, TRUE, speed);
        mpBody->BlendOut(1, TRUE, speed);
        mpArms[0]->BlendOut(1, TRUE, speed);
        mpArms[1]->BlendOut(1, TRUE, speed);
        mpLegs[0]->BlendOut(1, TRUE, speed);
        mpLegs[1]->BlendOut(1, TRUE, speed);
        mpLegs[0]->SetSupport(TRUE);
        mpLegs[1]->SetSupport(TRUE);
        mPhysicsMgr.ChangeState(EBlend_None);
        break;
    }

    case EBlend_RecoverArms: {
        f32 speed = RPBoxLerp(mpCondition->GetDownRatio(), mRecoverSpeedMin, mRecoverSpeedMax);
        mpArms[0]->BlendOut(1, TRUE, speed);
        mpArms[1]->BlendOut(1, TRUE, speed);
        break;
    }

    case EBlend_Clear: {
        mpHead->ClearBlend();
        mpBody->ClearBlend();
        mpArms[0]->ClearBlend();
        mpArms[1]->ClearBlend();
        mpLegs[0]->ClearBlend();
        mpLegs[1]->ClearBlend();
        mPhysicsMgr.ChangeState(EBlend_None);
        break;
    }
    }
}

void RPBoxBoxer::CalcLook() {
    EMode mode = mStateMgr.GetState();
    if (mode == EMode_Intro || mode == EMode_Win || mode == EMode_Lose) {
        mpHead->SetTarget(NULL);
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
        } else if (mPunchProgress > 0.0f && GetPunchArm()->mPunch.mKind != 5) {
            pos = GetPunchArm()->mTargetPose.pos;
        } else {
            pos = mpOpponent->mpHead->mpRigidBody->mPos;
        }
        mpHead->SetTarget(&pos);
    } else if (mpSandbag != NULL) {
        nw4r::math::VEC3 pos;
        if (mpSandbag->GetBagPos(&pos)) {
            mpHead->SetTarget(&pos);
        } else {
            mpHead->SetTarget(NULL);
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

void RPBoxBodyPart::OnSetPosition() {}

bool RPBoxBoxer::IsAction(int action) const {
    switch (action) {
    case EBoxerIs_Free: {
        return mActionMgr.GetState() == EAction_Fight ||
               mActionMgr.GetState() == EAction_Stand;
    }

    case EBoxerIs_PunchDodged: {
        return (mpArms[0]->mActionMgr.GetState() == RPBoxArm::EAction_Punch &&
                mpArms[0]->mPunch.mResult == RPBoxPunch::EResult_Ball) ||
               (mpArms[1]->mActionMgr.GetState() == RPBoxArm::EAction_Punch &&
                mpArms[1]->mPunch.mResult == RPBoxPunch::EResult_Ball);
    }

    case EBoxerIs_Dodge: {
        return mpOpponent != NULL && mpOpponent->IsAction(EBoxerIs_PunchDodged);
    }

    case EBoxerIs_PunchDodgedStart: {
        return ((mpArms[0]->mFlags2 & RPBoxArm::EFlag2_Result) &&
                mpArms[0]->mPunch.mResult == RPBoxPunch::EResult_Ball) ||
               ((mpArms[1]->mFlags2 & RPBoxArm::EFlag2_Result) &&
                mpArms[1]->mPunch.mResult == RPBoxPunch::EResult_Ball);
    }

    case EBoxerIs_DodgeStart: {
        return mpOpponent != NULL && mpOpponent->IsAction(EBoxerIs_PunchDodgedStart);
    }

    case EBoxerIs_CanDodge: {
        return mActionMgr.GetState() == EAction_Fight &&
               ToFrames(mActionMgr.GetFrame()) > 80.0f &&
               (mpArms[0]->mFlags2 & RPBoxArm::EFlag2_Guard) &&
               (mpArms[1]->mFlags2 & RPBoxArm::EFlag2_Guard) &&
               mpOpponent != NULL &&
               RPBoxScene::GetInstance()->GetDirector()->GetEvent() ==
                   RPBoxDirector::EEvent_None &&
               (RPBoxScene::GetInstance()->GetDirector()->mStatus &
                RPBoxDirector::EStatus_0) &&
               RPBoxScene::GetInstance()->GetDirector()->mActions.action30 == 0 &&
               (mModeFlags & EFlag_CanDodge);
    }

    case EBoxerIs_LeavePunch: {
        return mIsDodge;
    }

    case EBoxerIs_DownStart: {
        return IsAction(EBoxerIs_Down) && 0.0f == mActionMgr.GetFrame();
    }

    case EBoxerIs_Down: {
        return mActionMgr.GetState() == EAction_Down;
    }

    case EBoxerIs_OnFloor: {
        return mpPosture->mStateMgr.GetState() == RPBoxPosture::EState_Down;
    }

    case EBoxerIs_GetUpStart: {
        return IsAction(EBoxerIs_GetUp) && 0.0f == mActionMgr.GetFrame();
    }

    case EBoxerIs_GetUp: {
        return mActionMgr.GetState() == EAction_GetUp;
    }

    case EBoxerIs_GotUp: {
        RPBoxPosture* pPosture = mpPosture;
        return pPosture->mStateMgr.GetState() == RPBoxPosture::EState_Up &&
               mpEffect->IsRingWait();
    }

    case EBoxerIs_Hit: {
        bool result = false;
        if ((mpHead->mFlags & RPBoxBodyPart::EFlag_Hit) ||
            (mpBody->mFlags & RPBoxBodyPart::EFlag_Hit)) {
            result = true;
        }
        return result;
    }

    case EBoxerIs_Punch: {
        bool result = false;
        if (mpArms[0]->mActionMgr.GetState() == RPBoxArm::EAction_Punch ||
               mpArms[1]->mActionMgr.GetState() == RPBoxArm::EAction_Punch) {
            result = true;
        }
        return result;
    }

    case EBoxerIs_PunchGo: {
        return mpArms[0]->IsState(RPBoxArm::EIs_Punch) ||
            mpArms[1]->IsState(RPBoxArm::EIs_Punch);
    }

    case EBoxerIs_PunchStart: {
        return mpArms[0]->IsState(RPBoxArm::EIs_PunchStart) ||
            mpArms[1]->IsState(RPBoxArm::EIs_PunchStart);
    }

    case EBoxerIs_PunchResult: {
        bool result = false;
        if ((mpArms[0]->mFlags2 & RPBoxArm::EFlag2_Result) ||
            (mpArms[1]->mFlags2 & RPBoxArm::EFlag2_Result)) {
            result = true;
        }
        return result;
    }

    case EBoxerIs_PunchMiss: {
        bool result = false;
        if ((mpArms[0]->mFlags2 & RPBoxArm::EFlag2_Miss) ||
            (mpArms[1]->mFlags2 & RPBoxArm::EFlag2_Miss)) {
            result = true;
        }
        return result;
    }

    case EBoxerIs_TiredStart: {
        return IsAction(EBoxerIs_Tired) &&
               (0.0f == mpArms[0]->mActionMgr.GetFrame() ||
                0.0f == mpArms[1]->mActionMgr.GetFrame());
    }

    case EBoxerIs_Counter: {
        bool result = false;
        if ((mpArms[0]->mFlags2 & RPBoxArm::EFlag2_Counter) ||
            (mpArms[1]->mFlags2 & RPBoxArm::EFlag2_Counter)) {
            result = true;
        }
        return result;
    }

    case EBoxerIs_DodgeCounter: {
        bool result = false;
        if ((mpArms[0]->mFlags2 & RPBoxArm::EFlag2_DodgeCounter) ||
            (mpArms[1]->mFlags2 & RPBoxArm::EFlag2_DodgeCounter)) {
            result = true;
        }
        return result;
    }

    case EBoxerIs_HardHit: {
        bool result = false;
        if ((mpArms[0]->mFlags2 & RPBoxArm::EFlag2_HardHit) ||
            (mpArms[1]->mFlags2 & RPBoxArm::EFlag2_HardHit)) {
            result = true;
        }
        return result;
    }

    case EBoxerIs_KnockDown: {
        bool result = false;
        if ((mpArms[0]->mFlags2 & RPBoxArm::EFlag2_TargetDown) ||
            (mpArms[1]->mFlags2 & RPBoxArm::EFlag2_TargetDown)) {
            result = true;
        }
        return result;
    }

    case EBoxerIs_StrongHit: {
        return (mpArms[0]->mFlags2 &
                (RPBoxArm::EFlag2_TargetDown | RPBoxArm::EFlag2_HardHit)) ||
               (mpArms[0]->mFlags2 &
                (RPBoxArm::EFlag2_TargetDown | RPBoxArm::EFlag2_Counter)) ||
               (mpArms[1]->mFlags2 &
                (RPBoxArm::EFlag2_TargetDown | RPBoxArm::EFlag2_HardHit)) ||
               (mpArms[1]->mFlags2 &
                (RPBoxArm::EFlag2_TargetDown | RPBoxArm::EFlag2_Counter));
    }

    case EBoxerIs_MeetPunch: {
        bool result = false;
        if ((mpArms[0]->mFlags2 & RPBoxArm::EFlag2_MeetPunch) ||
            (mpArms[1]->mFlags2 & RPBoxArm::EFlag2_MeetPunch)) {
            result = true;
        }
        return result;
    }

    case EBoxerIs_Exhausted: {
        bool result = false;
        if ((mpArms[0]->mFlags2 & RPBoxArm::EFlag2_Exhausted) ||
            (mpArms[1]->mFlags2 & RPBoxArm::EFlag2_Exhausted)) {
            result = true;
        }
        return result;
    }

    case EBoxerIs_Guard: {
        bool result = false;
        if (mpArms[0]->mActionMgr.GetState() == RPBoxArm::EAction_Guard &&
            mpArms[1]->mActionMgr.GetState() == RPBoxArm::EAction_Guard) {
            result = true;
        }
        return result;
    }

    case EBoxerIs_Tired: {
        bool result = false;
        if (mpArms[0]->mActionMgr.GetState() == RPBoxArm::EAction_Tired &&
            mpArms[1]->mActionMgr.GetState() == RPBoxArm::EAction_Tired) {
            result = true;
        }
        return result;
    }

    case EBoxerIs_ArmTired: {
        bool result = false;
        if (mpArms[0]->mActionMgr.GetState() == RPBoxArm::EAction_Tired ||
            mpArms[1]->mActionMgr.GetState() == RPBoxArm::EAction_Tired) {
            result = true;
        }
        return result;
    }

    case EBoxerIs_UseStamina: {
        return (mModeFlags & EFlag_UseStamina) && !IsAction(EBoxerIs_Dodge) &&
               RPBoxScene::GetInstance()->GetDirector()->mStateMgr.mState !=
                   RPBoxDirector::EEvent_5 &&
               (RPBoxScene::GetInstance()->GetDirector()->mStatus &
                RPBoxDirector::EStatus_0);
    }

    case EBoxerIs_CanDamage: {
        return (RPBoxScene::GetInstance()->GetDirector()->mStatus &
                RPBoxDirector::EStatus_0) &&
               (mModeFlags & EFlag_CanDamage);
    }

    case EBoxerIs_CanPunch: {
        return !(RPBoxScene::GetInstance()->GetDirector()->mStatus &
                 RPBoxDirector::EStatus_Event1) &&
               (mModeFlags & EFlag_CanPunch);
    }

    case EBoxerIs_GlovesApart: {
        return mGloveNearRatio < mGlovesApartMax;
    }

    case EBoxerIs_HitBall: {
        bool result = false;
        if ((mpHead->mFlags & RPBoxBodyPart::EFlag_HitBall) ||
            (mpBody->mFlags & RPBoxBodyPart::EFlag_HitBall) ||
            (mpArms[0]->mFlags & RPBoxBodyPart::EFlag_HitBall) ||
            (mpArms[1]->mFlags & RPBoxBodyPart::EFlag_HitBall) ||
            (mpLegs[0]->mFlags & RPBoxBodyPart::EFlag_HitBall) ||
            (mpLegs[1]->mFlags & RPBoxBodyPart::EFlag_HitBall)) {
            result = true;
        }
        return result;
    }

    case EBoxerIs_Block: {
        bool result = false;
        if ((mpArms[0]->mFlags2 & RPBoxArm::EFlag2_Block) ||
            (mpArms[1]->mFlags2 & RPBoxArm::EFlag2_Block)) {
            result = true;
        }
        return result;
    }

    case EBoxerIs_FloorFirst: {
        bool result = false;
        if ((mpHead->mFlags & RPBoxBodyPart::EFlag_FloorFirst) ||
            (mpBody->mFlags & RPBoxBodyPart::EFlag_FloorFirst) ||
            (mpArms[0]->mFlags & RPBoxBodyPart::EFlag_FloorFirst) ||
            (mpArms[1]->mFlags & RPBoxBodyPart::EFlag_FloorFirst)) {
            result = true;
        }
        return result;
    }

    case EBoxerIs_MittFoul: {
        bool result = false;
        if ((mpArms[0]->mFlags2 & RPBoxArm::EFlag2_MittFoul) ||
            (mpArms[1]->mFlags2 & RPBoxArm::EFlag2_MittFoul)) {
            result = true;
        }
        return result;
    }

    case EBoxerIs_CounterOpen: {
        return 0.5f <= mPunchProgress && mPunchProgress < 2.0f &&
               mActionMgr.GetState() == EAction_Fight;
    }

    case EBoxerIs_DodgeCounterOpen: {
        return IsAction(EBoxerIs_PunchDodged) && mActionMgr.GetState() == EAction_Fight;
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
    return (mModeFlags & EFlag_ShowHands) || IsAction(EBoxerIs_Tired);
}

BOOL RPBoxBoxer::IsBodyVisible() {
    return !(mModeFlags & EFlag_HideBody);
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
        comboRate *= mComboRate;
    }

    switch (mActionMgr.GetState()) {
    case EAction_Mitt: {
        linScale *= mMittLinScale;
        angScale *= mMittAngScale;
        break;
    }

    case EAction_Hit: {
        linScale *= mRepeatLinScale;
        angScale *= mRepeatAngScale;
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
        mHitPower = pPunch->unk28 * pPunch->mPower;

        if (pPunch->GetDamage() > 0.0f) {
            mActionMgr.ChangeState(EAction_Hit);
            mPhysicsMgr.ChangeState(EBlend_Hit);
            mHitFrames = mHitLength;

            if (IsAction(EBoxerIs_CanDamage) &&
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
        mpHitPart->mpRigidBody->applyForceAt(pPunch->mPos, 0.0f,
                                      angRate * (angScale + dizzy),
                                      pPunch->mForce);
        f32 z = pPunch->mForce.z;
        f32 y = pPunch->mForce.y;
        f32 x = pPunch->mForce.x;
        mpHitPart->mpRigidBody->mForce.x += power * x;
        mpHitPart->mpRigidBody->mForce.y += power * y;
        mpHitPart->mpRigidBody->mForce.z += power * z;
        break;
    }

    case RPBoxPunch::EResult_Glove: {
        pushRate = mGloveHitRate;
        pushLinRate = mGloveHitLinRate;
        pushAngRate = mGloveHitAngRate;
        break;
    }

    case RPBoxPunch::EResult_Block: {
        pushRate = mMeetRate;
        pushLinRate = mMeetLinRate;
        pushAngRate = mMeetAngRate;
        break;
    }

    case RPBoxPunch::EResult_7: {
        pushRate = mMittHitRate;
        pushLinRate = mMittHitLinRate;
        pushAngRate = mMittHitAngRate;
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

    positions[0] = mpHead->mpCollider->mPos;
    positions[1] = mpBody->mpColliders[0]->mPos;
    positions[2] = mpBody->mpColliders[1]->mPos;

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
            if (!mpArms[i]->IsState(RPBoxArm::EIs_MittOpen)) {
                continue;
            }

            nw4r::math::VEC3 diff = mpArms[i]->mpRigidBody->mPos - rPos;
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
    : mpBoxer(pBoxer), mpRigidBody(NULL) {}

void RPBoxBodyPart::LoadResource() {}

void RPBoxBodyPart::Reset() {
    mComplementer.Reset();
    PSMTXIdentity(mMtx);
    mBlendRate = 0.0f;

    mShakeMgr.Reset(EShake_None);
    mBlendMgr.Reset(EBlend_Out);

    mHitFlags = 0;
    mFlags = 0;
    mBlendSpeed = mPhysicsRatio = mShake = 0.0f;
    unk54 = 1.0f;
    unkFC = RPUtlDohMath::VEC3_ZERO;
    mBlendLevel = 8;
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

void RPBoxBodyPart::PrepareFrame() {
    mFrameHitFlags = 0;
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
        mBlendRate -= mBlendSpeed * RP_DEBUG_STUB_7::GetStep();
        if (mBlendRate <= 0.0f) {
            mBlendRate = 0.0f;
        }
        mPhysicsRatio = -(mBlendRate - 2.0f) * mBlendRate;
        break;
    }

    case EBlend_In: {
        mBlendRate += mBlendSpeed * RP_DEBUG_STUB_7::GetStep();
        if (mBlendRate >= 1.0f) {
            mBlendRate = 1.0f;
        }
        mPhysicsRatio = mBlendRate * mBlendRate;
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
    nw4r::math::VEC3TransformNormal(&offset, &mMtx, &mpRigidBody->mCenterOffset);

    mMtx._03 = offset.x + mpRigidBody->mPos.x;
    mMtx._13 = offset.y + mpRigidBody->mPos.y;
    mMtx._23 = offset.z + mpRigidBody->mPos.z;
}

void RPBoxBodyPart::ClearHit() {
    mHitFlags = 0;
}

void RPBoxBodyPart::SetHitFlag(u32 flag) {
    mHitFlags |= flag;
    mFrameHitFlags |= flag;
}

void RPBoxBodyPart::Integrate(f32 linRate, f32 angRate) {
    f32 rate = 1.0f;

    mpRigidBody->mVel.x *= linRate;
    mpRigidBody->mVel.y *= linRate;
    mpRigidBody->mVel.z *= linRate;
    mpRigidBody->mAngMomentum.x *= angRate;
    mpRigidBody->mAngMomentum.y *= angRate;
    mpRigidBody->mAngMomentum.z *= angRate;
    mpRigidBody->integrateImpulse(rate * RP_DEBUG_STUB_7::GetStep());
}

// NOTE: The rotation of the center uses one more saved register in the original.
/**
 * @brief Gets the position of the rigid body of a part
 */
inline const nw4r::math::VEC3& GetRigidPos(const RPBoxBodyPart* pPart) {
    return pPart->mpRigidBody->mPos;
}

void RPBoxBodyPart::Follow(const nw4r::math::MTX34* pTarget) {
    PSMTXCopy(*pTarget, mComplementer.mFrom);
    mComplementer.Calc();

    const nw4r::math::MTX34& rMtx = mComplementer.mMtx;
    nw4r::math::VEC3 pos;
    nw4r::math::VEC3 offset;
    nw4r::math::VEC3TransformNormal(&offset, &rMtx, &mpRigidBody->mCenterOffset);

    pos.x = rMtx._03 - offset.x;
    pos.y = rMtx._13 - offset.y;
    pos.z = rMtx._23 - offset.z;
    nw4r::math::QUAT quat;
    C_QUATMtx(quat, rMtx);

    if (0.0f == mPhysicsRatio) {
        mpRigidBody->mPos = pos;
        mpRigidBody->mVel = mpRigidBody->mAngMomentum = RPUtlDohMath::VEC3_ZERO;
        mpRigidBody->mRot = quat;
        PSMTXCopy(rMtx, mMtx);
    } else {
        C_QUATSlerp(quat, mpRigidBody->mRot, quat, mPhysicsRatio);
        PSMTXQuat(mMtx, quat);
        RPBoxVec3Lerp(&pos, mPhysicsRatio, pos, GetRigidPos(this));

        nw4r::math::VEC3 center;
        RPUtlRigid* pRigid = mpRigidBody;
        RotateVec(&center, quat, pRigid->mCenterOffset);
        mMtx._03 = pos.x + center.x;
        mMtx._13 = pos.y + center.y;
        mMtx._23 = pos.z + center.z;

        pRigid->mRot = quat;
        mpRigidBody->mPos = pos;
    }
}

void RPBoxBodyPart::Push(const nw4r::math::VEC3& rNormal, f32 restitution,
                         f32 friction, f32 depth) {
    mpRigidBody->collideVelocity(rNormal, restitution, friction, depth);
}

void RPBoxBodyPart::BlendIn(int level, f32 speed) {
    if (level <= mBlendLevel) {
        mBlendLevel = level;
    }
    mBlendMgr.ChangeState(EBlend_In);
    mBlendSpeed = speed;
}

void RPBoxBodyPart::BlendOut(int level, BOOL force, f32 speed) {
    if (mBlendLevel == level || force) {
        mBlendMgr.ChangeState(EBlend_Out);
        mBlendLevel = LEVEL_NONE;
        mBlendSpeed = speed;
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
    mpRigidBody = new RPUtlRigid();
    mpRigidBody->init();

    mpSpring = new RPBoxSpring(mpRigidBody, mpBoxer->mpBody->mpRigidBody);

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

    mpRigidBody->init();
    mpRigidBody->setMass(mParam.mass);
    mpRigidBody->setBoxInertia(mParam.size.x, mParam.size.y, mParam.size.z, 1.0f);
    mpRigidBody->mCenterOffset.y = -mRadius;
    mpSpring->Reset();

    PSMTXIdentity(mPoseMtx);
    PSMTXIdentity(unk20C);
    unk20C._13 = mNeckHeight;
    mTarget.x = mTarget.y = 0.0f;
    mTarget.z = 1000.0f;
    PSVECNormalize(mTarget, mFront);

    mTurnScale = 1.0f;
    mLookRate = 1.0f;
    mNod = mNodStart = mNodEnd = RPUtlDohMath::VEC3_ZERO;
    mNodFrame = -1.0f;
    mNodLength = 0;
    mLastPos = mMove = RPUtlDohMath::VEC3_ZERO;
    unk200 = RPUtlDohMath::VEC3_ZERO;
    mFront = RPUtlDohMath::AXIS_ZP;
}

void RPBoxHead::OnSetPosition() {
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

void RPBoxHead::PrepareFrame() {
    RPBoxBodyPart::PrepareFrame();
    PSMTXIdentity(mPoseMtx);

    if (mpBoxer->IsAction(EBoxerIs_Punch)) {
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
    const nw4r::math::MTX34& rMtx = mpBoxer->mpBody->mMtx;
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
    nw4r::math::VEC3Sub(&dir, &mTarget, &mpRigidBody->mPos);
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
                     mTurnScale * (mTurnRate * RP_DEBUG_STUB_7::GetFrameStep()));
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
    PSMTXMultVec(mpBoxer->mpBody->mChestLocalMtx, neck, neck);
    mpSpring->SetOffset(1, neck);
}

void RPBoxHead::AddGravity(f32 accel) {
    f32 rate = mpBoxer->IsAction(EBoxerIs_Down) ? 1.0f : mParam.gravity;
    mpRigidBody->mForce.y += rate * (accel * mpRigidBody->mMass);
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
    PSMTXMultVec(mpBoxer->mpBody->mUpperMtx.mMtx, neck, neck);
    mtx._03 = neck.x;
    mtx._13 = neck.y;
    mtx._23 = neck.z;

    // @bug Both rates start from the linear one of the normal speed
    Move(&mtx,
         RPBoxLerp(RP_DEBUG_STUB_7::GetFrameStep(), sSlowRates[0], sRates[0]),
         RPBoxLerp(RP_DEBUG_STUB_7::GetFrameStep(), sSlowRates[0],
                   sRates[1]));
    RPBoxMtxLimit(&mMtx, &mpBoxer->mpBody->mUpperMtx.mMtx, 0.8f, 0.4f);
    C_QUATMtx(mpRigidBody->mRot, mMtx);

    nw4r::math::VEC3 offset;
    nw4r::math::VEC3TransformNormal(&offset, &mMtx, &mpRigidBody->mCenterOffset);
    mpRigidBody->mPos.x = mMtx._03 - offset.x;
    mpRigidBody->mPos.y = mMtx._13 - offset.y;
    mpRigidBody->mPos.z = mMtx._23 - offset.z;
    mpCollider->SetPos(mpRigidBody->mPos);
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
    nw4r::math::VEC3Sub(&move, &mpRigidBody->mPos, &mLastPos);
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
    mLastPos = mpRigidBody->mPos;
}

void RPBoxHead::SetHitFlag(u32 flag) {
    mHitFlags |= flag;
    mFrameHitFlags |= flag;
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
    pInfo->no = mpHead->mpBoxer->mSlot;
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
    pPart->mpRigidBody->collide(normal, rPos, pParam[0], pParam[1], pParam[2],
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
            !(pPart->mpBoxer->mpHead->mFlags & RPBoxBodyPart::EFlag_Floor) &&
            !(pPart->mpBoxer->mpBody->mFlags & RPBoxBodyPart::EFlag_Floor)) {
            pPart->mFlags |= RPBoxBodyPart::EFlag_FloorFirst;
            pPart->mpBoxer->mpHead->mFlags |= RPBoxBodyPart::EFlag_Floor;
            pPart->mpBoxer->mpBody->mFlags |= RPBoxBodyPart::EFlag_Floor;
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
    pInfo->no = pBody->mpBoxer->mSlot;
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
    if (pBoxer->mControl == 0) {
        return 0.25f *
               RPBoxGetRatio(pBoxer->mActionMgr.GetFrame(), 0.0f, 30.0f) *
               sHandSigns[IsLeftHand(pBoxer) ^ 1];
    }
    return 0.0f;
}

RPBoxBoxer::Body::Body(RPBoxBoxer* pBoxer) : RPBoxBodyPart(pBoxer) {}

void RPBoxBody::LoadResource() {
    nw4r::math::_VEC3 lean = {0.5f, 2.0f, 0.5f};
    mFootBaseShift.x = lean.x;
    mFootBaseShift.y = lean.y;
    mFootBaseShift.z = lean.z;
    unk448 = 1.0f;
    mFootTurnScale = -0.3f;
    mHipRate = 0.1f;
    mHipFrontScale = 0.5f;
    mHipTurnScale = 2.0f;
    mHipSideScale = 0.6f;
    nw4r::math::_VEC3 tilt = {-0.8f, 0.0f, 0.6f};
    mChestTiltScale.x = tilt.x;
    mChestTiltScale.y = tilt.y;
    mChestTiltScale.z = tilt.z;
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
    mFollowWait = 10;
    mFollowRise = 0.08f;
    mFollowFall = 0.12f;
    mFollowMin = 0.1f;
    RPBoxRigidParam param = {
        2.0f, {2.0f, 3.0f, 1.5f}, 4.0f, 8.0f, 0.1f, 0.1f};
    mParam = param;

    mpRigidBody = mpRigid = new RPUtlRigidCollider(SPHERE_MAX);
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
    PSMTXIdentity(mKneeBaseMtx);
    PSMTXIdentity(mFootBaseMtx);
    PSMTXIdentity(mChestLocalMtx);
    PSMTXIdentity(mChestMtx);
    PSMTXIdentity(unk2A4);
    PSMTXIdentity(mLastMtx);

    mChestMtx._13 = 1.75f;
    unk434 = 1.0f;
    mFollowMgr.Reset(EState_Guard);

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
    mpRigidBody->setMass(mParam.mass);
    mpRigidBody->setBoxInertia(mParam.size.x, mParam.size.y, mParam.size.z, 1.0f);

    // The original has these constants too, and never uses them
    nw4r::math::VEC3 center(0.0f, 3.2f, 0.0f);
    nw4r::math::VEC3 size(2.5f, 1.0f, 1.0f);
    unk438 = 0.0f;
    mCameraFollow = 1.0f;
    mTilt = RPUtlDohMath::VEC3_ZERO;
    mpBlendHit->Reset();
}

void RPBoxBody::Calc() {
    RPBoxBodyPart::Calc();

    mFollowMgr.Calc(RP_DEBUG_STUB_7::GetFrameStep());
    f32 frame = mFollowMgr.GetFrame();

    switch (mFollowMgr.GetState()) {
    case EState_Guard: {
        if (frame >= mFollowWait) {
            mCameraFollow += mFollowRise * RP_DEBUG_STUB_7::GetFrameStep();
            if (mCameraFollow >= 1.0f) {
                mCameraFollow = 1.0f;
            }
        }
        break;
    }

    case EState_Punch: {
        mCameraFollow -= mFollowFall * RP_DEBUG_STUB_7::GetFrameStep();
        if (mCameraFollow <= mFollowMin) {
            mCameraFollow = mFollowMin;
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

    up.x = mHipSideScale * angle.z;
    up.y = 1.0f;
    up.z = -mHipFrontScale * angle.x;
    PSVECNormalize(up, up);

    front.x = mHipTurnScale * angle.y;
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

    f32 side = mChestTiltScale.z * pWeave->unk44.z;
    chestUp.x += axisX.x * side;
    chestUp.y += axisX.y * side;
    chestUp.z += axisX.z * side;
    f32 tilt = mChestTiltScale.x * pWeave->unk44.x;
    chestUp.x += axisZ.x * tilt;
    chestUp.y += axisZ.y * tilt;
    chestUp.z += axisZ.z * tilt;
    f32 turn = mChestTiltScale.y * pWeave->unk44.y;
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
    PSMTXCopy(mChestMtx, mChestLocalMtx);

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
        PSMTXMultVec(mChestLocalMtx, pos, pos);
        mpRigid->SetSpherePos(i, pos);
    }
}

void RPBoxBody::PrepareFrame() {
    RPBoxBodyPart::PrepareFrame();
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
            PSMTXMultVec(mChestLocalMtx, center, center);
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
    RPBoxVec3Lerp(&mpRigidBody->mPos, pPosture->mStandRatio, mpRigidBody->mPos, pos);

    // @bug Both rates start from the linear one of the normal speed
    Move(&mtx,
         RPBoxLerp(RP_DEBUG_STUB_7::GetFrameStep(), sSlowRates[0], sRates[0]),
         RPBoxLerp(RP_DEBUG_STUB_7::GetFrameStep(), sSlowRates[0],
                   sRates[1]));
    RPBoxMtxLimit(&mMtx, &mpBoxer->mpPosture->unk34, 0.9f, -1.0f);
    C_QUATMtx(mpRigidBody->mRot, mMtx);

    if (mFlags & EFlag_FloorStay) {
        nw4r::math::VEC3 last;
        last.x = mLastMtx._03;
        last.y = mLastMtx._13;
        last.z = mLastMtx._23;
        mpRigidBody->mPos.x = last.x;
        mpRigidBody->mPos.z = last.z;
    }

    PSMTXConcat(mMtx, mChestLocalMtx, mUpperMtx.mFrom);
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

    PSMTXConcat(mMtx, mChestLocalMtx, mUpperMtx.mFrom);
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
        nw4r::math::VEC3Sub(&up, &mpRigidBody->mPos, &center);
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
    mWaistMtx.mFrom._03 = mpRigidBody->mPos.x;
    mWaistMtx.mFrom._13 = mpRigidBody->mPos.y;
    mWaistMtx.mFrom._23 = mpRigidBody->mPos.z;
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
                    mFootTurnScale * (NW4R_MATH_PI * GetStartTurn(mpBoxer)));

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
            waistUp.x = mpBoxer->mpBody->mWaistMtx.mMtx._01;
            waistUp.y = mpBoxer->mpBody->mWaistMtx.mMtx._11;
            waistUp.z = mpBoxer->mpBody->mWaistMtx.mMtx._21;
            nw4r::math::VEC3 bodyUp;
            bodyUp.x = mpBoxer->mpBody->mMtx._01;
            bodyUp.y = mpBoxer->mpBody->mMtx._11;
            bodyUp.z = mpBoxer->mpBody->mMtx._21;
            RPBoxVec3Lerp(&up, 0.8f, bodyUp, waistUp);
            PSVECNormalize(up, up);

            SetAxis(&mKneeBaseMtx, 0, &axisX);
            SetAxis(&mKneeBaseMtx, 1, &up);
            RPUtlDohMath::MTX34Normalize(&mKneeBaseMtx, &mKneeBaseMtx,
                                         RPUtlDohMath::AxisOrder_YX);
        }
    }

    PSMTXConcat(mtx, turnMtx, mtx);

    RPBoxWeave* pWeave = mpBoxer->mpWeave;
    const nw4r::math::VEC3& rPos = GetRigidPos(this);
    f32 height = mFootBaseShift.y;
    pos.x = axisY.x * height + rPos.x;
    pos.y = axisY.y * height + rPos.y;
    pos.z = axisY.z * height + rPos.z;
    f32 leanX = mFootBaseShift.x * pWeave->mLean.x;
    pos.x += boxerX.x * leanX;
    pos.y += boxerX.y * leanX;
    pos.z += boxerX.z * leanX;
    f32 leanZ = mFootBaseShift.z * pWeave->mLean.z;
    pos.x += boxerZ.x * leanZ;
    pos.y += boxerZ.y * leanZ;
    pos.z += boxerZ.z * leanZ;
    mtx._03 = pos.x;
    mtx._13 = pos.y;
    mtx._23 = pos.z;
    mFootBaseMtx = mtx;

    mTilt.y = 0.0f;
    mKneeBaseMtx._03 = mpRigidBody->mPos.x;
    mKneeBaseMtx._13 = mpRigidBody->mPos.y;
    mKneeBaseMtx._23 = mpRigidBody->mPos.z;
}

void RPBoxBody::SetHitFlag(u32 flag) {
    mHitFlags |= flag;
    mFrameHitFlags |= flag;
}

BOOL RPBoxBody::IsState(int state) {
    return RPBoxBodyPart::IsState(state);
}

void RPBoxBody::Sphere::VF_0xC() {
    RPBoxColliderInfo* pInfo = new RPBoxColliderInfo;
    pInfo->kind = 0;
    pInfo->no = mpBody->mpBoxer->mSlot;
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

    mpRigidBody = new RPUtlRigid();
    mpRigidBody->init();

    mpCollider = new RPBoxArm::Collider(this);
    mpCollider->VF_0xC();

    mpBlendLoop = new RPBoxMtxBlendLoop();
    mpBlendLoop->LoadResource();

    if (mpBoxer->GetNo() == 2) {
        mpBlendArm = new RPBoxMtxBlendArm();
        mpBlendArm->LoadResource();
    }

    mpSpring = new RPBoxSpring(mpRigidBody, mpBoxer->mpBody->mpRigidBody);
}

void RPBoxArm::Reset() {
    OnSetPosition();
}

void RPBoxArm::OnSetPosition() {
    RPBoxBoxer* pBoxer = mpBoxer;

    RPBoxBodyPart::Reset();

    mpRigidBody->init();
    mpRigidBody->setMass(pBoxer->mArmParam.mass);
    mpRigidBody->setBoxInertia(pBoxer->mArmParam.size.x, pBoxer->mArmParam.size.y,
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
                                            -1.0f - pBoxer->mElbowOffset));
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
    mTouchX = 0.0f;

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

    switch (mpBoxer->mControl) {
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

    mFlags2 &= ~(EFlag2_18 | EFlag2_Low | EFlag2_NotLow | EFlag2_LowBody);

    pWeave = mpBoxer->mpWeave;
    mpTiltHistory->get(8);

    mFlags2 |= EFlag2_NotLow;
    if (mSmoothTilt.y <= pBoxer->mLowGloveTilt.y &&
        -gRPBoxSideSigns[mSide] * mSmoothTilt.x >= pBoxer->mLowGloveTilt.x) {
        mFlags2 |= EFlag2_Low | EFlag2_LowBody;
        mFlags2 &= ~EFlag2_NotLow;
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
        if (mActionMgr.GetState() != EAction_MittOut &&
            mActionMgr.GetState() != EAction_MittRest) {
            mActionMgr.ChangeState(EAction_MittRest);
            mPunchMgr.ChangeState(EPunch_MittRest);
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

    if (mPunchMgr.GetState() == EPunch_BlockTurn) {
        mRotRate = pBoxer->mTurnBlockRotRate;
        mPosRate = pBoxer->mTurnBlockPosRate;
    } else if (mPunchMgr.GetState() == EPunch_Block) {
    } else if (mPunchMgr.GetState() == EPunch_MittHit) {
        mRotRate = pBoxer->mMittHitRotRate;
        mPosRate = pBoxer->mMittHitPosRate;
    } else if (mActionMgr.GetState() == EAction_Punch) {
        mPosRate = pBoxer->mPunchPosRate;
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
                if (mFlags2 & EFlag2_Low) {
                    kind = 3;
                }
            } else if (input.flags & RPBoxArmInput::EFlag_CloseB) {
                if (mFlags2 & EFlag2_NotLow) {
                    kind = 4;
                } else {
                    kind = 3;
                }
            } else {
                kind = 1;
                if (mFlags2 & EFlag2_LowBody) {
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
                         combo, input.power, one, mpBoxer->GetGloveNearRatio());
            mActionMgr.ChangeState(EAction_Punch);
            mpBoxer->mpStamina->Consume(RPBoxStamina::EAction_0,
                                        mPunch.GetPower());
        } else if (mActionMgr.GetState() == EAction_Punch) {
            mpBoxer->mpStamina->Consume(RPBoxStamina::EAction_1,
                                        mPunch.GetPower());
        }
    }

    if (input.flags & RPBoxArmInput::EFlag_MittOut) {
        if (mActionMgr.GetState() == EAction_MittRest) {
            mActionMgr.ChangeState(EAction_MittOut);
        }
    }

    if (IsState(EIs_Cross) && mActionMgr.GetState() == EAction_Guard) {
        mActionMgr.ChangeState(EAction_CrossOne);
    }

    nw4r::math::VEC3 tilt(input.tilt.x, input.tilt.z, input.tilt.z);
    tilt.x = RPBoxLerp(mFixedRatio, tilt.x, mFixedTilt.x);
    tilt.y = RPBoxLerp(mFixedRatio, tilt.y, mFixedTilt.y);
    tilt.z = RPBoxLerp(mFixedRatio, tilt.z, mFixedTilt.z);

    f32 rate = input.flags & RPBoxArmInput::EFlag_OldTilt ? 1.0f : 0.0f;
    f32 punch = mpBoxer->mPunchProgress;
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
    mFlags2 &= ~EFlag2_Guard;

    nw4r::math::VEC3 shoulder = mpBoxer->mGuardParam.shoulder;
    mShoulderPos = shoulder;
    mShoulderPos.x = gRPBoxSideSigns[mSide] * shoulder.x +
                     pWeave->unk44.z * pBoxer->mShoulderTurn.z;
    mShoulderPos.z += pWeave->unk44.x * pBoxer->mShoulderTurn.x +
                      pWeave->unk44.y * pBoxer->mShoulderTurn.y;

    RPBoxPosture* pPosture = mpBoxer->mpPosture;
    nw4r::math::VEC3Add(&mShoulderPos, &mShoulderPos, &pPosture->unk20C);
    PSMTXMultVec(pPosture->unk34, mShoulderPos, mShoulderPos);

    RPBoxPose pose;
    CalcGuardPose(&pose);
    RPBoxLerpPose(&mLocalPose, &mLocalPose, &pose,
                  mPosRate * (pBoxer->mGuardPosRate * RP_DEBUG_STUB_7::GetFrameStep()),
                  mRotRate *
                      (pBoxer->mGuardRotRate * RP_DEBUG_STUB_7::GetFrameStep()));

    nw4r::math::MTX34Mult(&mGuardPose.mtx, &mpBoxer->mpPosture->unk34,
                          &mLocalPose.mtx);
    nw4r::math::VEC3Add(&mGuardPose.pos, &mShoulderPos, &mLocalPose.pos);

    RPBoxVec3Lerp(&mSmoothTilt, pBoxer->mTiltRate, mSmoothTilt, mTilt);
    CalcGuardPos(&mGuardPos, &mSmoothTilt);
    nw4r::math::VEC3Add(&mGuardPos, &mShoulderPos, &mGuardPos);
}

void RPBoxArm::PrepareFrame() {
    RPBoxBoxer* pBoxer = mpBoxer;
    f32 ratio = 0.0f;

    mFrameHitFlags = 0;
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
            mpBoxer->mpBody->mFollowMgr.ChangeState(
                static_cast<RPBoxBody::EState>(0));
        }

        mFlags2 |= EFlag2_14 | EFlag2_Guard;
        mFlags2 &= ~(EFlag2_15 | EFlag2_16);

        if (mpBoxer->mpStamina->IsTired()) {
            mActionMgr.ChangeState(EAction_Tired);
        }
        break;
    }

    case EAction_Punch: {
        if (0.0f == frame) {
            mpBoxer->mpBody->mFollowMgr.ChangeState(
                static_cast<RPBoxBody::EState>(1));
            unk164 = 0.0f;
            mPunchNo = mpBoxer->mPunchNo;

            RPBoxBoxer* pOwner = mpBoxer;
            const RPBoxDirector::Actions& rActions =
                RPBoxScene::GetInstance()->GetDirector()->GetActions();
            if (rActions.action2 & 1 << pOwner->mSlot) {
                if (pOwner->mpOpponent->IsAction(EBoxerIs_DodgeCounterOpen)) {
                    RPBoxBoxer* pOpponent = mpBoxer->mpOpponent;
                    f32 power = pOpponent->GetPunchArm()->mPunch.GetPower();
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
            mPunchMgr.ChangeState(EPunch_Hang);
        }
        if (mpBoxer->mpStamina->GetState() == RPBoxStamina::EState_Normal) {
            mPunchMgr.ChangeState(EPunch_HangEnd);
        }
        break;
    }

    case EAction_CrossOne: {
        if (!IsState(EIs_Cross)) {
            mActionMgr.ChangeState(EAction_Guard);
        } else if (GetOther()->GetAction() == EAction_CrossOne) {
            mActionMgr.ChangeState(EAction_Cross);
        }

        if (mpBoxer->mpStamina->IsTired()) {
            mActionMgr.ChangeState(EAction_Tired);
        }
        break;
    }

    case EAction_Cross: {
        if (0.0f == frame) {
            mPunchRatio = 0.0f;
            mPunchMgr.ChangeState(EPunch_CrossIn);
        }
        ratio = mPunchRatio;
        break;
    }

    case EAction_6: {
        if (0.0f == frame) {
            mPunchMgr.ChangeState(EPunch_Hang);
        }
        break;
    }

    case EAction_7: {
        if (0.0f == frame) {
            mPunchRatio = 1.0f;
            mPunchMgr.ChangeState(EPunch_Hang);
            mTargetPose = mPose;
        }
        break;
    }

    case EAction_MittOut: {
        if (0.0f == frame) {
            mPunchMgr.ChangeState(EPunch_MittOut);
        }
        break;
    }

    case EAction_MittRest: {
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
    mFlags2 &= ~EFlag2_Miss;
    mFlags2 &= ~(EFlag2_Result | EFlag2_Contact | EFlag2_Counter | EFlag2_DodgeCounter);
    mFlags2 &= ~EFlag2_MeetPunch;
    mFlags2 &= ~EFlag2_17;
    mFlags2 &= ~EFlag2_Exhausted;
    mFlags2 &= ~(EFlag2_Block | EFlag2_MittHit | EFlag2_MittFoul);

    unk2AC = RPBoxLerp(ratio, 1.0f, pBoxer->unk330);
}

void RPBoxArm::AddGravity(f32 accel) {
    BOOL isTired = FALSE;
    if (mpBoxer->IsAction(EBoxerIs_Down) || IsState(EIs_Tired)) {
        isTired = TRUE;
    }

    f32 rate = isTired ? 1.0f : mpBoxer->mArmParam.gravity;
    mpRigidBody->mForce.y += rate * (accel * mpRigidBody->mMass);
}

void RPBoxArm::ClearHit() {
    mHitFlags = 0;
    mpCollider->ClearHit();
}

void RPBoxArm::CalcSpring() {
    nw4r::math::VEC3 offset(2.0f * gRPBoxSideSigns[mSide], sSpringOffset.y,
                            0.0f);
    PSMTXMultVec(mpBoxer->mpBody->mChestLocalMtx, offset, offset);
    mpSpring->SetOffset(1, offset);

    RPBoxBoxer* pBoxer = mpBoxer;
    f32 length = mBlendMgr.GetState() == EBlend_In ? pBoxer->mFreeArmLength
                                                   : mpSpring->GetLength();
    mpSpring->SetRestLength(
        RPBoxLerp(pBoxer->mArmLengthRate * RP_DEBUG_STUB_7::GetStep(),
                  mpSpring->GetLength(), length));
    mpSpring->Calc(pBoxer->mArmParam.spring, pBoxer->mArmParam.damping,
                   pBoxer->mArmParam.spring, pBoxer->mArmParam.damping, 1.0f,
                   pBoxer->mArmParam.angRate);
}

/**
 * @brief Moves the arm down or up when the boxer is tired
 */
inline void RPBoxArm::CalcCrossRatio() {
    f32 step = RP_DEBUG_STUB_7::GetStep();
    RPBoxBoxer* pBoxer = mpBoxer;

    if (mPunchMgr.GetState() == EPunch_CrossIn) {
        mPunchRatio += pBoxer->mCrossInSpeed * step;
    } else if (mPunchMgr.GetState() == EPunch_CrossOut) {
        mPunchRatio -= pBoxer->mCrossOutSpeed * step;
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
        RPBoxArm* pOther =
            mpBoxer->GetArmStep(static_cast<RPBoxSide>(mSide == 0));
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
            mFlags2 &= ~EFlag2_Interrupt;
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
            mFlags2 |= EFlag2_Miss;
        } else if (GetOther()->IsState(EIs_PunchStart) ||
                   (!RPBoxScene::GetInstance()->GetDirector()->IsFlag(1 << 1) &&
                    mpBoxer->mActionMgr.GetState() == 2) ||
                   mpBoxer->mControl == 2) {
            mPunch.mResult = RPBoxPunch::EResult_None;
            mPunch.mStateMgr.ChangeState(RPBoxPunch::EState_Hit);
            mFlags2 |= EFlag2_Interrupt;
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
            RPBoxArm* pOther =
                mpBoxer->GetArmStep(static_cast<RPBoxSide>(mSide == 0));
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

    case EPunch_CrossIn: {
        CalcCrossRatio();
        if (mPunchRatio >= 1.0f) {
            mPunchRatio = 1.0f;
            mPunchMgr.ChangeState(EPunch_Cross);
        }
        break;
    }

    case EPunch_Cross: {
        break;
    }

    case EPunch_CrossOut: {
        CalcCrossRatio();
        if (mPunchRatio <= 0.0f) {
            mPunchRatio = 0.0f;
            mPunchMgr.ChangeState(EPunch_Guard);
        }
        break;
    }

    case EPunch_Block:
    case EPunch_BlockTurn: {
        if (0.0f == frame) {
            mpBoxer->mpCombination->Reset();
            mFlags2 |= EFlag2_Block;
        } else if (frame >= pBoxer->mBlockFrames) {
            mPunchMgr.ChangeState(EPunch_Guard);
        }
        break;
    }

    case EPunch_Hang: {
        BlendIn(2, 1.0f);
        break;
    }

    case EPunch_HangEnd: {
        BlendOut(2, FALSE, 0.01f);
        mPunchMgr.ChangeState(EPunch_Guard);
        break;
    }

    case EPunch_MittHit: {
        if (0.0f == frame) {
            mActionMgr.ChangeState(EAction_MittRest);
        } else if (frame >= pBoxer->mMittHitFrames) {
            mPunchMgr.ChangeState(EPunch_MittRest);
        }
        break;
    }

    case EPunch_11:
    case EPunch_MittOut:
    case EPunch_MittRest: {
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

    f32 offsetX = pOwner->mGloveOffset.x * gRPBoxSideSigns[mSide];
    nw4r::math::VEC3 pos;
    const nw4r::math::VEC3& rPos = GetRigidPos(this);
    pos.x = x.x * offsetX + rPos.x;
    pos.y = x.y * offsetX + rPos.y;
    pos.z = x.z * offsetX + rPos.z;
    f32 offsetZ = pOwner->mGloveOffset.z;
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
                mFlags2 |= EFlag2_Exhausted;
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

    mFlags2 &= ~(EFlag2_Counter | EFlag2_DodgeCounter | EFlag2_TargetDown | EFlag2_HardHit);
    mPunch.ApplyHit();

    if (mPunch.mFlags & RPBoxPunch::EFlag_HitEnd) {
        mFlags2 |= EFlag2_TargetDown;
    }

    if (IsFlag2(EFlag2_Result)) {
        if (mPunch.unk114 == 3) {
            mFlags2 |= EFlag2_HardHit;
        }
        if (mPunch.unk114 == 4) {
            if (mPunch.mFlags & RPBoxPunch::EFlag_7) {
                mFlags2 |= EFlag2_DodgeCounter;
            } else {
                mFlags2 |= EFlag2_Counter;
            }
        }
    }

    nw4r::math::VEC3 diff;
    nw4r::math::VEC3Sub(&diff, &mStartPose.pos, &mpRigidBody->mPos);
    if (PSVECMag(diff) <= pBoxer->mNearGuardDist) {
        mFlags2 |= EFlag2_NearGuard;
    } else {
        mFlags2 &= ~EFlag2_NearGuard;
    }

    mUpperMtx.mRatio = mLowerMtx.mRatio = GetMotionRatio();

    const nw4r::math::MTX34& rBodyMtx = mpBoxer->mpBody->mMtx;
    nw4r::math::VEC3 elbow;
    nw4r::math::VEC3 bend;
    bend.x = rBodyMtx._01;
    bend.y = rBodyMtx._11;
    bend.z = rBodyMtx._21;
    bend.x *= -1.0f;
    bend.y *= -1.0f;
    bend.z *= -1.0f;

    RPUtlDohMath::GetMidPoint(&elbow, NULL, bend, mpSpring->GetPosition(1),
                              mpRigidBody->mPos, pBoxer->mUpperArmLength, pBoxer->mLowerArmLength);

    nw4r::math::VEC3 lowerDir;
    nw4r::math::VEC3 upperDir;
    nw4r::math::VEC3Sub(&upperDir, &elbow, &mpSpring->GetPosition(1));
    PSVECNormalize(upperDir, upperDir);
    nw4r::math::VEC3Sub(&lowerDir, &mpRigidBody->mPos, &elbow);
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
    nw4r::math::VEC3Sub(&dir, &elbow, &mpRigidBody->mPos);
    f32 length = PSVECMag(dir);

    if (length > 0.0f) {
        nw4r::math::VEC3Scale(&dir, &dir, 1.0f / length);
        back.x *= -1.0f;
        back.y *= -1.0f;
        back.z *= -1.0f;
        RPBoxVec3Lerp(&mElbowDir, pBoxer->mElbowDirRatio, back, dir);
        PSVECNormalize(mElbowDir, mElbowDir);

        f32 offset = pBoxer->mElbowOffset;
        mElbowPos.x = mElbowDir.x * offset + mpRigidBody->mPos.x;
        mElbowPos.y = mElbowDir.y * offset + mpRigidBody->mPos.y;
        mElbowPos.z = mElbowDir.z * offset + mpRigidBody->mPos.z;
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
    mFrameHitFlags |= flag;
}

void RPBoxArm::TouchArm(RPBoxArm* pArm) {
    u32 flag = pArm->GetSideFlag();

    if (pArm->IsState(EIs_Punch)) {
        if (mPunchMgr.GetState() == EPunch_Guard) {
            if (GetOther()->mPunchMgr.GetState() == EPunch_Guard &&
                mpBoxer->IsAction(EBoxerIs_GlovesApart)) {
                mPunchMgr.ChangeState(EPunch_BlockTurn);
            } else {
                mPunchMgr.ChangeState(EPunch_Block);
            }
        } else if (mPunchMgr.GetState() == EPunch_MittOut) {
            if (mFlags2 & EFlag2_MittHit) {
                mPunchMgr.ChangeState(EPunch_MittHit);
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
        return mpBoxer->IsAction(EBoxerIs_CanPunch) &&
               mActionMgr.GetState() == EAction_Guard &&
               mPunchMgr.GetState() == EPunch_Guard && !mpBoxer->IsAction(EBoxerIs_PunchDodged);
    }

    case EIs_CanGuardPunch: {
        return (mPunchMgr.GetState() == EPunch_Back ||
                mPunchMgr.GetState() == EPunch_Guard) &&
               mFlags2 & EFlag2_NearGuard;
    }

    case EIs_Tired: {
        return mPunchMgr.GetState() == EPunch_Hang;
    }

    case EIs_Cross: {
        return FALSE;
    }

    case EIs_MittRestStart: {
        return mActionMgr.GetState() == EAction_MittRest &&
               0.0f == mActionMgr.GetFrame();
    }

    case EIs_MittRest: {
        return mPunchMgr.GetState() == EPunch_MittRest;
    }

    case EIs_MittOpen: {
        BOOL result;
        BOOL isStay;
        isStay = result = FALSE;
        if (mPunchMgr.mState == EPunch_MittOut &&
            mPunchMgr.mNextState ==
                static_cast<EPunch>(RPBoxStateMgr<EPunch>::STATE_NONE)) {
            isStay = TRUE;
        }
        if (isStay && !(mFlags2 & EFlag2_MittHit)) {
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

    f32 lean = pBoxer->mGuardRatio - pBoxer->mGuardCloseMin;
    if (lean < 0.0f) {
        lean = 0.0f;
    }
    tilt.x += gRPBoxSideSigns[mSide] * (-lean * pBoxer->mGuardCloseShift);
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
                 (nw4r::math::VEC3Dot(&mpBoxer->mpHead->mpRigidBody->mPos, &axisZ) -
                  shoulder));
    } else {
        depth = tilt.z *
                (3.5f +
                 (nw4r::math::VEC3Dot(&mpBoxer->mpBody->mpRigidBody->mPos, &axisZ) -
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

    if (punch == EPunch_BlockTurn || punch == EPunch_Block || punch == EPunch_MittHit) {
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
        if (length > pBoxer->mBlockFollowMax) {
            f32 scale = pBoxer->mBlockFollowMax / length;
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

    if (mPunchMgr.GetState() == EPunch_BlockTurn) {
        const nw4r::math::VEC3& rTurn =
            mTouchX * gRPBoxSideSigns[mSide] < 0.0f ? pBoxer->mBlockTurnIn
                                                        : pBoxer->mBlockTurnOut;
        AddTurn(&angle.x, rTurn.x);
        AddTurn(&angle.y, rTurn.y);
        AddTurn(&angle.z, rTurn.z);
    } else if (GetOther()->mActionMgr.GetState() == EAction_Punch) {
        angle = static_cast<const nw4r::math::_VEC3&>(pBoxer->mOtherPunchAngle);
    }

    f32 lean = mpBoxer->mpWeave->unk44.z;
    if ((lean < 0.0f && mSide == 1) || (lean > 0.0f && mSide == 0)) {
        angle.z *= RPBoxLerp(nw4r::math::FAbs(lean), 1.0f, pBoxer->mLeanTwistScale);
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
                  RPBoxLerp(mpBoxer->mpStamina->GetSmoothSq(), pBoxer->mTiredGuardTilt,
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
            RPBoxLerp(sPunchNearCurve.Get(1.0f - mpBoxer->mGloveNearRatio), -1.0f, 1.0f),
        mSmoothTilt.y, mSmoothTilt.z);

    RPBoxWeave* pWeave = mpBoxer->mpWeave;
    ESide leanSide =
        pWeave->mLean.x >= 0.0f ? RPBoxSide_Right : RPBoxSide_Left;
    f32 leanX = GetSign(pWeave->mLean.x) *
                sPunchLeanCurve.Get(nw4r::math::FAbs(pWeave->mLean.x));

    value = tilt.z * pBoxer->mPunchRange.z + 100.0f;
    f32 height = tilt.y > 0.0f ? sPunchUpCurve.Get(tilt.y)
                               : -sPunchDownCurve.Get(-mTilt.y);
    nw4r::math::VEC3 offset(
        tilt.x * pBoxer->mPunchRange.x +
            leanX * (mSide == leanSide ? sLeanReach[0] : sLeanReach[1]),
        pBoxer->mPunchRange.y * height + pBoxer->mPunchHeight, value);

    dir.x = axisX.x * offset.x + axisY.x * offset.y + axisZ.x * offset.z;
    dir.y = axisX.y * offset.x + axisY.y * offset.y + axisZ.y * offset.z;
    dir.z = axisX.z * offset.x + axisY.z * offset.y + axisZ.z * offset.z;

    nw4r::math::VEC3 hitDir = dir;
    if (mpBoxer->mControl != 3) {
        RPBoxHitTarget* pTarget = NULL;
        if (mpBoxer->mpOpponent != NULL) {
            pTarget = mpBoxer->mpOpponent;
        }
        if (pTarget != NULL) {
            pTarget->GetTarget(&hitDir, pos, axisZ);
        }
    }

    f32 reach = pBoxer->mExtraReach + mPunch.GetReach(0);
    if (mpBoxer->mControl == 3) {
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
            GetPlanePoint(&end, dir, axisZ, pBoxer->mExtraReach + mPunch.GetReach(1));
            break;
        }
        }
        nw4r::math::VEC3Add(&pTargets[i], &pos, &end);
    }
}

f32 RPBoxArm::GetPunchProgress() const {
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

    mpRigidBody->mVel.x *= linRate;
    mpRigidBody->mVel.y *= linRate;
    mpRigidBody->mVel.z *= linRate;
    mpRigidBody->mAngMomentum.x *= angRate;
    mpRigidBody->mAngMomentum.y *= angRate;
    mpRigidBody->mAngMomentum.z *= angRate;
    mpRigidBody->integrateImpulse(rate * RP_DEBUG_STUB_7::GetStep());
}

void RPBoxArm::SetColliderKind(int kind) {
    switch (kind) {
    case 0: {
        f32 radius = 1.0f;
        int action = mActionMgr.GetState();
        if (action == EAction_MittOut) {
            radius = 1.9f;
        } else if (action == EAction_Guard) {
            radius = (2.8f * Pow4(mpBoxer->mGuardRatio) + 1.0f) * 0.5f;
        }
        mpCollider->SetRadius(radius);
        break;
    }

    case 1: {
        f32 radius =
            !(mpBoxer->mModeFlags & RPBoxBoxer::EFlag_SmallGloves) ? 1.4f : 0.5f;
        int action = mActionMgr.GetState();
        if (action == EAction_MittOut) {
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
    pInfo->no = mpArm->mpBoxer->mSlot;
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
                    pArm->mTouchX = nw4r::math::VEC3Dot(&axisX, &normal);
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

            case RPBoxArm::EAction_Cross: {
                result = RPBoxPunch::EResult_Cross;
                break;
            }

            case RPBoxArm::EAction_MittOut:
            case RPBoxArm::EAction_MittRest: {
                if (mpArm->mPunch.mResult == 0) {
                    if (pArm->IsState(8)) {
                        pArm->mFlags2 |= RPBoxArm::EFlag2_MittHit;
                        result = RPBoxPunch::EResult_7;
                    } else {
                        pArm->mFlags2 |= RPBoxArm::EFlag2_MittFoul;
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

            if (isStop && pBoxer->mpHitPart == NULL) {
                pBoxer->mpHitPart = pPart;
                mSpeed = speed;

                if (!(mpArm->mPunch.mFlags & RPBoxPunch::EFlag_7)) {
                    f32 power = pBoxer->GetPunchArm()->mPunch.GetPower();
                    if (pBoxer->IsAction(EBoxerIs_CounterOpen)) {
                        AddCounterPower(&mpArm->mPunch, power);
                    }
                }

                if (result == RPBoxPunch::EResult_7 ||
                    result == RPBoxPunch::EResult_8) {
                    pTarget = pBoxer;
                }
            } else if (pBoxer->mpHitPart != NULL && pBoxer->mpHitPart == pPart) {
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
        mpArm->mFlags2 |= RPBoxArm::EFlag2_Result;
        if (result != RPBoxPunch::EResult_Ball) {
            mpArm->mFlags2 |= RPBoxArm::EFlag2_Contact;
            if (result == RPBoxPunch::EResult_Block) {
                mpArm->mFlags2 |= RPBoxArm::EFlag2_MeetPunch;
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

// The registers of case EMotion_Punch depend on two things (found with
// tools/mwcc_trace.py, after about 12,000 forms by hand and by search):
// - The arm index must stay a temporary of GetArmStep, numbered above its stepped
//   pointer. The RPBoxSide parameter does that: an int parameter is folded into
//   the load of unk3D4. A getter that indexes (`mpArms[side]`) folds the addi of
//   mpArms away (20 lines).
// - The first load of mpBoxer in the case must be a load of its own, see REVIEW
//   below. Getters (const or not), inlines that take the manager or the boxer, a
//   base class that holds mpBoxer, `this->`, `(*this).`, references, a const f32&
//   and a ternary all leave the load shared (12 lines or more). A read through
//   `const BlendMgr*` separates it, but then two loads remain.
void RPBoxBlendMgr::Calc() {
    mMotionMgr.Calc(RP_DEBUG_STUB_7::GetFrameStep());
    if (0.0f == mMotionMgr.GetFrame()) {
        if (mMotionMgr.GetState() == EMotion_None) {
            mPrevMotion = 0;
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

    case EMotion_Idle: {
        if (1.0f == frame) {
            mFrame = mLength * RPUtlRandom::getF32();
        }
        mFadeIn = 0;
        mFadeOut = -1;
        length = -1;
        break;
    }

    case EMotion_Ball: {
        length = -1;
        mFadeIn = 0;
        mFadeOut = -1;
        mSpeed = mpBoxer->mpBallManager->mSpeed;
        break;
    }

    case EMotion_Sandbag: {
        length = -1;
        mFadeOut = -1;
        mFadeIn = 0;
        mSpeed = 1.0f;
        break;
    }

    case EMotion_Punch: {
        isFixed = TRUE;
        // REVIEW: The cast of `this` does nothing in C++. It is here because only a
        // first read of mpBoxer that the optimizer does not share with the later
        // reads gives the original's registers. The owner accepted it on
        // 2026-12-24. No natural form is known: about 200 were traced, see the
        // note above the function.
        f32 ratio = static_cast<BlendMgr*>(this)->mpBoxer->mPunchProgress;
        int kind = mpBoxer->GetArmStep(static_cast<RPBoxSide>(mpBoxer->mPunchSide))
                       ->mPunch.mKind;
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
                if (mPrevMotion == EMotion_Punch) {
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

    case EMotion_Pose: {
        mFadeIn = 0;
        mFadeOut = 9;
        length = 10;
        break;
    }

    case EMotion_FadeOut: {
        mFadeIn = 0;
        mFadeOut = 10;
        length = 10;
        mSpeed = 0.0f;
        break;
    }

    case EMotion_FadeOutSlow: {
        mFadeIn = 0;
        mFadeOut = 60;
        length = 60;
        mSpeed = 0.0f;
        break;
    }

    case EMotion_TrainerWait: {
        mFadeIn = mFadeOut = 0;
        length = -1;
        break;
    }

    case EMotion_Walk: {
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
        mpBoxer->mpBody->SetBlendRatio(ratio);
        mpBoxer->mpHead->SetBlendRatio(ratio);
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

    case EMotion_Idle:
    case EMotion_Ball:
    case EMotion_Sandbag:
    case EMotion_TrainerWait:
    case EMotion_Pose: {
        f32 ratio = mRatio;
        mpBoxer->mpBody->SetBlendRatio(ratio);
        mpBoxer->mpPosture->SetBlendRatio(ratio);
        mpBoxer->mpHead->SetBlendRatio(ratio);
        mpBoxer->mpArms[0]->SetBlendRatio(ratio);
        mpBoxer->mpArms[1]->SetBlendRatio(ratio);
        mpBoxer->mpLegs[0]->SetBlendRatio(ratio);
        mpBoxer->mpLegs[1]->SetBlendRatio(ratio);
        break;
    }

    case EMotion_Punch: {
        f32 ratio = mRatio;
        mpBoxer->mpPosture->SetBlendRatio(ratio);
        mpBoxer->mpBody->SetBlendRatio(ratio);
        mpBoxer->mpLegs[0]->SetGetUpRatio(ratio);
        mpBoxer->mpLegs[1]->SetGetUpRatio(ratio);
        break;
    }

    case EMotion_FadeOut:
    case EMotion_FadeOutSlow: {
        f32 ratio = mRatio;
        LowerBlendRatio(mpBoxer->mpBody, ratio);
        if (mpBoxer->mpPosture->GetBlendRatio() > ratio) {
            mpBoxer->mpPosture->SetBlendRatio(ratio);
        }
        LowerBlendRatio(mpBoxer->mpHead, ratio);
        LowerBlendRatio(mpBoxer->mpArms[0], ratio);
        LowerBlendRatio(mpBoxer->mpArms[1], ratio);
        LowerBlendRatio(mpBoxer->mpLegs[0], ratio);
        LowerBlendRatio(mpBoxer->mpLegs[1], ratio);
        break;
    }

    case EMotion_Walk: {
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

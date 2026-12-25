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
#include <Pack/RPUtility/RPUtlDohObjMgrBase.h>

#include <egg/core.h>

#include <nw4r/ut.h>

//! Part of its velocity that a body part keeps in each step: linear, angular
static const f32 VEL_RATES[] = {0.985f, 0.95f};
//! Same, for slow motion. The first value is used for both, the second never
static const f32 SLOW_VEL_RATES[] = {0.988f, 0.96f};
//! How a part reacts to the push of a collision: restitution, friction
static const f32 PUSH_PARAM[] = {0.01f, 0.8f};

// NOTE: The order of these is the one of the original .rodata
//! End of the spring of an arm on the chest. Only Y is used
static const nw4r::math::_VEC3 SHOULDER_OFFSET = {0.0f, 2.75f, 0.0f};
//! Reaction to a part of a boxer: restitution, linear and angular friction,
//! linear and angular rate of the spin
static const f32 BOXER_HIT_PARAM[] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
//! Same, for the floor
static const f32 FLOOR_HIT_PARAM[] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
//! Center of RPBoxAvoid, from the head
static const Vec HEAD_CENTER = {0.0f, 0.0f, -2.0f};
//! Limits of the guard pose of a player
static const RPBoxGuardParam GUARD_PARAM = {
    {3.0f, 3.0f, 3.5f},       {-5.4f, 0.0f, 0.0f},
    {1.5f, 3.0f, 0.0f},       {4.5f, 3.0f, 0.0f},
    {-0.95f, 0.21f, -0.407f}, {-0.5f, -0.03f, 0.12f},
    {-0.164f, -0.33f, 0.419f}};
//! Limits of the guard pose of the trainer with the mitts
static const RPBoxGuardParam MITT_GUARD_PARAM = {
    {2.0f, 3.5f, 3.0f},      {0.0f, 0.0f, 0.0f},  {0.0f, 1.5f, 0.0f},
    {0.0f, 0.0f, 0.0f},      {-0.54f, 0.5f, -0.346f}, {-0.6f, 0.5f, 0.0f},
    {-0.54f, 0.5f, 0.127f}};
//! Another guard pose. The original has it too, and never uses it
static const RPBoxGuardParam UNUSED_GUARD_PARAM = {
    {2.0f, 3.0f, 3.0f},       {-5.4f, 0.0f, 0.0f},
    {1.0f, 3.4f, 0.0f},       {3.5f, 3.0f, 0.0f},
    {-1.0f, 0.079f, -0.407f}, {-0.61f, 0.03f, 0.127f},
    {-0.103f, 0.066f, 0.261f}};
//! Distance to the side at the end of a punch that leans: of the arm away from
//! the side that the boxer leans to, and of the arm on that side
// NOTE: The third value is not used, but the original has it.
static const f32 LEAN_REACH[] = {4.0f, 7.0f, 0.0f};
const s8 gRPBoxSideSigns[] = {1, -1};

/**
 * @brief Part of a boxer that a collider belongs to
 * @details Values of RPBoxColliderInfo::partKind.
 */
enum {
    ESidePart_Arm,
    ESidePart_Leg, //!< Set by RPBoxLeg
    ESidePart_Head,
    ESidePart_BodySphere,   //!< RPBoxBody::Sphere
    ESidePart_BodyCollider, //!< RPBoxBody::Collider
    ESidePart_Avoid = 7,    //!< Set by RPBoxAvoid
};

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

void RPBoxLerpPose(RPBoxPose* pOut, const RPBoxPose* pFrom,
                   const RPBoxPose* pTo, f32 posRatio, f32 rotRatio);

/******************************************************************************
 *
 * RPBoxBoxer
 *
 ******************************************************************************/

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

/**
 * @brief Sets the settings and creates the parts of the boxer
 */
void RPBoxBoxer::Create() {
    // Hits, recovery and guard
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

    // Place of the gloves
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

    // Punches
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

    // Shape of the arm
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

    // Hits on the gloves and the mitts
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

    // Parts. The body has to be first, the springs of the others need it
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

/**
 * @brief Loads the models and the effects
 */
void RPBoxBoxer::LoadResource() {
    mpGlove->LoadResource();
    mpEffect->LoadResource();
}

/**
 * @brief Calculates the matrix of the boxer
 *
 * @param pMtx Place in the ring, from RPBoxPosition
 */
inline void RPBoxBoxer::CalcMatrix(const nw4r::math::MTX34* pMtx) {
    mpPosture->CalcFeet();
    PSMTXConcat(*pMtx, mpPosture->mFeetMtx, mMtx);
    PSMTXInverse(mMtx, mInvMtx);
}

/**
 * @brief Puts the boxer somewhere and restarts the pose of every part
 *
 * @param pMtx Place in the ring, from RPBoxPosition
 */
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

/**
 * @brief Resets the boxer at the start of a game
 * @details The opponent, the view and the flags are set after this.
 */
void RPBoxBoxer::Reset() {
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
    mControl = EControl_Show;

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
    mGuardParam = GUARD_PARAM;
    mIsDodge = 0;
    mStartTimer = 10;
    mPush = 0.0f;
}

/**
 * @brief Resets the parts that need the settings of SetView
 */
void RPBoxBoxer::ResetLate() {
    mpCtrl->Reset();
    mpGlove->Reset();
}

/**
 * @brief Gets the boxer ready for a round
 */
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
 * @brief Scales a rate per frame by the speed of the game
 */
inline f32 GetStepRate(f32 rate) {
    f32 stepRate = rate * RPUtlDohObjMgrBase::GetFrameStep();
    return stepRate;
}

/**
 * @brief Moves a value towards a target
 *
 * @param rate Part of the way, per frame
 */
inline void ApproachValue(f32* pValue, f32 target, f32 rate) {
    rate = GetStepRate(rate);
    *pValue = RPBoxLerp(rate, *pValue, target);
}

/**
 * @brief Reads the input and decides what the boxer does in this frame
 * @details The final poses are made later, see the class. Nothing runs while
 * the replay plays.
 */
void RPBoxBoxer::Calc() {
    if (RPBoxScene::GetInstance()->GetReplay()->IsPlay()) {
        return;
    }

    // A player who has beaten the champion and holds button 1 at the start gets
    // the special gloves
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

    // Follow a jump to another place
    RPBoxPosition* pPosition =
        RPBoxScene::GetInstance()->GetObjManager()->GetPosition();
    if (pPosition->IsLastFlag(RPBoxPosition::EFlag_Set)) {
        SetPosition(pPosition->GetMtx(mSlot));
    }

    // Input, and what the boxer does with it
    mpCtrl->Calc();
    CalcMode();
    CalcAction();
    CalcGuardParam();

    // Progress of the latest punch
    if (mpArms[0]->mPunchNo > mpArms[1]->mPunchNo) {
        mPunchSide = 0;
    } else {
        mPunchSide = 1;
    }
    mPunchProgress = GetPunchArm()->GetPunchProgress();
    mStopRatio = GetPunchArm()->mPunch.mStopRatio;

    if (0.0f == mPunchProgress) {
        mNoPunchFrame += RPUtlDohObjMgrBase::GetFrameStep();
    } else {
        mNoPunchFrame = 0.0f;
    }

    // A real punch stops the movement, which then comes back slowly
    if (mPunchProgress > 0.0f &&
        GetPunchArm()->mPunch.mKind != RPBoxPunch::EKind_Show) {
        mMoveRate = 0.0f;
    } else {
        mMoveRate = RPBoxLerp(0.05f * RPUtlDohObjMgrBase::GetFrameStep(),
                              mMoveRate, 1.0f);
    }

    // Who drives the other one back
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

    // Place, arms, weave, posture, and the rest of the body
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
        // MATCH: The original tests for this and does nothing
        if (0.0f == mActionMgr.GetFrame()) {
        }
        break;
    }

    case EAction_Mitt: {
        mode = RPBoxWeave::EMode_Mitt;
        break;
    }

    case EAction_Down: {
        mode = RPBoxWeave::EMode_Still;
        break;
    }

    case EAction_Stand:
    case EAction_7:
    case EAction_8: {
        mode = RPBoxWeave::EMode_Half;
        break;
    }
    }
    mpWeave->Calc(mode, mMoveRate);

    for (int i = 0; i < 2; i++) {
        mpPosture->RaiseHeight(mpLegs[i]->mBodyRise);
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
extern f32 gRPBoxGravity;

/**
 * @brief Starts the poses of the frame
 * @details Runs before the simulation steps.
 */
void RPBoxBoxer::CalcPhysics() {
    if (RPBoxScene::GetInstance()->GetReplay()->IsPlay()) {
        return;
    }

    mpBlendMgr->Calc();
    mpGlove->CalcMotion();

    // An arm that starts to punch takes the next number of mPunchNo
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

    f32 accel = -gRPBoxGravity;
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

/**
 * @brief Finishes the frame after the simulation steps
 * @details Makes the final matrices, then updates what depends on them: gloves,
 * stamina, camera, model, effects and the direction of the head.
 */
void RPBoxBoxer::Entry() {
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

    // How close together the gloves are, seen from the front
    nw4r::math::VEC3 diff;
    nw4r::math::VEC3 axisZ;
    nw4r::math::VEC3 axisY;
    nw4r::math::VEC3Sub(&diff, &mpArms[0]->mpRigidBody->mPos,
                        &mpArms[1]->mpRigidBody->mPos);
    RPBoxMtxGetAxes(&mMtx, NULL, &axisY, &axisZ);
    ProjectOnPlane(&diff, axisZ, 0.0f);

    mGloveNearRatio =
        1.0f - RPBoxGetRatio(PSVECMag(diff), mGloveNearDist, mGloveFarDist);
    f32 height = nw4r::math::FAbs(nw4r::math::VEC3Dot(&axisY, &diff));
    mGuardRatio = mGloveNearRatio *
                  (1.0f - RPBoxGetRatio(height, 0.5f, mGloveNearDist));

    mpStamina->Calc(IsAction(EBoxerIs_UseStamina),
                    !(RPBoxScene::GetInstance()->GetDirector()->mStatus &
                      RPBoxDirector::EStatus_Fight));
    mpCamera->SetFollow(mpBody->mCameraFollow);
    mpCamera->Calc();
    mpGlove->Calc();
    mpEffect->Calc();
    mpCtrl->CalcRumble();

    // The trainer holds the balls
    if (mpBallManager != NULL && mNo == RPBoxObjManager::BOXER_TRAINER) {
        for (int i = 0; i < 2; i++) {
            mpBallManager->SetHandMtx(i, mpArms[i]->mMtx);
        }
        mpBallManager->mPlayerX = mpOpponent->mpWeave->mLean.x;
    }

    CalcLook();
}

/**
 * @brief Ends the life rings when the scene ends
 */
void RPBoxBoxer::Exit() {
    mpEffect->Exit();
}

/**
 * @brief Forgets the contacts of the last simulation step
 */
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

/**
 * @brief Moves the parts by one simulation step
 * @details Runs before the collision tests of the step.
 */
void RPBoxBoxer::CalcCollision() {
    mpAvoid->mEnable = IsAction(EBoxerIs_CanDodge);

    if (mpOpponent != NULL) {
        nw4r::math::VEC3 pos;
        PSMTXMultVec(mpHead->mMtx, &HEAD_CENTER, pos);
        mpAvoid->Calc(&pos, &mMtx, &mInvMtx,
                      mpOpponent->IsAction(EBoxerIs_Punch));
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

/**
 * @brief Pushes the parts out of what they touched in this step
 */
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

/**
 * @brief Tests the arms of this boxer against the other boxer
 * @details RPBoxArm::Collider::OnHit decides what a contact means.
 *
 * @param pBoxer Other boxer
 * @param first Whether to test the arms against each other. The call for the
 * other boxer leaves that out.
 */
void RPBoxBoxer::CollideBoxer(RPBoxBoxer* pBoxer, BOOL first) {
    RPUtlCollider* pHeadCollider;
    RPBoxHead* pHead = pBoxer->mpHead;

    for (int i = 0; i < 2; i++) {
        RPBoxArm* pArm = mpArms[i];
        if (!pArm->IsCollide()) {
            continue;
        }

        pArm->SetColliderKind(RPBoxArm::EColliderKind_Boxer);
        u32 flag = pArm->GetSideFlag();
        RPUtlCollider* pCollider = pArm->GetCollider();

        // Arms
        if (first) {
            for (int j = 0; j < 2; j++) {
                RPBoxArm* pOther = pBoxer->mpArms[j];
                if (pOther->IsCollide()) {
                    pOther->SetColliderKind(RPBoxArm::EColliderKind_Boxer);
                    if (RPUtlCollider::Collide(pCollider, pOther->mpCollider,
                                               0.5f) == 1) {
                        pArm->TouchArm(pOther);
                        pOther->TouchArm(pArm);
                    }
                }
            }
        }

        // The place that the head has just left
        if (pBoxer->mpAvoid->mStateMgr.GetState() ==
                RPBoxAvoid::EState_Dodged &&
            pArm->mPunch.mResult == RPBoxPunch::EResult_None) {
            if (RPUtlCollider::Collide(pCollider, pBoxer->mpAvoid->mpCollider,
                                       0.0f) == 1) {
                mpArms[i]->SetHitFlag(RPBoxBodyPart::EHitFlag_Dodge);
            }
        }

        // Head: a punch has to touch the small collider first
        pHeadCollider = pHead->mpCollider;
        if (pArm->mPunch.mResult == RPBoxPunch::EResult_None) {
            pHead->SetColliderKind(RPBoxHead::EColliderKind_Punch);
            if (RPUtlCollider::Collide(pCollider, pHeadCollider, 1.0f) == 1) {
                mpArms[i]->SetHitFlag(RPBoxBodyPart::EHitFlag_Head);
                pHead->SetHitFlag(flag);
            }
        }
        pHead->SetColliderKind(RPBoxHead::EColliderKind_Full);
        RPUtlCollider::Collide(pHeadCollider, pCollider, 0.0f);

        // Upper body: a punch has to touch one of the colliders first
        if (pArm->mPunch.mResult == RPBoxPunch::EResult_None) {
            for (int j = 0; j < 2; j++) {
                if (RPUtlCollider::Collide(pCollider,
                                           pBoxer->mpBody->mpColliders[j],
                                           1.0f) == 1) {
                    mpArms[i]->SetHitFlag(RPBoxBodyPart::EHitFlag_Body);
                    pBoxer->mpBody->SetHitFlag(flag);
                }
            }
        }
        pBoxer->mpBody->mpRigid->Collide(pCollider, 0.0f);
    }
}

/**
 * @brief Tests the boxer against the ring
 */
void RPBoxBoxer::CollideField(RPBoxField* pField) {
    mpArms[1]->SetColliderKind(RPBoxArm::EColliderKind_Other);
    mpArms[0]->SetColliderKind(RPBoxArm::EColliderKind_Other);
    mpHead->SetColliderKind(RPBoxHead::EColliderKind_Full);
    pField->CollideBoxer(this);
}

/**
 * @brief Tests the parts of this boxer against each other
 * @details Also finds a dodge: the head has left the place of RPBoxAvoid.
 */
void RPBoxBoxer::CollideSelf() {
    mpHead->SetColliderKind(RPBoxHead::EColliderKind_Full);
    RPUtlCollider* pHeadCollider = mpHead->mpCollider;
    mpArms[1]->SetColliderKind(RPBoxArm::EColliderKind_Other);
    mpArms[0]->SetColliderKind(RPBoxArm::EColliderKind_Other);

    if (mpAvoid->mStateMgr.GetState() == RPBoxAvoid::EState_Watch &&
        RPUtlCollider::Collide(pHeadCollider, mpAvoid->mpCollider, 0.0f) !=
            1) {
        mpAvoid->mStateMgr.ChangeState(RPBoxAvoid::EState_Dodged);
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

    mpHead->SetColliderKind(RPBoxHead::EColliderKind_Self);
    mpBody->mpRigid->Collide(mpHead->mpCollider, 0.0f);
}

/**
 * @brief Gets the product of RPBoxLeg::GetRatio of both legs
 */
f32 RPBoxBoxer::GetLegRatio() const {
    return mpLegs[0]->GetRatio() * mpLegs[1]->GetRatio();
}

/**
 * @brief Starts what belongs to the part of the match that begins
 * @details Sets the action, the motion and what the boxer may do (mControl).
 */
void RPBoxBoxer::CalcMode() {
    mStateMgr.Calc(RPUtlDohObjMgrBase::GetFrameStep());

    f32 frame = mStateMgr.GetFrame();
    switch (mStateMgr.GetState()) {
    // The motion of the pose ends before the boxer can move
    case EMode_Intro: {
        if (0.0f == frame) {
            mActionMgr.Reset(EAction_Pose);
        } else if (mpBlendMgr->IsEnd()) {
            mActionMgr.Reset(EAction_Stand);
            mControl = EControl_Free;
        }
        break;
    }

    // The boxer walks when RPBoxPosition says so
    case EMode_RoundStart: {
        if (0.0f == frame) {
            mActionMgr.Reset(EAction_Stand);
            mControl = EControl_NoPunch;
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
            mControl = EControl_Show;
            mpBlendMgr->Start(RPBoxBlendMgr::EMotion_FadeOut);
            mActionMgr.ChangeState(EAction_Fight);
        }
        break;
    }

    // A boxer that is down does not punch, the other one only for show
    case EMode_Fight:
    case EMode_Down: {
        if (0.0f == frame) {
            if (mStateMgr.GetState() == EMode_Fight) {
                mpBlendMgr->Start(RPBoxBlendMgr::EMotion_FadeOut);
                mActionMgr.ChangeState(EAction_Fight);
                mControl = EControl_Fight;
            } else if (mActionMgr.GetState() == EAction_Down) {
                mControl = EControl_NoPunch;
            } else {
                mControl = EControl_Show;
            }
        }
        mpCondition->Calc(RPBoxScene::GetInstance()->GetMain()->mDownFrame);
        break;
    }

    case EMode_RoundEnd: {
        if (0.0f == frame) {
            mControl = EControl_Show;
        }
        break;
    }

    case EMode_Judge: {
        if (0.0f == frame) {
            mControl = EControl_NoPunch;
            mActionMgr.Reset(EAction_Idle);
            mpBlendMgr->Start(RPBoxBlendMgr::EMotion_FadeOut);
        }
        break;
    }

    // After the judges the idle motion only fades out, else the boxer poses
    case EMode_Win:
    case EMode_Lose: {
        if (0.0f == frame) {
            if (mStateMgr.GetPrevState() == EMode_Judge) {
                mpBlendMgr->Start(RPBoxBlendMgr::EMotion_FadeOutSlow);
            } else {
                mActionMgr.Reset(EAction_Pose);
            }
            mControl = EControl_Free;
        } else if (mpBlendMgr->IsEnd()) {
            mActionMgr.ChangeState(EAction_Stand);
            mpBlendMgr->Start(RPBoxBlendMgr::EMotion_FadeOutSlow);
        }
        break;
    }

    case EMode_Mitt: {
        if (0.0f == frame) {
            mControl = EControl_Mitt;
            mActionMgr.ChangeState(EAction_Mitt);
            mpBlendMgr->Start(RPBoxBlendMgr::EMotion_FadeOut);
        }
        break;
    }

    case EMode_Ball:
    case EMode_Sandbag: {
        if (0.0f == frame) {
            mControl = EControl_NoPunch;
            mActionMgr.Reset(mStateMgr.GetState() == EMode_Ball
                                 ? EAction_Ball
                                 : EAction_Sandbag);
        }
        break;
    }

    case EMode_TrainingEnd: {
        if (0.0f == frame) {
            mControl = EControl_Show;
        }
        break;
    }

    case EMode_TrainerWait: {
        if (0.0f == frame) {
            mControl = EControl_NoPunch;
            mActionMgr.Reset(EAction_TrainerWait);
        }
        break;
    }
    }
}

/**
 * @brief Runs the action of the boxer
 * @details A hit goes through EAction_Hit back to the fight. A knockdown goes
 * through EAction_Down and EAction_GetUp.
 */
void RPBoxBoxer::CalcAction() {
    BOOL isBlendEnd = TRUE;
    mActionMgr.Calc(RPUtlDohObjMgrBase::GetFrameStep());

    // A new action forgets that the parts touched the floor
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

    // Motion of a real punch
    if ((mActionMgr.GetState() == EAction_Fight ||
         mActionMgr.GetState() == EAction_Stand) &&
        IsAction(EBoxerIs_PunchStart) &&
        GetPunchArm()->mPunch.mKind != RPBoxPunch::EKind_Show) {
        mpBlendMgr->Start(RPBoxBlendMgr::EMotion_Punch);
    }

    switch (mActionMgr.GetState()) {
    case EAction_Fight:
    case EAction_Stand: {
        // The rigid bodies still fade out after these
        EAction prev = mActionMgr.GetPrevState();
        if (prev == EAction_Hit || prev == EAction_Down ||
            prev == EAction_GetUp) {
            isBlendEnd = FALSE;
        }

        if (IsAction(EBoxerIs_Guard)) {
            mpStamina->Consume(RPBoxStamina::EAction_Guard, -1.0f);
        } else if (IsAction(EBoxerIs_Tired)) {
            mpStamina->Consume(RPBoxStamina::EAction_Tired, -1.0f);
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

        // The head and the body recover before the boxer moves again. More
        // knockdowns make that later
        f32 rate = RPBoxLerp(mpCondition->GetDownRatio(), mRecoverTimeMax,
                             mRecoverTimeMin);
        // The arms alone come later than all parts, so that seems useless
        f32 armRate = mArmRecoverScale * rate;
        if (frame >= mHitFrames * rate &&
            (mPhysicsMgr.GetState() == EBlend_Hit ||
             mPhysicsMgr.GetState() == EBlend_RecoverArms)) {
            mPhysicsMgr.ChangeState(EBlend_Recover);
        }
        if (frame >= mHitFrames * armRate &&
            mPhysicsMgr.GetState() == EBlend_Hit) {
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
            mControl = EControl_None;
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
        // MATCH: The original tests for this and does nothing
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
        if (0.0f == frame || mpSandbag->IsTrainerChange()) {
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

    // Take the parts back from the rigid bodies, unless a hit or a fall runs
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

/**
 * @brief Moves the limits of the guard to the ones of the mode
 */
void RPBoxBoxer::CalcGuardParam() {
    const RPBoxGuardParam* pParam = &GUARD_PARAM;
    if (mStateMgr.GetState() == EMode_Mitt &&
        mNo == RPBoxObjManager::BOXER_TRAINER) {
        pParam = &MITT_GUARD_PARAM;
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

/**
 * @brief Hands the parts over to their rigid bodies and takes them back
 * @details Falling and getting up follow the flags of RPBoxPosture: each one
 * says that some parts do not hold themselves up any more.
 */
void RPBoxBoxer::CalcBlend() {
    mPhysicsMgr.Calc(RPUtlDohObjMgrBase::GetFrameStep());

    f32 frame = mPhysicsMgr.GetFrame();
    switch (mPhysicsMgr.GetState()) {
    case EBlend_Hit: {
        mpHead->BlendIn(3, 1.0f);
        mpBody->BlendIn(3, 1.0f);
        break;
    }

    // One part after another gives way
    case EBlend_Fall: {
        if (mpPosture->mFlags & RPBoxPosture::EFlag_Legs) {
            mpLegs[0]->SetSupport(FALSE);
            mpLegs[1]->SetSupport(FALSE);
        }
        if (mpPosture->mFlags & RPBoxPosture::EFlag_Body) {
            mpBody->BlendIn(1, 1.0f);
        }
        if (mpPosture->mFlags & RPBoxPosture::EFlag_Head) {
            mpHead->BlendIn(1, 1.0f);
        }
        if (mpPosture->mFlags & RPBoxPosture::EFlag_Arms) {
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

    // One part after another holds itself up again
    case EBlend_GetUp: {
        if (!(mpPosture->mFlags & RPBoxPosture::EFlag_Legs)) {
            mpLegs[0]->SetSupport(TRUE);
            mpLegs[1]->SetSupport(TRUE);
        }
        if (!(mpPosture->mFlags & RPBoxPosture::EFlag_Body)) {
            mpBody->BlendOut(1, FALSE, mFallBlendSpeed);
        }
        if (!(mpPosture->mFlags & RPBoxPosture::EFlag_Head)) {
            mpHead->BlendOut(1, FALSE, mFallBlendSpeed);
        }
        if (!(mpPosture->mFlags & RPBoxPosture::EFlag_Arms)) {
            mpArms[0]->BlendOut(1, FALSE, mFallBlendSpeed);
            mpArms[1]->BlendOut(1, FALSE, mFallBlendSpeed);
        }
        break;
    }

    // All parts come back. More knockdowns make it slower
    case EBlend_Recover: {
        f32 speed = RPBoxLerp(mpCondition->GetDownRatio(), mRecoverSpeedMin,
                              mRecoverSpeedMax);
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
        f32 speed = RPBoxLerp(mpCondition->GetDownRatio(), mRecoverSpeedMin,
                              mRecoverSpeedMax);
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

/**
 * @brief Tells the head what to look at
 * @details It looks forwards in a pose. In the fight it looks at the end of the
 * punch, or at the head of the other boxer. With a sandbag it looks at that.
 */
void RPBoxBoxer::CalcLook() {
    EMode mode = mStateMgr.GetState();
    if (mode == EMode_Intro || mode == EMode_Win || mode == EMode_Lose) {
        mpHead->SetTarget(NULL);
        return;
    }

    if (mpOpponent != NULL) {
        nw4r::math::VEC3 pos;
        // A hand has an old tilt (EFlag_OldTilt). Positive is the left one
        if (0.0f != mpWeave->mOldTiltSide) {
            if (mpWeave->mOldTiltSide > 0.0f) {
                RPBoxVec3Lerp(&pos, mpCombination->GetTimeRatio(),
                              mpArms[0]->mTargets[0], mpArms[0]->mTargets[1]);
            } else {
                RPBoxVec3Lerp(&pos, mpCombination->GetTimeRatio(),
                              mpArms[1]->mTargets[0], mpArms[1]->mTargets[1]);
            }
        } else if (mPunchProgress > 0.0f &&
                   GetPunchArm()->mPunch.mKind != RPBoxPunch::EKind_Show) {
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

/**
 * @brief Shows a frame of the replay
 *
 * @param index Frame, with a fraction
 */
void RPBoxBoxer::ApplyReplay(f32 index) {
    mpGlove->ApplyReplay(index);
    mpGlove->Calc();
    mpEffect->Calc();
}

void RPBoxBoxer::StoreReplay(u16 index) {
    mpGlove->StoreReplay(index);
}

/**
 * @brief Scales a number of frames by the speed of the game
 */
inline f32 ToFrames(u32 num) {
    return num * RPUtlDohObjMgrBase::GetFrameStep();
}

/**
 * @brief Called when the boxer was put somewhere else
 */
void RPBoxBodyPart::OnSetPosition() {}

/**
 * @brief Answers a question about the state of the boxer
 *
 * @param action EBoxerIs, which says what each case means
 */
bool RPBoxBoxer::IsAction(int action) const {
    switch (action) {
    case EBoxerIs_Free: {
        return mActionMgr.GetState() == EAction_Fight ||
               mActionMgr.GetState() == EAction_Stand;
    }

    // Dodging, see RPBoxAvoid. EResult_Ball also means that a punch was dodged
    case EBoxerIs_PunchDodged: {
        return (mpArms[0]->mActionMgr.GetState() == RPBoxArm::EAction_Punch &&
                mpArms[0]->mPunch.mResult == RPBoxPunch::EResult_Dodged) ||
               (mpArms[1]->mActionMgr.GetState() == RPBoxArm::EAction_Punch &&
                mpArms[1]->mPunch.mResult == RPBoxPunch::EResult_Dodged);
    }

    case EBoxerIs_Dodge: {
        return mpOpponent != NULL && mpOpponent->IsAction(EBoxerIs_PunchDodged);
    }

    case EBoxerIs_PunchDodgedStart: {
        return ((mpArms[0]->mFlags2 & RPBoxArm::EFlag2_Result) &&
                mpArms[0]->mPunch.mResult == RPBoxPunch::EResult_Dodged) ||
               ((mpArms[1]->mFlags2 & RPBoxArm::EFlag2_Result) &&
                mpArms[1]->mPunch.mResult == RPBoxPunch::EResult_Dodged);
    }

    case EBoxerIs_DodgeStart: {
        return mpOpponent != NULL &&
               mpOpponent->IsAction(EBoxerIs_PunchDodgedStart);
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
                RPBoxDirector::EStatus_Fight) &&
               RPBoxScene::GetInstance()->GetDirector()->mActions.armTired ==
                   0 &&
               (mModeFlags & EFlag_CanDodge);
    }

    case EBoxerIs_LeavePunch: {
        return mIsDodge;
    }

    // Knockdown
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

    // Hits, and the punch of this boxer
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

    // Guard and stamina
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
                   RPBoxDirector::EEvent_Dodge &&
               (RPBoxScene::GetInstance()->GetDirector()->mStatus &
                RPBoxDirector::EStatus_Fight);
    }

    // What the mode and the director allow
    case EBoxerIs_CanDamage: {
        return (RPBoxScene::GetInstance()->GetDirector()->mStatus &
                RPBoxDirector::EStatus_Fight) &&
               (mModeFlags & EFlag_CanDamage);
    }

    case EBoxerIs_CanPunch: {
        return !(RPBoxScene::GetInstance()->GetDirector()->mStatus &
                 RPBoxDirector::EStatus_DodgeCamera) &&
               (mModeFlags & EFlag_CanPunch);
    }

    // The rest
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
        return IsAction(EBoxerIs_PunchDodged) &&
               mActionMgr.GetState() == EAction_Fight;
    }

    default: {
        return false;
    }
    }
}

/**
 * @brief Draws the model and the effects
 */
// MATCH: Which passes the empty cases name is a guess. The jump table needs
// some after RENDERPASS_SYSDRAW, a gap before RENDERPASS_SV, and some after it.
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

/**
 * @brief Tests whether the view that draws is the one of this boxer
 */
BOOL RPBoxBoxer::IsOwnView() {
    return RPGrpRenderer::GetCurrentViewID() == mView3D;
}

/**
 * @brief Tests RPBoxScene::IsXluSnap
 */
BOOL RPBoxBoxer::IsXluSnap() {
    return RPBoxScene::GetInstance()->IsXluSnap() == TRUE;
}

/**
 * @brief Tests whether the player sees the hands of its boxer
 * @details Both hands give the same answer.
 */
BOOL RPBoxBoxer::IsHandVisible(int /* side */) const {
    return (mModeFlags & EFlag_ShowHands) || IsAction(EBoxerIs_Tired);
}

/**
 * @brief Tests whether the player sees the body of its boxer
 */
BOOL RPBoxBoxer::IsBodyVisible() {
    return !(mModeFlags & EFlag_HideBody);
}

/**
 * @brief Gets the height at which the boxer stands
 */
f32 RPBoxBoxer::GetFloorHeight() const {
    return mMtx._13;
}

/**
 * @brief Gets the part of its velocity that a leg keeps in a step
 */
f32 RPBoxBoxer::GetLegLinRate() const {
    return RPBoxLerp(RPUtlDohObjMgrBase::GetFrameStep(), SLOW_VEL_RATES[0],
                     VEL_RATES[0]);
}

/**
 * @brief Same as GetLegLinRate, for the rotation
 */
f32 RPBoxBoxer::GetLegAngRate() const {
    return RPBoxLerp(RPUtlDohObjMgrBase::GetFrameStep(), SLOW_VEL_RATES[0],
                     VEL_RATES[1]);
}

/**
 * @brief Takes a punch, see RPBoxHitTarget::Hit
 * @details A hit with damage makes the boxer stagger and pushes the part that
 * was touched (mpHitPart). RPBoxPosture sways the whole body.
 */
BOOL RPBoxBoxer::Hit(const RPBoxPunchHit* pPunch, f32 linRate, f32 angRate) {
    BOOL isDown = FALSE;
    f32 pushRate;
    f32 linScale = 1.0f;
    f32 angScale = 1.0f;
    f32 pushLinRate = 1.0f;
    f32 pushAngRate = 1.0f;

    // MATCH: The result is not used
    f32 comboRate = 1.0f;
    for (int i = 0; i < pPunch->mCombo; i++) {
        comboRate *= mComboRate;
    }

    // The trainer and a boxer that still staggers move less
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

    // What the punch hit
    f32 dizzy = 0.0f;
    switch (pPunch->mResult) {
    case RPBoxPunch::EResult_Head:
    case RPBoxPunch::EResult_Body:
    case RPBoxPunch::EResult_MittFoul: {
        f32 scale = pPunch->mResult == RPBoxPunch::EResult_Body ? 0.5f : 1.0f;
        pushRate = 1.0f;
        mHitPower = pPunch->mPower * pPunch->mHitPower;

        // Stagger, and take the damage. The body costs half the health
        if (pPunch->GetDamage() > 0.0f) {
            mActionMgr.ChangeState(EAction_Hit);
            mPhysicsMgr.ChangeState(EBlend_Hit);
            mHitFrames = mHitLength;

            if (IsAction(EBoxerIs_CanDamage) &&
                (RPBoxScene::GetInstance()->GetDirector()->mStatus &
                 RPBoxDirector::EStatus_Fight)) {
                // The targets see the punch as an RPBoxPunchHit
                const RPBoxPunch* pOwner =
                    reinterpret_cast<const RPBoxPunch*>(pPunch);
                f32 damage = pPunch->GetDamage();
                isDown = mpCondition->Damage(
                    scale * (damage * pOwner->GetHealthRate()),
                    damage * pOwner->GetHealthRate());
            }
        }

        if (isDown && !RPBoxScene::GetInstance()->GetMain()->Stub_802CB9C4()) {
            dizzy = mpCondition->mDizzy;
        }

        // Push the part. A knockdown pushes harder
        f32 power = linRate * (4.0f * dizzy + linScale);
        mpHitPart->mpRigidBody->applyForceAt(
            pPunch->mPos, 0.0f, angRate * (angScale + dizzy), pPunch->mForce);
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

    case RPBoxPunch::EResult_MeetPunch: {
        pushRate = mMeetRate;
        pushLinRate = mMeetLinRate;
        pushAngRate = mMeetAngRate;
        break;
    }

    case RPBoxPunch::EResult_Mitt: {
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

    // Sway of the whole body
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

/**
 * @brief Finds what a punch at this boxer should aim at
 * @details Takes the head, the chest or the hips, whichever is closest to the
 * line of the punch. For the trainer an open mitt goes first.
 *
 * @param[out] pOffset From the start of the punch to the target
 * @param rPos Start of the punch
 * @param rDir Direction of the punch
 */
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

    // The mitts
    switch (mNo) {
    case RPBoxObjManager::BOXER_TRAINER: {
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

/**
 * @brief Creates the rigid body and the colliders
 */
void RPBoxBodyPart::LoadResource() {}

/**
 * @brief Resets the pose and the blend
 */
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
    mBlendLevel = LEVEL_NONE;
}

/**
 * @brief First update of the part in a frame
 * @details Here it only runs mShake, which nothing starts and nothing reads.
 */
void RPBoxBodyPart::Calc() {
    mShakeMgr.Calc(RPUtlDohObjMgrBase::GetFrameStep());

    f32 frame = mShakeMgr.GetFrame();

    switch (mShakeMgr.GetState()) {
    case EShake_None: {
        break;
    }

    case EShake_Start: {
        // MATCH: The ratio is rounded, which needs a double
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

/**
 * @brief Starts the pose of a frame, and forgets the hits of the last one
 */
void RPBoxBodyPart::PrepareFrame() {
    mFrameHitFlags = 0;
    mFlags &= ~(EFlag_Hit | EFlag_HitBall);
    mFlags &= ~EFlag_FloorFirst;
}

/**
 * @brief Runs one simulation step
 * @details Here that is only the blend with the rigid body. Classes that
 * override it move the part too.
 */
void RPBoxBodyPart::CalcPose() {
    mFlags &= ~(EFlag_0 | EFlag_1);
    mFlags |= EFlag_1;
    mBlendMgr.Calc();

    f32 frame = mBlendMgr.GetFrame();
    switch (mBlendMgr.GetState()) {
    case EBlend_Out: {
        mBlendRate -= mBlendSpeed * RPUtlDohObjMgrBase::GetStep();
        if (mBlendRate <= 0.0f) {
            mBlendRate = 0.0f;
        }
        mPhysicsRatio = -(mBlendRate - 2.0f) * mBlendRate;
        break;
    }

    case EBlend_In: {
        mBlendRate += mBlendSpeed * RPUtlDohObjMgrBase::GetStep();
        if (mBlendRate >= 1.0f) {
            mBlendRate = 1.0f;
        }
        mPhysicsRatio = mBlendRate * mBlendRate;
        break;
    }
    }
}

/**
 * @brief Moves the rigid body by one step and blends the pose with it
 *
 * @param pTarget Pose without the animation and the rigid body
 * @param linRate Part of the velocity to keep
 * @param angRate Same, for the rotation
 */
void RPBoxBodyPart::Move(const nw4r::math::MTX34* pTarget, f32 linRate,
                         f32 angRate) {
    Integrate(linRate, angRate);
    Follow(pTarget);
}

/**
 * @brief Makes the final matrix of the frame
 * @details Here that is only the position, after the last push.
 */
void RPBoxBodyPart::CalcMtx() {
    nw4r::math::VEC3 offset;
    nw4r::math::VEC3TransformNormal(&offset, &mMtx,
                                    &mpRigidBody->mCenterOffset);

    mMtx._03 = offset.x + mpRigidBody->mPos.x;
    mMtx._13 = offset.y + mpRigidBody->mPos.y;
    mMtx._23 = offset.z + mpRigidBody->mPos.z;
}

void RPBoxBodyPart::ClearHit() {
    mHitFlags = 0;
}

/**
 * @brief Records that something touched the part
 *
 * @param flag EHitFlag, or the flags of the ring and the sandbags
 */
void RPBoxBodyPart::SetHitFlag(u32 flag) {
    mHitFlags |= flag;
    mFrameHitFlags |= flag;
}

/**
 * @brief Moves the rigid body by one step
 *
 * @param linRate Part of the velocity to keep
 * @param angRate Same, for the rotation
 */
void RPBoxBodyPart::Integrate(f32 linRate, f32 angRate) {
    f32 rate = 1.0f;

    mpRigidBody->mVel.x *= linRate;
    mpRigidBody->mVel.y *= linRate;
    mpRigidBody->mVel.z *= linRate;
    mpRigidBody->mAngMomentum.x *= angRate;
    mpRigidBody->mAngMomentum.y *= angRate;
    mpRigidBody->mAngMomentum.z *= angRate;
    mpRigidBody->integrateImpulse(rate * RPUtlDohObjMgrBase::GetStep());
}

/**
 * @brief Gets the position of the rigid body of a part
 */
inline const nw4r::math::VEC3& GetRigidPos(const RPBoxBodyPart* pPart) {
    return pPart->mpRigidBody->mPos;
}

/**
 * @brief Blends the pose with the animation and with the rigid body
 * @details The result goes to mMtx and back to the rigid body.
 *
 * @param pTarget Pose without the animation and the rigid body
 */
void RPBoxBodyPart::Follow(const nw4r::math::MTX34* pTarget) {
    // Animation
    PSMTXCopy(*pTarget, mComplementer.mFrom);
    mComplementer.Calc();

    const nw4r::math::MTX34& rMtx = mComplementer.mMtx;
    nw4r::math::VEC3 pos;
    nw4r::math::VEC3 offset;
    nw4r::math::VEC3TransformNormal(&offset, &rMtx,
                                    &mpRigidBody->mCenterOffset);

    pos.x = rMtx._03 - offset.x;
    pos.y = rMtx._13 - offset.y;
    pos.z = rMtx._23 - offset.z;
    nw4r::math::QUAT quat;
    C_QUATMtx(quat, rMtx);

    // Rigid body, which stands still while the pose alone moves the part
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

/**
 * @brief Pushes the part away from what it touches, see
 * RPUtlRigid::collideVelocity
 */
void RPBoxBodyPart::Push(const nw4r::math::VEC3& rNormal, f32 restitution,
                         f32 friction, f32 depth) {
    mpRigidBody->collideVelocity(rNormal, restitution, friction, depth);
}

/**
 * @brief Hands the part over to its rigid body
 *
 * @param level Priority. BlendOut needs the same one, or force
 * @param speed Change per frame
 */
void RPBoxBodyPart::BlendIn(int level, f32 speed) {
    if (level <= mBlendLevel) {
        mBlendLevel = level;
    }
    mBlendMgr.ChangeState(EBlend_In);
    mBlendSpeed = speed;
}

/**
 * @brief Takes the part back from its rigid body
 *
 * @param level Priority that BlendIn got
 * @param force Whether to ignore the priority
 * @param speed Change per frame
 */
void RPBoxBodyPart::BlendOut(int level, BOOL force, f32 speed) {
    if (mBlendLevel == level || force) {
        mBlendMgr.ChangeState(EBlend_Out);
        mBlendLevel = LEVEL_NONE;
        mBlendSpeed = speed;
    }
}

/**
 * @brief Answers a question about the state of the part
 *
 * @param state 0 asks whether a punch hit the part in this frame
 */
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
 * @brief Gets the rotation from one direction towards another one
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
        f32 angle =
            nw4r::math::Atan2Rad(length, nw4r::math::VEC3Dot(&rFrom, &rTo));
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

/**
 * @brief Stores the size, so that an arm knows which one it touched
 *
 * @param kind EColliderKind
 */
inline void RPBoxHead::Collider::SetKind(int kind) {
    mKind = kind;
    static_cast<RPBoxColliderInfo*>(mpUserData)->partNo =
        static_cast<u8>(kind);
}

RPBoxBoxer::Head::Head(RPBoxBoxer* pBoxer) : RPBoxBodyPart(pBoxer) {}

/**
 * @brief Creates the rigid body and the collider, sets the settings
 */
void RPBoxHead::LoadResource() {
    mpRigidBody = new RPUtlRigid();
    mpRigidBody->init();

    mpSpring = new RPBoxSpring(mpRigidBody, mpBoxer->mpBody->mpRigidBody);

    mpCollider = new RPBoxHead::Collider(this);
    mpCollider->CreateUserData();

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

/**
 * @brief Resets the head, it looks forwards
 */
void RPBoxHead::Reset() {
    RPBoxBodyPart::Reset();

    mpRigidBody->init();
    mpRigidBody->setMass(mParam.mass);
    mpRigidBody->setBoxInertia(mParam.size.x, mParam.size.y, mParam.size.z,
                               1.0f);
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

/**
 * @brief Looks forwards from the new place
 */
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

/**
 * @brief Calculates where the head looks, and the nod
 * @details A quick lean to the front or back starts a nod, a punch stops it.
 */
void RPBoxHead::PrepareFrame() {
    RPBoxBodyPart::PrepareFrame();
    PSMTXIdentity(mPoseMtx);

    // Nod
    if (mpBoxer->IsAction(EBoxerIs_Punch)) {
        mNodFrame = -1.0f;
    }

    if (mNodFrame >= 0.0f) {
        mNodFrame += RPUtlDohObjMgrBase::GetFrameStep();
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
        mNod.x = RPBoxLerp(mNodBackRate * RPUtlDohObjMgrBase::GetFrameStep(),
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

    // The head follows most of the lean of the body to the side
    nw4r::math::VEC3 up;
    const nw4r::math::MTX34& rMtx = mpBoxer->mpBody->mMtx;
    up.x = rMtx._01;
    // MATCH: All three are read, though two are replaced below
    up.y = rMtx._11;
    up.z = rMtx._21;
    up.x *= 0.8f;
    up.y = 1.0f;
    up.z = 0.0f;
    PSVECNormalize(up, up);
    mPoseMtx._01 = up.x;
    mPoseMtx._11 = up.y;
    mPoseMtx._21 = up.z;

    // Turn the front towards the target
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
                     mTurnScale *
                         (mTurnRate * RPUtlDohObjMgrBase::GetFrameStep()));
        RotateVec(&mFront, turn, mFront);
    }

    // Matrix, with the nod
    const nw4r::math::VEC3& rFront = mFront;
    mPoseMtx._02 = rFront.x;
    mPoseMtx._12 = rFront.y;
    mPoseMtx._22 = rFront.z;
    RPUtlDohMath::MTX34Normalize(&mPoseMtx, &mPoseMtx,
                                 RPUtlDohMath::AxisOrder_ZY);

    nw4r::math::MTX34 nodMtx;
    PSMTXRotRad(nodMtx, 'x', NW4R_MATH_PI * mNod.x);
    PSMTXConcat(mPoseMtx, nodMtx, mPoseMtx);

    // MATCH: This does nothing
    nw4r::math::MTX34 mtx;
    PSMTXIdentity(mtx);
    PSMTXConcat(mPoseMtx, mtx, mPoseMtx);

    // The spring holds the head at the neck
    nw4r::math::VEC3 neck(0.0f, mNeckHeight, 0.0f);
    PSMTXMultVec(mpBoxer->mpBody->mChestLocalMtx, neck, neck);
    mpSpring->SetOffset(1, neck);
}

/**
 * @brief Adds the gravity, all of it when the boxer is down
 */
void RPBoxHead::AddGravity(f32 accel) {
    f32 rate = mpBoxer->IsAction(EBoxerIs_Down) ? 1.0f : mParam.gravity;
    mpRigidBody->mForce.y += rate * (accel * mpRigidBody->mMass);
}

void RPBoxHead::ClearHit() {
    mHitFlags = 0;
    mpCollider->ClearHit();
}

/**
 * @brief Pulls the head to the neck
 */
void RPBoxHead::CalcSpring() {
    mpSpring->Calc(mParam.spring, mParam.damping, mParam.spring,
                   mParam.damping, 1.0f, mParam.angRate);
}

/**
 * @brief Moves the head by one simulation step
 */
void RPBoxHead::CalcPose() {
    RPBoxBodyPart::CalcPose();

    // Put the pose on the neck
    nw4r::math::MTX34 mtx;
    PSMTXCopy(mPoseMtx, mtx);
    nw4r::math::VEC3 neck(0.0f, mNeckHeight, 0.0f);
    PSMTXMultVec(mpBoxer->mpBody->mUpperMtx.mMtx, neck, neck);
    mtx._03 = neck.x;
    mtx._13 = neck.y;
    mtx._23 = neck.z;

    Move(&mtx,
         RPBoxLerp(RPUtlDohObjMgrBase::GetFrameStep(), SLOW_VEL_RATES[0],
                   VEL_RATES[0]),
         RPBoxLerp(RPUtlDohObjMgrBase::GetFrameStep(), SLOW_VEL_RATES[0],
                   VEL_RATES[1]));
    // The neck does not bend or turn further than this
    RPBoxMtxLimit(&mMtx, &mpBoxer->mpBody->mUpperMtx.mMtx, 0.8f, 0.4f);
    C_QUATMtx(mpRigidBody->mRot, mMtx);

    nw4r::math::VEC3 offset;
    nw4r::math::VEC3TransformNormal(&offset, &mMtx,
                                    &mpRigidBody->mCenterOffset);
    mpRigidBody->mPos.x = mMtx._03 - offset.x;
    mpRigidBody->mPos.y = mMtx._13 - offset.y;
    mpRigidBody->mPos.z = mMtx._23 - offset.z;
    mpCollider->SetPos(mpRigidBody->mPos);
}

/**
 * @brief Pushes the head out of what it touched
 */
void RPBoxHead::ApplyCollision() {
    if (mpCollider->mState != RPUtlCollider::EState_Hit) {
        return;
    }

    nw4r::math::VEC3 push;
    mpCollider->GetPush(&push);
    Push(push, PUSH_PARAM[0], PUSH_PARAM[1], 1.0f);
}

/**
 * @brief Makes the final matrix, and smooths the movement of the head
 * @details mMove blends its direction and its length separately. RPBoxEffect
 * reads it.
 */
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

    f32 rate = 0.1f * RPUtlDohObjMgrBase::GetFrameStep();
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

/**
 * @brief Sets the size of the collider
 *
 * @param kind EColliderKind
 */
void RPBoxHead::SetColliderKind(int kind) {
    switch (kind) {
    case EColliderKind_Full: {
        mpCollider->SetRadius(mRadius);
        break;
    }

    case EColliderKind_Punch: {
        mpCollider->SetRadius(mPunchRadius);
        break;
    }

    case EColliderKind_Self: {
        mpCollider->SetRadius(0.6f * mRadius);
        break;
    }
    }

    mpCollider->SetKind(kind);
}

BOOL RPBoxHead::IsState(int state) {
    return RPBoxBodyPart::IsState(state);
}

/**
 * @brief Creates the description of the collider that others read
 */
void RPBoxHead::Collider::CreateUserData() {
    mKind = EColliderKind_Full;
    RPBoxColliderInfo* pInfo = new RPBoxColliderInfo;
    pInfo->kind = RPBoxColliderInfo::EKind_Boxer;
    pInfo->no = mpHead->mpBoxer->mSlot;
    pInfo->partKind = ESidePart_Head;
    pInfo->partNo = static_cast<u8>(mKind);
    pInfo->pOwner = mpHead;
    mpUserData = pInfo;
}

/**
 * @brief Stops the rigid body of a part at a contact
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
 * @brief Called when a part touches the ring
 * @details In a fall, the first contact of the head or the body counts as the
 * impact. The body stops sliding when the fall is over.
 */
inline void TouchFloor(RPBoxBodyPart* pPart, const RPUtlColliderHit* pHit,
                       const nw4r::math::VEC3& rPos, f32 step) {
    CollidePart(pPart, pHit, rPos, step, FLOOR_HIT_PARAM);

    if (pPart->mpBoxer->mActionMgr.GetState() != RPBoxBoxer::EAction_Down) {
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

/**
 * @brief Stops the head at a boxer or the ring
 * @details EKind_Body is the ring. The balls do not move the head.
 */
void RPBoxHead::Collider::OnHit(RPUtlCollider* pOther,
                              const RPUtlColliderHit* pHit, f32 step) {
    const RPBoxColliderInfo* pInfo =
        static_cast<const RPBoxColliderInfo*>(pOther->mpUserData);
    nw4r::math::VEC3 pos;
    nw4r::math::VEC3Add(&pos, &mPos, pHit->pContactPos);

    switch (pInfo->kind) {
    case RPBoxColliderInfo::EKind_Ball: {
        break;
    }

    case RPBoxColliderInfo::EKind_Boxer: {
        if (pInfo->partKind <= ESidePart_BodySphere) {
            CollidePart(mpHead, pHit, pos, step, BOXER_HIT_PARAM);
        }
        break;
    }

    case RPBoxColliderInfo::EKind_Field: {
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
    pInfo->kind = RPBoxColliderInfo::EKind_Boxer;
    pInfo->no = pBody->mpBoxer->mSlot;
    pInfo->partKind = ESidePart_BodyCollider;
    pInfo->partNo = no;
    pInfo->pOwner = pBody;
    mpUserData = pInfo;
}

//! Direction of the main hand along the X axis, for the left and the right one
static const s8 HAND_SIGNS[] = {1, -1};

//! Tilt of the hips from RPBoxWeave::mAngle: backwards, forwards, turn, side
static RPBoxCurve sHipBackCurve(0.0f, 0.0f, 4.0f, 1.0f, 1.0f, -4.0f);
static RPBoxCurve sHipFrontCurve(0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0.0f);
static RPBoxCurve sHipTurnCurve(0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f);
static RPBoxCurve sHipSideCurve(0.0f, 0.0f, 4.0f, 1.0f, 1.0f, -4.0f);

/**
 * @brief Tests whether the left hand is the main hand
 */
inline bool IsLeftHand(const RPBoxBoxer* pBoxer) {
    return pBoxer->mModeFlags & RPBoxBoxer::EFlag_LeftHand;
}

/**
 * @brief Gets the turn of the fighting stance, in half turns
 * @details In a fight the boxer turns by 45 degrees to the side of its main
 * hand. That takes the first 30 frames of each action.
 */
inline f32 GetStartTurn(const RPBoxBoxer* pBoxer) {
    if (pBoxer->mControl == RPBoxBoxer::EControl_Fight) {
        return 0.25f *
               RPBoxGetRatio(pBoxer->mActionMgr.GetFrame(), 0.0f, 30.0f) *
               HAND_SIGNS[IsLeftHand(pBoxer) ^ 1];
    }
    return 0.0f;
}

RPBoxBoxer::Body::Body(RPBoxBoxer* pBoxer) : RPBoxBodyPart(pBoxer) {}

/**
 * @brief Sets the settings, creates the rigid body and the colliders
 */
void RPBoxBody::LoadResource() {
    // Hips, chest and base of the feet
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
    // Spheres and colliders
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
    // Camera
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
        mpColliders[i]->CreateUserData();
    }

    mpBlendHit = new RPBoxMtxBlendHit();
    mpBlendHit->LoadResource();
}

/**
 * @brief Resets the pose, places the spheres and sets up the rigid body
 */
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

    // Two spheres at the chest and two at the hips, left and right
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
    mpRigidBody->setBoxInertia(mParam.size.x, mParam.size.y, mParam.size.z,
                               1.0f);

    // MATCH: These constants are never used
    nw4r::math::VEC3 center(0.0f, 3.2f, 0.0f);
    nw4r::math::VEC3 size(2.5f, 1.0f, 1.0f);
    unk438 = 0.0f;
    mCameraFollow = 1.0f;
    mTilt = RPUtlDohMath::VEC3_ZERO;
    mpBlendHit->Reset();
}

/**
 * @brief Calculates the turn of the hips and the chest from the weave
 */
void RPBoxBody::Calc() {
    RPBoxBodyPart::Calc();

    // The camera follows less during a punch
    mFollowMgr.Calc(RPUtlDohObjMgrBase::GetFrameStep());
    f32 frame = mFollowMgr.GetFrame();

    switch (mFollowMgr.GetState()) {
    case EState_Guard: {
        if (frame >= mFollowWait) {
            mCameraFollow += mFollowRise * RPUtlDohObjMgrBase::GetFrameStep();
            if (mCameraFollow >= 1.0f) {
                mCameraFollow = 1.0f;
            }
        }
        break;
    }

    case EState_Punch: {
        mCameraFollow -= mFollowFall * RPUtlDohObjMgrBase::GetFrameStep();
        if (mCameraFollow <= mFollowMin) {
            mCameraFollow = mFollowMin;
        }
        break;
    }
    }

    // Turn of the weave, with a curve for each direction
    nw4r::math::MTX34 hipMtx;
    nw4r::math::MTX34 turnMtx;
    nw4r::math::MTX34 invMtx;
    nw4r::math::MTX34 chestMtx;
    RPBoxWeave* pWeave = mpBoxer->mpWeave;
    nw4r::math::VEC3 angle(
        pWeave->mAngle.x,
        GetSign(pWeave->mAngle.y) *
            sHipTurnCurve.Get(nw4r::math::FAbs(pWeave->mAngle.y)),
        GetSign(pWeave->mAngle.z) *
            sHipSideCurve.Get(nw4r::math::FAbs(pWeave->mAngle.z)));
    nw4r::math::VEC3 up;
    nw4r::math::VEC3 front;
    nw4r::math::VEC3 axisX;
    nw4r::math::VEC3 axisY;
    nw4r::math::VEC3 axisZ;

    if (angle.x > 0.0f) {
        angle.x = sHipBackCurve.Get(angle.x);
    } else {
        angle.x = -sHipFrontCurve.Get(-angle.x);
    }

    // Hips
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

    // Turn of the stance
    PSMTXRotRad(turnMtx, 'y', NW4R_MATH_PI * GetStartTurn(mpBoxer));
    turnMtx._03 = 0.0f;
    turnMtx._13 = 0.0f;
    turnMtx._23 = 0.25f;

    RPBoxMtxLerpRot(&mHipMtx, mHipRate * RPUtlDohObjMgrBase::GetFrameStep(),
                    &mHipMtx, &hipMtx);
    PSMTXConcat(mHipMtx, turnMtx, mPoseMtx);

    // Chest. RPBoxPosture::mMoveMtx only moves, so these are the plain axes
    PSMTXInverse(mpBoxer->mpPosture->mMoveMtx, invMtx);
    GetAxis(&axisX, invMtx, 0);
    GetAxis(&axisY, invMtx, 1);
    GetAxis(&axisZ, invMtx, 2);

    nw4r::math::VEC3 chestUp(0.0f, 1.0f, 0.0f);
    nw4r::math::VEC3 chestFront(0.0f, 0.0f, 1.0f);

    f32 side = mChestTiltScale.z * pWeave->mAngle.z;
    chestUp.x += axisX.x * side;
    chestUp.y += axisX.y * side;
    chestUp.z += axisX.z * side;
    f32 tilt = mChestTiltScale.x * pWeave->mAngle.x;
    chestUp.x += axisZ.x * tilt;
    chestUp.y += axisZ.y * tilt;
    chestUp.z += axisZ.z * tilt;
    f32 turn = mChestTiltScale.y * pWeave->mAngle.y;
    chestFront.x += axisX.x * turn;
    chestFront.y += axisX.y * turn;
    chestFront.z += axisX.z * turn;
    PSVECNormalize(chestUp, chestUp);
    PSVECNormalize(chestFront, chestFront);

    SetAxis(&chestMtx, 1, &chestUp);
    SetAxis(&chestMtx, 2, &chestFront);
    RPUtlDohMath::MTX34Normalize(&chestMtx, &chestMtx,
                                 RPUtlDohMath::AxisOrder_YZ);
    RPBoxMtxLerpRot(&mChestMtx, mChestRate * RPUtlDohObjMgrBase::GetFrameStep(),
                    &mChestMtx, &chestMtx);
    PSMTXCopy(mChestMtx, mChestLocalMtx);

    // The upper spheres move with the chest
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

/**
 * @brief Moves the colliders of the chest (0) and the hips (1)
 */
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

/**
 * @brief Moves the upper body by one simulation step
 */
void RPBoxBody::CalcPose() {
    RPBoxBodyPart::CalcPose();

    nw4r::math::MTX34 mtx;
    PSMTXConcat(mpBoxer->mpPosture->mBaseMtx, mPoseMtx, mtx);

    // While it stands, the posture alone places the body
    RPBoxPosture* pPosture = mpBoxer->mpPosture;
    nw4r::math::VEC3 pos;
    pos.x = pPosture->mBaseMtx._03;
    pos.y = pPosture->mBaseMtx._13;
    pos.z = pPosture->mBaseMtx._23;
    RPBoxVec3Lerp(&mpRigidBody->mPos, pPosture->mStandRatio, mpRigidBody->mPos,
                  pos);

    Move(&mtx,
         RPBoxLerp(RPUtlDohObjMgrBase::GetFrameStep(), SLOW_VEL_RATES[0],
                   VEL_RATES[0]),
         RPBoxLerp(RPUtlDohObjMgrBase::GetFrameStep(), SLOW_VEL_RATES[0],
                   VEL_RATES[1]));
    RPBoxMtxLimit(&mMtx, &mpBoxer->mpPosture->mBaseMtx, 0.9f, -1.0f);
    C_QUATMtx(mpRigidBody->mRot, mMtx);

    // It does not slide on the floor
    if (mFlags & EFlag_FloorStay) {
        nw4r::math::VEC3 last;
        last.x = mLastMtx._03;
        last.y = mLastMtx._13;
        last.z = mLastMtx._23;
        mpRigidBody->mPos.x = last.x;
        mpRigidBody->mPos.z = last.z;
    }

    // Chest, and what the legs need
    PSMTXConcat(mMtx, mChestLocalMtx, mUpperMtx.mFrom);
    mUpperMtx.mRatio = GetMotionRatio();
    mUpperMtx.Calc();
    CalcWaist();
    CalcFront();

    mpRigid->UpdateSpheres(mMtx);
    CalcColliders();
}

/**
 * @brief Pushes the upper body out of what it touched
 */
void RPBoxBody::ApplyCollision() {
    nw4r::math::VEC3 push;
    if (mpRigid->CalcPush(&push)) {
        Push(push, PUSH_PARAM[0], PUSH_PARAM[1], 1.0f);
    }
}

/**
 * @brief Makes the final matrices of the frame
 */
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

/**
 * @brief Calculates mWaistMtx, where the legs join
 * @details Its X axis is halfway between the body and the line from foot to
 * foot, its Y axis halfway between the body and the line from the feet to it.
 */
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
 * @brief Moves a point onto a plane, same as ProjectOnPlane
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

/**
 * @brief Calculates the matrices that the feet and the knees use, and mTilt
 */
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

    // The feet take back a part of the turn of the stance
    PSMTXRotAxisRad(turnMtx, boxerY,
                    mFootTurnScale * (NW4R_MATH_PI * GetStartTurn(mpBoxer)));

    // MATCH: The tilt in the space of the boxer is not used
    nw4r::math::VEC3 local;
    nw4r::math::VEC3TransformNormal(&local, &mpBoxer->mInvMtx, &axisY);
    mTilt.x = axisY.x;
    mTilt.z = axisY.z;

    // Level the axes. X is halfway to the one of the boxer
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

            // The knees follow mostly the tilt of the waist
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

    // The feet stand below a point above the body, moved by the lean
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

/**
 * @brief Creates the description of the sphere that others read
 */
void RPBoxBody::Sphere::CreateUserData() {
    RPBoxColliderInfo* pInfo = new RPBoxColliderInfo;
    pInfo->kind = RPBoxColliderInfo::EKind_Boxer;
    pInfo->no = mpBody->mpBoxer->mSlot;
    pInfo->partKind = ESidePart_BodySphere;
    pInfo->partNo = mNo;
    pInfo->pOwner = mpBody;
    mpUserData = pInfo;
}

void RPBoxBody::Sphere::ClearHit() {
    mState = EState_None;
    mPush.x = mPush.y = mPush.z = mPushOther.x = mPushOther.y = mPushOther.z =
        0.0f;
}

/**
 * @brief Stops the upper body at a boxer or the ring
 */
void RPBoxBody::Sphere::OnHit(RPUtlCollider* pOther,
                              const RPUtlColliderHit* pHit, f32 step) {
    const RPBoxColliderInfo* pInfo =
        static_cast<const RPBoxColliderInfo*>(pOther->mpUserData);
    nw4r::math::VEC3 pos;
    nw4r::math::VEC3Add(&pos, &mPos, pHit->pContactPos);

    switch (pInfo->kind) {
    case RPBoxColliderInfo::EKind_Boxer: {
        if (pInfo->partKind <= ESidePart_BodySphere) {
            CollidePart(mpBody, pHit, pos, step, BOXER_HIT_PARAM);
        }
        break;
    }

    case RPBoxColliderInfo::EKind_Field: {
        TouchFloor(mpBody, pHit, pos, step);
        break;
    }
    }
}

/**
 * @brief Does nothing. RPBoxArm::Collider::OnHit handles a punch
 */
void RPBoxBody::Collider::OnHit(RPUtlCollider* /* pOther */,
                              const RPUtlColliderHit* pHit, f32 /* step */) {
    // MATCH: The result is not used
    nw4r::math::VEC3 pos;
    nw4r::math::VEC3Add(&pos, &mPos, pHit->pContactPos);
}

/******************************************************************************
 *
 * RPBoxArm
 *
 ******************************************************************************/

RPBoxBoxer::Arm::Arm(RPBoxBoxer* pBoxer, int side)
    : RPBoxBodyPart(pBoxer),
      mSide(static_cast<ESide>(side)),
      mPunch(side != 0),
      mpBlendLoop(NULL),
      mpBlendArm(NULL) {
    mpPosHistory = new RPUtlRingBuffer<nw4r::math::VEC3>(20);
    mpTiltHistory = new RPUtlRingBuffer<nw4r::math::VEC3>(20);
}

/**
 * @brief Creates the rigid body, the collider and the spring
 */
void RPBoxArm::LoadResource() {
    // MATCH: These constants are never used
    nw4r::math::_VEC3 offset = {-0.5f, -1.0f, 3.0f};
    f32 damping = 6.0f;
    f32 spring = 4.0f;

    mpRigidBody = new RPUtlRigid();
    mpRigidBody->init();

    mpCollider = new RPBoxArm::Collider(this);
    mpCollider->CreateUserData();

    mpBlendLoop = new RPBoxMtxBlendLoop();
    mpBlendLoop->LoadResource();

    if (mpBoxer->GetNo() == RPBoxObjManager::BOXER_TRAINER) {
        mpBlendArm = new RPBoxMtxBlendArm();
        mpBlendArm->LoadResource();
    }

    mpSpring = new RPBoxSpring(mpRigidBody, mpBoxer->mpBody->mpRigidBody);
}

/**
 * @brief Resets the arm, same as OnSetPosition
 */
void RPBoxArm::Reset() {
    OnSetPosition();
}

/**
 * @brief Resets the arm to its guard
 */
void RPBoxArm::OnSetPosition() {
    RPBoxBoxer* pBoxer = mpBoxer;

    RPBoxBodyPart::Reset();

    mpRigidBody->init();
    mpRigidBody->setMass(pBoxer->mArmParam.mass);
    mpRigidBody->setBoxInertia(pBoxer->mArmParam.size.x,
                               pBoxer->mArmParam.size.y,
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

/**
 * @brief Reads the input: starts a punch, moves the guard
 * @details Kinds of punch (RPBoxPunch::EKind): 0 jab, 1 straight, 2 body blow,
 * 3 uppercut, 4 hook, 5 only for show. RPBoxPunch::Start turns the first
 * straight of a combination into a jab, unless the main hand does it.
 */
// MATCH: The sides that are compared have to be enums (RPBoxSide). With int
// getters the order of the loads changes. isFree has to come from an inline.
void RPBoxArm::Calc() {
    RPBoxWeave* pWeave;
    RPBoxBoxer* pBoxer = mpBoxer;
    RPBoxArmInput input = pBoxer->mInputs[mSide];

    RPBoxBodyPart::Calc();

    // What the boxer may do
    switch (mpBoxer->mControl) {
    case RPBoxBoxer::EControl_NoPunch: {
        input.flags = 0;
        break;
    }

    case RPBoxBoxer::EControl_None: {
        input.flags = 0;
        input.tilt.x = input.tilt.y = input.tilt.z = 0.0f;
        break;
    }

    case RPBoxBoxer::EControl_Fight:
    case RPBoxBoxer::EControl_Show:
    case RPBoxBoxer::EControl_Free: {
        break;
    }
    }

    mFlags2 &= ~(EFlag2_18 | EFlag2_Low | EFlag2_NotLow | EFlag2_LowBody);

    pWeave = mpBoxer->mpWeave;
    // MATCH: The result is not used
    mpTiltHistory->get(8);

    // A low glove punches from below
    mFlags2 |= EFlag2_NotLow;
    if (mSmoothTilt.y <= pBoxer->mLowGloveTilt.y &&
        -gRPBoxSideSigns[mSide] * mSmoothTilt.x >= pBoxer->mLowGloveTilt.x) {
        mFlags2 |= EFlag2_Low | EFlag2_LowBody;
        mFlags2 &= ~EFlag2_NotLow;
    }

    // Follow the action of the boxer
    switch (mpBoxer->mActionMgr.GetState()) {
    case RPBoxBoxer::EAction_Down: {
        if (0.0f == mpBoxer->mActionMgr.GetFrame()) {
            mPunchMgr.Reset(EPunch_Guard);
            mPunch.Cancel();
        }
        break;
    }

    case RPBoxBoxer::EAction_Mitt: {
        if (mActionMgr.GetState() != EAction_MittOut &&
            mActionMgr.GetState() != EAction_MittRest) {
            mActionMgr.ChangeState(EAction_MittRest);
            mPunchMgr.ChangeState(EPunch_MittRest);
        }
        break;
    }

    case RPBoxBoxer::EAction_Hit: {
        break;
    }
    }

    // Where the tilt comes from
    mTiltMgr.Calc(RPUtlDohObjMgrBase::GetFrameStep());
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
        if (mpBoxer->mActionMgr.GetState() != RPBoxBoxer::EAction_Hit) {
            mTiltMgr.ChangeState(ETilt_Free);
        }
        break;
    }
    }

    // Speed of the guard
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

    // Start a punch
    if (input.flags & RPBoxArmInput::EFlag_Punch) {
        if (IsState(EIs_CanPunch)) {
            int kind;
            BOOL isFree = IsFreePunch();

            if (isFree) {
                kind = RPBoxPunch::EKind_Show;
            } else if (input.flags & RPBoxArmInput::EFlag_CloseA) {
                kind = RPBoxPunch::EKind_Hook;
                if (mFlags2 & EFlag2_Low) {
                    kind = RPBoxPunch::EKind_Uppercut;
                }
            } else if (input.flags & RPBoxArmInput::EFlag_CloseB) {
                if (mFlags2 & EFlag2_NotLow) {
                    kind = RPBoxPunch::EKind_Hook;
                } else {
                    kind = RPBoxPunch::EKind_Uppercut;
                }
            } else {
                kind = RPBoxPunch::EKind_Straight;
                if (mFlags2 & EFlag2_LowBody) {
                    kind = RPBoxPunch::EKind_BodyBlow;
                }
            }

            // A punch counts for the combination when the other arm hit last
            f32 one = 1.0f;
            u16 combo = mpBoxer->mpCombination->GetCount();
            f32 ratio = mpBoxer->mpCombination->GetTimeRatio();
            if (combo != 0 && mSide == mpBoxer->mpCombination->GetSide()) {
                combo = 0;
                ratio = 0.0f;
            }

            // The sooner it follows, the more it aims by itself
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
            mpBoxer->mpStamina->Consume(RPBoxStamina::EAction_PunchStart,
                                        mPunch.GetPower());
        } else if (mActionMgr.GetState() == EAction_Punch) {
            mpBoxer->mpStamina->Consume(RPBoxStamina::EAction_PunchBusy,
                                        mPunch.GetPower());
        }
    }

    // Hold a mitt out
    if (input.flags & RPBoxArmInput::EFlag_MittOut) {
        if (mActionMgr.GetState() == EAction_MittRest) {
            mActionMgr.ChangeState(EAction_MittOut);
        }
    }

    if (IsState(EIs_Cross) && mActionMgr.GetState() == EAction_Guard) {
        mActionMgr.ChangeState(EAction_CrossOne);
    }

    // Tilt. The Z axis moves the guard up and down as well as forwards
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

    // Never happens
    if (IsFlag2(EFlag2_2)) {
        mFlags2 &= ~EFlag2_2;
        mActionMgr.ChangeState(EAction_7);
    }
    mFlags2 &= ~EFlag2_Guard;

    // Shoulder
    nw4r::math::VEC3 shoulder = mpBoxer->mGuardParam.shoulder;
    mShoulderPos = shoulder;
    mShoulderPos.x = gRPBoxSideSigns[mSide] * shoulder.x +
                     pWeave->mAngle.z * pBoxer->mShoulderTurn.z;
    mShoulderPos.z += pWeave->mAngle.x * pBoxer->mShoulderTurn.x +
                      pWeave->mAngle.y * pBoxer->mShoulderTurn.y;

    RPBoxPosture* pPosture = mpBoxer->mpPosture;
    nw4r::math::VEC3Add(&mShoulderPos, &mShoulderPos,
                        &pPosture->mShoulderOffset);
    PSMTXMultVec(pPosture->mBaseMtx, mShoulderPos, mShoulderPos);

    // Guard, smoothed
    RPBoxPose pose;
    CalcGuardPose(&pose);
    RPBoxLerpPose(
        &mLocalPose, &mLocalPose, &pose,
        mPosRate * (pBoxer->mGuardPosRate * RPUtlDohObjMgrBase::GetFrameStep()),
        mRotRate *
            (pBoxer->mGuardRotRate * RPUtlDohObjMgrBase::GetFrameStep()));

    nw4r::math::MTX34Mult(&mGuardPose.mtx, &mpBoxer->mpPosture->mBaseMtx,
                          &mLocalPose.mtx);
    nw4r::math::VEC3Add(&mGuardPose.pos, &mShoulderPos, &mLocalPose.pos);

    // Start of a punch, from the smoothed tilt
    RPBoxVec3Lerp(&mSmoothTilt, pBoxer->mTiltRate, mSmoothTilt, mTilt);
    CalcGuardPos(&mGuardPos, &mSmoothTilt);
    nw4r::math::VEC3Add(&mGuardPos, &mShoulderPos, &mGuardPos);
}

/**
 * @brief Runs the action of the arm and calculates the start of its pose
 */
void RPBoxArm::PrepareFrame() {
    RPBoxBoxer* pBoxer = mpBoxer;
    f32 ratio = 0.0f;

    mFrameHitFlags = 0;
    mFlags &= ~(EFlag_Hit | EFlag_HitBall);
    mFlags &= ~EFlag_FloorFirst;
    mActionMgr.Calc(RPUtlDohObjMgrBase::GetFrameStep());

    f32 frame = mActionMgr.GetFrame();

    switch (mActionMgr.GetState()) {
    case 0: {
        break;
    }

    case EAction_Guard: {
        if (0.0f == frame) {
            mpBoxer->mpBody->mFollowMgr.ChangeState(
                RPBoxBody::EState_Guard);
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
                RPBoxBody::EState_Punch);
            unk164 = 0.0f;
            mPunchNo = mpBoxer->mPunchNo;

            // The boxer has dodged a punch that still runs: this one is a
            // counter and adds the power of that one
            RPBoxBoxer* pOwner = mpBoxer;
            const RPBoxDirector::Actions& rActions =
                RPBoxScene::GetInstance()->GetDirector()->GetActions();
            if (rActions.dodge & 1 << pOwner->mSlot) {
                if (pOwner->mpOpponent->IsAction(EBoxerIs_DodgeCounterOpen)) {
                    RPBoxBoxer* pOpponent = mpBoxer->mpOpponent;
                    f32 power = pOpponent->GetPunchArm()->mPunch.GetPower();
                    mPunch.mFlags |=
                        RPBoxPunch::EFlag_DodgeCounter |
                        RPBoxPunch::EFlag_Counter;
                    mPunch.mDamageBase = power;
                }
            }
        }

        // Such a counter also follows the target
        if (mPunchMgr.GetState() == EPunch_Go) {
            if (mPunch.mFlags & RPBoxPunch::EFlag_DodgeCounter) {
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

    // Both arms have to ask for it. EIs_Cross is always false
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

    // Start of the pose: the guard, with the turn of a mitt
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

    // Flags that last one frame
    mFlags2 &= ~EFlag2_3;
    mFlags2 &= ~EFlag2_Miss;
    mFlags2 &= ~(EFlag2_Result | EFlag2_Contact | EFlag2_Counter |
                 EFlag2_DodgeCounter);
    mFlags2 &= ~EFlag2_MeetPunch;
    mFlags2 &= ~EFlag2_17;
    mFlags2 &= ~EFlag2_Exhausted;
    mFlags2 &= ~(EFlag2_Block | EFlag2_MittHit | EFlag2_MittFoul);

    unk2AC = RPBoxLerp(ratio, 1.0f, pBoxer->unk330);
}

/**
 * @brief Adds the gravity, all of it when the boxer is down or tired
 */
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

/**
 * @brief Pulls the hand to the shoulder
 * @details The rest length is the last length of the arm, so the spring mostly
 * damps. While the rigid body moves the arm, it moves to mFreeArmLength.
 */
void RPBoxArm::CalcSpring() {
    nw4r::math::VEC3 offset(2.0f * gRPBoxSideSigns[mSide], SHOULDER_OFFSET.y,
                            0.0f);
    PSMTXMultVec(mpBoxer->mpBody->mChestLocalMtx, offset, offset);
    mpSpring->SetOffset(1, offset);

    RPBoxBoxer* pBoxer = mpBoxer;
    f32 length = mBlendMgr.GetState() == EBlend_In ? pBoxer->mFreeArmLength
                                                   : mpSpring->GetLength();
    mpSpring->SetRestLength(
        RPBoxLerp(pBoxer->mArmLengthRate * RPUtlDohObjMgrBase::GetStep(),
                  mpSpring->GetLength(), length));
    mpSpring->Calc(pBoxer->mArmParam.spring, pBoxer->mArmParam.damping,
                   pBoxer->mArmParam.spring, pBoxer->mArmParam.damping, 1.0f,
                   pBoxer->mArmParam.angRate);
}

/**
 * @brief Moves the arm into EPunch_Cross or out of it
 */
inline void RPBoxArm::CalcCrossRatio() {
    f32 step = RPUtlDohObjMgrBase::GetStep();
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

/**
 * @brief Runs the punch and moves the arm by one simulation step
 */
void RPBoxArm::CalcPose() {
    RPBoxBoxer* pBoxer = mpBoxer;
    mPunch.Calc();

    // Follow the state of the punch
    if (mPunch.mStateMgr.GetState() == RPBoxPunch::EState_Go &&
        mPunchMgr.GetState() == EPunch_Guard) {
        mPunchMgr.ChangeState(EPunch_Go);
    } else if (mPunch.mStateMgr.GetState() == RPBoxPunch::EState_Hit &&
               mPunchMgr.GetState() == EPunch_Go) {
        mPunchMgr.ChangeState(EPunch_Hit);
    }

    // A punch of the other arm asks to end the stop. That does nothing, since
    // ClearHitStop only works before the hit (RPBoxPunch::EState_Go)
    EPunch punch = mPunchMgr.GetState();
    if (punch == EPunch_Hit || punch == EPunch_Back) {
        RPBoxArm* pOther =
            mpBoxer->GetArmStep(static_cast<RPBoxSide>(mSide == 0));
        if (pOther->mPunchMgr.GetState() == EPunch_Go &&
            0.0f == pOther->mPunchMgr.GetFrame()) {
            mPunch.ClearHitStop();
        }
    }

    mPunchMgr.Calc(RPUtlDohObjMgrBase::GetFrameStep());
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

        // It ends as a miss. A new punch of the other arm, a hit on this boxer
        // (the flag against that is never set) or EControl_NoPunch stops it
        f32 ratio = mPunchRatio;
        f32 max = mPunch.mHitRatioMax;
        if (ratio >= max) {
            mPunchRatio = max;
            mPunch.mResult = RPBoxPunch::EResult_None;
            mPunch.mStateMgr.ChangeState(RPBoxPunch::EState_Hit);
            mFlags2 |= EFlag2_Miss;
        } else if (GetOther()->IsState(EIs_PunchStart) ||
                   (!RPBoxScene::GetInstance()->GetDirector()->IsFlag(
                        RPBoxDirector::EFlag_KeepPunch) &&
                    mpBoxer->mActionMgr.GetState() ==
                        RPBoxBoxer::EAction_Hit) ||
                   mpBoxer->mControl == RPBoxBoxer::EControl_NoPunch) {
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
        if (mPunch.mResult != RPBoxPunch::EResult_Dodged) {
            mFlags2 |= EFlag2_14 | EFlag2_15;
        }

        if (mPunchMgr.GetStep() == 0) {
            mPunch.CalcRatio(&mPunchRatio, &mPosRatio, &mRotRatio, -1.0f);
            if (mPunchRatio <= 0.0f) {
                mPunchMgr.SetStep(1);
            }
        }

        // The arm that punched last waits until the other one is back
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

    // Pose between the guard and the end of the punch
    nw4r::math::VEC3 last = mPose.pos;
    RPBoxLerpPose(&mPose, &mStartPose, &mTargetPose, mPosRatio, mRotRatio);
    nw4r::math::VEC3Add(&mPose.pos, &mPunch.mOffset, &mPose.pos);
    mPose.mtx._03 = mPose.pos.x;
    mPose.mtx._13 = mPose.pos.y;
    mPose.mtx._23 = mPose.pos.z;

    // Direction of the punch, from the movement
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

    Move(&mPose.mtx,
         RPBoxLerp(RPUtlDohObjMgrBase::GetFrameStep(), SLOW_VEL_RATES[0],
                   VEL_RATES[0]),
         RPBoxLerp(RPUtlDohObjMgrBase::GetFrameStep(), SLOW_VEL_RATES[0],
                   VEL_RATES[1]));
    SetColliderKind(EColliderKind_Boxer);

    // Collider, in front of the hand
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

/**
 * @brief Runs the stop of a punch after a hit or a miss
 * @details The first frame takes the stamina and counts the combination.
 */
void RPBoxArm::CalcPunchHit() {
    f32 frame = mPunchMgr.GetFrame();

    if (0.0f == frame) {
        switch (mPunch.mResult) {
        case RPBoxPunch::EResult_None: {
            mpBoxer->mpStamina->Consume(RPBoxStamina::EAction_PunchMiss,
                                        mPunch.GetPower());
            break;
        }

        case RPBoxPunch::EResult_Glove: {
            if (mpBoxer->mpStamina->IsEmpty()) {
                mFlags2 |= EFlag2_Exhausted;
                mPunch.SetTired();
            }
            mpBoxer->mpStamina->Consume(RPBoxStamina::EAction_PunchBlocked,
                                        mPunch.GetPower());
            break;
        }

        case RPBoxPunch::EResult_Dodged: {
            mpBoxer->mpStamina->Consume(RPBoxStamina::EAction_PunchDodged,
                                        mPunch.GetPower());
            mFlags2 |= EFlag2_16;
            break;
        }

        case RPBoxPunch::EResult_Head:
        case RPBoxPunch::EResult_Body: {
            mpBoxer->mpStamina->Consume(RPBoxStamina::EAction_PunchHit,
                                        mPunch.GetPower());
            break;
        }

        case RPBoxPunch::EResult_MeetPunch:
        case RPBoxPunch::EResult_Cross:
        case RPBoxPunch::EResult_Mitt:
        case RPBoxPunch::EResult_MittFoul:
        case RPBoxPunch::EResult_Sandbag:
        case RPBoxPunch::EResult_10: {
            break;
        }
        }

        if (mPunch.mResult == RPBoxPunch::EResult_Body ||
            mPunch.mResult == RPBoxPunch::EResult_Head ||
            mPunch.mResult == RPBoxPunch::EResult_Sandbag ||
            mPunch.mResult == RPBoxPunch::EResult_Mitt) {
            mpBoxer->mpCombination->Add(mSide != 0);
        } else {
            mpBoxer->mpCombination->Reset();
        }
    }

    if (frame >= mPunch.GetHitFrame() &&
        mPunch.mResult != RPBoxPunch::EResult_Dodged) {
        mFlags2 |= EFlag2_14 | EFlag2_15;
    }

    mPunch.CalcRatio(&mPunchRatio, &mPosRatio, &mRotRatio, -1.0f);
}

/**
 * @brief Pushes the hand out of what it touched
 * @details After a hit the end of the punch moves too, so the glove stays.
 */
void RPBoxArm::ApplyCollision() {
    if (mpCollider->mState != RPUtlCollider::EState_Hit) {
        return;
    }

    nw4r::math::VEC3 push;
    mpCollider->GetPush(&push);
    Push(push, PUSH_PARAM[0], PUSH_PARAM[1], 1.0f);

    if (mPunchMgr.GetState() == EPunch_Hit &&
        mPunch.mResult != RPBoxPunch::EResult_None &&
        mPunch.mResult != RPBoxPunch::EResult_Dodged) {
        nw4r::math::VEC3Add(&mTargetPose.pos, &push, &mTargetPose.pos);
    }
}

/**
 * @brief Gives the hit to the target, and calculates the elbow
 * @details The elbow bends downwards, between the end of the spring at the
 * shoulder and the hand.
 */
void RPBoxArm::CalcMtx() {
    RPBoxBoxer* pBoxer = mpBoxer;
    RPBoxBodyPart::CalcMtx();

    // Result of the punch
    mFlags2 &= ~(EFlag2_Counter | EFlag2_DodgeCounter | EFlag2_TargetDown |
                 EFlag2_HardHit);
    mPunch.ApplyHit();

    if (mPunch.mFlags & RPBoxPunch::EFlag_TargetDown) {
        mFlags2 |= EFlag2_TargetDown;
    }

    if (IsFlag2(EFlag2_Result)) {
        if (mPunch.mStrength == RPBoxHitStrength_Hard) {
            mFlags2 |= EFlag2_HardHit;
        }
        if (mPunch.mStrength == RPBoxHitStrength_Counter) {
            if (mPunch.mFlags & RPBoxPunch::EFlag_DodgeCounter) {
                mFlags2 |= EFlag2_DodgeCounter;
            } else {
                mFlags2 |= EFlag2_Counter;
            }
        }
    }

    // How far the hand is from its guard
    nw4r::math::VEC3 diff;
    nw4r::math::VEC3Sub(&diff, &mStartPose.pos, &mpRigidBody->mPos);
    if (PSVECMag(diff) <= pBoxer->mNearGuardDist) {
        mFlags2 |= EFlag2_NearGuard;
    } else {
        mFlags2 &= ~EFlag2_NearGuard;
    }

    mUpperMtx.mRatio = mLowerMtx.mRatio = GetMotionRatio();

    // Elbow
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
                              mpRigidBody->mPos, pBoxer->mUpperArmLength,
                              pBoxer->mLowerArmLength);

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

    // Upper arm and lower arm, X along the arm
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

    // Direction for the wrist: between straight back and to the elbow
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

/**
 * @brief Blends two poses
 * @details The rotation is blended through the Y and Z axes.
 *
 * @param[out] pOut Blended pose
 * @param pFrom Pose at zero
 * @param pTo Pose at one
 * @param posRatio Blend ratio of the position
 * @param rotRatio Blend ratio of the rotation
 */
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

/**
 * @brief Called when this arm touches one of the other boxer
 * @details A guard starts to block the punch. A mitt that is held out was hit.
 */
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

/**
 * @brief Answers a question about the state of the arm
 *
 * @param state EIs, which says what each case means
 */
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
               mPunchMgr.GetState() == EPunch_Guard &&
               !mpBoxer->IsAction(EBoxerIs_PunchDodged);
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

/**
 * @brief Tests whether the arm can touch things, not on its way back
 */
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

/**
 * @brief Calculates where the hand guards
 *
 * @param[out] pPos Position, from the shoulder
 * @param pTilt Tilt of the arm, from -1 to 1
 */
void RPBoxArm::CalcGuardPos(nw4r::math::VEC3* pPos,
                            const nw4r::math::VEC3* pTilt) const {
    RPBoxBoxer* pBoxer = mpBoxer;
    nw4r::math::VEC3 tilt = *pTilt;

    // Up and down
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

    // A closed guard pulls the gloves inwards
    f32 close = pBoxer->mGuardRatio - pBoxer->mGuardCloseMin;
    if (close < 0.0f) {
        close = 0.0f;
    }
    tilt.x += gRPBoxSideSigns[mSide] * (-close * pBoxer->mGuardCloseShift);
    if (tilt.x < -1.0f) {
        tilt.x = -1.0f;
    } else if (tilt.x > 1.0f) {
        tilt.x = 1.0f;
    }

    // Forwards, from the depth of the head or of the body
    nw4r::math::VEC3 axisZ;
    nw4r::math::VEC3 axisX;
    nw4r::math::VEC3 axisY;
    RPBoxMtxGetAxes(&pBoxer->mpPosture->mBaseMtx, &axisX, &axisY, &axisZ);

    f32 shoulder = nw4r::math::VEC3Dot(&mShoulderPos, &axisZ);
    f32 depth;
    if (tilt.z > 0.0f) {
        depth = tilt.z *
                (2.5f +
                 (nw4r::math::VEC3Dot(&mpBoxer->mpHead->mpRigidBody->mPos,
                                      &axisZ) -
                  shoulder));
    } else {
        depth = tilt.z *
                (3.5f +
                 (nw4r::math::VEC3Dot(&mpBoxer->mpBody->mpRigidBody->mPos,
                                      &axisZ) -
                  shoulder));
        if (depth < 0.0f) {
            depth = 0.0f;
        }
    }

    // Limits. The arm on the side of the lean crosses over
    const RPBoxGuardParam& rParam = pBoxer->mGuardParam;
    f32 tiltY = tilt.y;
    f32 bodyLean = mpBoxer->mpWeave->mAngle.z;
    f32 limitY = tiltY > 0.0f ? rParam.outside.y : rParam.inside.y;
    f32 limitX = gRPBoxSideSigns[mSide] * tilt.x > 0.0f ? rParam.outside.x
                                                        : rParam.inside.x;
    nw4r::math::VEC3 limit(limitX, limitY, 0.0f);
    f32 cross =
        gRPBoxSideSigns[mSide] * bodyLean >= 0.0f ? rParam.cross.x : 0.0f;
    int punch = mPunchMgr.GetState();

    nw4r::math::VEC3Scale(pPos, &axisX, limit.x * tilt.x + bodyLean * cross);
    AddScaled(pPos, axisY, tiltY * limit.y);
    AddScaled(pPos, axisZ, depth);

    if (punch == EPunch_BlockTurn || punch == EPunch_Block ||
        punch == EPunch_MittHit) {
        // Follow the arm mTouchSide of the other boxer, seen from the front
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

/**
 * @brief Calculates the turn of the glove
 *
 * @param[out] pMtx Rotation
 * @param pAngle X and Z tilt the glove, then Y turns it around its own Z axis.
 * In half turns. The right arm mirrors Y and Z
 */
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
 * @brief Blends two turns the short way round, in half turns
 */
inline void LerpTurn(f32* pOut, f32 ratio, f32 from, f32 to) {
    *pOut = RPBoxWrapTurn(ratio * RPBoxWrapTurn(to - from) + from);
}

/**
 * @brief Adds two turns, in half turns
 */
inline void AddTurn(f32* pTurn, const f32& add) {
    *pTurn = RPBoxWrapTurn(*pTurn + add);
}

/**
 * @brief Calculates the guard from the tilt
 *
 * @param[out] pPose Pose, from the shoulder
 */
void RPBoxArm::CalcGuardPose(RPBoxPose* pPose) const {
    RPBoxBoxer* pBoxer = mpBoxer;
    const RPBoxGuardParam& rParam = pBoxer->mGuardParam;
    nw4r::math::VEC3 ratio = mAngle;
    nw4r::math::VEC3 angle;

    // Angle for the tilt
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

    // Block, or keep a guard while the other arm punches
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

    // The glove on the side of the lean turns less, then the other way
    f32 lean = mpBoxer->mpWeave->mAngle.z;
    if ((lean < 0.0f && mSide == 1) || (lean > 0.0f && mSide == 0)) {
        angle.z *= RPBoxLerp(nw4r::math::FAbs(lean), 1.0f,
                             pBoxer->mLeanTwistScale);
    }
    CalcGuardMtx(&pPose->mtx, &angle);

    // A tired boxer cannot raise the guard to the top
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
                  RPBoxLerp(mpBoxer->mpStamina->GetSmoothSq(),
                            pBoxer->mTiredGuardTilt, 1.0f)),
        mTilt.z);
    CalcGuardPos(&pPose->pos, &tilt);
}

/**
 * @brief Calculates where a punch would end
 *
 * @param[out] pTargets In world space: 0 where the tilt points, 1 at the
 * target, 2 for a punch that is only for show
 */
void RPBoxArm::CalcTargets(nw4r::math::VEC3* pTargets) const {
    RPBoxBoxer* pBoxer = mpBoxer;
    nw4r::math::VEC3 pos(mShoulderPos.x, mGuardPos.y, mGuardPos.z);

    nw4r::math::VEC3 axisX;
    nw4r::math::VEC3 axisY;
    nw4r::math::VEC3 axisZ;
    RPBoxMtxGetAxes(&pBoxer->mMtx, &axisX, &axisY, &axisZ);

    // MATCH: The sign is not used, but the local is needed here
    f32 value = gRPBoxSideSigns[mSide];
    nw4r::math::VEC3 dir;
    nw4r::math::VEC3 tilt(
        gRPBoxSideSigns[mSide] *
            RPBoxLerp(sPunchNearCurve.Get(1.0f - mpBoxer->mGloveNearRatio),
                      -1.0f, 1.0f),
        mSmoothTilt.y, mSmoothTilt.z);

    // Direction from the tilt and the lean
    RPBoxWeave* pWeave = mpBoxer->mpWeave;
    ESide awaySide =
        pWeave->mLean.x >= 0.0f ? RPBoxSide_Right : RPBoxSide_Left;
    f32 leanX = GetSign(pWeave->mLean.x) *
                sPunchLeanCurve.Get(nw4r::math::FAbs(pWeave->mLean.x));

    value = tilt.z * pBoxer->mPunchRange.z + 100.0f;
    f32 height = tilt.y > 0.0f ? sPunchUpCurve.Get(tilt.y)
                               : -sPunchDownCurve.Get(-mTilt.y);
    nw4r::math::VEC3 offset(
        tilt.x * pBoxer->mPunchRange.x +
            leanX * (mSide == awaySide ? LEAN_REACH[0] : LEAN_REACH[1]),
        pBoxer->mPunchRange.y * height + pBoxer->mPunchHeight, value);

    dir.x = axisX.x * offset.x + axisY.x * offset.y + axisZ.x * offset.z;
    dir.y = axisX.y * offset.x + axisY.y * offset.y + axisZ.y * offset.z;
    dir.z = axisX.z * offset.x + axisY.z * offset.y + axisZ.z * offset.z;

    // Direction to the other boxer
    nw4r::math::VEC3 hitDir = dir;
    if (mpBoxer->mControl != RPBoxBoxer::EControl_Free) {
        RPBoxHitTarget* pTarget = NULL;
        if (mpBoxer->mpOpponent != NULL) {
            pTarget = mpBoxer->mpOpponent;
        }
        if (pTarget != NULL) {
            pTarget->GetTarget(&hitDir, pos, axisZ);
        }
    }

    // Stop at the depth of the target, or when the arm is stretched
    f32 reach = pBoxer->mExtraReach + mPunch.GetReach(0);
    if (mpBoxer->mControl == RPBoxBoxer::EControl_Free) {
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
            GetPlanePoint(&end, dir, axisZ,
                          pBoxer->mExtraReach + mPunch.GetReach(1));
            break;
        }
        }
        nw4r::math::VEC3Add(&pTargets[i], &pos, &end);
    }
}

/**
 * @brief Gets the progress of the punch
 * @details 0 without a punch, up to 1 on the way, between 1 and 2 during the
 * stop, and between 2 and 3 on the way back.
 */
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
    mpRigidBody->integrateImpulse(rate * RPUtlDohObjMgrBase::GetStep());
}

/**
 * @brief Sets the size of the collider for the test that follows
 * @details A closed guard makes the gloves bigger against the other boxer.
 *
 * @param kind EColliderKind
 */
void RPBoxArm::SetColliderKind(int kind) {
    switch (kind) {
    case EColliderKind_Boxer: {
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

    case EColliderKind_Other: {
        f32 radius =
            !(mpBoxer->mModeFlags & RPBoxBoxer::EFlag_SmallGloves) ? 1.4f
                                                                   : 0.5f;
        int action = mActionMgr.GetState();
        if (action == EAction_MittOut) {
            radius = 2.1f;
        }
        mpCollider->SetRadius(radius);
        break;
    }
    }
}

/**
 * @brief Gets how far the mitt rests, 0 while it is held out
 * @details Only for the trainer, the others have no mpBlendArm.
 */
f32 RPBoxArm::GetBlendArmRatio() const {
    return mpBlendArm->GetRatio();
}

/**
 * @brief Creates the description of the collider that others read
 */
void RPBoxArm::Collider::CreateUserData() {
    RPBoxColliderInfo* pInfo = new RPBoxColliderInfo;
    pInfo->kind = RPBoxColliderInfo::EKind_Boxer;
    pInfo->no = mpArm->mpBoxer->mSlot;
    pInfo->partKind = ESidePart_Arm;
    pInfo->partNo = mpArm->GetSide();
    pInfo->pOwner = mpArm;
    mpUserData = pInfo;
    mSpeed = 0.0f;
}

/**
 * @brief Raises the damage of a punch by the power of the punch that it met
 */
inline void AddCounterPower(RPBoxPunch* pPunch, f32 power) {
    pPunch->mFlags |= RPBoxPunch::EFlag_Counter;
    pPunch->mDamageBase = power;
}

/**
 * @brief Decides what a punch hit, or stops the arm at a contact
 * @details A hit needs two touches of the same part in one frame. The first one
 * stores the part (mpHitPart): a glove, the small collider of the head, or a
 * collider of the body. The second one gives the hit. A mitt, a sandbag and a
 * dodge need only one.
 */
void RPBoxArm::Collider::OnHit(RPUtlCollider* pOther,
                               const RPUtlColliderHit* pHit, f32 step) {
    RPBoxArm* pOwnArm = mpArm;
    // MATCH: The pointer has to be const, which picks its register
    const RPBoxColliderInfo* const pOwn =
        static_cast<RPBoxColliderInfo*>(GetUserData());
    const RPBoxColliderInfo* pInfo =
        static_cast<RPBoxColliderInfo*>(pOther->GetUserData());
    nw4r::math::VEC3 pos;
    nw4r::math::VEC3Add(&pos, &mPos, pHit->pContactPos);

    // Is this the punch of the arm, on something else than this boxer
    bool isOther = (pInfo->kind == RPBoxColliderInfo::EKind_Boxer &&
                    pInfo->no != pOwn->no) ||
                   pInfo->kind != RPBoxColliderInfo::EKind_Boxer;
    bool isPunch = pOwnArm->IsPunch() &&
                   mpArm->mPunch.mResult == RPBoxPunch::EResult_None &&
                   isOther && mpArm->mPunch.mKind != RPBoxPunch::EKind_Show;

    nw4r::math::VEC3 normal;
    f32 speed = 0.0f;
    nw4r::math::VEC3Scale(&normal, &pHit->normal, step);
    f32 length = PSVECMag(normal);
    if (length > 0.0f) {
        nw4r::math::VEC3Scale(&normal, &normal, 1.0f / length);
    }

    if (isPunch && pInfo->partKind != ESidePart_Avoid) {
        // How straight the punch meets the surface. A glancing one does not hit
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
    case RPBoxColliderInfo::EKind_Boxer: {
        RPBoxBodyPart* pPart = NULL;
        bool isStop = false;

        switch (pInfo->partKind) {
        // A glove, which has to guard, punch or hold a mitt
        case ESidePart_Arm: {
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
                // The director never sets this flag, so punches do not meet
                if (RPBoxScene::GetInstance()->GetDirector()->IsFlag(
                        RPBoxDirector::EFlag_MeetPunch) &&
                    pArm->mPunchMgr.GetState() == RPBoxArm::EPunch_Go) {
                    result = RPBoxPunch::EResult_MeetPunch;
                }
                break;
            }

            case RPBoxArm::EAction_Cross: {
                result = RPBoxPunch::EResult_Cross;
                break;
            }

            case RPBoxArm::EAction_MittOut:
            case RPBoxArm::EAction_MittRest: {
                if (mpArm->mPunch.mResult == RPBoxPunch::EResult_None) {
                    if (pArm->IsState(RPBoxArm::EIs_MittOpen)) {
                        pArm->mFlags2 |= RPBoxArm::EFlag2_MittHit;
                        result = RPBoxPunch::EResult_Mitt;
                    } else {
                        pArm->mFlags2 |= RPBoxArm::EFlag2_MittFoul;
                        result = RPBoxPunch::EResult_MittFoul;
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

        case ESidePart_Head: {
            if (isPunch) {
                pPart = static_cast<RPBoxBodyPart*>(pInfo->pOwner);
                if (pInfo->partNo == RPBoxHead::EColliderKind_Punch) {
                    isStop = true;
                } else {
                    result = RPBoxPunch::EResult_Head;
                }
            }
            break;
        }

        case ESidePart_BodySphere: {
            if (isPunch) {
                pPart = static_cast<RPBoxBodyPart*>(pInfo->pOwner);
                result = RPBoxPunch::EResult_Body;
            }
            break;
        }

        case ESidePart_BodyCollider: {
            if (isPunch) {
                pPart = static_cast<RPBoxBodyPart*>(pInfo->pOwner);
                isStop = true;
            }
            break;
        }

        // The place that the head has left: the punch was dodged
        case ESidePart_Avoid: {
            if (isPunch) {
                pTarget = mpArm->mpBoxer->mpOpponent;
                result = RPBoxPunch::EResult_Dodged;
                isStop = true;
            }
            break;
        }
        }

        if (pPart != NULL) {
            RPBoxBoxer* pBoxer = pPart->mpBoxer;

            // First touch, or the hit on the part that was touched first
            if (isStop && pBoxer->mpHitPart == NULL) {
                pBoxer->mpHitPart = pPart;
                mSpeed = speed;

                // A counter adds the power of the punch it answers
                if (!(mpArm->mPunch.mFlags & RPBoxPunch::EFlag_DodgeCounter)) {
                    f32 power = pBoxer->GetPunchArm()->mPunch.GetPower();
                    if (pBoxer->IsAction(EBoxerIs_CounterOpen)) {
                        AddCounterPower(&mpArm->mPunch, power);
                    }
                }

                if (result == RPBoxPunch::EResult_Mitt ||
                    result == RPBoxPunch::EResult_MittFoul) {
                    pTarget = pBoxer;
                }
            } else if (pBoxer->mpHitPart != NULL &&
                       pBoxer->mpHitPart == pPart) {
                pTarget = pBoxer;
                pPart->mFlags |= RPBoxBodyPart::EFlag_Hit;
            }
        }

        if (result == RPBoxPunch::EResult_None &&
            pInfo->partKind <= ESidePart_BodySphere) {
            CollidePart(mpArm, pHit, pos, step, BOXER_HIT_PARAM);
        }
        break;
    }

    case RPBoxColliderInfo::EKind_Field: {
        TouchFloor(mpArm, pHit, pos, step);
        break;
    }

    case RPBoxColliderInfo::EKind_Sandbag: {
        if (isPunch) {
            RPBoxSandbagBag* pBag =
                static_cast<RPBoxSandbagBag*>(pInfo->pOwner);
            RPBoxSandbagBag::sHitSphere = pInfo->partNo;
            mSpeed = speed;
            if (pBag->IsAlive()) {
                pTarget = pBag;
                result = RPBoxPunch::EResult_Sandbag;
            }
        }
        break;
    }
    }

    // Tell the punch, which gives the hit to the target in CalcMtx
    if (pTarget != NULL && result != RPBoxPunch::EResult_None) {
        mpArm->mPunch.Hit(pTarget, result, &mPos, &pOther->mPos, mSpeed);
        mpArm->mFlags2 |= RPBoxArm::EFlag2_Result;
        if (result != RPBoxPunch::EResult_Dodged) {
            mpArm->mFlags2 |= RPBoxArm::EFlag2_Contact;
            if (result == RPBoxPunch::EResult_MeetPunch) {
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

//! Frame of the motion that shows the hit, for each RPBoxPunch::EKind
static const u16 HIT_FRAMES[] = {9, 19, 19, 19, 19, 9};
//! End of the stop after the hit (guess). Never used
static const u16 END_FRAMES[] = {11, 21, 21, 21, 20, 11};

/**
 * @brief Lowers the weight of the animation, but never raises it
 */
inline void LowerBlendRatio(RPBoxBodyPart* pPart, f32 ratio) {
    if (pPart->GetBlendRatio() > ratio) {
        pPart->SetBlendRatio(ratio);
    }
}

RPBoxBoxer::BlendMgr::BlendMgr(RPBoxBoxer* pBoxer) : mpBoxer(pBoxer) {}

/**
 * @brief Runs the motion and gives its weight to the parts
 * @details The motion of a punch stands still at HIT_FRAMES during the stop, as
 * the hand does, and goes on from there on the way back.
 */
// MATCH: GetArmStep has to take an RPBoxSide. An int or an index changes the
// registers of case EMotion_Punch.
void RPBoxBlendMgr::Calc() {
    // A new motion starts from its first frame
    mMotionMgr.Calc(RPUtlDohObjMgrBase::GetFrameStep());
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
    mStateMgr.Calc(RPUtlDohObjMgrBase::GetFrameStep());

    // Fades, length and speed of each motion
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
        // MATCH: The cast of `this` does nothing, but gives this first read of
        // mpBoxer a load of its own. The owner accepted it on 2026-12-24
        f32 ratio = static_cast<BlendMgr*>(this)->mpBoxer->mPunchProgress;
        int kind =
            mpBoxer->GetArmStep(static_cast<RPBoxSide>(mpBoxer->mPunchSide))
                ->mPunch.mKind;
        int hit = HIT_FRAMES[kind];
        int rest = HIT_FRAMES[kind] - hit;
        if (kind == RPBoxPunch::EKind_Show) {
            ratio = 0.0f;
        }

        if (0.0f == ratio) {
            length = 0;
        } else {
            // The animation follows the progress of the punch
            length = -1;
            if (ratio <= 1.0f) {
                // MATCH: The result is not used
                f32 start = RPBoxGetRatio(ratio, 0.0f, 1.0f);
                mFrame = ratio * hit;
            } else if (ratio < 2.0f) {
                mFrame = (ratio - 1.0f) * rest + hit;
            } else {
                mFrame = RPBoxLerp(ratio - 2.0f, hit, mLength);
            }

            // It fades in, unless the last motion was a punch too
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

    // Advance the animation, and fade it
    switch (mStateMgr.GetState()) {
    case EState_None: {
        break;
    }

    case EState_Play: {
        if (!isFixed) {
            mRatio = 1.0f;
            mFrame += mSpeed * RPUtlDohObjMgrBase::GetFrameStep();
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

    // Give the weight to the parts that the motion moves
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
        mpBoxer->mpLegs[0]->SetFootBlendRatio(ratio);
        mpBoxer->mpLegs[1]->SetFootBlendRatio(ratio);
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

/**
 * @brief Sets the weight of the animation
 *
 * @param ratio 0 is only the calculated pose, 1 only the animation
 */
void RPBoxBodyPart::SetBlendRatio(f32 ratio) {
    mComplementer.SetLerp(ratio);
}

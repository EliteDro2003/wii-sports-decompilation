#include <Pack/RPGraphics.h>
#include <Pack/RPSports/RPBoxScene/RPBoxBodyPart.h>
#include <Pack/RPSports/RPBoxScene/RPBoxBoxer.h>
#include <Pack/RPSports/RPBoxScene/RPBoxCameraNormal.h>
#include <Pack/RPSports/RPBoxScene/RPBoxCurve.h>
#include <Pack/RPSports/RPBoxScene/RPBoxDirector.h>
#include <Pack/RPSports/RPBoxScene/RPBoxMain.h>
#include <Pack/RPSports/RPBoxScene/RPBoxObjManager.h>
#include <Pack/RPSports/RPBoxScene/RPBoxPosture.h>
#include <Pack/RPSports/RPBoxScene/RPBoxScene.h>
#include <Pack/RPSports/RPBoxScene/RPBoxUtl.h>
#include <Pack/RPSports/RPBoxScene/RPBoxWeave.h>
#include <Pack/RPUtility/RPUtlDohMath.h>
#include <Pack/RPUtility/RPUtlDohObjMgrBase.h>

#include <egg/gfxe.h>

// Curves over a progress from 0 to 1. CalcEvent uses sCurveTurn and sCurveBack
static RPBoxCurve sCurveTilt(0.0f, 0.0f, 4.0f, 1.0f, 1.0f, 0.0f);
static RPBoxCurve sCurveUnused(0.0f, 0.0f, 30.0f, 1.0f, 0.0f, 0.0f);
static RPBoxCurve sCurveTurn(0.0f, 0.0f, 3.0f, 1.0f, 1.0f, 0.0f);
static RPBoxCurve sCurveBack(0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f);
static RPBoxCurve sCurveAlpha(0.0f, 0.0f, 2.0f, 1.0f, 1.0f, 0.0f);

//! Move of the camera when the body tilts all the way
static const nw4r::math::_VEC3 TILT_MOVE = {1.0f, -4.0f, 0.0f};

/**
 * @brief Keeps a value inside of a range
 */
inline f32 Clamp(f32 value, f32 min, f32 max) {
    if (value < min) {
        value = min;
    } else if (value > max) {
        value = max;
    }
    return value;
}

/**
 * @brief Keeps a value between zero and one
 */
inline void Saturate(f32* pValue) {
    if (*pValue < 0.0f) {
        *pValue = 0.0f;
    } else if (*pValue > 1.0f) {
        *pValue = 1.0f;
    }
}

/**
 * @brief Gets 1 for a value above zero, otherwise -1
 */
inline f32 GetSign(f32 value) {
    return value > 0.0f ? 1.0f : -1.0f;
}

/**
 * @brief Maps the size of a value to the range from 0 to 1, keeps its sign
 */
inline f32 GetSignedRatio(const f32& rValue, f32 start, f32 end) {
    f32 ratio = RPBoxGetRatio(nw4r::math::FAbs(rValue), start, end);
    f32 sign = GetSign(rValue);
    return sign * ratio;
}

/**
 * @brief Gets the columns of a matrix, those that are wanted
 */
inline void GetMtxAxes(const nw4r::math::MTX34& rMtx, nw4r::math::VEC3* pX,
                       nw4r::math::VEC3* pY, nw4r::math::VEC3* pZ) {
    if (pX != NULL) {
        pX->x = rMtx._00;
        pX->y = rMtx._10;
        pX->z = rMtx._20;
    }
    if (pY != NULL) {
        pY->x = rMtx._01;
        pY->y = rMtx._11;
        pY->z = rMtx._21;
    }
    if (pZ != NULL) {
        pZ->x = rMtx._02;
        pZ->y = rMtx._12;
        pZ->z = rMtx._22;
    }
}

inline void GetMtxTrans(const nw4r::math::MTX34& rMtx,
                        nw4r::math::VEC3* pTrans) {
    pTrans->x = rMtx._03;
    pTrans->y = rMtx._13;
    pTrans->z = rMtx._23;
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
 * @brief Gets a position on an axis
 */
inline void MulAdd(nw4r::math::VEC3* pPos, const nw4r::math::VEC3& rAxis,
                   f32 scale, const nw4r::math::VEC3& rBase) {
    pPos->x = rAxis.x * scale + rBase.x;
    pPos->y = rAxis.y * scale + rBase.y;
    pPos->z = rAxis.z * scale + rBase.z;
}

/**
 * @brief Makes a rotation around an axis
 */
inline void QuatRotAxisRad(nw4r::math::QUAT* pQuat,
                           const nw4r::math::VEC3& rAxis, f32 angle) {
    f32 cos, sin;
    nw4r::math::SinCosRad(&sin, &cos, 0.5f * angle);

    f32 s = sin;
    f32 c = cos;
    pQuat->x = rAxis.x * s;
    pQuat->y = rAxis.y * s;
    pQuat->z = rAxis.z * s;
    pQuat->w = c;
}

/**
 * @brief Turns a vector
 */
inline void QuatRotVec(nw4r::math::VEC3* pVec, const nw4r::math::QUAT& rQuat) {
    nw4r::math::QUAT p;
    p.x = rQuat.y * pVec->z - rQuat.z * pVec->y + rQuat.w * pVec->x;
    p.y = -rQuat.x * pVec->z + rQuat.z * pVec->x + rQuat.w * pVec->y;
    p.z = rQuat.x * pVec->y - rQuat.y * pVec->x + rQuat.w * pVec->z;
    p.w = -rQuat.x * pVec->x - rQuat.y * pVec->y - rQuat.z * pVec->z;

    pVec->x = p.x * rQuat.w + p.y * -rQuat.z - p.z * -rQuat.y + p.w * -rQuat.x;
    pVec->y = -p.x * -rQuat.z + p.y * rQuat.w + p.z * -rQuat.x + p.w * -rQuat.y;
    pVec->z = p.x * -rQuat.y - p.y * -rQuat.x + p.z * rQuat.w + p.w * -rQuat.z;
}

/**
 * @brief Gets how opaque the boxer is for the camera that renders now
 * @details It is opaque when it is hit, down, far away or not seen from behind.
 */
void RPBoxCameraNormal::GetBoxerAlpha(u8* pAlpha) {
    const RPGrpCamera* pCamera = GetRenderCamera();

    nw4r::math::VEC3 viewPos;
    nw4r::math::VEC3TransformCoord(&viewPos, &pCamera->GetViewMtx(),
                                   &mpBoxer->mpHead->mpRigidBody->mPos);
    f32 depth = RPBoxGetRatio(-viewPos.z, mFadeStart, mFadeEnd);

    f32 alpha = RPBoxLerp(sCurveAlpha.Get(mOpaque), mAlpha, 1.0f);
    alpha = Clamp(alpha, 0.0f, 1.0f);

    // GetForward points to the back of the camera, so -1 is seen from behind
    nw4r::math::VEC3 dir;
    dir.x = mpBoxer->mMtx._02;
    dir.y = mpBoxer->mMtx._12;
    dir.z = mpBoxer->mMtx._22;

    alpha = RPBoxLerp(mCloseRatio, alpha, 0.0f);
    f32 dot = nw4r::math::VEC3Dot(&dir, &pCamera->GetForward());
    alpha = RPBoxLerp(RPBoxGetRatio(dot, -1.0f, -0.5f), alpha, 1.0f);
    alpha = RPBoxLerp(depth, alpha, 1.0f);
    *pAlpha = 255.0f * alpha;
}

RPGrpCamera* RPBoxCameraNormal::GetRenderCamera() {
    return RPGrpRenderer::GetCurrentCamera();
}

/**
 * @brief Moves the camera for the events of the director
 * @details EEvent_1, EEvent_2 and EEvent_7 never start in this game. So it only
 * saves the view. In EEvent_1 the camera would turn around the center between
 * the arm that punches and the head of the other boxer.
 */
void RPBoxCameraNormal::CalcEvent() {
    f32 frame = RPBoxScene::GetInstance()->GetDirector()->mStateMgr.GetFrame();
    mEventTo.up = static_cast<const RPGrpCamera*>(this)->GetUp();

    switch (RPBoxScene::GetInstance()->GetDirector()->GetEvent()) {
    case RPBoxDirector::EEvent_DodgeCamera: {
        if (frame == 0.0f) {
            int other = (RPBoxScene::GetInstance()
                             ->GetDirector()
                             ->GetActions()
                             .dodge &
                         1) ^
                        1;
            u8 no = other == 0;

            EPart part = RPBoxScene::GetInstance()
                                     ->GetObjManager()
                                     ->GetBoxer(no)
                                     ->mPunchSide == 0
                             ? EPart_LeftArm
                             : EPart_RightArm;
            GetPartPos(no, part, &mEventTo.target);

            nw4r::math::VEC3 viewPos;
            nw4r::math::VEC3TransformCoord(&viewPos, &GetViewMtx(),
                                           &mEventTo.target);

            // Distance to go back, but sCurveBack is always zero
            nw4r::math::VEC3 otherPos;
            GetPartPos(other, EPart_Head, &otherPos);
            nw4r::math::VEC3 diff;
            GetPartPos(no, EPart_Head, &diff);
            nw4r::math::VEC3Sub(&diff, &diff, &otherPos);
            mEventLength = 0.6f * nw4r::math::VEC3Len(&diff);

            // Turn around the up axis of both bodies
            mEventAxis = RPUtlDohMath::VEC3_ZERO;
            for (int i = 0; i < 2; i++) {
                const RPBoxBodyPart* pBody = RPBoxScene::GetInstance()
                                                 ->GetObjManager()
                                                 ->GetBoxer(i)
                                                 ->mpBody;
                nw4r::math::VEC3 axis;
                axis.x = pBody->mMtx._01;
                axis.y = pBody->mMtx._11;
                axis.z = pBody->mMtx._21;
                mEventAxis += axis;
            }
            mEventAxis *= 0.5f;
            nw4r::math::VEC3Normalize(&mEventAxis, &mEventAxis);

            // The target moves to the center between the arm and the head
            nw4r::math::VEC3Add(&mEventTo.target, &mEventTo.target, &otherPos);
            mEventTo.target *= 0.5f;

            nw4r::math::VEC3TransformCoord(&otherPos, &GetViewMtx(), &otherPos);
            mEventSide = GetSign(otherPos.x - viewPos.x);

            // The old target, at the depth of the new one
            nw4r::math::VEC3 viewTarget;
            nw4r::math::VEC3TransformCoord(&viewTarget, &GetViewMtx(),
                                           &mEventTo.target);
            nw4r::math::VEC3TransformCoord(&mEventFrom.target, &GetViewMtx(),
                                           &mView.target);
            mEventFrom.target.z = viewTarget.z;
            nw4r::math::VEC3TransformCoord(&mEventFrom.target, &GetWorldMtx(),
                                           &mEventFrom.target);

            mEventFrom.up = mView.up;
            mEventFrom.pos = mView.pos;
            mEventTo.pos = mView.pos;
            mEventTo.up = mView.up;
            mEventRatio = 0.0f;
        } else {
            // An eighth of a turn around the target
            f32 turn =
                sCurveTurn.Get(
                    RPBoxScene::GetInstance()->GetDirector()->mEventRatio);
            f32 back =
                sCurveBack.Get(
                    RPBoxScene::GetInstance()->GetDirector()->mEventRatio);

            nw4r::math::VEC3 diff =
                mEventFrom.pos -
                static_cast<const RPGrpCamera*>(this)->GetTarget();
            diff *= 1.0f + mEventLength * back / nw4r::math::VEC3Len(&diff);
            nw4r::math::QUAT quat;
            QuatRotAxisRad(&quat, mEventAxis, NW4R_MATH_PI / 4.0f * turn);
            QuatRotVec(&diff, quat);
            nw4r::math::VEC3Add(
                &mView.pos, &static_cast<const RPGrpCamera*>(this)->GetTarget(),
                &diff);
        }

        mEventRatio += 0.05f;
        Saturate(&mEventRatio);

        nw4r::math::VEC3 target;
        RPBoxVec3Lerp(&target,
                      RPBoxScene::GetInstance()->GetDirector()->mEventRatio,
                      mEventFrom.target, mEventTo.target);
        SetPosition(mView.pos);
        SetTarget(target);
        break;
    }

    case RPBoxDirector::EEvent_DodgeWait: {
        SaveView();
        if (RPBoxScene::GetInstance()->GetDirector()->IsDodge(
                mpBoxer->mSlot)) {
            mCloseGoal = 1.0f;
        }
        break;
    }

    case RPBoxDirector::EEvent_Exhausted: {
        SaveView();
        break;
    }

    case RPBoxDirector::EEvent_None: {
        SaveView();
        break;
    }

    default: {
        SaveView();
        break;
    }
    }
}

/**
 * @brief Moves the camera with the boxer
 */
void RPBoxCameraNormal::CalcFollow() {
    f32 step = RPUtlDohObjMgrBase::GetFrameStep();
    const ModeParam* pParam = mpParam;

    mFollow = RPBoxLerp(mFollowSpeed, mFollow, mFollowGoal);

    nw4r::math::MTX34 boxerMtx;
    nw4r::math::MTX34Copy(&boxerMtx, &mpBoxer->mMtx);

    nw4r::math::VEC3 trans;
    nw4r::math::VEC3 axisX;
    nw4r::math::VEC3 axisY;
    nw4r::math::VEC3 axisZ;
    GetMtxAxes(boxerMtx, &axisX, &axisY, &axisZ);
    GetMtxTrans(boxerMtx, &trans);

    // Lean of the boxer, without the small values
    nw4r::math::VEC3 weave(mpBoxer->mpWeave->mLean.x,
                           -nw4r::math::FAbs(mpBoxer->mpWeave->mLean.x),
                           mpBoxer->mpWeave->mLean.z);
    weave.x = GetSign(weave.x) * RPBoxGetRatio(nw4r::math::FAbs(weave.x),
                                               mWeaveParam.dead.x, 1.0f);
    weave.y = GetSign(weave.y) * RPBoxGetRatio(nw4r::math::FAbs(weave.y),
                                               mWeaveParam.dead.y, 1.0f);
    weave.z = GetSign(weave.z) * RPBoxGetRatio(nw4r::math::FAbs(weave.z),
                                               mWeaveParam.dead.z, 1.0f);

    // Follow the lean
    f32 speed = mpBoxer->ScaleSpeed(mFollow * step);
    nw4r::math::VEC3 rate(mWeaveParam.rate.x * speed,
                          mWeaveParam.rate.y * speed,
                          mWeaveParam.rate.z * speed);
    f32 nearRate = 0.4f;
    mWeaveX.Calc(weave.x, mWeaveParam.threshold.x, rate.x * nearRate, rate.x);
    mWeaveY.Calc(weave.y, mWeaveParam.threshold.y, rate.y * nearRate, rate.y);
    mWeaveZ.Calc(weave.z, mWeaveParam.threshold.z, rate.z * nearRate, rate.z);

    nw4r::math::VEC3 pos;
    nw4r::math::VEC3 lean(mWeaveX.GetValue(), mWeaveY.GetValue(),
                          mpBoxer->mpWeave->mLean.z);

    // Values for the lean to the front or back
    f32 height = pParam->height.base;
    f32 distance = pParam->distance.base;
    f32 pitch = pParam->pitch.base;
    f32 alpha = pParam->alpha.base;
    if (lean.z < 0.0f) {
        distance += -lean.z * pParam->distance.back;
        pitch += -lean.z * pParam->pitch.back;
        height += -lean.z * pParam->height.back;
        alpha += -lean.z * pParam->alpha.back;
    } else {
        distance += lean.z * pParam->distance.front;
        pitch += lean.z * pParam->pitch.front;
        height += lean.z * pParam->height.front;
        alpha += lean.z * pParam->alpha.front;
    }
    mHeight = RPBoxLerp(pParam->height.rate, mHeight, height);
    mBaseDistance = RPBoxLerp(pParam->distance.rate, mBaseDistance, distance);
    mPitch.x = RPBoxLerp(pParam->pitch.rate, mPitch.x, pitch);
    mAlpha = RPBoxLerp(pParam->alpha.rate, mAlpha, alpha);
    Saturate(&mAlpha);

    // Point to look at, without the move of the body
    MulAdd(&pos, axisY, mHeight, trans);
    nw4r::math::VEC3 move(pParam->move.x * lean.x, pParam->move.y * lean.y,
                          pParam->move.z * lean.z);
    AddScaled(&pos, axisX, move.x);
    AddScaled(&pos, axisY, move.y);
    AddScaled(&pos, axisZ, move.z);

    // The factor is zero, so a punch does not change the distance
    f32 scale = 0.0f;
    f32 offset = scale * sCurveUnused.Get(mpBoxer->mPunchProgress / 3.0f);
    mPunchDistance = RPBoxLerp(0.9f * step, mPunchDistance, offset);

    // The boxer is opaque in the first frames after a hit, and when it is down
    f32 goal = 0.0f;
    int action = mpBoxer->mActionMgr.GetState();
    if (action == RPBoxBoxer::EAction_Hit &&
        static_cast<u32>(mpBoxer->mActionMgr.GetFrame()) <= 10) {
        goal = 1.0f;
    }
    if (action == RPBoxBoxer::EAction_Down) {
        goal = 1.0f;
    }
    mOpaque = RPBoxLerp(mOpaque > goal ? 0.1f : 0.95f, mOpaque, goal);

    // IsAction30 is never true in this game
    bool isOther =
        !RPBoxScene::GetInstance()->GetDirector()->IsTired(
            mpBoxer->mSlot) &&
        RPBoxScene::GetInstance()->GetDirector()->IsTired(
            1 - mpBoxer->mSlot);
    bool isSelf = RPBoxScene::GetInstance()->GetDirector()->IsTired(
        mpBoxer->mSlot);
    if (isOther) {
        mCloseGoal = 1.0f;
    }
    if (isSelf) {
        mAwayGoal = 1.0f;
    }

    // Further back when a boxer is down, and after a round
    f32 back = 0.0f;
    f32 tilt = 0.0f;
    if (RPBoxScene::GetInstance()->GetDirector()->GetActions().down != 0) {
        back = 0.6f;
        tilt = 0.15f;
    } else if (mpBoxer->mStateMgr.GetState() == RPBoxBoxer::EMode_RoundEnd) {
        back = 1.0f;
    }
    if (mpBoxer->mStateMgr.GetState() == RPBoxBoxer::EMode_TrainingEnd) {
        back = 0.1f;
    } else if (mpBoxer->mActionMgr.GetState() == RPBoxBoxer::EAction_7) {
        back = 0.6f;
    } else if (mpBoxer->mStateMgr.GetState() == RPBoxBoxer::EMode_Ready) {
        back = 0.0f;
    }
    mBackRatio =
        RPBoxLerp(mBackRatio < back ? 0.008f : 0.05f, mBackRatio, back);
    mBackPitch =
        RPBoxLerp(mBackPitch < tilt ? 0.008f : 0.05f, mBackPitch, tilt);

    // View without the body: behind the boxer, turned by the lean
    nw4r::math::MTX34 rotMtx;
    PSMTXRotAxisRad(rotMtx, axisY, NW4R_MATH_PI * (lean.x * pParam->turn.rate));
    nw4r::math::VEC3 target;
    nw4r::math::VEC3 cameraPos;
    nw4r::math::VEC3 forward;
    nw4r::math::VEC3TransformCoord(&forward, &rotMtx, &axisZ);

    f32 zoom = mBaseDistance + mPunchDistance - 10.0f * mCloseRatio +
               15.0f * mAwayRatio +
               11.0f * (RPBoxScene::GetInstance()->GetMain()->GetMode() ==
                        RPBoxMain::EMode_Versus);
    zoom = RPBoxLerp(mBackRatio, zoom, 50.0f);

    nw4r::math::VEC3Add(&target, &pos, &forward);
    forward.x *= -zoom;
    forward.y *= -zoom;
    forward.z *= -zoom;
    PSMTXRotAxisRad(rotMtx, axisX, NW4R_MATH_PI * (mPitch.x + mBackPitch));
    nw4r::math::VEC3TransformCoord(&forward, &rotMtx, &forward);
    nw4r::math::VEC3Add(&cameraPos, &pos, &forward);
    nw4r::math::VEC3 up = axisY;

    // Follow the rigid body of the posture, in the space of the boxer
    nw4r::math::MTX34 bodyMtx;
    mpBoxer->mpPosture->GetRigidMtx(&bodyMtx);
    bodyMtx._13 = mpBoxer->mpPosture->GetRigidHeight();

    nw4r::math::VEC3 bodyPos;
    nw4r::math::VEC3 lastPos;
    GetMtxTrans(mBodyMtx, &lastPos);
    GetMtxTrans(bodyMtx, &bodyPos);
    RPBoxVec3Lerp(&bodyPos, 0.2f * step, lastPos, bodyPos);

    // A tilt of the body to the front or back rolls the camera and lowers it
    nw4r::math::VEC3 bodyAxis;
    bodyAxis.x = bodyMtx._02;
    bodyAxis.y = bodyMtx._12;
    bodyAxis.z = bodyMtx._22;
    f32 angle = nw4r::math::Atan2Rad(bodyAxis.z, bodyAxis.y) -
                NW4R_MATH_PI / 2.0f;
    angle = Clamp(angle, -NW4R_MATH_PI / 2.0f, NW4R_MATH_PI / 2.0f);
    f32 ratio = GetSignedRatio(angle, 0.0f, 1.5f);

    f32 curve = GetSign(ratio) * sCurveTilt.Get(nw4r::math::FAbs(ratio));
    nw4r::math::MTX34 tiltMtx;
    PSMTXRotRad(tiltMtx, 'z', NW4R_MATH_PI * (-0.1f * curve));

    mTiltMove.x = RPBoxLerp(0.8f * step, mTiltMove.x, TILT_MOVE.x * ratio);
    mTiltMove.y = RPBoxLerp(0.8f * step, mTiltMove.y,
                            TILT_MOVE.y * nw4r::math::FAbs(ratio));

    RPBoxMtxLerpRot(&mBodyMtx, 0.6f * step, &mBodyMtx, &tiltMtx);
    mBodyMtx._03 = bodyPos.x;
    mBodyMtx._13 = bodyPos.y;
    mBodyMtx._23 = bodyPos.z;

    // Add the body to the view
    bodyPos += mTiltMove;
    nw4r::math::VEC3 worldPos;
    nw4r::math::VEC3TransformNormal(&worldPos, &boxerMtx, &bodyPos);
    nw4r::math::MTX34 mtx;
    nw4r::math::MTX34Mult(&mtx, &boxerMtx, &mBodyMtx);

    nw4r::math::VEC3Add(&target, &worldPos, &target);
    nw4r::math::VEC3Add(&cameraPos, &worldPos, &cameraPos);
    nw4r::math::VEC3TransformNormal(&up, &mtx, &up);

    mView.pos = cameraPos;
    mView.target = target;
    mView.up = up;

    // A camera needs a target away from its position
    nw4r::math::VEC3 diff = mView.pos - mView.target;
    if (nw4r::math::VEC3Len(&diff) <= 1e-22f) {
        mView.pos = RPUtlDohMath::AXIS_ZP;
        mView.target = RPUtlDohMath::VEC3_ZERO;
    }

    SetPosition(mView.pos);
    SetTarget(mView.target);
    SetUp(mView.up);
}

/**
 * @brief Follows the boxer, then applies the events of the director
 */
void RPBoxCameraNormal::Calc() {
    SetCameraType(ECameraType_LookAt);
    mCloseGoal = 0.0f;
    mAwayGoal = 0.0f;

    switch (mMode) {
    case 0: {
        CalcFollow();
        CalcEvent();
        break;
    }

    case 1: {
        break;
    }
    }

    mCloseRatio = RPBoxLerp(0.05f, mCloseRatio, mCloseGoal);
    mAwayRatio = RPBoxLerp(0.04f, mAwayRatio, mAwayGoal);

    RPBoxCameraBase::Calc();
}

/**
 * @brief Goes back to a fixed place, and picks the settings for the mode
 */
void RPBoxCameraNormal::Reset() {
    RPBoxCameraBase::Reset();

    SetCameraType(ECameraType_Orbit);
    nw4r::math::VEC3 target(0.0f, 12.99f, 0.0f);
    nw4r::math::VEC3 rotation(-22.0f, 0.0f, 0.0f);
    f32 distance = -32.0f;
    SetTarget(target);
    SetRotation(rotation);
    SetDistance(distance);
    CalcMatrix();
    SetCameraType(ECameraType_LookAt);

    mWeaveX.Reset();
    mWeaveY.Reset();
    mWeaveZ.Reset();

    mBaseDistance = 0.0f;
    mHeight = 0.0f;
    mPitch = RPUtlDohMath::VEC3_ZERO;
    mTiltMove = RPUtlDohMath::VEC3_ZERO;
    mFollow = mFollowGoal = 1.0f;
    unk228 = unk22C = unk230 = 0.0f;

    switch (RPBoxScene::GetInstance()->GetMain()->GetMode()) {
    case RPBoxMain::EMode_Mitt: {
        mpParam = &mMittParam;
        break;
    }

    case RPBoxMain::EMode_Ball: {
        mpParam = &mBallParam;
        break;
    }

    case RPBoxMain::EMode_Sandbag: {
        mpParam = &mSandbagParam;
        break;
    }

    default: {
        mpParam = &mNormalParam;
        break;
    }
    }

    nw4r::math::MTX34Identity(&mBodyMtx);
    mPunchDistance = 0.0f;
    mAlpha = 0.0f;
    mEventRatio = 0.0f;
    mFovy =
        EGG::Screen::GetTVMode() == EGG::Screen::TV_MODE_STD ? 36.0f : 30.0f;

    mEventAxis = RPUtlDohMath::AXIS_YP;
    mEventTo.pos = mEventFrom.pos = RPUtlDohMath::AXIS_ZP;
    mEventTo.target = mEventFrom.target = RPUtlDohMath::VEC3_ZERO;
    mEventTo.up = mEventFrom.up = RPUtlDohMath::AXIS_YP;
    mView.target = mView.pos = RPUtlDohMath::VEC3_ZERO;
    mView.up = RPUtlDohMath::AXIS_YP;

    mCloseRatio = mCloseGoal = 0.0f;
    mAwayRatio = mAwayGoal = 0.0f;
    mEventSide = 0.0f;
    mOpaque = 0.0f;
    mBackRatio = 0.0f;
    mBackPitch = 0.0f;
}

/**
 * @brief Sets up the settings for each mode
 */
RPBoxCameraNormal::RPBoxCameraNormal(RPBoxBoxer* pBoxer)
    : mpBoxer(pBoxer), mMode(0), mpParam(NULL) {
    mFollowSpeed = 0.01f;

    WeaveParam weaveParam = {{0.05f, 0.06f, 0.0f},
        {0.2f, 0.4f, 1.0f},
        {0.2f, 0.2f, 0.2f}};
    mWeaveParam = weaveParam;

    ModeParam normalParam = {{0.0f}, {3.0f, 2.73f, 0.0f},
        {4.32f, -5.17f, -2.73f, 0.06f}, {0.0517f, -0.05f, -0.05f, 0.05f},
        {24.13f, -10.0f, -4.54f, 0.08f}, {0.5f, 0.0f, 0.0f, 0.08f}};
    mNormalParam = normalParam;

    ModeParam mittParam = {{0.04f}, {4.0f, 0.0f, 0.0f},
        {3.32f, 0.0f, 0.0f, 0.06f}, {0.051f, 0.0f, 0.0f, 0.05f},
        {18.3f, 0.0f, 0.0f, 0.08f}, {0.4f, 0.0f, 0.0f, 0.08f}};
    mMittParam = mittParam;

    ModeParam ballParam = {{0.02f}, {4.0f, 0.0f, 0.0f},
        {2.73f, 0.0f, 0.0f, 0.06f}, {0.06f, 0.0f, 0.0f, 0.05f},
        {30.27f, -5.0f, 5.0f, 0.08f}, {0.4f, -0.0f, 0.0f, 0.08f}};
    mBallParam = ballParam;

    ModeParam sandbagParam = {{0.04f}, {4.0f, 0.0f, 0.0f},
        {4.9f, 0.0f, 0.0f, 0.06f}, {-0.015f, 0.0f, 0.0f, 0.05f},
        {24.0f, -2.0f, 4.0f, 0.08f}, {0.4f, 0.0f, 0.0f, 0.08f}};
    mSandbagParam = sandbagParam;

    mFadeStart = 32.0f;
    mFadeEnd = 80.0f;
}

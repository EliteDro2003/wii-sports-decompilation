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
#include <Pack/RPUtility/RP_DEBUG_STUB_7.h>

#include <egg/gfxe.h>

// NOTE: Every name in this unit is a guess, except for the class.

static RPBoxCurve sCurveTilt(0.0f, 0.0f, 4.0f, 1.0f, 1.0f, 0.0f);
static RPBoxCurve sCurveUnused(0.0f, 0.0f, 30.0f, 1.0f, 0.0f, 0.0f);
static RPBoxCurve sCurveTurn(0.0f, 0.0f, 3.0f, 1.0f, 1.0f, 0.0f);
static RPBoxCurve sCurveBack(0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f);
static RPBoxCurve sCurveAlpha(0.0f, 0.0f, 2.0f, 1.0f, 1.0f, 0.0f);

//! Move of the head when it tilts all the way
static const nw4r::math::_VEC3 sTiltMove = {1.0f, -4.0f, 0.0f};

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

inline f32 GetSign(f32 value) {
    return value > 0.0f ? 1.0f : -1.0f;
}

/**
 * @brief Maps the size of a value to the range from zero to one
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

void RPBoxCameraNormal::GetBoxerAlpha(u8* pAlpha) {
    const RPGrpCamera* pCamera = GetRenderCamera();

    nw4r::math::VEC3 viewPos;
    nw4r::math::VEC3TransformCoord(&viewPos, &pCamera->GetViewMtx(),
                                   &mpBoxer->mpHead->mpRigidBody->mPos);
    f32 depth = RPBoxGetRatio(-viewPos.z, mFadeStart, mFadeEnd);

    f32 alpha = RPBoxLerp(sCurveAlpha.Get(unk418), mAlpha, 1.0f);
    alpha = Clamp(alpha, 0.0f, 1.0f);

    nw4r::math::VEC3 dir;
    dir.x = mpBoxer->mMtx._02;
    dir.y = mpBoxer->mMtx._12;
    dir.z = mpBoxer->mMtx._22;

    alpha = RPBoxLerp(unk408, alpha, 0.0f);
    f32 dot = nw4r::math::VEC3Dot(&dir, &pCamera->GetForward());
    alpha = RPBoxLerp(RPBoxGetRatio(dot, -1.0f, -0.5f), alpha, 1.0f);
    alpha = RPBoxLerp(depth, alpha, 1.0f);
    *pAlpha = 255.0f * alpha;
}

RPGrpCamera* RPBoxCameraNormal::GetRenderCamera() {
    return RPGrpRenderer::GetCurrentCamera();
}

void RPBoxCameraNormal::CalcEvent() {
    f32 frame = RPBoxScene::GetInstance()->GetDirector()->mStateMgr.GetFrame();
    mEventTo.up = static_cast<const RPGrpCamera*>(this)->GetUp();

    switch (RPBoxScene::GetInstance()->GetDirector()->GetEvent()) {
    case RPBoxDirector::EEvent_DodgeCamera: {
        if (frame == 0.0f) {
            int other =
                (RPBoxScene::GetInstance()->GetDirector()->GetActions().dodge &
                 1) ^
                1;
            u8 no = other == 0;

            EPart part = RPBoxScene::GetInstance()
                                     ->GetObjManager()
                                     ->GetBoxer(no)
                                     ->mPunchSide == 0
                             ? EPart_Arm0
                             : EPart_Arm1;
            GetPartPos(no, part, &mEventTo.target);

            nw4r::math::VEC3 viewPos;
            nw4r::math::VEC3TransformCoord(&viewPos, &GetViewMtx(),
                                           &mEventTo.target);

            nw4r::math::VEC3 otherPos;
            GetPartPos(other, EPart_Head, &otherPos);
            nw4r::math::VEC3 diff;
            GetPartPos(no, EPart_Head, &diff);
            nw4r::math::VEC3Sub(&diff, &diff, &otherPos);
            mEventLength = 0.6f * nw4r::math::VEC3Len(&diff);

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

            nw4r::math::VEC3Add(&mEventTo.target, &mEventTo.target, &otherPos);
            mEventTo.target *= 0.5f;

            nw4r::math::VEC3TransformCoord(&otherPos, &GetViewMtx(), &otherPos);
            unk44C = GetSign(otherPos.x - viewPos.x);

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
            unk448 = 0.0f;
        } else {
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

        unk448 += 0.05f;
        Saturate(&unk448);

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
            unk40C = 1.0f;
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

void RPBoxCameraNormal::CalcFollow() {
    f32 step = RP_DEBUG_STUB_7::GetFrameStep();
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

    nw4r::math::VEC3 weave(mpBoxer->mpWeave->mLean.x,
                           -nw4r::math::FAbs(mpBoxer->mpWeave->mLean.x),
                           mpBoxer->mpWeave->mLean.z);
    weave.x = GetSign(weave.x) * RPBoxGetRatio(nw4r::math::FAbs(weave.x),
                                               mWeaveParam.dead.x, 1.0f);
    weave.y = GetSign(weave.y) * RPBoxGetRatio(nw4r::math::FAbs(weave.y),
                                               mWeaveParam.dead.y, 1.0f);
    weave.z = GetSign(weave.z) * RPBoxGetRatio(nw4r::math::FAbs(weave.z),
                                               mWeaveParam.dead.z, 1.0f);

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

    MulAdd(&pos, axisY, mHeight, trans);
    nw4r::math::VEC3 move(pParam->move.x * lean.x, pParam->move.y * lean.y,
                          pParam->move.z * lean.z);
    AddScaled(&pos, axisX, move.x);
    AddScaled(&pos, axisY, move.y);
    AddScaled(&pos, axisZ, move.z);

    // NOTE: The factor is zero, so this only moves unk27C to zero
    f32 scale = 0.0f;
    f32 offset = scale * sCurveUnused.Get(mpBoxer->mPunchProgress / 3.0f);
    unk27C = RPBoxLerp(0.9f * step, unk27C, offset);

    f32 goal = 0.0f;
    int action = mpBoxer->mActionMgr.GetState();
    if (action == 2 &&
        static_cast<u32>(mpBoxer->mActionMgr.GetFrame()) <= 10) {
        goal = 1.0f;
    }
    if (action == 4) {
        goal = 1.0f;
    }
    unk418 = RPBoxLerp(unk418 > goal ? 0.1f : 0.95f, unk418, goal);

    bool isOther =
        !RPBoxScene::GetInstance()->GetDirector()->IsTired(
            mpBoxer->mSlot) &&
        RPBoxScene::GetInstance()->GetDirector()->IsTired(
            1 - mpBoxer->mSlot);
    bool isSelf = RPBoxScene::GetInstance()->GetDirector()->IsTired(
        mpBoxer->mSlot);
    if (isOther) {
        unk40C = 1.0f;
    }
    if (isSelf) {
        unk414 = 1.0f;
    }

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
    } else if (mpBoxer->mActionMgr.GetState() == 7) {
        back = 0.6f;
    } else if (mpBoxer->mStateMgr.GetState() == RPBoxBoxer::EMode_Ready) {
        back = 0.0f;
    }
    unk41C = RPBoxLerp(unk41C < back ? 0.008f : 0.05f, unk41C, back);
    unk420 = RPBoxLerp(unk420 < tilt ? 0.008f : 0.05f, unk420, tilt);

    nw4r::math::MTX34 rotMtx;
    PSMTXRotAxisRad(rotMtx, axisY, NW4R_MATH_PI * (lean.x * pParam->roll.rate));
    nw4r::math::VEC3 target;
    nw4r::math::VEC3 cameraPos;
    nw4r::math::VEC3 forward;
    nw4r::math::VEC3TransformCoord(&forward, &rotMtx, &axisZ);

    f32 zoom = mBaseDistance + unk27C - 10.0f * unk408 + 15.0f * unk410 +
               11.0f * (RPBoxScene::GetInstance()->GetMain()->GetMode() ==
                        RPBoxMain::EMode_Versus);
    zoom = RPBoxLerp(unk41C, zoom, 50.0f);

    nw4r::math::VEC3Add(&target, &pos, &forward);
    forward.x *= -zoom;
    forward.y *= -zoom;
    forward.z *= -zoom;
    PSMTXRotAxisRad(rotMtx, axisX, NW4R_MATH_PI * (mPitch.x + unk420));
    nw4r::math::VEC3TransformCoord(&forward, &rotMtx, &forward);
    nw4r::math::VEC3Add(&cameraPos, &pos, &forward);
    nw4r::math::VEC3 up = axisY;

    nw4r::math::MTX34 headMtx;
    mpBoxer->mpPosture->GetRigidMtx(&headMtx);
    headMtx._13 = mpBoxer->mpPosture->GetRigidHeight();

    nw4r::math::VEC3 headPos;
    nw4r::math::VEC3 lastPos;
    GetMtxTrans(mHeadMtx, &lastPos);
    GetMtxTrans(headMtx, &headPos);
    RPBoxVec3Lerp(&headPos, 0.2f * step, lastPos, headPos);

    nw4r::math::VEC3 headAxis;
    headAxis.x = headMtx._02;
    headAxis.y = headMtx._12;
    headAxis.z = headMtx._22;
    f32 angle = nw4r::math::Atan2Rad(headAxis.z, headAxis.y) -
                NW4R_MATH_PI / 2.0f;
    angle = Clamp(angle, -NW4R_MATH_PI / 2.0f, NW4R_MATH_PI / 2.0f);
    f32 ratio = GetSignedRatio(angle, 0.0f, 1.5f);

    f32 curve = GetSign(ratio) * sCurveTilt.Get(nw4r::math::FAbs(ratio));
    nw4r::math::MTX34 tiltMtx;
    PSMTXRotRad(tiltMtx, 'z', NW4R_MATH_PI * (-0.1f * curve));

    mHeadMove.x = RPBoxLerp(0.8f * step, mHeadMove.x, sTiltMove.x * ratio);
    mHeadMove.y = RPBoxLerp(0.8f * step, mHeadMove.y,
                            sTiltMove.y * nw4r::math::FAbs(ratio));

    RPBoxMtxLerpRot(&mHeadMtx, 0.6f * step, &mHeadMtx, &tiltMtx);
    mHeadMtx._03 = headPos.x;
    mHeadMtx._13 = headPos.y;
    mHeadMtx._23 = headPos.z;

    headPos += mHeadMove;
    nw4r::math::VEC3 worldPos;
    nw4r::math::VEC3TransformNormal(&worldPos, &boxerMtx, &headPos);
    nw4r::math::MTX34 mtx;
    nw4r::math::MTX34Mult(&mtx, &boxerMtx, &mHeadMtx);

    nw4r::math::VEC3Add(&target, &worldPos, &target);
    nw4r::math::VEC3Add(&cameraPos, &worldPos, &cameraPos);
    nw4r::math::VEC3TransformNormal(&up, &mtx, &up);

    mView.pos = cameraPos;
    mView.target = target;
    mView.up = up;

    nw4r::math::VEC3 diff = mView.pos - mView.target;
    if (nw4r::math::VEC3Len(&diff) <= 1e-22f) {
        mView.pos = RPUtlDohMath::AXIS_ZP;
        mView.target = RPUtlDohMath::VEC3_ZERO;
    }

    SetPosition(mView.pos);
    SetTarget(mView.target);
    SetUp(mView.up);
}

void RPBoxCameraNormal::Calc() {
    SetCameraType(ECameraType_LookAt);
    unk40C = 0.0f;
    unk414 = 0.0f;

    switch (unk224) {
    case 0: {
        CalcFollow();
        CalcEvent();
        break;
    }

    case 1: {
        break;
    }
    }

    unk408 = RPBoxLerp(0.05f, unk408, unk40C);
    unk410 = RPBoxLerp(0.04f, unk410, unk414);

    RPBoxCameraBase::Calc();
}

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
    mHeadMove = RPUtlDohMath::VEC3_ZERO;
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

    nw4r::math::MTX34Identity(&mHeadMtx);
    unk27C = 0.0f;
    mAlpha = 0.0f;
    unk448 = 0.0f;
    mFovy =
        EGG::Screen::GetTVMode() == EGG::Screen::TV_MODE_STD ? 36.0f : 30.0f;

    mEventAxis = RPUtlDohMath::AXIS_YP;
    mEventTo.pos = mEventFrom.pos = RPUtlDohMath::AXIS_ZP;
    mEventTo.target = mEventFrom.target = RPUtlDohMath::VEC3_ZERO;
    mEventTo.up = mEventFrom.up = RPUtlDohMath::AXIS_YP;
    mView.target = mView.pos = RPUtlDohMath::VEC3_ZERO;
    mView.up = RPUtlDohMath::AXIS_YP;

    unk408 = unk40C = 0.0f;
    unk410 = unk414 = 0.0f;
    unk44C = 0.0f;
    unk418 = 0.0f;
    unk41C = 0.0f;
    unk420 = 0.0f;
}

RPBoxCameraNormal::RPBoxCameraNormal(RPBoxBoxer* pBoxer)
    : mpBoxer(pBoxer), unk224(0), mpParam(NULL) {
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

#include <Pack/RPGraphics.h>
#include <Pack/RPSports/RPBoxScene/RPBoxCameraBase.h>
#include <Pack/RPSports/RPBoxScene/RPBoxCameraManager.h>
#include <Pack/RPSports/RPBoxScene/RPBoxCurve.h>
#include <Pack/RPSports/RPBoxScene/RPBoxDirector.h>
#include <Pack/RPSports/RPBoxScene/RPBoxMain.h>
#include <Pack/RPSports/RPBoxScene/RPBoxReplay.h>
#include <Pack/RPSports/RPBoxScene/RPBoxScene.h>
#include <Pack/RPSports/RPBoxScene/RPBoxUtl.h>
#include <Pack/RPUtility/RPUtlDohMath.h>
#include <Pack/RPUtility/RPUtlRandom.h>
#include <Pack/RPUtility/RP_DEBUG_STUB_7.h>

#include <egg/gfxe.h>

static RPBoxCurve sCurveReplay(0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f);

//! Place of the split cameras
static const RPBoxCameraBase::Orbit sSplitOrbit = {
    {0.0f, 0.0f, 0.0f}, {10.0f, 20.2f, 0.0f}, -26.0f};

//! Shift of the boxer on the screen of the split cameras
static const nw4r::math::_VEC2 sSplitOffset = {20.0f, 0.0f};

//! Places of the introduction
static const RPBoxCameraBase::Orbit sIntroOrbit0 = {
    {-7.0f, 3.7f, -7.0f}, {-19.0f, 44.0f, 0.0f}, -200.0f};
static const RPBoxCameraBase::Orbit sIntroOrbit1 = {
    {-18.0f, 3.7f, -0.9f}, {-10.0f, 89.0f, 0.0f}, -70.0f};

//! Same places again, unused
static const RPBoxCameraBase::Orbit sIntroOrbit2 = {
    {-7.0f, 3.7f, -7.0f}, {-19.0f, 44.0f, 0.0f}, -200.0f};
static const RPBoxCameraBase::Orbit sIntroOrbit3 = {
    {-18.0f, 3.7f, -0.9f}, {-10.0f, 89.0f, 0.0f}, -70.0f};

//! Places of the knockdown scene
static const RPBoxCameraBase::LookAt sDownLookAt0 = {
    {0.0f, 79.0f, -10.0f}, {0.0f, 66.0f, 96.0f}, {0.0f, 0.0f, 0.0f}};
static const RPBoxCameraBase::LookAt sDownLookAt1 = {
    {0.0f, 5.89f, 16.0f}, {0.0f, 5.69f, 17.981f}, {0.0f, 0.0f, 0.0f}};

//! Places of the result scenes
static const RPBoxCameraBase::Orbit sWinOrbit = {
    {0.0f, -0.5f, 0.0f}, {3.0f, -38.0f, 0.0f}, -26.0f};
static const RPBoxCameraBase::Orbit sLoseOrbit = {
    {0.0f, -0.5f, 0.0f}, {-25.0f, -20.0f, 0.0f}, -27.0f};
static const RPBoxCameraBase::Orbit sJudgeOrbit = {
    {0.0f, -0.5f, 0.0f}, {10.0f, 0.0f, 0.0f}, -25.0f};

//! Place of the camera that turns around the ring
static const RPBoxCameraBase::Orbit sTurnOrbit = {
    {0.0f, 27.0f, 0.0f}, {-15.0f, 44.0f, 0.0f}, -218.75f};

//! Start and end of the training scene
static const RPBoxCameraBase::Orbit sTrainingFrom = {
    {-1.0f, -1.5f, 0.0f}, {-0.52f, -24.0f, 0.0f}, -30.0f};
static const RPBoxCameraBase::Orbit sTrainingTo = {
    {-1.0f, -2.5f, 0.0f}, {-0.52f, -18.0f, 0.0f}, -29.0f};

/**
 * @brief Gets -1 or 1 at random
 */
inline f32 RandSign() {
    return RPUtlRandom::getF32() - 0.5f > 0.0f ? 1.0f : -1.0f;
}

/**
 * @brief Moves an angle in half turns to the range from -1 to 1
 */
inline f32 WrapAngle(f32 angle) {
    while (angle > 1.0f) {
        angle -= 2.0f;
    }
    while (angle < -1.0f) {
        angle += 2.0f;
    }
    return angle;
}

/**
 * @brief Blends two angles in half turns over the shorter side
 */
inline f32 LerpAngle(f32 ratio, f32 from, f32 to) {
    return WrapAngle(ratio * WrapAngle(to - from) + from);
}

void RPBoxCameraIdle::CalcScene(u16 no, f32 frame) {
    switch (no) {
    case 1: {
        BOOL isChange = FALSE;
        for (int i = 1; i < 12; i++) {
            if (mShotMgr.IsPassFrame(100.0f * i)) {
                isChange = TRUE;
                break;
            }
        }

        if (frame == 0.0f || isChange) {
            EShot shot = static_cast<EShot>(
                static_cast<int>(4.0f * RPUtlRandom::getF32()));
            if (shot != mShotMgr.GetPrevState()) {
                mShotMgr.ChangeState(shot);
            }
        }

        mShotMgr.Calc(RP_DEBUG_STUB_7::GetFrameStep());

        f32 ratio = 0.5f * RP_DEBUG_STUB_7::GetFrameStep();
        f32 shotFrame = mShotMgr.GetFrame();

        if (shotFrame == 0.0f) {
            mShotMgr.SetStep(RandSign());

            nw4r::math::VEC3 rot = GetRotation();
            rot.y = 360.0f * RPUtlRandom::getF32();
            SetRotation(rot);
            ratio = 1.0f;
        }

        switch (mShotMgr.GetState()) {
        case EShot_Both:
        case EShot_BothNear: {
            nw4r::math::VEC3 center;
            nw4r::math::VEC3 diff;
            nw4r::math::VEC3 pos0;
            GetPartPos(0, EPart_Chest, &pos0);
            nw4r::math::VEC3 pos1;
            GetPartPos(1, EPart_Chest, &pos1);

            nw4r::math::VEC3Add(&center, &pos0, &pos1);
            nw4r::math::VEC3Scale(&center, &center, 0.5f);
            nw4r::math::VEC3Sub(&diff, &pos0, &pos1);
            f32 dist = nw4r::math::VEC3Len(&diff);

            RPBoxVec3Lerp(&center, ratio, GetTarget(), center);

            nw4r::math::VEC3 rot;
            rot = GetRotation();
            rot.x = mShotMgr.GetState() == EShot_Both ? -40.0f : -20.0f;
            rot.y += 0.1f * mShotMgr.GetStep();

            SetCameraType(ECameraType_Orbit);
            SetTarget(center);
            SetRotation(rot);

            f32 minDist = mShotMgr.GetState() == EShot_Both ? 25.0f : 14.0f;
            if (minDist < dist) {
                minDist = dist;
            }

            SetDistance(-minDist);
            break;
        }

        case EShot_Head0:
        case EShot_Head1: {
            int boxer = mShotMgr.GetState() == EShot_Head0 ? 0 : 1;

            if (shotFrame == 0.0f) {
                SetDistance(-8.0f * (1.0f + 0.2f * RPUtlRandom::getF32()));

                nw4r::math::VEC3 rot;
                rot.x = 10.0f * (2.0f * (RPUtlRandom::getF32() - 0.5f));
                f32 dir = 120.0f * RPUtlRandom::getF32();
                f32 base = GetBoxerDir(boxer);
                rot.y = base + (dir - 60.0f);
                rot.z = 0.0f;
                SetRotation(rot);
            }

            nw4r::math::VEC3 pos;
            GetPartPos(boxer, EPart_Head, &pos);
            pos.y += 4.0f;
            RPBoxVec3Lerp(&pos, ratio, GetTarget(), pos);
            SetTarget(pos);
            break;
        }
        }

        SetCameraType(ECameraType_Orbit);
        unk218 = true;
        break;
    }

    case 2: {
        break;
    }
    }
}

// NOTE: Only the order of the stores of RPBoxStateMgr::Reset differs. About 35
// forms of it were tried. RPBoxCameraSplit::Reset uses the same inline and
// matches.
void RPBoxCameraIdle::Reset() {
    ResetDemo();
    mShotMgr.Reset(EShot_Both);
}

void RPBoxCameraIdle::VF_0x18() {}

void RPBoxCameraSplit::CalcScene(u16 no, f32 frame) {
    switch (no) {
    case 1: {
        if (frame == 0.0f) {
            Orbit orbit;
            nw4r::math::VEC3 pos;
            GetPartPos(mBoxer, EPart_Chest, &pos);

            orbit.target = pos;
            orbit.rotation = sSplitOrbit.rotation;
            f32 side = mBoxer == 0 ? -1.0f : 1.0f;
            orbit.rotation.y = orbit.rotation.y * side + GetBoxerDir(mBoxer);
            orbit.distance = sSplitOrbit.distance;

            SetTarget(pos);
            SetRotation(orbit.rotation);
            SetDistance(orbit.distance);
            SetCameraType(ECameraType_Orbit);
            CalcMatrix();

            nw4r::math::VEC2 offset;
            offset.x = sSplitOffset.x;
            offset.y = sSplitOffset.y;
            offset.x *= mBoxer == 0 ? 1.0f : -1.0f;
            OffsetOnScreen(&pos, pos, offset);

            orbit.target = pos;
            SetFrom(orbit);
            SetTo(orbit);
            StartMove(0, ECurve_Smooth);
        }
        break;
    }
    }
}

void RPBoxCameraSplit::Reset() {
    ResetDemo();
}

void RPBoxCameraSplit::VF_0x18() {}

/**
 * @brief Fills the columns of a matrix, those that are given
 */
inline void SetMtxAxes(nw4r::math::MTX34* pMtx, const nw4r::math::VEC3* pX,
                       const nw4r::math::VEC3* pY, const nw4r::math::VEC3* pZ,
                       const nw4r::math::VEC3* pTrans) {
    if (pX != NULL) {
        pMtx->_00 = pX->x;
        pMtx->_10 = pX->y;
        pMtx->_20 = pX->z;
    }
    if (pY != NULL) {
        pMtx->_01 = pY->x;
        pMtx->_11 = pY->y;
        pMtx->_21 = pY->z;
    }
    if (pZ != NULL) {
        pMtx->_02 = pZ->x;
        pMtx->_12 = pZ->y;
        pMtx->_22 = pZ->z;
    }
    if (pTrans != NULL) {
        pMtx->_03 = pTrans->x;
        pMtx->_13 = pTrans->y;
        pMtx->_23 = pTrans->z;
    }
}

// NOTE: Float registers around the inlined curve differ, although the curve
// itself matches in other units. The original also keeps the addresses of target.y and target.z in
// registers.
void RPBoxCameraReplay::CalcScene(u16 no, f32 frame) {
    if (!RPBoxScene::GetInstance()->GetReplay()->IsPlay()) {
        return;
    }

    SetCameraType(ECameraType_LookAt);
    unk218 = true;

    if (frame == 0.0f) {
        switch (no) {
        case 1: {
            mPitchStart = 0.0f;
            mYawStart = RPBoxLerp(RPUtlRandom::getF32(), 0.25f, 0.42f);
            mYawEnd = RPBoxLerp(RPUtlRandom::getF32(), 0.25f, 0.42f);
            if (RPUtlRandom::getF32() > 0.5f) {
                mYawStart = 1.0f - mYawStart;
                mYawEnd = 1.0f - mYawEnd;
            }

            mFocusStart = RPUtlRandom::getF32();
            mFocusEnd = RPUtlRandom::getF32();
            mSide = RandSign();
            mDistRate = RPUtlRandom::getF32();
            break;
        }

        case 2: {
            mDistRate = 0.0f;
            mFocusStart = mFocusEnd = 0.5f;
            mSide *= -1.0f;
            break;
        }
        }

        f32 pitch = mPitchStart;
        while (nw4r::math::FAbs(WrapAngle(pitch - mPitchStart)) <= 0.1f) {
            f32 sign = RandSign();
            f32 rate = RPUtlRandom::getF32();
            pitch = (sign < 0.0f ? 0.15f : 0.2f) * (sign * rate);
        }
        mPitchStart = pitch;
        f32 rate = RPUtlRandom::getF32();
        mPitchEnd = WrapAngle(0.1f * (rate * RandSign()) + mPitchStart);
        mDist = 45.0f;
    }

    RPBoxReplay* pReplay = RPBoxScene::GetInstance()->GetReplay();
    f32 ratio = sCurveReplay.Get(pReplay->mPlayFrame / pReplay->mLength);

    f32 focus = LerpAngle(ratio, mFocusStart, mFocusEnd);
    f32 zoom =
        RPBoxLerp(nw4r::math::FAbs(focus - 0.5f) / 0.5f, 1.0f, 0.6f);
    f32 distRate = RPBoxLerp(mDistRate, 0.0f, 0.5f);

    nw4r::math::VEC3 worldPos[2];
    nw4r::math::VEC3 screenPos[2];
    nw4r::math::VEC3 viewPos[2];
    for (int i = 0; i < 2; i++) {
        GetPartPos(i, EPart_Glove, &worldPos[i]);
        GetWorldToScreen(&screenPos[i], worldPos[i], mpScreen);
        PSMTXMultVec(GetViewMtx(), worldPos[i], viewPos[i]);
    }

    nw4r::math::VEC3 axis;
    nw4r::math::VEC3 target;
    nw4r::math::VEC3 viewDiff = viewPos[0] - viewPos[1];
    f32 depth = viewPos[0].z - viewPos[1].z;
    depth = nw4r::math::FAbs(depth);

    if (frame > 0.0f) {
        nw4r::math::VEC3 diff = screenPos[0] - screenPos[1];
        f32 dist = nw4r::math::FSqrt(diff.x * diff.x + diff.y * diff.y);
        f32 goal =
            zoom * RPBoxLerp(RPBoxGetRatio(dist, 10.0f, 1000.0f), 8.0f, 100.0f);
        mDist = RPBoxLerp(0.1f, mDist, goal);
    }

    RPBoxVec3Lerp(&target, RPBoxLerp(focus, 0.4f, 0.6f), worldPos[0],
                  worldPos[1]);

    nw4r::math::VEC3Sub(&axis, &worldPos[0], &worldPos[1]);
    nw4r::math::VEC3Normalize(&axis, &axis);

    nw4r::math::MTX34 mtx;
    SetMtxAxes(&mtx, &axis, &RPUtlDohMath::AXIS_YP, NULL, NULL);
    RPUtlDohMath::MTX34Normalize(&mtx, &mtx, RPUtlDohMath::AxisOrder_YX);

    f32 pitch = LerpAngle(ratio, mPitchStart, mPitchEnd);
    f32 yaw = mSide * LerpAngle(ratio, mYawStart, mYawEnd);

    nw4r::math::MTX34 mtxPitch;
    PSMTXRotRad(mtxPitch, 'x', NW4R_MATH_DEG_TO_RAD(180.0f * pitch));
    nw4r::math::MTX34 mtxYaw;
    PSMTXRotRad(mtxYaw, 'y', NW4R_MATH_DEG_TO_RAD(180.0f * yaw));
    PSMTXConcat(mtx, mtxYaw, mtx);
    PSMTXConcat(mtx, mtxPitch, mtx);

    axis.x = mtx._02;
    axis.y = mtx._12;
    axis.z = mtx._22;

    nw4r::math::VEC3 move = mLastTarget - target;
    f32 moveDist = nw4r::math::VEC3Len(&move);

    if (frame > 0.0f) {
        if (moveDist > 1.0f) {
            RPBoxVec3Lerp(&target, 0.9f, mLastTarget, target);
        } else {
            RPBoxVec3Lerp(&target, 0.2f, mLastTarget, target);
        }
    } else {
        mLastTarget = target;
    }
    SetTarget(mLastTarget);

    const RPGrpCamera& rCamera = *this;
    f32 dist = 45.0f * distRate + mDist;
    nw4r::math::VEC3 pos;
    pos.x = rCamera.GetTarget().x + axis.x * dist;
    pos.y = rCamera.GetTarget().y + axis.y * dist;
    pos.z = rCamera.GetTarget().z + axis.z * dist;
    if (pos.y <= 2.0f) {
        pos.y = 2.0f;
    }
    if (frame > 0.0f) {
        RPBoxVec3Lerp(&pos, 0.02f, rCamera.GetPosition(), pos);
    }
    SetPosition(pos);

    RPGrpDrawPathDOF* pDOF =
        RPGrpModelManager::GetCurrent()->GetDrawPathManager(0)->GetDrawPathDOF();
    nw4r::math::VEC3 look = rCamera.GetTarget() - rCamera.GetPosition();
    pDOF->SetFocusDist(nw4r::math::VEC3Len(&look));

    f32 range = depth;
    range *= 1.4f;
    if (range < 30.0f) {
        range = 30.0f;
    }
    pDOF->SetFocusRange(range);
}

// NOTE: Only the order of the stores of RPBoxStateMgr::Reset differs. About 35
// forms of it were tried. RPBoxCameraSplit::Reset uses the same inline and
// matches.
void RPBoxCameraReplay::Reset() {
    ResetDemo();

    mFocusStart = mFocusEnd = 0.5f;
    mPitchStart = mYawStart = 0.0f;
    mPitchEnd = mYawEnd = 0.0f;
    mDist = 10.0f;
    mSide = 1.0f;

    SetPosition(-18.0f, 4.7f, -14.0f);
    SetUp(0.0f, 1.0f, 0.0f);
    SetTarget(0.0f, 8.0f, -1.0f);
    mLastTarget = GetTarget();

    mFovy =
        EGG::Screen::GetTVMode() == EGG::Screen::TV_MODE_STD ? 32.0f : 28.0f;
}

void RPBoxCameraReplay::VF_0x18() {}

void RPBoxCameraEvent::CalcScene(u16 no, f32 frame) {
    switch (no) {
    case 0: {
        break;
    }

    case 1: {
        if (frame == 0.0f) {
            Orbit from = sIntroOrbit0;
            from.distance -= 5.0f;
            SetFrom(from);
            SetTo(sIntroOrbit0);
            StartMove(61, ECurve_Linear);
        } else if (frame == 60.0f) {
            SetFromCurrent();
            SetTo(sIntroOrbit1);
            StartMove(261, ECurve_In);
        } else if (frame == 320.0f) {
            Orbit to = sIntroOrbit1;
            to.distance += 5.0f;
            SetFromCurrent();
            SetTo(to);
            StartMove(100, ECurve_Linear);
        }
        break;
    }

    case 2: {
        if (frame == 0.0f) {
            SetFrom(sDownLookAt0);
            SetTo(sDownLookAt0);
            StartMove(100, ECurve_Linear);
        } else if (frame == 99.0f) {
            SetFrom(sDownLookAt0);
            SetTo(sDownLookAt1);
            StartMove(200, ECurve_Smooth);
        }
        break;
    }

    case 3:
    case 4: {
        if (frame == 0.0f) {
            int boxer = 0;
            RPBoxMain* pMain = RPBoxScene::GetInstance()->GetMain();
            if (pMain->mResult == RPBoxMain::EResult_Win1 &&
                pMain->GetMode() == RPBoxMain::EMode_Versus) {
                boxer = 1;
            }

            f32 side = -1.0f;
            nw4r::math::VEC3 pos;
            GetPartPos(boxer, EPart_Chest, &pos);

            Orbit from = no == 3 ? sWinOrbit : sLoseOrbit;
            from.target.x += pos.x;
            from.target.y += pos.y;
            from.target.z += pos.z;
            from.rotation.y = side * from.rotation.y + GetBoxerDir(boxer);

            Orbit to;
            to = from;
            to.distance += no == 3 ? 3.0f : 1.0f;
            to.rotation.x += no == 3 ? 8.0f : 1.0f;

            SetFrom(from);
            SetTo(to);
            StartMove(no == 3 ? 120 : 100, ECurve_Out);
        }
        break;
    }

    case 5: {
        if (frame == 0.0f) {
            EPart part = EPart_Chest;
            int result = RPBoxScene::GetInstance()->GetMain()->mResult;
            if (result == RPBoxMain::EResult_Draw) {
                part = EPart_ChestCenter;
            }

            u8 boxer = result == RPBoxMain::EResult_Win0 ? 0 : 1;
            f32 side = boxer == 0 ? -1.0f : 1.0f;
            nw4r::math::VEC3 pos;
            GetPartPos(boxer, part, &pos);

            Orbit from = sJudgeOrbit;
            from.target.x += pos.x;
            from.target.y += pos.y;
            from.target.z += pos.z;
            if (part == EPart_ChestCenter) {
                from.rotation.y = 0.0f;
            } else {
                from.rotation.y = side * from.rotation.y + GetBoxerDir(boxer);
            }

            Orbit to;
            to = from;
            to.distance += 1.0f;
            to.rotation.x += 2.0f;
            to.rotation.y *= result == RPBoxMain::EResult_Win0 ? 1.0f : -1.0f;

            SetFromCurrent();
            SetTo(to);
            StartMove(110, ECurve_Smooth);
        }
        break;
    }

    case 7: {
        SetFrom(sDownLookAt1);
        SetTo(sDownLookAt1);
        StartMove(1, ECurve_Smooth);
        break;
    }

    case 8: {
        unk218 = true;
        nw4r::math::VEC3 target = sTurnOrbit.target;
        nw4r::math::VEC3 rot = sTurnOrbit.rotation;

        rot.y = 0.03f * frame;
        target.x = 70.0f * nw4r::math::SinDeg(-90.0f + rot.y);
        target.z = 70.0f * nw4r::math::CosDeg(-90.0f + rot.y);
        SetTarget(target);
        SetRotation(rot);
        SetDistance(sTurnOrbit.distance);
        SetCameraType(ECameraType_Orbit);
        break;
    }

    case 9: {
        if (frame == 0.0f) {
            Orbit from;
            Orbit to;
            nw4r::math::VEC3 pos;
            GetPartPos(0, EPart_Chest, &pos);

            from.target.x = sTrainingFrom.target.x + pos.x;
            from.target.y = sTrainingFrom.target.y + pos.y;
            from.target.z = sTrainingFrom.target.z + pos.z;
            from.rotation.x = sTrainingFrom.rotation.x;
            from.rotation.y = sTrainingFrom.rotation.y;
            from.rotation.z = sTrainingFrom.rotation.z;
            from.rotation.y += GetBoxerDir(mBoxer);
            from.distance = sTrainingFrom.distance;

            to.target.x = sTrainingTo.target.x + pos.x;
            to.target.y = sTrainingTo.target.y + pos.y;
            to.target.z = sTrainingTo.target.z + pos.z;
            to.rotation.x = sTrainingTo.rotation.x;
            to.rotation.y = sTrainingTo.rotation.y;
            to.rotation.z = sTrainingTo.rotation.z;
            to.rotation.y += GetBoxerDir(mBoxer);
            to.distance = sTrainingTo.distance;

            SetFrom(from);
            SetTo(to);
            StartMove(60, ECurve_Smooth);
        }
        break;
    }

    case 10:
    case 11: {
        break;
    }
    }
}

// NOTE: Only the order of the stores of RPBoxStateMgr::Reset differs. About 35
// forms of it were tried. RPBoxCameraSplit::Reset uses the same inline and
// matches.
void RPBoxCameraEvent::Reset() {
    ResetDemo();
    SetPosition(-18.0f, 4.7f, -14.0f);
    SetUp(0.0f, 1.0f, 0.0f);
    SetTarget(0.0f, 8.0f, -1.0f);
}

void RPBoxCameraEvent::VF_0x18() {}

void RPBoxCameraDemo::Calc() {
    mStateMgr.Calc();
    CalcScene(mStateMgr.GetState(), mStateMgr.GetFrame());

    if (!IsMove() && !(unk23E & 1) && !unk218) {
        mStateMgr.ChangeState(0);
    }

    RPBoxCameraBase::Calc();
    unk23E &= ~1;
}

void RPBoxCameraDemo::Reset() {
    ResetDemo();
}

void RPBoxCameraDemo::VF_0x18() {}

RPBoxCameraDemo::RPBoxCameraDemo(u8 boxer) : mBoxer(boxer), unk23E(0) {}

RPBoxCameraIdle::RPBoxCameraIdle() : RPBoxCameraDemo(0) {}

RPBoxCameraSplit::RPBoxCameraSplit(u8 boxer) : RPBoxCameraDemo(boxer) {}

RPBoxCameraReplay::RPBoxCameraReplay() : RPBoxCameraDemo(0) {}

RPBoxCameraEvent::RPBoxCameraEvent() : RPBoxCameraDemo(0) {}

void RPBoxCameraManager::VF_0x20() {
    mpDemo->Calc();
    mpReplay->Calc();
    unk18->Calc();
    for (int i = 0; i < 2; i++) {
        mpSplits[i]->Calc();
    }
}

void RPBoxCameraManager::VF_0x1C() {}

void RPBoxCameraManager::VF_0x18() {}

void RPBoxCameraManager::VF_0x14() {
    mpDemo->Reset();
    mpReplay->Reset();
    unk18->Reset();
    for (int i = 0; i < 2; i++) {
        mpSplits[i]->Reset();
    }
}

void RPBoxCameraManager::VF_0x10() {}

void RPBoxCameraManager::VF_0xC() {
    RPBoxCameraDemo* pDemo = new RPBoxCameraEvent();
    pDemo->VF_0x18();
    mpDemo = pDemo;

    pDemo = new RPBoxCameraReplay();
    pDemo->VF_0x18();
    mpReplay = pDemo;

    RPBoxCameraDemo* pIdle = new RPBoxCameraIdle();
    pIdle->VF_0x18();
    unk18 = pIdle;

    for (int i = 0; i < 2; i++) {
        RPBoxCameraDemo* pSplit = new RPBoxCameraSplit(i);
        pSplit->VF_0x18();
        mpSplits[i] = pSplit;
    }
}

RPBoxCameraManager::RPBoxCameraManager() : unk18(NULL) {}

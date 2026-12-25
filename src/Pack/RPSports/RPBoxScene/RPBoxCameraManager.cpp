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
#include <Pack/RPUtility/RPUtlDohObjMgrBase.h>

#include <egg/gfxe.h>
#include <egg/math.h>

// Speeds the turn of a replay up and slows it down
static RPBoxCurve sCurveReplay(0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f);

//! Place of the split cameras, relative to the boxer
static const RPBoxCameraBase::Orbit sSplitOrbit = {
    {0.0f, 0.0f, 0.0f}, {10.0f, 20.2f, 0.0f}, -26.0f};

//! Offset of the target on the screen of the split cameras
static const nw4r::math::_VEC2 sSplitOffset = {20.0f, 0.0f};

//! Places of the round start
static const RPBoxCameraBase::Orbit sIntroOrbit0 = {
    {-7.0f, 3.7f, -7.0f}, {-19.0f, 44.0f, 0.0f}, -200.0f};
static const RPBoxCameraBase::Orbit sIntroOrbit1 = {
    {-18.0f, 3.7f, -0.9f}, {-10.0f, 89.0f, 0.0f}, -70.0f};

//! Same places again, unused
static const RPBoxCameraBase::Orbit sIntroOrbit2 = {
    {-7.0f, 3.7f, -7.0f}, {-19.0f, 44.0f, 0.0f}, -200.0f};
static const RPBoxCameraBase::Orbit sIntroOrbit3 = {
    {-18.0f, 3.7f, -0.9f}, {-10.0f, 89.0f, 0.0f}, -70.0f};

//! Places of the judge scene
static const RPBoxCameraBase::LookAt sJudgeLookAt0 = {
    {0.0f, 79.0f, -10.0f}, {0.0f, 66.0f, 96.0f}, {0.0f, 0.0f, 0.0f}};
static const RPBoxCameraBase::LookAt sJudgeLookAt1 = {
    {0.0f, 5.89f, 16.0f}, {0.0f, 5.69f, 17.981f}, {0.0f, 0.0f, 0.0f}};

//! Places of the result scenes, relative to the boxer
static const RPBoxCameraBase::Orbit sWinOrbit = {
    {0.0f, -0.5f, 0.0f}, {3.0f, -38.0f, 0.0f}, -26.0f};
static const RPBoxCameraBase::Orbit sLoseOrbit = {
    {0.0f, -0.5f, 0.0f}, {-25.0f, -20.0f, 0.0f}, -27.0f};
static const RPBoxCameraBase::Orbit sWinnerOrbit = {
    {0.0f, -0.5f, 0.0f}, {10.0f, 0.0f, 0.0f}, -25.0f};

//! Place of the camera that turns around the ring
static const RPBoxCameraBase::Orbit sTurnOrbit = {
    {0.0f, 27.0f, 0.0f}, {-15.0f, 44.0f, 0.0f}, -218.75f};

//! Start and end of the training scene, relative to the boxer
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

/**
 * @brief Films the boxers for the big screen of the hall
 * @details Every 100 frames it picks one of the four shots at random. Nothing
 * changes when the pick is the current shot or the one before it.
 */
void RPBoxCameraHallScreen::CalcScene(u16 no, f32 frame) {
    switch (no) {
    case EScene_Film: {
        // Pick a shot at the start, and again at each 100 frames of a shot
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

        mShotMgr.Calc(RPUtlDohObjMgrBase::GetFrameStep());

        f32 ratio = 0.5f * RPUtlDohObjMgrBase::GetFrameStep();
        f32 shotFrame = mShotMgr.GetFrame();

        if (shotFrame == 0.0f) {
            // The camera jumps to a new shot, with a random direction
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

            // Follow the center between the boxers
            nw4r::math::VEC3Add(&center, &pos0, &pos1);
            nw4r::math::VEC3Scale(&center, &center, 0.5f);
            nw4r::math::VEC3Sub(&diff, &pos0, &pos1);
            f32 dist = nw4r::math::VEC3Len(&diff);

            RPBoxVec3Lerp(&center, ratio, GetTarget(), center);

            // Turn slowly around them
            nw4r::math::VEC3 rot;
            rot = GetRotation();
            rot.x = mShotMgr.GetState() == EShot_Both ? -40.0f : -20.0f;
            rot.y += 0.1f * mShotMgr.GetStep();

            SetCameraType(ECameraType_Orbit);
            SetTarget(center);
            SetRotation(rot);

            // Keep far enough away to see both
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

            // Random place in front of the boxer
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

            // Follow the head
            nw4r::math::VEC3 pos;
            GetPartPos(boxer, EPart_Head, &pos);
            pos.y += 4.0f;
            RPBoxVec3Lerp(&pos, ratio, GetTarget(), pos);
            SetTarget(pos);
            break;
        }
        }

        SetCameraType(ECameraType_Orbit);
        mIsPlaced = true;
        break;
    }

    case EScene_Stop: {
        break;
    }
    }
}

void RPBoxCameraHallScreen::Reset() {
    ResetDemo();
    mShotMgr.Reset(EShot_Both);
}

/**
 * @brief Does nothing. RPBoxCameraManager calls it after the constructor
 */
void RPBoxCameraHallScreen::VF_0x18() {}

/**
 * @brief Shows the boxer from the front, on one side of the picture
 */
void RPBoxCameraSplit::CalcScene(u16 no, f32 frame) {
    switch (no) {
    case EScene_Intro: {
        if (frame == 0.0f) {
            Orbit orbit;
            nw4r::math::VEC3 pos;
            GetPartPos(mBoxer, EPart_Chest, &pos);

            orbit.target = pos;
            orbit.rotation = sSplitOrbit.rotation;
            f32 side = mBoxer == 0 ? -1.0f : 1.0f;
            orbit.rotation.y = orbit.rotation.y * side + GetBoxerDir(mBoxer);
            orbit.distance = sSplitOrbit.distance;

            // OffsetOnScreen needs the view without the offset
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

/**
 * @brief Does nothing. RPBoxCameraManager calls it after the constructor
 */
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

/**
 * @brief Shows the boxers in a replay
 * @details The camera turns from one random angle to another as the replay
 * plays. The angles are relative to the line between the boxers. Its target
 * stays where it was in the first frame of the scene.
 */
void RPBoxCameraReplay::CalcScene(u16 no, f32 frame) {
    if (!RPBoxScene::GetInstance()->GetReplay()->IsPlay()) {
        return;
    }

    SetCameraType(ECameraType_LookAt);
    mIsPlaced = true;

    // Random values for the scene
    if (frame == 0.0f) {
        switch (no) {
        case EScene_First: {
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

        case EScene_Second: {
            // The yaw angles of the first replay, mirrored to the other boxer
            mDistRate = 0.0f;
            mFocusStart = mFocusEnd = 0.5f;
            mSide *= -1.0f;
            break;
        }
        }

        // The pitch has to change by more than 0.1 half turns
        f32 pitch = mPitchStart;
        while (nw4r::math::FAbs(WrapAngle(pitch - mPitchStart)) <= 0.1f) {
            f32 sign = RandSign();
            f32 rate = RPUtlRandom::getF32();
            pitch = (sign < 0.0f ? 0.15f : 0.2f) * (sign * rate);
        }
        mPitchStart = pitch;
        f32 rate = RPUtlRandom::getF32();
        f32 sign = RandSign();
        mPitchEnd = WrapAngle(0.1f * (sign * rate) + mPitchStart);
        mDist = 45.0f;
    }

    RPBoxReplay* pReplay = RPBoxScene::GetInstance()->GetReplay();
    f32 play = pReplay->mPlayFrame;
    play = play / pReplay->mLength;
    f32 ratio = sCurveReplay.Get(play);

    // The camera is nearer when the focus is on one of the boxers
    f32 focus = LerpAngle(ratio, mFocusStart, mFocusEnd);
    f32 zoom =
        RPBoxLerp(nw4r::math::FAbs(focus - 0.5f) / 0.5f, 1.0f, 0.6f);
    f32 distRate = RPBoxLerp(mDistRate, 0.0f, 0.5f);

    // Heads in the world, on the screen and in the view
    nw4r::math::VEC3 worldPos[2];
    nw4r::math::VEC3 screenPos[2];
    nw4r::math::VEC3 viewPos[2];
    for (int i = 0; i < 2; i++) {
        GetPartPos(i, EPart_ModelHead, &worldPos[i]);
        GetWorldToScreen(&screenPos[i], worldPos[i], mpScreen);
        PSMTXMultVec(GetViewMtx(), worldPos[i], viewPos[i]);
    }

    nw4r::math::VEC3 axis;
    EGG::Vector3f target;
    nw4r::math::VEC3 viewDiff = viewPos[0] - viewPos[1];
    f32 depth = viewPos[0].z - viewPos[1].z;
    depth = nw4r::math::FAbs(depth);

    // Move away when the heads are far apart on the screen
    if (frame > 0.0f) {
        nw4r::math::VEC3 diff = screenPos[0] - screenPos[1];
        f32 dist = nw4r::math::FSqrt(diff.x * diff.x + diff.y * diff.y);
        f32 goal =
            zoom * RPBoxLerp(RPBoxGetRatio(dist, 10.0f, 1000.0f), 8.0f, 100.0f);
        mDist = RPBoxLerp(0.1f, mDist, goal);
    }

    // Target between the heads
    RPBoxVec3Lerp(&target, RPBoxLerp(focus, 0.4f, 0.6f), worldPos[0],
                  worldPos[1]);

    // Direction from the target to the camera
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

    nw4r::math::VEC3 move = mSceneTarget - target;
    f32 moveDist = nw4r::math::VEC3Len(&move);

    // The result is not used after the first frame, SetTarget gets mSceneTarget
    if (frame > 0.0f) {
        if (moveDist > 1.0f) {
            RPBoxVec3Lerp(&target, 0.9f, mSceneTarget, target);
        } else {
            RPBoxVec3Lerp(&target, 0.2f, mSceneTarget, target);
        }
    } else {
        mSceneTarget = target;
    }
    SetTarget(mSceneTarget);

    // Position, stays above the floor and follows slowly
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

    // Depth of field: focus on the target, with a range for both heads
    RPGrpDrawPathDOF* pDOF = RPGrpModelManager::GetCurrent()
                                 ->GetDrawPathManager(0)
                                 ->GetDrawPathDOF();
    nw4r::math::VEC3 look = rCamera.GetTarget() - rCamera.GetPosition();
    pDOF->SetFocusDist(nw4r::math::VEC3Len(&look));

    f32 range = depth;
    range *= 1.4f;
    if (range < 30.0f) {
        range = 30.0f;
    }
    pDOF->SetFocusRange(range);
}

/**
 * @brief Sets the angle of view
 * @details The first Calc replaces the place of the camera, and the first
 * replay picks its own values.
 */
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
    mSceneTarget = GetTarget();

    mFovy =
        EGG::Screen::GetTVMode() == EGG::Screen::TV_MODE_STD ? 32.0f : 28.0f;
}

/**
 * @brief Does nothing. RPBoxCameraManager calls it after the constructor
 */
void RPBoxCameraReplay::VF_0x18() {}

/**
 * @brief Runs a scene, see EScene
 */
void RPBoxCameraEvent::CalcScene(u16 no, f32 frame) {
    switch (no) {
    case EScene_None: {
        break;
    }

    case EScene_RoundStart: {
        if (frame == 0.0f) {
            // A little closer, slowly
            Orbit from = sIntroOrbit0;
            from.distance -= 5.0f;
            SetFrom(from);
            SetTo(sIntroOrbit0);
            StartMove(61, ECurve_Linear);
        } else if (frame == 60.0f) {
            // To the ring
            SetFromCurrent();
            SetTo(sIntroOrbit1);
            StartMove(261, ECurve_In);
        } else if (frame == 320.0f) {
            // RPBoxMain ends the round start at this frame, so this is hardly
            // seen
            Orbit to = sIntroOrbit1;
            to.distance += 5.0f;
            SetFromCurrent();
            SetTo(to);
            StartMove(100, ECurve_Linear);
        }
        break;
    }

    case EScene_Judge: {
        if (frame == 0.0f) {
            // Wait high up, beside the ring
            SetFrom(sJudgeLookAt0);
            SetTo(sJudgeLookAt0);
            StartMove(100, ECurve_Linear);
        } else if (frame == 99.0f) {
            // Down to the boxers
            SetFrom(sJudgeLookAt0);
            SetTo(sJudgeLookAt1);
            StartMove(200, ECurve_Smooth);
        }
        break;
    }

    case EScene_Win:
    case EScene_Lose: {
        if (frame == 0.0f) {
            // The first boxer, unless the second player wins
            int boxer = 0;
            RPBoxMain* pMain = RPBoxScene::GetInstance()->GetMain();
            if (pMain->mResult == RPBoxMain::EResult_Win1 &&
                pMain->GetMode() == RPBoxMain::EMode_Versus) {
                boxer = 1;
            }

            f32 side = -1.0f;
            nw4r::math::VEC3 pos;
            GetPartPos(boxer, EPart_Chest, &pos);

            Orbit from = no == EScene_Win ? sWinOrbit : sLoseOrbit;
            from.target.x += pos.x;
            from.target.y += pos.y;
            from.target.z += pos.z;
            from.rotation.y = side * from.rotation.y + GetBoxerDir(boxer);

            // Slowly closer
            Orbit to;
            to = from;
            to.distance += no == EScene_Win ? 3.0f : 1.0f;
            to.rotation.x += no == EScene_Win ? 8.0f : 1.0f;

            SetFrom(from);
            SetTo(to);
            StartMove(no == EScene_Win ? 120 : 100, ECurve_Out);
        }
        break;
    }

    case EScene_Winner: {
        if (frame == 0.0f) {
            // From the current view to the front of the winner. After a draw
            // to both boxers
            EPart part = EPart_Chest;
            int result = RPBoxScene::GetInstance()->GetMain()->mResult;
            if (result == RPBoxMain::EResult_Draw) {
                part = EPart_ChestCenter;
            }

            u8 boxer = result == RPBoxMain::EResult_Win0 ? 0 : 1;
            f32 side = boxer == 0 ? -1.0f : 1.0f;
            nw4r::math::VEC3 pos;
            GetPartPos(boxer, part, &pos);

            Orbit from = sWinnerOrbit;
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

    case EScene_Draw: {
        // A new move in each frame keeps the scene and the view
        SetFrom(sJudgeLookAt1);
        SetTo(sJudgeLookAt1);
        StartMove(1, ECurve_Smooth);
        break;
    }

    case EScene_Turn: {
        // The target is beside the center, so the ring is on the right of the
        // picture. This scene has no end
        mIsPlaced = true;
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

    case EScene_Training: {
        if (frame == 0.0f) {
            // Around the front of the player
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

    case EScene_10:
    case EScene_11: {
        break;
    }
    }
}

/**
 * @brief Sets a place that the first Calc replaces, see RPBoxCameraBase::Reset
 */
void RPBoxCameraEvent::Reset() {
    ResetDemo();
    SetPosition(-18.0f, 4.7f, -14.0f);
    SetUp(0.0f, 1.0f, 0.0f);
    SetTarget(0.0f, 8.0f, -1.0f);
}

/**
 * @brief Does nothing. RPBoxCameraManager calls it after the constructor
 */
void RPBoxCameraEvent::VF_0x18() {}

/**
 * @brief Runs the scene, and ends it when it moves the camera no more
 */
void RPBoxCameraDemo::Calc() {
    mStateMgr.Calc();
    CalcScene(mStateMgr.GetState(), mStateMgr.GetFrame());

    if (!IsMove() && !(mSceneFlags & ESceneFlag_Keep) && !mIsPlaced) {
        mStateMgr.ChangeState(EScene_None);
    }

    RPBoxCameraBase::Calc();
    mSceneFlags &= ~ESceneFlag_Keep;
}

void RPBoxCameraDemo::Reset() {
    ResetDemo();
}

/**
 * @brief Does nothing, and every class replaces it
 */
void RPBoxCameraDemo::VF_0x18() {}

RPBoxCameraDemo::RPBoxCameraDemo(u8 boxer) : mBoxer(boxer), mSceneFlags(0) {}

RPBoxCameraHallScreen::RPBoxCameraHallScreen() : RPBoxCameraDemo(0) {}

RPBoxCameraSplit::RPBoxCameraSplit(u8 boxer) : RPBoxCameraDemo(boxer) {}

RPBoxCameraReplay::RPBoxCameraReplay() : RPBoxCameraDemo(0) {}

RPBoxCameraEvent::RPBoxCameraEvent() : RPBoxCameraDemo(0) {}

/**
 * @brief Calculates the cameras, after everything else has moved
 */
void RPBoxCameraManager::Entry() {
    mpEvent->Calc();
    mpReplay->Calc();
    mpHallScreen->Calc();
    for (int i = 0; i < 2; i++) {
        mpSplits[i]->Calc();
    }
}

/**
 * @brief Does nothing. Entry updates the cameras later in the frame
 */
void RPBoxCameraManager::CalcPhysics() {}

/**
 * @brief Does nothing. Entry updates the cameras later in the frame
 */
void RPBoxCameraManager::Calc() {}

/**
 * @brief Resets the cameras
 */
void RPBoxCameraManager::Reset() {
    mpEvent->Reset();
    mpReplay->Reset();
    mpHallScreen->Reset();
    for (int i = 0; i < 2; i++) {
        mpSplits[i]->Reset();
    }
}

/**
 * @brief Does nothing. The cameras have no resources to load
 */
void RPBoxCameraManager::LoadResource() {}

/**
 * @brief Creates the cameras
 */
void RPBoxCameraManager::Create() {
    RPBoxCameraDemo* pDemo = new RPBoxCameraEvent();
    pDemo->VF_0x18();
    mpEvent = pDemo;

    pDemo = new RPBoxCameraReplay();
    pDemo->VF_0x18();
    mpReplay = pDemo;

    RPBoxCameraDemo* pHallScreen = new RPBoxCameraHallScreen();
    pHallScreen->VF_0x18();
    mpHallScreen = pHallScreen;

    for (int i = 0; i < 2; i++) {
        RPBoxCameraDemo* pSplit = new RPBoxCameraSplit(i);
        pSplit->VF_0x18();
        mpSplits[i] = pSplit;
    }
}

RPBoxCameraManager::RPBoxCameraManager() : mpHallScreen(NULL) {}

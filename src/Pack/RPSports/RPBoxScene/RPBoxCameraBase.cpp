#include <Pack/RPGraphics.h>
#include <Pack/RPSports/RPBoxScene/RPBoxBodyPart.h>
#include <Pack/RPSports/RPBoxScene/RPBoxBoxer.h>
#include <Pack/RPSports/RPBoxScene/RPBoxCameraBase.h>
#include <Pack/RPSports/RPBoxScene/RPBoxCurve.h>
#include <Pack/RPSports/RPBoxScene/RPBoxGlove.h>
#include <Pack/RPSports/RPBoxScene/RPBoxObjManager.h>
#include <Pack/RPSports/RPBoxScene/RPBoxScene.h>
#include <Pack/RPSports/RPBoxScene/RPBoxUtl.h>
#include <Pack/RPUtility/RPUtlDohObjMgrBase.h>

#include <egg/gfxe.h>

// From 0 to 1, see ECurve
static RPBoxCurve sCurveSmooth(0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f);
static RPBoxCurve sCurveOut(0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0.0f);
static RPBoxCurve sCurveIn(0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f);

/**
 * @brief Moves a position in the world by an offset on the screen
 * @details Uses the screen from SetScreen and the current view.
 */
void RPBoxCameraBase::OffsetOnScreen(nw4r::math::VEC3* pOut,
                                     const nw4r::math::VEC3& rPos,
                                     const nw4r::math::VEC2& rOffset) const {
    nw4r::math::VEC3 pos;
    GetWorldToScreen(&pos, rPos, mpScreen);

    pos.x += rOffset.x;
    pos.y += rOffset.y;

    GetScreenToWorld(pOut, pos, mpScreen);
}

/**
 * @brief Gets the direction that a boxer faces, in degrees
 */
f32 RPBoxCameraBase::GetBoxerDir(u8 boxer) const {
    RPBoxBoxer* pBoxer =
        RPBoxScene::GetInstance()->GetObjManager()->GetBoxer(boxer);

    f32 dir = nw4r::math::Atan2Rad(pBoxer->mMtx._02, pBoxer->mMtx._22);
    f32 ratio = dir / NW4R_MATH_PI;
    return 180.0f * ratio;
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
 * @brief Gets the position of a part of a boxer in the world
 *
 * @param boxer Boxer, does not matter for the two centers
 * @param part Part
 * @param[out] pPos Position
 */
void RPBoxCameraBase::GetPartPos(u8 boxer, EPart part,
                                 nw4r::math::VEC3* pPos) const {
    RPBoxBoxer* pBoxer =
        RPBoxScene::GetInstance()->GetObjManager()->GetBoxer(boxer);

    switch (part) {
    case EPart_Head: {
        pBoxer->mpHead->mpRigidBody->GetPos(pPos);
        const nw4r::math::MTX34& rMtx = pBoxer->mpHead->mMtx;
        // Replaces the position of the rigid body
        pPos->x = rMtx._03;
        pPos->y = rMtx._13;
        pPos->z = rMtx._23;

        nw4r::math::VEC3 axis;
        axis.x = rMtx._01;
        axis.y = rMtx._11;
        axis.z = rMtx._21;

        // Down from the origin of the head
        AddScaled(pPos, axis, -2.0f);
        break;
    }

    case EPart_Chest: {
        nw4r::math::VEC3 pos(0.0f, 8.2f, 0.0f);
        nw4r::math::VEC3Transform(pPos, &pBoxer->mMtx, &pos);
        break;
    }

    case EPart_ModelHead: {
        nw4r::math::MTX34 mtx;
        pBoxer->mpGlove->GetHeadModelMtx(&mtx);
        pPos->x = mtx._03;
        pPos->y = mtx._13;
        pPos->z = mtx._23;

        nw4r::math::VEC3 axis;
        axis.x = mtx._01;
        axis.y = mtx._11;
        axis.z = mtx._21;

        // The Y axis of the joint points to the front, so this goes back
        AddScaled(pPos, axis, -2.0f);
        break;
    }

    case EPart_LeftArm: {
        pBoxer->mpArms[0]->mpRigidBody->GetPos(pPos);
        break;
    }

    case EPart_RightArm: {
        pBoxer->mpArms[1]->mpRigidBody->GetPos(pPos);
        break;
    }

    case EPart_Body: {
        pBoxer->mpBody->mpRigidBody->GetPos(pPos);
        break;
    }

    case EPart_HeadCenter: {
        nw4r::math::VEC3 pos0;
        GetPartPos(0, EPart_Head, &pos0);
        nw4r::math::VEC3 pos1;
        GetPartPos(1, EPart_Head, &pos1);

        nw4r::math::VEC3Add(pPos, &pos0, &pos1);
        nw4r::math::VEC3Scale(pPos, pPos, 0.5f);
        break;
    }

    case EPart_ChestCenter: {
        nw4r::math::VEC3 pos0;
        GetPartPos(0, EPart_Chest, &pos0);
        nw4r::math::VEC3 pos1;
        GetPartPos(1, EPart_Chest, &pos1);

        nw4r::math::VEC3Add(pPos, &pos0, &pos1);
        nw4r::math::VEC3Scale(pPos, pPos, 0.5f);
        break;
    }
    }
}

/**
 * @brief Blends the view matrices of two places
 *
 * @param[out] pMtx View matrix
 * @param ratio Blend ratio
 * @param curve Curve for the ratio
 * @param pFrom Place at zero
 * @param pTo Place at one
 */
void RPBoxCameraBase::Blend(nw4r::math::MTX34* pMtx, f32 ratio,
                            ECurve curve, const Place* pFrom,
                            const Place* pTo) {
    const Place* places[2] = {pFrom, pTo};
    nw4r::math::MTX34 mtxs[2];

    // View matrix of each place
    for (int i = 0; i < 2; i++) {
        RPGrpCamera camera;

        switch (places[i]->type) {
        case Place::EType_LookAt: {
            camera.SetCameraType(RPGrpCamera::ECameraType_LookAt);
            camera.SetPosition(places[i]->lookAt.pos);
            camera.SetTarget(places[i]->lookAt.target);
            camera.SetUp(0.0f, 1.0f, 0.0f);
            break;
        }

        case Place::EType_Orbit: {
            camera.SetCameraType(RPGrpCamera::ECameraType_Orbit);
            camera.SetTarget(places[i]->orbit.target);
            camera.SetRotation(places[i]->orbit.rotation.x,
                               places[i]->orbit.rotation.y,
                               places[i]->orbit.rotation.z);
            camera.SetDistance(places[i]->orbit.distance);
            break;
        }

        case Place::EType_None: {
            camera.Identity();
            break;
        }
        }

        camera.CalcMatrix();
        PSMTXCopy(camera.GetViewMtx(), mtxs[i]);
    }

    // Blend
    switch (curve) {
    case ECurve_Linear: {
        break;
    }

    case ECurve_Smooth: {
        ratio = sCurveSmooth.Get(ratio);
        break;
    }

    case ECurve_Out: {
        ratio = sCurveOut.Get(ratio);
        break;
    }

    case ECurve_In: {
        ratio = sCurveIn.Get(ratio);
        break;
    }
    }

    if (ratio <= 0.0f) {
        PSMTXCopy(mtxs[0], *pMtx);
    } else if (ratio >= 1.0f) {
        PSMTXCopy(mtxs[1], *pMtx);
    } else {
        RPBoxMtxLerp(pMtx, ratio, &mtxs[0], &mtxs[1]);
    }
}

void RPBoxCameraBase::SetTo(const Orbit& rOrbit) {
    mPlaces[1].orbit = rOrbit;
    mPlaces[1].type = Place::EType_Orbit;
}

void RPBoxCameraBase::SetTo(const LookAt& rLookAt) {
    mPlaces[1].lookAt = rLookAt;
    mPlaces[1].type = Place::EType_LookAt;
}

void RPBoxCameraBase::SetFrom(const Orbit& rOrbit) {
    mPlaces[0].orbit = rOrbit;
    mPlaces[0].type = Place::EType_Orbit;
}

void RPBoxCameraBase::SetFrom(const LookAt& rLookAt) {
    mPlaces[0].lookAt = rLookAt;
    mPlaces[0].type = Place::EType_LookAt;
}

/**
 * @brief Makes the current view the first place
 */
void RPBoxCameraBase::SetFromCurrent() {
    const RPGrpCamera& rCamera = *this;

    mPlaces[0].lookAt.target = rCamera.GetTarget();
    mPlaces[0].lookAt.pos = rCamera.GetPosition();
    mPlaces[0].lookAt.up = rCamera.GetUp();
    mPlaces[0].type = Place::EType_LookAt;
}

/**
 * @brief Starts a move from the first place to the second one
 *
 * @param length Game frames, with 0 the next Calc goes to the second place
 * @param curve How the move speeds up and slows down
 */
void RPBoxCameraBase::StartMove(u16 length, ECurve curve) {
    mCurve = curve;
    mMoveFrame = 0.0f;
    mMoveLength = length;
    mMoveRatio = 0.0f;
    mIsMove = TRUE;
}

/**
 * @brief Advances the move, unless the camera placed itself in this frame
 */
void RPBoxCameraBase::Calc() {
    switch (mIsMove) {
    case FALSE: {
        break;
    }

    case TRUE: {
        if (mIsPlaced) {
            break;
        }

        SetCameraType(ECameraType_Anm);

        mMoveFrame += RPUtlDohObjMgrBase::GetFrameStep();
        if (mMoveFrame >= mMoveLength) {
            mIsMove = FALSE;
            mMoveFrame = mMoveLength;
            mMoveRatio = 1.0f;
        } else {
            mMoveRatio = mMoveFrame / mMoveLength;
        }

        nw4r::math::MTX34 mtx;
        Blend(&mtx, mMoveRatio, mCurve, &mPlaces[0], &mPlaces[1]);
        SetAnmViewMtx(mtx);
        break;
    }

    default: {
        break;
    }
    }

    mIsPlaced = false;
    CalcMatrix();
}

/**
 * @brief Goes back to the identity view
 * @details The move between two empty places ends in the first Calc.
 */
void RPBoxCameraBase::Reset() {
    Identity();

    mPlaces[0].type = mPlaces[1].type = Place::EType_None;
    mCurve = ECurve_Linear;
    mMoveFrame = 0.0f;
    mMoveLength = 0;
    mMoveRatio = 0.0f;
    mIsMove = TRUE;
    mIsPlaced = false;

    mFovy =
        EGG::Screen::GetTVMode() == EGG::Screen::TV_MODE_STD ? 50.0f : 45.0f;
}

RPBoxCameraBase::RPBoxCameraBase() : mpScreen(NULL), mFovy(45.0f) {}

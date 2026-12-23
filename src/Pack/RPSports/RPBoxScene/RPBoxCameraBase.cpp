#include <Pack/RPGraphics.h>
#include <Pack/RPSports/RPBoxScene/RPBoxBodyPart.h>
#include <Pack/RPSports/RPBoxScene/RPBoxBoxer.h>
#include <Pack/RPSports/RPBoxScene/RPBoxCameraBase.h>
#include <Pack/RPSports/RPBoxScene/RPBoxCurve.h>
#include <Pack/RPSports/RPBoxScene/RPBoxGlove.h>
#include <Pack/RPSports/RPBoxScene/RPBoxObjManager.h>
#include <Pack/RPSports/RPBoxScene/RPBoxScene.h>
#include <Pack/RPSports/RPBoxScene/RPBoxUtl.h>
#include <Pack/RPUtility/RP_DEBUG_STUB_7.h>

#include <egg/gfxe.h>

static RPBoxCurve sCurveSmooth(0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f);
static RPBoxCurve sCurveOut(0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0.0f);
static RPBoxCurve sCurveIn(0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f);

void RPBoxCameraBase::OffsetOnScreen(nw4r::math::VEC3* pOut,
                                     const nw4r::math::VEC3& rPos,
                                     const nw4r::math::VEC2& rOffset) const {
    nw4r::math::VEC3 pos;
    GetWorldToScreen(&pos, rPos, mpScreen);

    pos.x += rOffset.x;
    pos.y += rOffset.y;

    GetScreenToWorld(pOut, pos, mpScreen);
}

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

void RPBoxCameraBase::GetPartPos(u8 boxer, EPart part,
                                 nw4r::math::VEC3* pPos) const {
    RPBoxBoxer* pBoxer =
        RPBoxScene::GetInstance()->GetObjManager()->GetBoxer(boxer);

    switch (part) {
    case EPart_Head: {
        pBoxer->unkE0->unk140->GetPos(pPos);
        const nw4r::math::MTX34& rMtx = pBoxer->unkE0->mMtx;
        pPos->x = rMtx._03;
        pPos->y = rMtx._13;
        pPos->z = rMtx._23;

        nw4r::math::VEC3 axis;
        axis.x = rMtx._01;
        axis.y = rMtx._11;
        axis.z = rMtx._21;

        AddScaled(pPos, axis, -2.0f);
        break;
    }

    case EPart_Chest: {
        nw4r::math::VEC3 pos(0.0f, 8.2f, 0.0f);
        nw4r::math::VEC3Transform(pPos, &pBoxer->mMtx, &pos);
        break;
    }

    case EPart_Glove: {
        nw4r::math::MTX34 mtx;
        pBoxer->mpGlove->GetMtx(&mtx);
        pPos->x = mtx._03;
        pPos->y = mtx._13;
        pPos->z = mtx._23;

        nw4r::math::VEC3 axis;
        axis.x = mtx._01;
        axis.y = mtx._11;
        axis.z = mtx._21;

        AddScaled(pPos, axis, -2.0f);
        break;
    }

    case EPart_Arm0: {
        pBoxer->mpArms[0]->unk140->GetPos(pPos);
        break;
    }

    case EPart_Arm1: {
        pBoxer->mpArms[1]->unk140->GetPos(pPos);
        break;
    }

    case EPart_Body: {
        pBoxer->unkE4->unk140->GetPos(pPos);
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

// NOTE: Only the order of the float instructions of RPBoxCurve::Get differs.
// See the note there.
void RPBoxCameraBase::Blend(nw4r::math::MTX34* pMtx, f32 ratio,
                            ECurve curve, const Place* pFrom,
                            const Place* pTo) {
    const Place* places[2] = {pFrom, pTo};
    nw4r::math::MTX34 mtxs[2];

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

void RPBoxCameraBase::SetFromCurrent() {
    const RPGrpCamera& rCamera = *this;

    mPlaces[0].lookAt.target = rCamera.GetTarget();
    mPlaces[0].lookAt.pos = rCamera.GetPosition();
    mPlaces[0].lookAt.up = rCamera.GetUp();
    mPlaces[0].type = Place::EType_LookAt;
}

void RPBoxCameraBase::StartMove(u16 length, ECurve curve) {
    mCurve = curve;
    mMoveFrame = 0.0f;
    mMoveLength = length;
    mMoveRatio = 0.0f;
    mIsMove = TRUE;
}

void RPBoxCameraBase::Calc() {
    switch (mIsMove) {
    case FALSE: {
        break;
    }

    case TRUE: {
        if (unk218) {
            break;
        }

        SetCameraType(ECameraType_Anm);

        mMoveFrame += RP_DEBUG_STUB_7::GetFrameStep();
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

    unk218 = false;
    CalcMatrix();
}

void RPBoxCameraBase::Reset() {
    Identity();

    mPlaces[0].type = mPlaces[1].type = Place::EType_None;
    mCurve = ECurve_Linear;
    mMoveFrame = 0.0f;
    mMoveLength = 0;
    mMoveRatio = 0.0f;
    mIsMove = TRUE;
    unk218 = false;

    mFovy =
        EGG::Screen::GetTVMode() == EGG::Screen::TV_MODE_STD ? 50.0f : 45.0f;
}

RPBoxCameraBase::RPBoxCameraBase() : mpScreen(NULL), mFovy(45.0f) {}

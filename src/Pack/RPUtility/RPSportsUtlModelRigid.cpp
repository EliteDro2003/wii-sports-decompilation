#include <Pack/RPGraphics.h>
#include <Pack/RPUtility/RPSportsUtlModelRigid.h>

#include <egg/math.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

// TODO: Use literals once every function in the unit is written.
extern const f32 lbl_804C1B88; // FLT_EPSILON
extern const f32 lbl_804C1B8C; // 1.0f
extern const f32 lbl_804C1B90; // 0.0f

inline RPSportsUtlModel::~RPSportsUtlModel() {}

inline RPSportsUtlModelRigidParam::RPSportsUtlModelRigidParam() {
    unk10 = lbl_804C1B88;
    unk14 = lbl_804C1B88;
    unk18 = lbl_804C1B90;
    unk1C = lbl_804C1B90;
}

inline RPSportsUtlModelRigidVecPair::RPSportsUtlModelRigidVecPair()
    : first(EGG::Vector3f::zero), second(EGG::Vector3f::zero) {}

namespace {
inline void SetAxes(nw4r::math::MTX34* pMtx, const nw4r::math::VEC3& rX,
                    const nw4r::math::VEC3& rY, const nw4r::math::VEC3& rZ) {
    pMtx->_00 = rX.x;
    pMtx->_10 = rX.y;
    pMtx->_20 = rX.z;
    pMtx->_01 = rY.x;
    pMtx->_11 = rY.y;
    pMtx->_21 = rY.z;
    pMtx->_02 = rZ.x;
    pMtx->_12 = rZ.y;
    pMtx->_22 = rZ.z;
    pMtx->_03 = EGG::Vector3f::zero.x;
    pMtx->_13 = EGG::Vector3f::zero.y;
    pMtx->_23 = EGG::Vector3f::zero.z;
}

inline void SetMtx12(nw4r::math::MTX34* pMtx, f32 xx, f32 xy, f32 xz, f32 yx,
                     f32 yy, f32 yz, f32 zx, f32 zy, f32 zz, f32 tx, f32 ty,
                     f32 tz) {
    pMtx->_00 = xx;
    pMtx->_10 = xy;
    pMtx->_20 = xz;
    pMtx->_01 = yx;
    pMtx->_11 = yy;
    pMtx->_21 = yz;
    pMtx->_02 = zx;
    pMtx->_12 = zy;
    pMtx->_22 = zz;
    pMtx->_03 = tx;
    pMtx->_13 = ty;
    pMtx->_23 = tz;
}

inline void SetMtx12R(nw4r::math::MTX34* pMtx, f32 tz, f32 ty, f32 tx, f32 zz,
                      f32 zy, f32 zx, f32 yz, f32 yy, f32 yx, f32 xz, f32 xy,
                      f32 xx) {
    SetMtx12(pMtx, xx, xy, xz, yx, yy, yz, zx, zy, zz, tx, ty, tz);
}

inline void SetMtx9R(nw4r::math::MTX34* pMtx, const nw4r::math::VEC3& rT,
                     f32 zz, f32 zy, f32 zx, f32 yz, f32 yy, f32 yx, f32 xz,
                     f32 xy, f32 xx) {
    SetMtx12(pMtx, xx, xy, xz, yx, yy, yz, zx, zy, zz, rT.x, rT.y, rT.z);
}

inline void SetMtx9RT(nw4r::math::MTX34* pMtx, f32 zz, f32 zy, f32 zx, f32 yz,
                      f32 yy, f32 yx, f32 xz, f32 xy, f32 xx,
                      const nw4r::math::VEC3& rT) {
    SetMtx12(pMtx, xx, xy, xz, yx, yy, yz, zx, zy, zz, rT.x, rT.y, rT.z);
}

inline bool IsZeroSq(const EGG::Vector3f& rVec) {
    return rVec.squaredLength() <= lbl_804C1B88;
}

inline void Transpose(nw4r::math::MTX34* pDst, const nw4r::math::MTX34* pSrc) {
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            pDst->m[i][j] = pSrc->m[j][i];
        }
    }
    pDst->_03 = EGG::Vector3f::zero.x;
    pDst->_13 = EGG::Vector3f::zero.y;
    pDst->_23 = EGG::Vector3f::zero.z;
}
inline EGG::Vector3f& AsVec(nw4r::math::VEC3& rVec) {
    return static_cast<EGG::Vector3f&>(rVec);
}
} // namespace

// Multiplies a vector by a matrix (in RPUtility)
extern "C" EGG::Vector3f fn_801C3250(const nw4r::math::MTX34& rMtx,
                                     const EGG::Vector3f& rVec);

RPSportsUtlModelRigid::~RPSportsUtlModelRigid() {}

RPSportsUtlModelRigid::RPSportsUtlModelRigid(
    const RPSportsUtlModelRigidParam& rParam) {
    mParam.unk0 = rParam.unk0;
    mParam.mass = rParam.mass;
    mParam.unk8 = rParam.unk8;
    mParam.radius = rParam.radius;
    mParam.unk10 = rParam.unk10;
    mParam.unk14 = rParam.unk14;
    mParam.unk18 = rParam.unk18;
    mParam.unk1C = rParam.unk1C;

    mVecE0 = EGG::Vector3f::zero;
    mInertia = 0.4f * mParam.mass * mParam.radius * mParam.radius;

    mPos = EGG::Vector3f::zero;
    mVec1C = EGG::Vector3f::zero;
    nw4r::math::VEC3 axisX(lbl_804C1B8C, lbl_804C1B90, lbl_804C1B90);
    nw4r::math::VEC3 axisY(lbl_804C1B90, lbl_804C1B8C, lbl_804C1B90);
    nw4r::math::VEC3 axisZ(lbl_804C1B90, lbl_804C1B90, lbl_804C1B8C);

    mAxisX = axisX;
    mAxisY = axisY;
    mAxisZ = axisZ;

    SetAxes(&mMtx, mAxisX, mAxisY, mAxisZ);

    Transpose(&mInvMtx, &mMtx);

    mpPair0 = new RPSportsUtlModelRigidVecPair();
    mpPair1 = new RPSportsUtlModelRigidVecPair();
    mpPair2 = new RPSportsUtlModelRigidVecPair();
}

void RPSportsUtlModelRigid::Step() {
    mPrevPos = AsVec(mPos);

    bool rest;
    if (AsVec(mVec1C).length() > mParam.unk14) {
        rest = false;
    } else {
        rest = !(mVecE0.length() > mParam.unk14 / mParam.mass);
    }

    if (rest) {
        AsVec(mVec1C) = EGG::Vector3f::zero;
        mVecE0 = EGG::Vector3f::zero;
    }

    AsVec(mVec1C) -= AsVec(mVec1C) * mParam.unk18;
    mVecE0 -= mVecE0 * mParam.unk18;
    mVec1C.y -= mParam.unk8;
    AsVec(mPos) += AsVec(mVec1C);

    EGG::Matrix34f mtx;
    mtx.setBase(0, AsVec(mAxisX));
    mtx.setBase(1, AsVec(mAxisY));
    mtx.setBase(2, AsVec(mAxisZ));

    EGG::Matrix34f rot;
    EGG::Vector3f axis = fn_801C3250(mtx, mVecE0);
    f32 angle = axis.normalise();
    if (angle > lbl_804C1B88) {
        EGG::Vector3f newX;
        EGG::Vector3f newY;
        EGG::Vector3f newZ;

        rot.setAxisRotation(axis, angle);
        newX = fn_801C3250(rot, AsVec(mAxisX));
        newY = fn_801C3250(rot, AsVec(mAxisY));
        newZ = fn_801C3250(rot, AsVec(mAxisZ));

        newZ.normalise();
        if (IsZeroSq(newZ)) {
            newZ = AsVec(mAxisZ);
        }

        newY.normalise();
        if (IsZeroSq(newY)) {
            newY = AsVec(mAxisY);
        }

        newX = newY.cross(newZ);
        newX.normalise();
        if (IsZeroSq(newX)) {
            newX = EGG::Vector3f(-newZ.z, lbl_804C1B90, newZ.x);
            newX.normalise();
            newY = newZ.cross(newX);
            newX = newY.cross(newZ);
            newX.normalise();
        } else {
            newY = newZ.cross(newX);
        }

        AsVec(mAxisX) = newX;
        AsVec(mAxisY) = newY;
        AsVec(mAxisZ) = newZ;
    }

    UpdateMtx();
}

void RPSportsUtlModelRigid::UpdateMtx() {
    SetAxes(&mMtx, mAxisX, mAxisY, mAxisZ);
    Transpose(&mInvMtx, &mMtx);
}

int RPSportsUtlModelRigid::GetContactState(const EGG::Vector3f& rNormal,
                                           EGG::Vector3f* pVel) {
    EGG::Plane3f plane(rNormal, EGG::Vector3f::zero);
    EGG::Vector3f slideVel = plane.project(AsVec(mVec1C));
    EGG::Vector3f arm = -rNormal * mParam.radius;
    EGG::Vector3f spin = fn_801C3250(mMtx, mVecE0);
    EGG::Vector3f spinVel = spin.cross(arm);
    EGG::Vector3f vel = slideVel + spinVel;

    if (pVel != NULL) {
        *pVel = vel;
    }

    f32 slideSpeed = slideVel.length();
    f32 spinSpeed = spinVel.length();
    if (slideSpeed <= mParam.unk14 && spinSpeed <= mParam.unk14) {
        return 0;
    }

    f32 speed = vel.length();
    if (slideSpeed > mParam.unk14 && spinSpeed > mParam.unk14 &&
        speed <= mParam.unk14) {
        return 2;
    }

    return 1;
}

void RPSportsUtlModelRigid::ApplyContact(const EGG::Vector3f& rPoint,
                                         const EGG::Vector3f& rVel,
                                         f32 linRate, f32 angRate,
                                         f32 friction) {
    EGG::Vector3f linVel;
    EGG::Vector3f angVel;
    CalcContact(&linVel, &angVel, rPoint, rVel, linRate, angRate, friction);
    AsVec(mVec1C) += linVel;
    mVecE0 += angVel;
}

void RPSportsUtlModelRigid::CalcContact(EGG::Vector3f* pLinVel,
                                        EGG::Vector3f* pAngVel,
                                        const EGG::Vector3f& rPoint,
                                        const EGG::Vector3f& rVel,
                                        f32 linRate, f32 angRate,
                                        f32 friction) {
    EGG::Vector3f arm = AsVec(mPos) - rPoint;
    arm.normalise();
    EGG::Vector3f normal = arm;
    arm *= mParam.radius;

    EGG::Vector3f dir = rVel;
    dir.normalise();
    bool zero = dir.squaredLength() <= lbl_804C1B88;
    if (zero) {
        return;
    }

    EGG::Vector3f normVel = normal * rVel.dot(normal);
    EGG::Vector3f dirVel = dir * normVel.dot(dir);
    dirVel += (normVel - dirVel) * friction;
    *pLinVel = (dirVel * linRate) / mParam.mass;

    EGG::Vector3f tanVel = rVel - normVel;
    tanVel *= angRate;
    UpdateMtx();
    EGG::Vector3f localVel = fn_801C3250(mInvMtx, tanVel);
    EGG::Vector3f localArm = fn_801C3250(mInvMtx, -arm);
    *pAngVel = localArm.cross(localVel) / mInertia;
}

EGG::Vector3f
RPSportsUtlModelRigid::GetSpinVelocity(const EGG::Vector3f& rOffset) {
    nw4r::math::MTX34 mtx;
    SetMtx12R(&mtx, EGG::Vector3f::zero.z, EGG::Vector3f::zero.y, EGG::Vector3f::zero.x, mAxisZ.z, mAxisZ.y, mAxisZ.x, mAxisY.z, mAxisY.y, mAxisY.x, mAxisX.z, mAxisX.y, mAxisX.x);
    EGG::Vector3f spin = fn_801C3250(mtx, mVecE0);
    return spin.cross(rOffset);
}

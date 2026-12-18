#include <Pack/RPGraphics.h>
#include <Pack/RPUtility/RPSportsUtlModelRigid.h>

#include <egg/math.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

// TODO: These constants belong to this translation unit. The functions at
// 0x801C4B7C-0x801C6464 (currently RPUtl_801C4B7C) use them too, so that code
// is part of this file and the two splits must be merged.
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
} // namespace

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

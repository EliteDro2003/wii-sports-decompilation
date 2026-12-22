#include <Pack/RPSports/RPGolScene/RPGolUtlMtx2.h>

void RPGolUtlMtx2::MakeFlipMtx(const nw4r::math::VEC3& rPos,
                               nw4r::math::MTX34* pMtx, f32 sin, f32 cos) {
    pMtx->_00 = -cos;
    pMtx->_11 = -sin;
    pMtx->_22 = cos;
    pMtx->_02 = 0.0f;
    pMtx->_01 = 0.0f;
    pMtx->_12 = 0.0f;
    pMtx->_10 = 0.0f;
    pMtx->_21 = 0.0f;
    pMtx->_20 = 0.0f;
    pMtx->_03 = rPos.x;
    pMtx->_13 = rPos.y;
    pMtx->_23 = rPos.z;
}

void RPGolUtlMtx2::Rotate(const nw4r::math::MTX34& rRot,
                          nw4r::math::MTX34* pMtx) {
    f32 x = pMtx->_03;
    f32 y = pMtx->_13;
    f32 z = pMtx->_23;
    nw4r::math::MTX34Mult(pMtx, &rRot, pMtx);
    pMtx->_03 = x;
    pMtx->_13 = y;
    pMtx->_23 = z;
}

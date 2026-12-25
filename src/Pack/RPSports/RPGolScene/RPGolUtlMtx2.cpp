#include <Pack/RPSports/RPGolScene/RPGolUtlMtx2.h>

/**
 * @brief Makes a matrix that puts a model upside down at a position
 * @details This is half a turn around the Z axis, with a scale.
 *
 * @param rPos Position
 * @param[out] pMtx Matrix
 * @param scaleY Scale of the height
 * @param scaleXZ Scale of the width and the depth
 */
void RPGolUtlMtx2::MakeFlipMtx(const nw4r::math::VEC3& rPos,
                               nw4r::math::MTX34* pMtx, f32 scaleY,
                               f32 scaleXZ) {
    pMtx->_00 = -scaleXZ;
    pMtx->_11 = -scaleY;
    pMtx->_22 = scaleXZ;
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

/**
 * @brief Applies a rotation to a matrix, but keeps its translation
 */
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

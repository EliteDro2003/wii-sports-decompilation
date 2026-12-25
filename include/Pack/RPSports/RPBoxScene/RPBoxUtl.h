#ifndef RP_SPORTS_BOX_UTL_H
#define RP_SPORTS_BOX_UTL_H
#include <Pack/types_pack.h>

#include <nw4r/math.h>

#include <math.h>

//! @addtogroup rp_box
//! @{

/**
 * @brief Side of a boxer: an arm, a hand or a leg
 * @details NOTE: Names are a guess, see RPBoxCtrlCpu::EHand. The type is not:
 * RPBoxArm::Calc matches only when the sides it compares are enums.
 */
enum RPBoxSide {
    RPBoxSide_Left,
    RPBoxSide_Right,

    RPBoxSide_Max
};

/**
 * @brief Strength of a hit, see RPBoxArm::GetHitStrength
 * @details RPBoxPunch::Hit sets it. Light to hard go by the damage. Blocked
 * hits and hits on a mitt or a ball have none.
 */
// MATCH: RPBoxCtrl::CalcRumble needs an enum
enum RPBoxHitStrength {
    RPBoxHitStrength_None,
    RPBoxHitStrength_Light,
    RPBoxHitStrength_Middle,
    RPBoxHitStrength_Hard,
    RPBoxHitStrength_Counter,
};

// NOTE: No official symbols exist for these functions. Every use was inlined.

/**
 * @brief Blends two values
 *
 * @param ratio Blend ratio
 * @param from Value at zero
 * @param to Value at one
 */
inline f32 RPBoxLerp(f32 ratio, f32 from, f32 to) {
    return from * (1.0f - ratio) + to * ratio;
}

/**
 * @brief Gets how far a value is between two others
 */
inline f32 RPBoxGetRatio(f32 value, f32 start, f32 end) {
    if (value <= start) {
        return 0.0f;
    }
    if (value >= end) {
        return 1.0f;
    }
    return (value - start) / (end - start);
}

/**
 * @brief Blends two positions
 *
 * @param[out] pOut Blended position
 * @param ratio Blend ratio
 * @param rFrom Position at zero
 * @param rTo Position at one
 */
inline void RPBoxVec3Lerp(nw4r::math::VEC3* pOut, f32 ratio,
                          const nw4r::math::VEC3& rFrom,
                          const nw4r::math::VEC3& rTo) {
    if (ratio == 0.0f) {
        *pOut = rFrom;
    } else if (ratio == 1.0f) {
        *pOut = rTo;
    } else {
        pOut->x = ratio * (rTo.x - rFrom.x) + rFrom.x;
        pOut->y = ratio * (rTo.y - rFrom.y) + rFrom.y;
        pOut->z = ratio * (rTo.z - rFrom.z) + rFrom.z;
    }
}

/**
 * @brief Moves a value towards a target
 *
 * @param[in,out] pValue Value
 * @param target Value to reach
 * @param step Most that the value can change
 */
inline void RPBoxApproach(f32* pValue, f32 target, f32 step) {
    f32 value = *pValue;
    f32 diff = target - value;

    if (nw4r::math::FAbs(diff) <= step) {
        *pValue = target;
    } else {
        *pValue = value + step * (diff > 0.0f ? 1.0f : -1.0f);
    }
}

/**
 * @brief Blends the rotation of two matrices
 *
 * @param[out] pOut Blended matrix, with the translation of pFrom
 * @param ratio Blend ratio
 * @param pFrom Matrix at zero
 * @param pTo Matrix at one
 */
inline void RPBoxMtxLerpRot(nw4r::math::MTX34* pOut, f32 ratio,
                            const nw4r::math::MTX34* pFrom,
                            const nw4r::math::MTX34* pTo) {
    nw4r::math::VEC3 trans(pFrom->_03, pFrom->_13, pFrom->_23);
    nw4r::math::QUAT quat;
    nw4r::math::QUAT quatFrom;
    nw4r::math::QUAT quatTo;

    C_QUATMtx(quatFrom, *pFrom);
    C_QUATMtx(quatTo, *pTo);
    C_QUATSlerp(quatFrom, quatTo, quat, ratio);
    PSMTXQuat(*pOut, quat);

    pOut->_03 = trans.x;
    pOut->_13 = trans.y;
    pOut->_23 = trans.z;
}

/**
 * @brief Blends two matrices without scaling
 *
 * @param[out] pOut Blended matrix
 * @param ratio Blend ratio
 * @param pFrom Matrix at zero
 * @param pTo Matrix at one
 */
inline void RPBoxMtxLerp(nw4r::math::MTX34* pOut, f32 ratio,
                         const nw4r::math::MTX34* pFrom,
                         const nw4r::math::MTX34* pTo) {
    nw4r::math::VEC3 trans((1.0f - ratio) * pFrom->_03 + ratio * pTo->_03,
                           (1.0f - ratio) * pFrom->_13 + ratio * pTo->_13,
                           (1.0f - ratio) * pFrom->_23 + ratio * pTo->_23);
    nw4r::math::QUAT quat;
    nw4r::math::QUAT quatFrom;
    nw4r::math::QUAT quatTo;

    C_QUATMtx(quatFrom, *pFrom);
    C_QUATMtx(quatTo, *pTo);
    C_QUATSlerp(quatFrom, quatTo, quat, ratio);
    PSMTXQuat(*pOut, quat);

    pOut->_03 = trans.x;
    pOut->_13 = trans.y;
    pOut->_23 = trans.z;
}

/**
 * @brief Gets the axes of a matrix
 *
 * @param pMtx Matrix
 * @param[out] pX X-axis (optional)
 * @param[out] pY Y-axis (optional)
 * @param[out] pZ Z-axis (optional)
 */
inline void RPBoxMtxGetAxes(const nw4r::math::MTX34* pMtx,
                            nw4r::math::VEC3* pX, nw4r::math::VEC3* pY,
                            nw4r::math::VEC3* pZ) {
    if (pX != NULL) {
        pX->x = pMtx->_00;
        pX->y = pMtx->_10;
        pX->z = pMtx->_20;
    }
    if (pY != NULL) {
        pY->x = pMtx->_01;
        pY->y = pMtx->_11;
        pY->z = pMtx->_21;
    }
    if (pZ != NULL) {
        pZ->x = pMtx->_02;
        pZ->y = pMtx->_12;
        pZ->z = pMtx->_22;
    }
}

/**
 * @brief Sets the axes of a matrix
 *
 * @param[out] pMtx Matrix
 * @param pX X-axis (optional)
 * @param pY Y-axis (optional)
 * @param pZ Z-axis (optional)
 */
inline void RPBoxMtxSetAxes(nw4r::math::MTX34* pMtx,
                            const nw4r::math::VEC3* pX,
                            const nw4r::math::VEC3* pY,
                            const nw4r::math::VEC3* pZ) {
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
}

/**
 * @brief Keeps a turn, in units of half a circle, between -1 and 1
 */
inline f32 RPBoxWrapTurn(f32 turn) {
    while (turn > 1.0f) {
        turn -= 2.0f;
    }
    while (turn < -1.0f) {
        turn += 2.0f;
    }
    return turn;
}

// In the unit of RPBoxSpring
void RPBoxMtxLimit(nw4r::math::MTX34* pMtx, const nw4r::math::MTX34* pBase,
                   f32 maxTilt, f32 maxTwist);

//! @}

#endif

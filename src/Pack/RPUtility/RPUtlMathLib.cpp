#include <Pack/types_pack.h>

#include <egg/math.h>

#include <nw4r/math.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

/**
 * @brief Bends a ratio with a curve that goes from 0 to 1
 *
 * @param type 0: no curve, 1: sine (fast at first), 2: square (slow at first),
 * 3: square root (fast at first), 4: cosine (slow at both ends)
 * @param t Ratio, limited to 0 to 1
 * @return 0 for any other type
 */
extern "C" f32 RPUtlMathLibEase(int type, f32 t) {
    if (t < 0.0f) {
        t = 0.0f;
    }
    if (t > 1.0f) {
        t = 1.0f;
    }

    switch (type) {
    case 0:
        return t;
    case 1:
        return EGG::Math<f32>::sin(0.5f * (t * EGG::Math<f32>::pi()));
    case 2:
        return t * t;
    case 3:
        return EGG::Math<f32>::sqrt(t);
    case 4:
        return 0.5f * (1.0f - EGG::Math<f32>::cos(t * EGG::Math<f32>::pi()));
    }

    return 0.0f;
}

/**
 * @brief Two vectors, the same layout as RPSportsUtlModelRigidVecPair
 */
struct RPUtlMathLibVecPair {
    EGG::Vector3f mMin; // at 0x0
    EGG::Vector3f mMax; // at 0xC
};

/**
 * @brief Adds both ends of a range, see RPSportsUtlModelRigidVecPair
 */
extern "C" EGG::Vector3f RPUtlMathLibAddPair(const RPUtlMathLibVecPair* pPair) {
    return pPair->mMin + pPair->mMax;
}

/**
 * @brief Turns a vector by a matrix, without its translation
 */
extern "C" void RPUtlMathLibRotate(nw4r::math::VEC3* pOut,
                                   const nw4r::math::MTX34* pMtx,
                                   const nw4r::math::VEC3* pVec) {
    f32 x = pMtx->_00 * pVec->x + pMtx->_01 * pVec->y + pMtx->_02 * pVec->z;
    f32 y = pMtx->_10 * pVec->x + pMtx->_11 * pVec->y + pMtx->_12 * pVec->z;
    f32 z = pMtx->_20 * pVec->x + pMtx->_21 * pVec->y + pMtx->_22 * pVec->z;
    pOut->x = x;
    pOut->y = y;
    pOut->z = z;
}

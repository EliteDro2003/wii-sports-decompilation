#include <Pack/types_pack.h>

#include <egg/math.h>

#include <nw4r/math.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.
// The helpers below have unknown owners, so they keep their address names.

extern "C" f32 fn_801C32BC(int type, f32 t) {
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

// An unknown pair of points.
struct RPUtlLytPointPair {
    EGG::Vector3f mFirst;  // at 0x0
    EGG::Vector3f mSecond; // at 0xC
};

extern "C" EGG::Vector3f fn_801C32B4(const RPUtlLytPointPair* pPair) {
    return pPair->mFirst + pPair->mSecond;
}

extern "C" void fn_801C3250(nw4r::math::VEC3* pOut,
                            const nw4r::math::MTX34* pMtx,
                            const nw4r::math::VEC3* pVec) {
    f32 x = pMtx->_00 * pVec->x + pMtx->_01 * pVec->y + pMtx->_02 * pVec->z;
    f32 y = pMtx->_10 * pVec->x + pMtx->_11 * pVec->y + pMtx->_12 * pVec->z;
    f32 z = pMtx->_20 * pVec->x + pMtx->_21 * pVec->y + pMtx->_22 * pVec->z;
    pOut->x = x;
    pOut->y = y;
    pOut->z = z;
}

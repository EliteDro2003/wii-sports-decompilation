#define RP_UTILITY_VEC_NO_INLINE_DTOR
#include <Pack/RPUtility.h>
#include <Pack/RPUtility/RPUtlMath.h>
#include <Pack/RPUtility/RPUtlVec.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

void RPUtlMath::Identity(nw4r::math::MTX34* pOut) {
    PSMTXIdentity(*pOut);
}

void RPUtlMath::FromQuat(nw4r::math::MTX34* pOut,
                         const nw4r::math::QUAT& rQuat) {
    PSMTXQuat(*pOut, rQuat);
}

void RPUtlMath::RotXYZRad(nw4r::math::MTX34* pOut, f32 rx, f32 ry, f32 rz) {
    nw4r::math::MTX34RotXYZRad(pOut, rx, ry, rz);
}

void RPUtlMath::RotAxisRad(nw4r::math::MTX34* pOut,
                           const nw4r::math::VEC3* pAxis, f32 rad) {
    nw4r::math::MTX34RotAxisRad(pOut, pAxis, rad);
}

bool RPUtlMath::Inverse(nw4r::math::MTX34* pOut,
                        const nw4r::math::MTX34& rMtx) {
    return PSMTXInverse(rMtx, *pOut);
}

RPUtlVec3::~RPUtlVec3() {}

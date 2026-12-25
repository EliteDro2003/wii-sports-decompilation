#include <Pack/RPSports/RPBoxScene/RPBoxMtxComplementer.h>
#include <Pack/RPSports/RPBoxScene/RPBoxUtl.h>
#include <Pack/RPUtility/RPUtlDohMath.h>

/**
 * @brief Blends two matrices, or copies one when the ratio is out of range
 */
inline void BlendMtx(nw4r::math::MTX34* pOut, f32 ratio,
                     const nw4r::math::MTX34* pFrom,
                     const nw4r::math::MTX34* pTo) {
    if (ratio <= 0.0f) {
        PSMTXCopy(*pFrom, *pOut);
    } else if (ratio >= 1.0f) {
        PSMTXCopy(*pTo, *pOut);
    } else {
        RPBoxMtxLerp(pOut, ratio, pFrom, pTo);
    }
}

/**
 * @brief Blends mFrom and mTo with the ratio into mMtx
 */
void RPBoxMtxComplementer::Calc() {
    switch (mMode) {
    case EMode_Lerp: {
        BlendMtx(&mMtx, mRatio, &mFrom, &mTo);
        break;
    }

    case EMode_KeepY: {
        BlendMtx(&mMtx, mRatio, &mFrom, &mTo);

        nw4r::math::VEC3 axis;
        axis.x = mFrom._01;
        axis.y = mFrom._11;
        axis.z = mFrom._21;

        mMtx._01 = axis.x;
        mMtx._11 = axis.y;
        mMtx._21 = axis.z;

        RPUtlDohMath::MTX34Normalize(&mMtx, &mMtx, RPUtlDohMath::AxisOrder_YZ);
        break;
    }
    }
}

/**
 * @brief Sets all matrices to the identity and the ratio to 0
 */
void RPBoxMtxComplementer::Reset() {
    PSMTXIdentity(mMtx);
    PSMTXIdentity(mTo);
    PSMTXIdentity(mFrom);
    mMode = EMode_Lerp;
    mRatio = 0.0f;
}

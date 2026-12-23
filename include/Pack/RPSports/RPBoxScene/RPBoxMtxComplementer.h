#ifndef RP_SPORTS_BOX_MTX_COMPLEMENTER_H
#define RP_SPORTS_BOX_MTX_COMPLEMENTER_H
#include <Pack/types_pack.h>

#include <nw4r/math.h>

//! @addtogroup rp_box
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Blend between two matrices
 */
class RPBoxMtxComplementer {
public:
    enum EMode {
        EMode_Lerp, //!< Blend only
        EMode_KeepY //!< Blend, then take over the Y-axis of the start
    };

public:
    /**
     * @brief Clears the matrices and the ratio
     */
    void Reset();

    /**
     * @brief Blends the matrices with the current ratio
     */
    void Calc();

    /**
     * @brief Blends without keeping an axis
     */
    void SetLerp(f32 ratio) {
        mMode = EMode_Lerp;
        mRatio = ratio;
    }

public:
    EMode mMode;             // at 0x0
    nw4r::math::MTX34 mTo;   // at 0x4, matrix at one
    nw4r::math::MTX34 mFrom; // at 0x34, matrix at zero
    f32 mRatio;              // at 0x64
    nw4r::math::MTX34 mMtx;  // at 0x68, blended matrix

public:
    virtual ~RPBoxMtxComplementer() {} // at 0x8
};

//! @}

#endif

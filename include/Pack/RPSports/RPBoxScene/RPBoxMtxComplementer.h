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
 * @details RPBoxBoxer, RPBoxLeg and RPBoxPosture use it for parts of the body.
 * The user sets mFrom, mTo and the ratio, then calls Calc and reads mMtx.
 */
class RPBoxMtxComplementer {
public:
    enum EMode {
        EMode_Lerp, //!< Blend only
        EMode_KeepY //!< Blend, then take the Y axis of mFrom. Never set.
    };

public:
    void Reset();
    void Calc();

    /**
     * @brief Sets the ratio for Calc, which then keeps no axis
     */
    void SetLerp(f32 ratio) {
        mMode = EMode_Lerp;
        mRatio = ratio;
    }

public:
    EMode mMode;             // at 0x0
    nw4r::math::MTX34 mTo;   // at 0x4, matrix at ratio 1
    nw4r::math::MTX34 mFrom; // at 0x34, matrix at ratio 0
    f32 mRatio;              // at 0x64, 0 to 1
    nw4r::math::MTX34 mMtx;  // at 0x68, blended matrix

public:
    virtual ~RPBoxMtxComplementer() {} // at 0x8
};

//! @}

#endif

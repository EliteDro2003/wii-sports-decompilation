#ifndef RP_SPORTS_BOX_MTX_BLEND_H
#define RP_SPORTS_BOX_MTX_BLEND_H
#include <Pack/types_pack.h>

//! @addtogroup rp_box
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Ratio that moves between 0 and 1, base of the matrix blends
 * @details The derived classes in RPBoxMtxBlendParts.h turn the ratio into a
 * matrix.
 */
class RPBoxMtxBlend {
public:
    /**
     * @brief What to do when the ratio leaves the range
     */
    enum EMode {
        EMode_Clamp, //!< Stop at 0 and 1
        EMode_Loop,  //!< Start again at the other end
    };

protected:
    EMode mMode; // at 0x0
    f32 mRatio;  // at 0x4

public:
    RPBoxMtxBlend(EMode mode);
    virtual ~RPBoxMtxBlend() {} // at 0x8

    virtual void LoadResource(); // at 0xC
    virtual void Reset();        // at 0x10
    virtual void Calc(f32 step); // at 0x14

    f32 GetRatio() const {
        return mRatio;
    }
};

//! @}

#endif

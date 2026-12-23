#ifndef RP_SPORTS_BOX_MTX_BLEND_H
#define RP_SPORTS_BOX_MTX_BLEND_H
#include <Pack/types_pack.h>

//! @addtogroup rp_box
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Ratio that moves between zero and one, base of the matrix blends
 */
class RPBoxMtxBlend {
public:
    /**
     * @brief What to do outside zero to one
     */
    enum EMode {
        EMode_Clamp,
        EMode_Loop,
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

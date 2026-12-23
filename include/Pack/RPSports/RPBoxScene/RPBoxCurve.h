#ifndef RP_SPORTS_BOX_CURVE_H
#define RP_SPORTS_BOX_CURVE_H
#include <Pack/types_pack.h>

//! @addtogroup rp_box
//! @{

// NOTE: No official symbols exist for this class. Every name is a guess. The
// Boxing units with a static initializer build tables of these. The virtual
// table and destructor are in the unit of RPBoxBoxer.

/**
 * @brief Cubic curve between two keys
 */
class RPBoxCurve {
public:
    /**
     * @brief Point that the curve goes through
     */
    struct Key {
        f32 frame; // at 0x0
        f32 value; // at 0x4
        f32 slope; // at 0x8
    };

private:
    Key mStart; // at 0x0
    Key mEnd;   // at 0xC

public:
    RPBoxCurve(f32 startFrame, f32 startValue, f32 startSlope, f32 endFrame,
               f32 endValue, f32 endSlope) {
        mStart.frame = startFrame;
        mStart.value = startValue;
        mStart.slope = startSlope;
        mEnd.frame = endFrame;
        mEnd.value = endValue;
        mEnd.slope = endSlope;
    }

    virtual ~RPBoxCurve() {} // at 0x8

    /**
     * @brief Gets the value at a frame
     * @details NOTE: The arithmetic is right, but no form found so far gives
     * the original instruction order where this is inlined. About 35 were
     * tried: with and without locals for the squares, the difference of the
     * values and the keys, static forms with four parameter orders, and
     * operands swapped in each product.
     */
    f32 Get(f32 frame) const {
        f32 diff = frame - mStart.frame;
        f32 t = diff / (mEnd.frame - mStart.frame);
        f32 a = t * t - t;

        return ((t + t) * a - t * t) * (mStart.value - mEnd.value) +
               mStart.value -
               diff * (t * mStart.slope -
                       (mEnd.slope * a + (mStart.slope * a + mStart.slope)));
    }
};

//! @}

#endif

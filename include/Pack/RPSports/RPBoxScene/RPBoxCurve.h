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
     * @brief Gets the value of a curve at a frame
     * @details NOTE: The arithmetic is right, but no form found so far gives
     * the original instruction order where this is inlined. About 35 were
     * tried: with and without locals for the squares, the difference of the
     * values and the keys, reading the members directly, four parameter
     * orders, and operands swapped in each product. A generated search over
     * several thousand more (operand order, which terms are locals, and their
     * order) found forms with the right instruction and load order in a small
     * test, but never the right registers, and none matched a real caller.
     */
    static f32 Calc(f32 frame, f32 startFrame, f32 startValue, f32 startSlope,
                    f32 endFrame, f32 endValue, f32 endSlope) {
        f32 diff = frame - startFrame;
        f32 t = diff / (endFrame - startFrame);
        f32 t2 = t * t;
        f32 a = t2 - t;

        return ((t + t) * a - t2) * (startValue - endValue) + startValue -
               diff * (t * startSlope -
                       (endSlope * a + (startSlope * a + startSlope)));
    }

    /**
     * @brief Gets the value at a frame
     */
    f32 Get(f32 frame) const {
        return Calc(frame, mStart.frame, mStart.value, mStart.slope,
                    mEnd.frame, mEnd.value, mEnd.slope);
    }
};

//! @}

#endif

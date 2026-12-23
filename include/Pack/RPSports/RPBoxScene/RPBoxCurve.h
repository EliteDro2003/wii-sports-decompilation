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
     * @details NOTE: The same formula as Get, which does not call this: the
     * registers of its callers only match when it reads the keys itself.
     */
    static f32 Calc(f32 frame, f32 endFrame, f32 endSlope, f32 startSlope,
                    f32 endValue, f32 startFrame, f32 startValue) {
        f32 diff, range, t, t2, a, base, sum;
        diff = frame - startFrame;
        range = endFrame - startFrame;
        t = diff / range;
        t2 = t * t;
        sum = t + t;
        a = t2 - t;
        range = startValue - endValue;
        base = sum * a - t2;
        sum = startSlope * a + startSlope;
        base = base * range + startValue;
        sum = endSlope * a + sum;
        sum = t * startSlope - sum;
        sum = base - diff * sum;
        return sum;
    }

    /**
     * @brief Gets the value at a frame
     * @details NOTE: The declaration order and the two reused locals (range and
     * sum) pick the registers where this is inlined.
     */
    f32 Get(f32 frame) const {
        f32 diff, range, t, t2, a, base, sum;
        diff = frame - mStart.frame;
        range = mEnd.frame - mStart.frame;
        t = diff / range;
        t2 = t * t;
        sum = t + t;
        a = t2 - t;
        range = mStart.value - mEnd.value;
        base = sum * a - t2;
        sum = mStart.slope * a + mStart.slope;
        base = base * range + mStart.value;
        sum = mEnd.slope * a + sum;
        sum = t * mStart.slope - sum;
        sum = base - diff * sum;
        return sum;
    }
};

//! @}

#endif

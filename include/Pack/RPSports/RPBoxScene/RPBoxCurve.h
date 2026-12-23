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
     * @details NOTE: The order of the parameters and of the declarations picks
     * the registers where this is inlined. The order of the assignments picks
     * the order of the instructions.
     */
    static f32 Calc(f32 frame, f32 endSlope, f32 endFrame, f32 startSlope,
                    f32 startFrame, f32 endValue, f32 startValue) {
        f32 result, base, rate, sum, delta, diff, t, t2, a, twice, span, blend,
            slope;

        diff = frame - startFrame;
        span = endFrame - startFrame;
        t = diff / span;
        t2 = t * t;
        twice = t + t;
        a = t2 - t;
        delta = startValue - endValue;
        sum = startSlope * a + startSlope;
        blend = twice * a - t2;
        rate = endSlope * a + sum;
        base = blend * delta + startValue;
        slope = t * startSlope - rate;
        result = base - diff * slope;

        return result;
    }

    /**
     * @brief Gets the value at a frame
     */
    f32 Get(f32 frame) const {
        return Calc(frame, mEnd.slope, mEnd.frame, mStart.slope, mStart.frame,
                    mEnd.value, mStart.value);
    }
};

//! @}

#endif

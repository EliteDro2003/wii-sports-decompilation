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
     * the order of the instructions. Get does not call this: the registers of
     * its callers only match when it reads the keys itself.
     */
    static f32 Calc(f32 frame, f32 endFrame, f32 endSlope, f32 startSlope,
                    f32 endValue, f32 startFrame, f32 startValue) {
        f32 base, rate, sum, delta, result, diff, span, t, t2, a, twice, blend,
            slope;
        diff = frame - startFrame;
        delta = startValue - endValue;
        span = endFrame - startFrame;
        t = diff / span;
        t2 = t * t;
        twice = t + t;
        a = t2 - t;
        sum = startSlope * a + startSlope;
        blend = twice * a - t2;
        rate = endSlope * a + sum;
        slope = t * startSlope - rate;
        base = blend * delta + startValue;
        result = base - diff * slope;
        return result;
    }

    /**
     * @brief Gets the value at a frame
     */
    f32 Get(f32 frame) const {
        f32 base, rate, sum, delta, result, diff, t, t2, a, twice, blend, slope;
        diff = frame - mStart.frame;
        t = diff / (mEnd.frame - mStart.frame);
        t2 = t * t;
        twice = t + t;
        a = t2 - t;
        delta = mStart.value - mEnd.value;
        sum = mStart.slope * a + mStart.slope;
        blend = twice * a - t2;
        rate = mEnd.slope * a + sum;
        slope = t * mStart.slope - rate;
        base = blend * delta + mStart.value;
        result = base - diff * slope;
        return result;
    }

    /**
     * @brief Gets the value at a frame
     * @details NOTE: The same as Get, with a local for the length of the
     * curve. RPBoxPosture only matches with the local, and RPBoxPunch only
     * without it, so there are two functions here. The original may have had
     * one that fits both. The name is a guess.
     */
    f32 GetValue(f32 frame) const {
        f32 base, rate, sum, delta, result, diff, span, t, t2, a, twice, blend,
            slope;
        diff = frame - mStart.frame;
        span = mEnd.frame - mStart.frame;
        t = diff / span;
        t2 = t * t;
        twice = t + t;
        a = t2 - t;
        delta = mStart.value - mEnd.value;
        sum = mStart.slope * a + mStart.slope;
        blend = twice * a - t2;
        rate = mEnd.slope * a + sum;
        slope = t * mStart.slope - rate;
        base = blend * delta + mStart.value;
        result = base - diff * slope;
        return result;
    }
};

//! @}

#endif

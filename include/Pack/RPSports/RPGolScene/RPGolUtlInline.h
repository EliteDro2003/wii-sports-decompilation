#ifndef RP_SPORTS_GOL_UTL_INLINE_H
#define RP_SPORTS_GOL_UTL_INLINE_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolMathTrig.h>

//! @addtogroup rp_gol
//! @{

// NOTE: These helpers have no symbols, because they are inlined everywhere. The
// original code shows them as one repeated instruction pattern. The class name
// and all function names are guesses.

/**
 * @brief Range helpers of golf
 */
class RPGolUtlInline {
public:
    /**
     * @brief Limits a value to a range
     */
    static f32 Clamp(f32 x, f32 min, f32 max) {
        if (x < min) {
            x = min;
        } else if (x > max) {
            x = max;
        }

        return x;
    }

    /**
     * @brief Maps a value from one range to another, without a limit
     */
    static f32 Map(f32 x, f32 inMin, f32 inMax, f32 outMin, f32 outMax) {
        // NOTE: The in-place subtraction matters for the constants
        f32 range = inMax;
        range -= inMin;
        if (range == 0.0f) {
            return outMin;
        }

        return outMin + (outMax - outMin) * (x - inMin) / range;
    }

    /**
     * @brief Maps a value from one range to another along a bias curve
     *
     * @param bias Shape of the curve
     */
    static f32 MapBias(f32 bias, f32 x, f32 inMin, f32 inMax, f32 outMin,
                       f32 outMax) {
        return outMin + (outMax - outMin) *
                            RPGolMathTrig::fn_802A3CF4(
                                bias, (x - inMin) / (inMax - inMin));
    }

    /**
     * @brief Maps a value from one range to another along the inverse bias curve
     *
     * @param bias Shape of the curve
     */
    static f32 MapBiasInv(f32 bias, f32 x, f32 inMin, f32 inMax, f32 outMin,
                          f32 outMax) {
        return outMin + (outMax - outMin) *
                            RPGolMathTrig::fn_802A3BF4(
                                bias, (x - inMin) / (inMax - inMin));
    }
};

//! @}

#endif

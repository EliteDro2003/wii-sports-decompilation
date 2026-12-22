#ifndef RP_SPORTS_GOL_MATH_TRIG_H
#define RP_SPORTS_GOL_MATH_TRIG_H
#include <Pack/types_pack.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Angle and bias curve helpers of golf
 */
class RPGolMathTrig {
public:
    /**
     * @brief Gets the arc cosine, in radians
     */
    static f32 Acos(f32 x);

    // NOTE: These two are bias curves. Each undoes the other.
    static f32 fn_802A3BF4(f32 a, f32 b);
    static f32 fn_802A3CF4(f32 a, f32 b);
};

//! @}

#endif

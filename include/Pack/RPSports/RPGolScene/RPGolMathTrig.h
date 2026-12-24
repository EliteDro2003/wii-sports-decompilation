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
    static f32 Acos(f32 x);

    /**
     * @name Bias curves
     * @details Each undoes the other, apart from the special cases at the ends.
     */
    /**@{*/
    static f32 InvBias(f32 bias, f32 x);
    static f32 Bias(f32 bias, f32 x);
    /**@}*/
};

//! @}

#endif

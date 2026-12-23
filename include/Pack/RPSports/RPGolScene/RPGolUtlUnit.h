#ifndef RP_SPORTS_GOL_UTL_UNIT_H
#define RP_SPORTS_GOL_UTL_UNIT_H
#include <Pack/types_pack.h>

//! @addtogroup rp_gol
//! @{

// NOTE: This helper has no symbol, because it is inlined everywhere. The
// original code shows it as constants that are set at startup. All names are
// guesses.

/**
 * @brief Unit conversions of golf
 */
class RPGolUtlUnit {
public:
    /**
     * @brief Converts yards to the units of the course (ten per meter)
     */
    static f32 FromYard(f32 yard) {
        return 9.144f * yard;
    }
};

//! @}

#endif

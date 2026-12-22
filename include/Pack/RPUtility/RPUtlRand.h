#ifndef RP_UTILITY_RAND_H
#define RP_UTILITY_RAND_H
#include <Pack/types_pack.h>

//! @addtogroup rp_utility
//! @{

// NOTE: No official symbols exist for this class. Names are guesses.

/**
 * @brief Small random number state that the Tennis scene updates inline
 */
class RPUtlRand {
public:
    /**
     * @brief Advances the linear congruential generator
     */
    static u32 NextLcg() {
        sLcgState = sLcgState * 0x41C64E6D + 12345;
        return sLcgState;
    }

    /**
     * @brief Advances the linear feedback shift register
     */
    static u32 NextLfsr() {
        if (sLfsrState & 1) {
            sLfsrState = (sLfsrState ^ 0x11020) >> 1;
        } else {
            sLfsrState >>= 1;
        }

        return sLfsrState;
    }

    /**
     * @brief Random 31-bit integer
     */
    static int Rand() {
        u32 lcg = NextLcg();

        u32 lfsr = sLfsrState;
        if (lfsr & 1) {
            lfsr ^= 0x11020;
        }
        sLfsrState = lfsr >> 1;

        return (lcg ^ sLfsrState) >> 1;
    }

    /**
     * @brief Random float in [0, 1]
     */
    static f32 RandF() {
        return (Rand() & 0x7FFF) / 32767.0f;
    }

    /**
     * @brief Random float in about [-1, 1]
     */
    static f32 RandSF() {
        return ((Rand() & 0x7FFF) - 0x4000) / 16383.0f;
    }

    static u32 sLcgState;
    static u32 sLfsrState;
};

//! @}

#endif

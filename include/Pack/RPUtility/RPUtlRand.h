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
        u32 state = sLfsrState;
        if (state & 1) {
            state ^= 0x11020;
        }

        state >>= 1;
        sLfsrState = state;
        return state;
    }

    /**
     * @brief Random integer in [0, 0x7FFF]
     */
    static int Rand() {
        u32 lcg = NextLcg();
        u32 lfsr = NextLfsr();
        return ((lcg ^ lfsr) >> 1) & 0x7FFF;
    }

    /**
     * @brief Random float in [0, 1]
     */
    static f32 RandF() {
        return Rand() / 32767.0f;
    }
    /**
     * @brief Random float in about [-1, 1]
     */
    static f32 RandSignedF() {
        return (Rand() - 0x4000) / 16383.0f;
    }
    /**
     * @brief Random boolean
     */
    static BOOL RandB() {
        return Rand() & 1;
    }

    static u32 sLcgState;
    static u32 sLfsrState;
};

//! @}

#endif

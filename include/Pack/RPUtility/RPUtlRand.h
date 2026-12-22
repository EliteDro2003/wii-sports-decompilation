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
            sLfsrState ^= 0x11020;
        }

        sLfsrState >>= 1;
        return sLfsrState;
    }

    /**
     * @brief Gets a random number from both generators (0-32767)
     */
    static int GetInt() {
        NextLcg();
        NextLfsr();
        return ((sLcgState ^ sLfsrState) >> 1) & 0x7FFF;
    }

    /**
     * @brief Gets a random number from 0 to 1
     */
    static f32 GetFloat() {
        return GetInt() / 32767.0f;
    }

    static u32 sLcgState;
    static u32 sLfsrState;
};

//! @}

#endif

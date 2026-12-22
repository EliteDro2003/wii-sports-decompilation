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
     * @brief Random integer in [0, 0x7FFFFFFF]
     */
    static int Next() {
        NextLcg();
        NextLfsr();
        return (sLcgState ^ sLfsrState) >> 1;
    }

    /**
     * @brief Random integer in [0, 0x7FFF]
     */
    static int Rand() {
        NextLcg();
        NextLfsr();
        return ((sLcgState ^ sLfsrState) >> 1) & 0x7FFF;
    }

    /**
     * @brief Random integer in [0, num)
     */
    static int Rand(int num) {
        NextLcg();
        NextLfsr();
        return static_cast<int>((sLcgState ^ sLfsrState) >> 1) % num;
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

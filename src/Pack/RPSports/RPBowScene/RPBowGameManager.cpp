#include <Pack/RPSports/RPBowScene/bowling.h>

// TODO: Only a few small functions are decompiled.

// A bit set that stores 30 flags per word
struct RPBowFlagSet {
    u32 words[4]; // at 0x0
    int count;    // at 0x10
};

extern "C" {

void fn_8032EFF8() {}

/**
 * @brief Counts the set flags
 */
int fn_8032E4B4(const RPBowFlagSet* pSet) {
    int num = 0;
    for (int i = 0; i < pSet->count; i++) {
        if (pSet->words[i / 30] & (1 << (i % 30))) {
            num++;
        }
    }

    return num;
}

/**
 * @brief Counts the clear flags
 */
int fn_8032E43C(const RPBowFlagSet* pSet) {
    return pSet->count - fn_8032E4B4(pSet);
}

} // extern "C"

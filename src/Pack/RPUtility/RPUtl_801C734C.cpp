#include <Pack/types_pack.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.
// Boxing uses this as a smoothed value that also counts how many frames in a
// row it stayed close to its target.

struct SmoothValue {
    f32 value; // at 0x0
    u16 count; // at 0x4
};

extern "C" void fn_801C739C(SmoothValue* pSmooth) {
    pSmooth->count = 0;
    pSmooth->value = 0.0f;
}

extern "C" void fn_801C734C(SmoothValue* pSmooth, const f32* pTarget,
                            f32 threshold, f32 nearRate, f32 farRate) {
    f32 diff = *pTarget - pSmooth->value;
    f32 scale = 1.0f;

    if (__fabs(diff) < threshold) {
        pSmooth->count++;
        pSmooth->value = pSmooth->value + diff * (nearRate * scale);
    } else {
        pSmooth->count = 0;
        pSmooth->value = pSmooth->value + diff * (farRate * scale);
    }
}

// Not in the final game (stripped by the linker), but needed to order the
// float constants. The name and body are guesses.
extern "C" void SmoothValue_Init(SmoothValue* pSmooth) {
    pSmooth->count = 0;
    pSmooth->value = 0.0f;
}

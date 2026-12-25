#include <Pack/types_pack.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

/**
 * @brief Members of RPUtlStableValue, see there
 */
struct SmoothValue {
    f32 value; // at 0x0
    u16 count; // at 0x4
};

/**
 * @brief Sets the value and the frame count to 0
 */
extern "C" void RPUtlStableValueReset(SmoothValue* pSmooth) {
    pSmooth->count = 0;
    pSmooth->value = 0.0f;
}

/**
 * @brief Moves the value toward a target for one frame
 *
 * @param pSmooth Value
 * @param pTarget Target
 * @param threshold Distance below which the value is close
 * @param nearRate Part of the distance to move when it is close
 * @param farRate Part of the distance to move otherwise
 */
extern "C" void RPUtlStableValueCalc(SmoothValue* pSmooth, const f32* pTarget,
                                     f32 threshold, f32 nearRate,
                                     f32 farRate) {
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

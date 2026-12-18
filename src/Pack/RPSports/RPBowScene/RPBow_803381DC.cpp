#include <Pack/RPSports/RPBowScene/bowling.h>

// NOTE: No official symbols exist for this unit. Names are guesses.
// TODO: Only the small functions are decompiled.

ThrowPosState_A::ThrowPosState_A() {}

struct RPBowBoundsPair;
extern "C" void fn_8032889C(RPBowBoundsPair* pBounds,
                            const nw4r::math::VEC3* pPoint);

struct RPBowHeightSource {
    u8 _00[0x70];
    f32 height; // at 0x70
};

extern "C" {

/**
 * @brief Grows the outer box to include a height
 */
void fn_80338724(void* /* pThis */, RPBowBoundsPair* pBounds,
                 RPBowHeightSource* pSource) {
    nw4r::math::VEC3 point(0.0f, pSource->height, 0.0f);
    fn_8032889C(pBounds, &point);
}

void fn_80338720() {}

void fn_8033871C() {}

} // extern "C"

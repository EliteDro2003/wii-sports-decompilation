#include <Pack/RPSports/RPBowScene/bowling.h>

// NOTE: No official symbols exist for this unit. Names are guesses.
// TODO: Only the small functions are decompiled.

ThrowPosState_A::ThrowPosState_A() {}

/**
 * @brief Runs fn_8033C3B0, passing 0 instead of f1 when the value from
 * unkPtr_0x18 is outside a limit taken from r5
 */
void LaneContext::fn_803394C0(PinPhysicsBody* r4, UnknownLaneContextStruct5* r5,
                              ThrowContext* r6, void* r7, void* r8, void* r9,
                              float f1) {
    f32 limit = 0.5f * r5->field_0x14 - (r5->field_0x8C - r5->field_0x90) -
                1.8f - r5->field_0x110;

    if (*unkPtr_0x18->vfunc_0x34() < -limit ||
        *unkPtr_0x18->vfunc_0x34() > limit) {
        fn_8033C3B0(r4, r5, r6, r7, r8, r9, 0.0f);
    } else {
        fn_8033C3B0(r4, r5, r6, r7, r8, r9, f1);
    }
}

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

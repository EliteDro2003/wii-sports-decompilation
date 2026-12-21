#include <Pack/RPSports/RPBowScene/RPBowDebugRecord.h>
#include <Pack/RPSports/RPBowScene/RPBowLane.h>
#include <Pack/RPSports/RPBowScene/RPBowLaneNagitaoshi.h>
#include <Pack/RPSports/RPBowScene/RPBowPhysics.h>

// NOTE: No official symbols exist for this unit. Names are guesses.
// TODO: Only the small functions are decompiled.

ThrowPosState_A::ThrowPosState_A() {}

/**
 * @brief Runs fn_8033C3B0, passing 0 instead of f1 when the value from
 * unkPtr_0x18 is outside a limit taken from r5
 */
void RPBowLane::fn_803394C0(PinPhysicsBody* r4, UnknownLaneContextStruct5* r5,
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


// NOTE: No official symbols exist for this unit. Its functions are virtuals
// of a lane context class whose vtable (lbl_803CA770) lives in
// RPBow_80313028. Names are guesses.
// TODO: fn_8033A564 and fn_8033AC68 (pin physics, about 0x1000 bytes
// together) and the destructor fn_8033B5D8 are not decompiled.

extern "C" u8 lbl_804BCE80[0x2D0];
extern "C" void fn_803256C4(void* pLane, void* pWork);

struct LaneBallPair {
    u8 _00[0x20DC];
    u8* pBallA;   // at 0x20DC
    u8* pBallB;   // at 0x20E0
    u8 _20E4[0x8F4];
    bool useBallB; // at 0x29D8
};

extern "C" {

/**
 * @brief Gets the state block of the active ball
 */
u8* fn_8033B66C(LaneBallPair* pLane) {
    if (pLane->useBallB) {
        return pLane->pBallB + 0xC8;
    }

    return pLane->pBallA + 0xC8;
}

void fn_8033B668() {}

/**
 * @brief Runs the lane update with the shared work buffer
 */
void fn_8033A558(void* pLane) {
    fn_803256C4(pLane, lbl_804BCE80);
}

} // extern "C"

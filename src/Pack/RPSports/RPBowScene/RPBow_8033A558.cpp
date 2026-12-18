#include <Pack/RPSports/RPBowScene/bowling.h>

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

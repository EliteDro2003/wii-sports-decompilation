#include <Pack/RPSports/RPBowScene/bowling.h>

// NOTE: No official symbols exist for this unit. Names are guesses.
// TODO: Only the small functions are decompiled.

struct RPBowZone {
    u8 _00[0x10];
    f32 minZ;  // at 0x10
    u8 _14[0x38];
    f32 minX;  // at 0x4C
    f32 maxX;  // at 0x50
    f32 innerMinZ; // at 0x54
    f32 innerMaxZ; // at 0x58
};

struct RPBowModeHolder {
    u8 _00[0x78];
    int mode; // at 0x78
};

struct RPBowModeOwner {
    u8 _00[0x518];
    RPBowModeHolder* pHolder; // at 0x518
};

extern "C" {

/**
 * @brief Tells whether a point is outside the zone's inner box
 */
bool fn_80323734(void* /* pThis */, const nw4r::math::VEC3* pPos,
                 const RPBowZone* pZone) {
    if (pPos->z < pZone->minZ) {
        return false;
    }

    if (pPos->x > pZone->minX && pPos->x < pZone->maxX &&
        pPos->z > pZone->innerMinZ && pPos->z < pZone->innerMaxZ) {
        return false;
    }

    return true;
}

bool fn_80322114(RPBowModeOwner* pOwner) {
    return pOwner->pHolder->mode == 2;
}

} // extern "C"

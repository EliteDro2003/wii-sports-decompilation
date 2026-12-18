#include <Pack/RPSports/RPBowScene/bowling.h>

#include <cstring>

// NOTE: No official symbols exist for these functions. Names are guesses.
// TODO: Only the small functions are decompiled. The owning classes are not
// in bowling.h, so local structs model the fields these functions touch.

struct RPBowSwingTrack {
    u8 _00[0xC];
    bool active;   // at 0xC
    u8 _0D[0x3];
    u8 data[0xDC]; // at 0x10
};

struct RPBowSwingHistory {
    u8 _00[0x198];
    int entryA; // at 0x198
    int entryB; // at 0x19C
    int entryC; // at 0x1A0
};

struct RPBowSwingOwner {
    u8 _00[0x8];
    RPBowSwingHistory* pHistory; // at 0x8
};

struct RPBowSwingTimer {
    u8 _00[0x60];
    int frame;       // at 0x60
    u8 _64[0xB8];
    int endFrame;    // at 0x11C
    int result;      // at 0x120
};

static inline void ResetTrack(RPBowSwingTrack* pTrack) {
    std::memset(pTrack->data, 0, sizeof(pTrack->data));
    std::memset(&pTrack->active, 0, sizeof(pTrack->active));
    *reinterpret_cast<int*>(pTrack->data + 0xC) = 0;
    *reinterpret_cast<int*>(pTrack->data + 0x10) = -1;
}

extern "C" {

void fn_8031ECB0() {}

/**
 * @brief Resets a swing track
 */
void fn_8031EB70(RPBowSwingTrack* pTrack) {
    ResetTrack(pTrack);
}

/**
 * @brief Resets a swing track (second copy)
 */
void fn_8031EB18(RPBowSwingTrack* pTrack) {
    ResetTrack(pTrack);
}

/**
 * @brief Tells whether any history entry is set
 */
bool fn_8031C3C0(RPBowSwingOwner* pOwner) {
    RPBowSwingHistory* pHistory = pOwner->pHistory;
    if (pHistory->entryA < 0 && pHistory->entryB < 0 &&
        pHistory->entryC < 0) {
        return false;
    }

    return true;
}

/**
 * @brief Gets the swing result while the timer runs
 */
bool fn_8031C388(RPBowSwingTimer* pTimer, f32* pWeight, int* pResult) {
    if (pTimer->frame != 0 && pTimer->frame < pTimer->endFrame) {
        *pWeight = 1.0f;
        *pResult = pTimer->result;
        return true;
    }

    return false;
}

} // extern "C"

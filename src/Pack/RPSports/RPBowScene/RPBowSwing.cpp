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

// The swing tuning values
struct RPBowSwingSetup {
    u8 _00[0x4];
    void* pOwner;                // at 0x4
    RPBowSwingHistory* pHistory; // at 0x8
    u8 _0C[0xE0];
    f32 field_0xEC;              // at 0xEC
    f32 field_0xF0;              // at 0xF0
    f32 field_0xF4;              // at 0xF4
    f32 field_0xF8;              // at 0xF8
    int field_0xFC;              // at 0xFC
    f32 field_0x100;             // at 0x100
    f32 field_0x104;             // at 0x104
    int field_0x108;             // at 0x108
    int field_0x10C;             // at 0x10C
    int field_0x110;             // at 0x110
    bool field_0x114;            // at 0x114
    u8 _115[0x3];
    f32 field_0x118;             // at 0x118
    int field_0x11C;             // at 0x11C
    int field_0x120;             // at 0x120
    u8 _124[0x4];
    int field_0x128;             // at 0x128
    f32 field_0x12C;             // at 0x12C
    int field_0x130;             // at 0x130
    f32 field_0x134;             // at 0x134
    f32 field_0x138;             // at 0x138
    int field_0x13C;             // at 0x13C
    f32 field_0x140;             // at 0x140
    f32 field_0x144;             // at 0x144
    int field_0x148;             // at 0x148
};

// Builds the swing history buffer (in RPUtility)
extern "C" RPBowSwingHistory* fn_801C71F4(void* pMem, int size);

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

/**
 * @brief Creates the swing history and sets the swing tuning
 */
void fn_8031EBC8(RPBowSwingSetup* pSetup, void* pOwner) {
    pSetup->pOwner = pOwner;

    RPBowSwingHistory* pHistory =
        static_cast<RPBowSwingHistory*>(operator new(0x1B8));
    if (pHistory != NULL) {
        pHistory = fn_801C71F4(pHistory, 0x200);
    }
    pSetup->pHistory = pHistory;

    pSetup->field_0xEC = 0.5f;
    pSetup->field_0xF0 = 2.0f;
    pSetup->field_0xF4 = 1.2f;
    pSetup->field_0xF8 = 1.2f;
    pSetup->field_0xFC = 8;
    pSetup->field_0x100 = 7.0f;
    pSetup->field_0x104 = 3.8f;
    pSetup->field_0x108 = 8;
    pSetup->field_0x10C = 8;
    pSetup->field_0x110 = 5;
    pSetup->field_0x114 = true;
    pSetup->field_0x118 = 1.0f;
    pSetup->field_0x11C = 3;
    pSetup->field_0x120 = 6;
    pSetup->field_0x128 = 6;
    pSetup->field_0x12C = -0.15f;
    pSetup->field_0x130 = 40;
    pSetup->field_0x134 = -2.6f;
    pSetup->field_0x138 = -0.6f;
    pSetup->field_0x13C = 8;
    pSetup->field_0x140 = -2.1991131f;
    pSetup->field_0x144 = -0.6f;
    pSetup->field_0x148 = 10;
}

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

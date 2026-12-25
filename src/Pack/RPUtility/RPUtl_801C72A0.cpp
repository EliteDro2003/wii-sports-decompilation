#include <Pack/types_pack.h>

#include <cstring>

// NOTE: No official symbols exist for this translation unit. Names are guesses.
// These are the functions of RPBoxAccTracker (RPBoxAccAnalyzer.h). The structs
// repeat the members that they use.

struct AccHistory {
    u8 _00[0x1A4];
    f32 slopeScale[2]; // at 0x1A4
    f32 slopeBase[2];  // at 0x1AC
    f32 threshold;     // at 0x1B4

    void SetSlopeScale(f32 scale) {
        slopeScale[0] = scale;
        slopeScale[1] = scale;
    }

    void SetSlopeBase(f32 base) {
        slopeBase[0] = base;
        slopeBase[1] = base;
    }
};

// Builds the history buffer (in RPUtlAccComplementer.cpp)
extern "C" AccHistory* RPUtlAccComplementerInit(void* pMem, int size);

struct BoxAccTracker {
    u8 _00[0x30];
    int arg;              // at 0x30, unknown, always 0
    AccHistory* pHistory; // at 0x34
};

/**
 * @brief Creates the acceleration history (RPUtlAccComplementer.cpp)
 * @details It holds 256 samples and has its own values for the slopes.
 */
extern "C" void RPBoxAccTrackerInit(BoxAccTracker* pTracker, int arg) {
    pTracker->arg = arg;

    AccHistory* pHistory = static_cast<AccHistory*>(operator new(0x1B8));
    if (pHistory != NULL) {
        pHistory = RPUtlAccComplementerInit(pHistory, 0x100);
    }
    pTracker->pHistory = pHistory;

    pTracker->pHistory->SetSlopeScale(0.8f);
    pTracker->pHistory->SetSlopeBase(1.0f);
}

// Not in the final game (stripped by the linker), but needed to order the
// float constants. The name and body are guesses.
extern "C" void BoxAccTracker_ResetSlopeBase(BoxAccTracker* pTracker) {
    pTracker->pHistory->SetSlopeBase(1.0f);
}

// The same object as BoxAccTracker
struct BoxPadState {
    u8 _00[0x4];
    u8 data0[0xC];  // at 0x4
    u8 data1[0x20]; // at 0x10
};

/**
 * @brief Clears the data before the history, whose meaning is unknown
 */
extern "C" void RPBoxAccTrackerClear(BoxPadState* pState) {
    std::memset(pState->data1, 0, sizeof(pState->data1));
    std::memset(pState->data0, 0, sizeof(pState->data0));
}

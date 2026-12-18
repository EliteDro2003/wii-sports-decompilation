#include <Pack/RPSports/RPBowScene/bowling.h>

#include <cstring>

// NOTE: No official symbols exist for this unit. These are virtuals and
// helpers of a lane context variant. Names are guesses.
// TODO: Only the small functions are decompiled.

extern "C" void fn_803256C4(void* pLane, BowlingPhysicsData* pData);
extern "C" void fn_80327558(void* pLane);
extern "C" void fn_80340304(void* pSub);

// One saved obstacle record. It has the layout of ObstacleInstance (the gap
// at 0x424 is PhysicsBody's vtable pointer), but copying ObstacleInstance
// itself does not give the original code, so this copy uses stand-in types.
struct RPBowLaneRecordBlockA {
    u32 words[0x108];
};

struct RPBowLaneRecordBlockB {
    u32 words[0x3D];
};

// A word the record copy skips: its assignment does nothing
struct RPBowLaneRecordEmpty {
    u32 unused;

    RPBowLaneRecordEmpty& operator=(const RPBowLaneRecordEmpty&) { return *this; }
};

struct RPBowLaneRecord {
    u8 flag;                      // at 0x0
    RPBowLaneRecordBlockA blockA; // at 0x4
    RPBowLaneRecordEmpty gap;     // at 0x424 (not copied)
    RPBowLaneRecordBlockB blockB; // at 0x428
    u8 flag2;                     // at 0x51C
    f32 value;                    // at 0x520
};

// Two record buffers that can be copied into each other
struct RPBowLaneRecordStore {
    RPBowLaneRecord* pWork;  // at 0x0
    RPBowLaneRecord* pSaved; // at 0x4
};

struct RPBowLaneSlot {
    u8 _00[0x30];
    int index; // at 0x30
};

struct RPBowLaneVariant {
    u8 _00[0x8];
    RPBowLaneSlot* pSlot; // at 0x8
    u8 _0C[0x20BC];
    void* pSub;           // at 0x20C8
    u8 _20CC[0x4];
    bool flag;            // at 0x20D0
    u8 work[0x30];        // at 0x20D1
};

// Tuning values stored after the base lane context
struct RPBowLaneTuning {
    u8 _00[0x2080];
    f32 values[18]; // at 0x2080
};

extern "C" {

/**
 * @brief Sets up the pin setter and the lane's tuning values
 */
void fn_80342D60(LaneContext* pLane, RPBowPinSetterModel* pPinSetter) {
    pLane->fn_80327858(2, 10, 0.0f, pPinSetter);

    f32* pValues = reinterpret_cast<RPBowLaneTuning*>(pLane)->values;
    pValues[0] = 0.05f;
    pValues[1] = 1.0f;
    pValues[2] = 0.9f;
    pValues[3] = 0.9f;
    pValues[4] = 8.0f;
    pValues[5] = 0.5f;
    pValues[12] = 1.0f;
    pValues[10] = 0.05f;
    pValues[13] = 5.0f;
    pValues[11] = 0.1f;
    pValues[6] = 1.0f;
    pValues[8] = 0.8f;
    pValues[7] = 5.0f;
    pValues[9] = 0.2f;
    pValues[14] = 0.2f;
    pValues[15] = 0.5f;
    pValues[16] = 0.6f;
    pValues[17] = 1.0f;
}

/**
 * @brief Copies the saved records back into the work buffer
 */
void fn_80340C48(RPBowLaneRecordStore* pStore) {
    for (int i = 0; i < 48; i++) {
        pStore->pWork[i] = pStore->pSaved[i];
    }
}

/**
 * @brief Saves the work buffer's records
 */
void fn_80340FEC(RPBowLaneRecordStore* pStore) {
    for (int i = 0; i < 48; i++) {
        pStore->pSaved[i] = pStore->pWork[i];
    }
}

#pragma push
#pragma dont_inline on
void fn_80342D58(RPBowLaneVariant* pLane) {
    fn_80340FEC(static_cast<RPBowLaneRecordStore*>(pLane->pSub));
}

void fn_80342D50(RPBowLaneVariant* pLane) {
    fn_80340C48(static_cast<RPBowLaneRecordStore*>(pLane->pSub));
}
#pragma pop

/**
 * @brief Resets the lane, then clears the extra work area
 */
void fn_80342D0C(RPBowLaneVariant* pLane) {
    fn_80327558(pLane);
    pLane->flag = false;
    std::memset(pLane->work, 0, sizeof(pLane->work));
}

/**
 * @brief Runs the lane update with the global physics data
 */
void fn_80342D00(void* pLane) {
    fn_803256C4(pLane, &gBowlingPhysicsData);
}

void fn_80341CD4() {}

/**
 * @brief Runs the base update, then the sub-object's update
 */
void fn_803415A4(RPBowLaneVariant* pLane) {
    reinterpret_cast<LaneContext*>(pLane)->fn_80325154();
    fn_80340304(pLane->pSub);
}

/**
 * @brief Gets the byte offset of the current slot's record
 */
int fn_80340C34(RPBowLaneVariant* pLane) {
    return pLane->pSlot->index * 0x150 + 0x44;
}

} // extern "C"

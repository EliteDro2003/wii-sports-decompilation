#include <Pack/RPSports/RPBowScene/bowling.h>

// TODO: Only a few small functions are decompiled.

// A bit set that stores 30 flags per word
struct RPBowFlagSet {
    u32 words[4]; // at 0x0
    int count;    // at 0x10
};

// The scene parts the debug handler touches
struct RPBowDebugSceneC {
    u8 _00[0x4];
    void* pGameMode;                     // at 0x4
    RPBowSceneObjectManager* pObjMgr;    // at 0x8
    u8 _0C[0x4];
    RPBowCameraTransform* pCamTransform; // at 0x10
    u8 _14[0x4];
    void* pLaneData;                     // at 0x18
    RPBowGlobalLaneManager* pLanes;      // at 0x1C
    u8 _20[0x4];
    RPBowManagerContext* pContext;       // at 0x24
    u8 _28[0x14];
    int mode;                            // at 0x3C
};

extern "C" void fn_8031641C(RPBowSceneObjectManager* pMgr, u32 state, f32 rate);
extern "C" void fn_80320EF8(void* pLaneData);
extern "C" void fn_8032F514(void* pGameMode);
extern "C" void fn_80320EFC(void* pLaneData);

extern "C" {

/**
 * @brief Runs debug actions for the scene
 */
void fn_8032EA58(RPBowDebugSceneC* pScene, u32 state, int action) {
    if (action == 2) {
        fn_8031641C(pScene->pObjMgr, state,
                    pScene->pCamTransform->fn_8031B3C0());
    }

    if (state == 1 && action == 6) {
        pScene->pObjMgr->UpdateAllEntities();
        pScene->pLanes->TickNpcLanes();
        if (pScene->mode == 2) {
            fn_80320EF8(pScene->pLaneData);
        }
    }

    if (state == 4 && action == 3) {
        fn_8032F514(pScene->pGameMode);
        fn_80320EFC(pScene->pLaneData);
        pScene->pContext->DebugPrintStates();
    }
}

void fn_8032EFF8() {}

/**
 * @brief Counts the set flags
 */
int fn_8032E4B4(const RPBowFlagSet* pSet) {
    int num = 0;
    for (int i = 0; i < pSet->count; i++) {
        if (pSet->words[i / 30] & (1 << (i % 30))) {
            num++;
        }
    }

    return num;
}

/**
 * @brief Counts the clear flags
 */
int fn_8032E43C(const RPBowFlagSet* pSet) {
    return pSet->count - fn_8032E4B4(pSet);
}

} // extern "C"

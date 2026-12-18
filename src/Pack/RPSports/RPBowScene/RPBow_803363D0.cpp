#include <Pack/RPSports/RPBowScene/bowling.h>

// NOTE: No official symbols exist for this unit. Names are guesses.
// TODO: Only the small functions are decompiled.

// A second copy of the physics data, used by another lane context variant
extern "C" BowlingPhysicsData lbl_804BCE80;

// The scene parts the debug handler touches
struct RPBowDebugSceneA {
    u8 _00[0x4];
    void* pGameMode;                     // at 0x4
    RPBowSceneObjectManager* pObjMgr;    // at 0x8
    u8 _0C[0x4];
    RPBowCameraTransform* pCamTransform; // at 0x10
    u8 _14[0x4];
    void* pLaneData;                     // at 0x18
    void* pLane;                         // at 0x1C
    u8 _20[0x14];
    int mode; // at 0x34
};

extern "C" void fn_8031641C(RPBowSceneObjectManager* pMgr, u32 state, f32 rate);
extern "C" void fn_803381DC(void* pLane);
extern "C" void fn_80320EF8(void* pLaneData);
extern "C" void fn_8032F514(void* pGameMode);
extern "C" void fn_80320EFC(void* pLaneData);

extern "C" {

/**
 * @brief Runs debug actions for the scene
 */
void fn_8033758C(RPBowDebugSceneA* pScene, u32 state, int action) {
    if (action == 2) {
        fn_8031641C(pScene->pObjMgr, state,
                    pScene->pCamTransform->fn_8031B3C0());
    }

    if (state == 1 && action == 6) {
        pScene->pObjMgr->UpdateAllEntities();
        fn_803381DC(pScene->pLane);
        if (pScene->mode == 2) {
            fn_80320EF8(pScene->pLaneData);
        }
    }

    if (state == 4 && action == 3) {
        fn_8032F514(pScene->pGameMode);
        fn_80320EFC(pScene->pLaneData);
    }
}

void fn_80337EA0() {}

f32 fn_80337E90() {
    return lbl_804BCE80.field_90;
}

} // extern "C"

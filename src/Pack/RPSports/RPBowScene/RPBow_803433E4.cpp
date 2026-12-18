#include <Pack/RPSports/RPBowScene/bowling.h>

// NOTE: No official symbols exist for this unit. Names are guesses.
// TODO: Only the empty functions are decompiled.

void RPBowNpcMovementState::fn_80346568() {}

extern "C" void fn_803460F8() {}

// The scene parts the debug handler touches
struct RPBowDebugSceneB {
    u8 _00[0x4];
    void* pGameMode;                     // at 0x4
    RPBowSceneObjectManager* pObjMgr;    // at 0x8
    u8 _0C[0x4];
    RPBowCameraTransform* pCamTransform; // at 0x10
    u8 _14[0x4];
    void* pLaneData;                     // at 0x18
    void* pLane;                         // at 0x1C
    u8 _20[0x1C7B4];
    int mode; // at 0x1C7D4
};

extern "C" void fn_8031641C(RPBowSceneObjectManager* pMgr, u32 state, f32 rate);
extern "C" void fn_803415A4(void* pLane);
extern "C" void fn_80320EF8(void* pLaneData);
extern "C" void fn_8032F514(void* pGameMode);
extern "C" void fn_80320EFC(void* pLaneData);

// The lane status the start step reads
struct RPBowLaneStatusView {
    u8 _00[0x8];
    s32 index; // at 0x8
    u8 _0C[0xA8];
    s32 forced; // at 0xB4
    u8 _B8[0x18];
    s32 current;  // at 0xD0

    s32 GetStatus() const {
        if (forced >= 0) {
            return forced;
        }
        return *reinterpret_cast<const s32*>(
            reinterpret_cast<const u8*>(this) + index * 0x28 + 0x30);
    }
};

struct RPBowStartUi {
    u8 _00[0x12];
    u8 visible; // at 0x12
    u8 _13[0xF];
    u8 done;    // at 0x22
};

struct RPBowStartPlayer {
    u8 _00[0x78];
    s32 direction; // at 0x78
};

struct RPBowStartMode {
    u8 _00[0x44];
    s32 mode; // at 0x44
};

struct RPBowStartObjects {
    u8 _00[0x4];
    RPBowStartMode* pMode; // at 0x4
    u8 _08[0x28];
    RPBowStartPlayer* pPlayer; // at 0x30
};

struct RPBowStartHolder {
    u8 _00[0x8];
    s32 playerNo; // at 0x8
};

struct RPBowStartControllers {
    u8 _00[0xC];
    s32 directions[4]; // at 0xC
};

struct RPBowStartScene {
    u8 _00[0x4];
    RPBowStartUi* pUi;                 // at 0x4
    RPBowStartObjects* pObjects;       // at 0x8
    RPBowStartHolder* pHolder;         // at 0xC
    RPBowCameraTransform* pCamTransform; // at 0x10
    RPBowLaneStatusView* pStatus;      // at 0x14
    u8 _18[0x4];
    LaneContext* pLane;                // at 0x1C
    u8 _20[0x8];
    RPBowStartControllers* pControllers; // at 0x28
    u8 _2C[0x1C7A8];
    s32 mode;      // at 0x1C7D4
    s32 step;      // at 0x1C7D8
    u8 _1C7DC[0x4];
    u8* pPositions; // at 0x1C7E0
    u8 started;    // at 0x1C7E4
    u8 _1C7E5[0x3];
    f32 angle;     // at 0x1C7E8
};

extern "C" void* lbl_804BF740;
extern "C" s32 fn_801F93FC(void* pMgr);
extern "C" void fn_8031FDC4(RPBowStartHolder* pHolder, int alternate, u8 flag);
extern "C" void fn_8031F28C(RPBowStartHolder* pHolder, int arg);
extern "C" void fn_8031EFE4(nw4r::math::MTX34* pOutMtx, RPBowStartHolder* pHolder);
extern "C" void fn_80347C9C(RPBowStartControllers* pCtrl, s32 playerNo);
extern "C" void fn_80345D88(RPBowStartScene* pScene, u8 pos);

extern "C" {

/**
 * @brief Starts a throw turn and keeps the ball matrix in step
 */
void fn_80344400(RPBowStartScene* pScene) {
    if (pScene->step == 0) {
        pScene->angle = (pScene->pStatus->GetStatus() & 1) ? 17.5f : 0.0f;
        pScene->pCamTransform->ctSub.offsetX = pScene->angle;

        RPBowLaneStatusView* pStatus = pScene->pStatus;
        pStatus->current = pStatus->GetStatus();

        RPBowCameraTransform* pCam = pScene->pCamTransform;
        if (pCam->state != 2) {
            pCam->state = (BowlingCameraStates)2;
            pCam->counter = -1;
            pCam->animFinished = false;
        }

        fn_8031FDC4(pScene->pHolder, 0, 1);
        pScene->pLane->throwContext.throwState = 0;
        RPBowStartUi* pStartUi = pScene->pUi;
        pStartUi->visible = 1;
        pStartUi->done = 0;
        fn_80347C9C(pScene->pControllers, fn_801F93FC(lbl_804BF740));
        pScene->pHolder->playerNo = fn_801F93FC(lbl_804BF740);
        RPBowStartPlayer* pPlayer = pScene->pObjects->pPlayer;
        s32 playerNo = fn_801F93FC(lbl_804BF740);
        pPlayer->direction = pScene->pControllers->directions[playerNo];
        fn_80345D88(pScene, pScene->pPositions[fn_801F93FC(lbl_804BF740)]);
        pScene->started = 1;
        pScene->pObjects->pMode->mode = 8;
    }

    RPBowStartUi* pUi = pScene->pUi;
    if (pUi->done) {
        pUi->visible = 0;
        pUi->done = 0;
        pScene->mode = 1;
        pScene->step = -1;
        pScene->pObjects->pMode->mode = 1;
    }

    pScene->pCamTransform->fn_8031B3C0();
    fn_8031F28C(pScene->pHolder, 0);
    nw4r::math::MTX34 mtx;
    fn_8031EFE4(&mtx, pScene->pHolder);
    pScene->pLane->throwContext.ballMtx = mtx;
}

/**
 * @brief Runs debug actions for the scene
 */
void fn_803449B8(RPBowDebugSceneB* pScene, u32 state, int action) {
    if (action == 2) {
        fn_8031641C(pScene->pObjMgr, state,
                    pScene->pCamTransform->fn_8031B3C0());
    }

    if (state == 1 && action == 6) {
        pScene->pObjMgr->UpdateAllEntities();
        fn_803415A4(pScene->pLane);
        if (pScene->mode == 2) {
            fn_80320EF8(pScene->pLaneData);
        }
    }

    if (state == 4 && action == 3) {
        fn_8032F514(pScene->pGameMode);
        fn_80320EFC(pScene->pLaneData);
    }
}

} // extern "C"


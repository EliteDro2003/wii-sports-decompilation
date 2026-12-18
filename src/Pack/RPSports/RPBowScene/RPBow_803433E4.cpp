#include <Pack/RPSports/RPBowScene/bowling.h>

#include <cstring>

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
    u8 _00[0x4];
    s32 kind;     // at 0x4
    s32 index;    // at 0x8
    u8 work[0xA0]; // at 0xC
    u8 flagAC;    // at 0xAC
    u8 flagAD;    // at 0xAD
    u8 _AE;
    u8 flagAF;    // at 0xAF
    u8 _B0;
    u8 option;    // at 0xB1
    u8 _B2[0x2];
    s32 forced;   // at 0xB4
    s32 limit;    // at 0xB8
    PinStatus pins; // at 0xBC

    void SetPins(const PinStatus& p) { pins = p; }
    s32 current;  // at 0xD0
    bool flagD4;  // at 0xD4
    u8 _D5[0x3];
    s32 playerNo; // at 0xD8
    u8 _DC[0x4];
    s32 direction; // at 0xE0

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

// Saved pin and obstacle poses for one lane
struct RPBowLaneSnapshot {
    nw4r::math::MTX34 pinMtx[10];           // at 0x0
    PhysicsBody pinBodies[10];              // at 0x1E0
    u8 _BB8[0x30];
    s32 pinCount;                           // at 0xBE8
    nw4r::math::MTX34 obstacleMtx[16];      // at 0xBEC
    f32 obstacleScale[16];                  // at 0xEEC
    s32 obstacleCount;                      // at 0xF2C
};

// Builds a body's pose as a matrix
static inline nw4r::math::MTX34 GetBodyMtx(const PhysicsBody& rBody) {
    const PhysicsBodyState& st = rBody.state;
    return nw4r::math::MTX34(st.basisX.x, st.basisY.x, st.basisZ.x, st.position.x,
                             st.basisX.y, st.basisY.y, st.basisZ.y, st.position.y,
                             st.basisX.z, st.basisY.z, st.basisZ.z, st.position.z);
}

// Gets a pin's pose, or the identity if the pin does not exist
static inline nw4r::math::MTX34 GetPinMtx(const LaneContext* pLane, int i, int count) {
    if (i >= count) {
        nw4r::math::MTX34 mtx;
        PSMTXIdentity(mtx);
        return mtx;
    }
    return GetBodyMtx(*pLane->pPinManager->pPinBodies[i]);
}

struct RPBowStartScene {
    u8 _00[0x4];
    union {
        RPBowStartUi* pUi;             // at 0x4
        void* pGameMode;
    };
    RPBowStartObjects* pObjects;       // at 0x8
    RPBowStartHolder* pHolder;         // at 0xC
    RPBowCameraTransform* pCamTransform; // at 0x10
    RPBowLaneStatusView* pStatus;      // at 0x14
    void* pModeOwner;                  // at 0x18
    LaneContext* pLane;                // at 0x1C
    void* pModeHolder;                 // at 0x20
    RPBowObstacleManager* pObstacleMgr; // at 0x24
    RPBowStartControllers* pControllers; // at 0x28
    void* pModeVal;                    // at 0x2C
    RPBowLaneSnapshot snapshots[20]; // at 0x30
    u8 _12FF0[0x97E4];
    s32 mode;      // at 0x1C7D4
    s32 step;      // at 0x1C7D8
    u8 option;     // at 0x1C7DC
    u8 _1C7DD[0x3];
    u8* pPositions; // at 0x1C7E0
    u8 started;    // at 0x1C7E4
    u8 _1C7E5[0x3];
    f32 angle;     // at 0x1C7E8
    bool special;  // at 0x1C7EC
    u8 flag1C7ED;  // at 0x1C7ED
    u8 _1C7EE[0x2];
    f32 value1C7F0; // at 0x1C7F0
    f32 value1C7F4; // at 0x1C7F4
    s32 value1C7F8; // at 0x1C7F8
    u8 restart;    // at 0x1C7FC

    RPBowLaneSnapshot& CurrentSnapshot() { return snapshots[pStatus->current]; }
};

extern "C" void* lbl_804BF740;
extern "C" s32 fn_801F93FC(void* pMgr);
extern "C" void fn_8031FDC4(RPBowStartHolder* pHolder, int alternate, u8 flag);
extern "C" void fn_8031F28C(RPBowStartHolder* pHolder, int arg);
extern "C" void fn_8031EFE4(nw4r::math::MTX34* pOutMtx, RPBowStartHolder* pHolder);
extern "C" void fn_80347C9C(RPBowStartControllers* pCtrl, s32 playerNo);
extern "C" void fn_80345D88(RPBowStartScene* pScene, u8 pos);
void UpdatePinHitState(PinStatus* pOut, RPBowObstacleManager* pMgr, u32 status, u32 pos);
extern "C" void fn_80347BA8(RPBowStartControllers* pCtrl);
extern "C" void fn_803305D8(void* pGameMode);
extern "C" void fn_8032F6A4(void* pGameMode, void* pModeVal, void* pMode);
extern "C" void fn_803231A4(void* pOwner, void* pController, void* pHolder,
                            void* pLane, void* pData, u8 flag, f32 value);
extern "C" void fn_80316B08(RPBowSceneObjectManager* pMgr, int idx, u8 value);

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
 * @brief Places the neighbouring lanes' obstacles and resets the pins
 *
 * TODO: Not matching yet. The record pointer, the snapshot base and the
 * scale pointer get r26-r28 in a different order than the original.
 */
void fn_80344650(RPBowStartScene* pScene, s32 status, u32 pos, int arg) {
    pScene->pLane->laneXOffset = pScene->angle;
    pScene->pObstacleMgr->ResetLaneObstacles(status, pos, pScene->angle);

    f32 rightShift = 17.23f;
    f32 leftShift = 16.47f;
    ObstacleInstance* pInst;
    for (int side = 0; side < 2; side++) {
        pInst = &pScene->pObstacleMgr->obstacles[(side + 1) * 16];
        int lane;
        if (side == 0) {
            lane = status - 1;
        } else {
            lane = status + 1;
        }

        if (lane >= 0 && lane < 20) {
            for (int j = 0; j < 16; j++) {
                pInst[j].active = 0;
            }

            for (int i = 0; i < pScene->snapshots[lane].obstacleCount; i++) {
                nw4r::math::MTX34 mtx = pScene->snapshots[lane].obstacleMtx[i];
                f32 offset;
                if ((status & 1) == 0) {
                    if (side == 0) {
                        offset = -leftShift;
                    } else {
                        offset = rightShift;
                    }
                } else if (side == 0) {
                    offset = 0.0f;
                } else {
                    offset = rightShift + leftShift;
                }
                mtx._03 += offset;

                pInst->body.fn_80329088(10.0f, 0.5f, 1.0f, 0.0f);
                pInst->body.state.position = nw4r::math::VEC3(mtx._03, mtx._13, mtx._23);
                pInst->body.state.basisX = nw4r::math::VEC3(mtx._00, mtx._10, mtx._20);
                pInst->body.state.basisY = nw4r::math::VEC3(mtx._01, mtx._11, mtx._21);
                pInst->body.state.basisZ = nw4r::math::VEC3(mtx._02, mtx._12, mtx._22);
                pInst->baseScale = pScene->snapshots[lane].obstacleScale[i];
                pInst->active = 1;
                pInst++;
            }
        }
    }

    pScene->pObstacleMgr->UpdateObstacleCollisionBounds();
    // The lane status at 0x20CC is not named in the header yet
    *reinterpret_cast<s32*>(static_cast<LaneContextExt*>(pScene->pLane)->pad_0x20CC) = status;

    PinStatus pins;
    UpdatePinHitState(&pins, pScene->pObstacleMgr, status, pos);
    pScene->pLane->fn_80327330(&pins);
    pScene->pLane->ResetPinSetterState(0);
    LaneContext* pLane = pScene->pLane;
    pLane->field_1EC4 = 0;
    pLane->field_1EC0 = 0;

    PinStatus copy;
    PinStatus hit;
    UpdatePinHitState(&hit, pScene->pObstacleMgr, status, pos);
    copy = hit;
    pScene->pStatus->SetPins(copy);

    if (arg) {
        fn_8031FDC4(pScene->pHolder, 0, 1);
    } else {
        fn_8031FDC4(pScene->pHolder, 1, 0);
    }
}

/**
 * @brief Saves the current lane's standing pins and obstacles
 *
 * TODO: Not matching yet. Some snapshot addresses add the lane offset and
 * the slot offset in the other operand order.
 */
void fn_8034588C(RPBowStartScene* pScene) {
    int n = 0;
    for (int i = 0; i < 10; i++) {
        LaneContext* pLane = pScene->pLane;
        int count = pLane->pinCount;
        if (i >= count ? false : pLane->pPinManager->pPinBodies[i]->isActive) {
            pScene->CurrentSnapshot().pinMtx[n] = GetPinMtx(pLane, i, count);
            pScene->CurrentSnapshot().pinMtx[n]._03 -= pScene->angle;

            nw4r::math::MTX34 mtx = pScene->CurrentSnapshot().pinMtx[n];
            pScene->CurrentSnapshot().pinBodies[n] =
                *pScene->pLane->pPinManager->pPinBodies[i];
            pScene->CurrentSnapshot().pinBodies[n].state.position =
                nw4r::math::VEC3(mtx._03, mtx._13, mtx._23);
            pScene->CurrentSnapshot().pinBodies[n].state.basisX =
                nw4r::math::VEC3(mtx._00, mtx._10, mtx._20);
            pScene->CurrentSnapshot().pinBodies[n].state.basisY =
                nw4r::math::VEC3(mtx._01, mtx._11, mtx._21);
            pScene->CurrentSnapshot().pinBodies[n].state.basisZ =
                nw4r::math::VEC3(mtx._02, mtx._12, mtx._22);
            n++;
            pScene->value1C7F8 = pScene->pStatus->current;
        }
    }

    int m = 0;
    for (int i = 0; i < 16; i++) {
        ObstacleInstance* pInst = &pScene->pObstacleMgr->obstacles[i];
        if (pInst->active) {
            nw4r::math::MTX34 mtx = GetBodyMtx(pInst->body);
            pScene->CurrentSnapshot().obstacleScale[m] = pInst->baseScale;
            pScene->CurrentSnapshot().obstacleMtx[m] = mtx;
            pScene->CurrentSnapshot().obstacleMtx[m]._03 -= pScene->angle;
            m++;
        }
    }
}

/**
 * @brief Saves the pin and obstacle poses of every lane
 */
void fn_80345D88(RPBowStartScene* pScene, u8 pos) {
    for (int lane = 0; lane < 20; lane++) {
        pScene->pLane->laneXOffset = 0.0f;
        pScene->pObstacleMgr->ResetLaneObstacles(lane, pos, 0.0f);
        pScene->pObstacleMgr->UpdateObstacleCollisionBounds();

        PinStatus pins;
        UpdatePinHitState(&pins, pScene->pObstacleMgr, lane, pos);
        pScene->pLane->fn_80327330(&pins);

        pScene->snapshots[lane].pinCount = 0;
        for (int i = 0; i < 10; i++) {
            LaneContext* pLane = pScene->pLane;
            int count = pLane->pinCount;
            if (i >= count ? false : pLane->pPinManager->pPinBodies[i]->isActive) {
                pScene->snapshots[lane].pinMtx[pScene->snapshots[lane].pinCount] =
                    GetPinMtx(pLane, i, count);
                pScene->snapshots[lane].pinCount++;
            }
        }

        pScene->snapshots[lane].obstacleCount = 0;
        for (int i = 0; i < 16; i++) {
            ObstacleInstance* pInst = &pScene->pObstacleMgr->obstacles[i];
            if (pInst->active) {
                nw4r::math::MTX34 mtx = GetBodyMtx(pInst->body);
                pScene->snapshots[lane].obstacleScale[pScene->snapshots[lane].obstacleCount] =
                    pInst->baseScale;
                pScene->snapshots[lane].obstacleMtx[pScene->snapshots[lane].obstacleCount] = mtx;
                pScene->snapshots[lane].obstacleCount++;
            }
        }
    }
}

/**
 * @brief Sets up a new game on the lane
 */
void fn_803460FC(RPBowStartScene* pScene, int, u8 option, u8* pPositions,
                 u8 statusOption, s32 forced, s32 limit, bool restart) {
    if (fn_801F93FC(lbl_804BF740) == 0) {
        fn_80347BA8(pScene->pControllers);
    }

    static_cast<LaneContextExt*>(pScene->pLane)->powerThrowsPinManager =
        reinterpret_cast<RPBowPowerThrowsPinManager*>(pScene->pObstacleMgr);
    fn_80345D88(pScene, *pPositions);

    if (restart) {
        pScene->mode = 0;
        pScene->step = -1;
    } else {
        pScene->mode = 1;
        pScene->step = -1;
    }
    pScene->step = 0;

    RPBowLaneStatusView* pStatus;
    bool special;
    s32 direction;
    s32 currentNo = fn_801F93FC(lbl_804BF740);
    direction = pScene->pControllers->directions[currentNo];
    pStatus = pScene->pStatus;
    special = pScene->special;
    pStatus->kind = 4;
    pStatus->index = 0;
    std::memset(pStatus->work, 0, sizeof(pStatus->work));
    pStatus->flagAC = 0;
    pStatus->flagAD = 0;
    pStatus->flagAF = 0;
    pStatus->current = pStatus->GetStatus();
    pStatus->option = statusOption;
    pStatus->forced = forced;
    pStatus->limit = limit >= 0 ? limit + 1 : 20;
    pStatus->current = pStatus->GetStatus();
    pStatus->flagD4 = special;
    pStatus->playerNo = 0;
    pStatus->direction = direction;

    pScene->pStatus->playerNo = fn_801F93FC(lbl_804BF740);
    pScene->angle = (pScene->pStatus->GetStatus() & 1) ? 17.5f : 0.0f;
    fn_80344650(pScene, pScene->pStatus->GetStatus(), *pPositions, 1);

    fn_803305D8(pScene->pGameMode);
    fn_8032F6A4(pScene->pGameMode, pScene->pModeVal, pScene->pStatus);
    fn_803231A4(pScene->pModeOwner, pScene->pControllers, pScene->pModeHolder,
                pScene->pLane, pScene->pHolder, *pPositions, pScene->angle);

    pScene->pCamTransform->ResetCameraTransform();
    pScene->pCamTransform->transitionStyle = pScene->special;
    pScene->option = option;
    pScene->pCamTransform->ctSub.offsetX = pScene->angle;

    for (int i = 0; i < 4; i++) {
        fn_80316B08(reinterpret_cast<RPBowSceneObjectManager*>(pScene->pObjects),
                    i, pPositions[i]);
    }

    pScene->pPositions = pPositions;
    pScene->flag1C7ED = 0;
    reinterpret_cast<RPBowSceneObjectManager*>(pScene->pObjects)->SetAlternateMode(0);
    reinterpret_cast<RPBowSceneObjectManager*>(pScene->pObjects)->bDrawPropsActive = 1;
    pScene->pLane->field_0x2074 = pScene->special ? -5.0f : -9999.0f;
    pScene->value1C7F4 = 0.0f;
    pScene->value1C7F0 = 0.0f;
    pScene->value1C7F8 = -1;
    pScene->restart = restart;

    fn_80347C9C(pScene->pControllers, fn_801F93FC(lbl_804BF740));
    pScene->pHolder->playerNo = fn_801F93FC(lbl_804BF740);
    RPBowStartPlayer* pPlayer = pScene->pObjects->pPlayer;
    s32 playerNo = fn_801F93FC(lbl_804BF740);
    pPlayer->direction = pScene->pControllers->directions[playerNo];
    pScene->started = 1;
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


#include <Pack/RPSports/RPBowScene/RPBowCamera.h>
#include <Pack/RPSports/RPBowScene/RPBowChallengeDataManager.h>
#include <Pack/RPSports/RPBowScene/RPBowField.h>
#include <Pack/RPSports/RPBowScene/RPBowGate.h>
#include <Pack/RPSports/RPBowScene/RPBowLane.h>
#include <Pack/RPSports/RPBowScene/RPBowLaneNagitaoshi.h>
#include <Pack/RPSports/RPBowScene/RPBowObjManager.h>
#include <Pack/RPSports/RPBowScene/RPBowPhysics.h>
#include <Pack/RPSports/RPBowScene/RPBowPinStatus.h>
#include <Pack/RPSports/RPBowScene/RPBowPlayer.h>
#include <Pack/RPSports/RPBowScene/RPBowPinModel.h>
#include <Pack/RPSports/RPBowScene/RPBowScoreManager.h>
#include <Pack/RPSports/RPBowScene/RPBowSequenceCommon.h>
#include <Pack/RPSports/RPBowScene/RPBowThrowLine.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsBaseScene.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsScore.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsStaticMem.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsWipeText3D.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>

#include <cstring>
#include <RPSports/RPSportsCommon/RPSportsPlayer.h>
#include <RPSports/RPSportsCommon/RPSportsPlayerMgr.h>

// NOTE: No official symbols exist for this unit. Names are guesses.
// The functions are written in reverse address order (-inline deferred).

extern "C" void fn_803415A4(void* pLane);
extern "C" void fn_80320EF8(void* pLaneData);
extern "C" void fn_8032F514(void* pGameMode);
extern "C" void fn_80320EFC(void* pLaneData);

// The lane status the start step reads
struct RPBowAimCircle;

// One frame's throw record in the lane status
struct RPBowFrameRecord {
    s32 misses;     // at 0x0
    s32 throwCount; // at 0x4
    u8 results[0x1C]; // at 0x8
    s32 clears;     // at 0x24
};

struct RPBowLaneStatusView {
    u8 _00[0x4];
    s32 kind;     // at 0x4
    s32 index;    // at 0x8
    union {
        u8 work[0xA0];              // at 0xC
        RPBowFrameRecord frames[4]; // at 0xC
    };
    u8 flagAC;    // at 0xAC
    u8 flagAD;    // at 0xAD
    u8 _AE;
    u8 flagAF;    // at 0xAF
    u8 flagB0;    // at 0xB0
    u8 option;    // at 0xB1
    u8 _B2[0x2];
    s32 forced;   // at 0xB4
    s32 limit;    // at 0xB8
    PinStatus pins; // at 0xBC

    void SetPins(const PinStatus& p) { pins = p; }
    inline void RecordThrow(const PinStatus& rResult);
    s32 current;  // at 0xD0
    bool flagD4;  // at 0xD4
    u8 _D5[0x3];
    s32 playerNo; // at 0xD8
    f32 field_0xDC; // at 0xDC
    s32 direction; // at 0xE0

    s32 GetCurrent() const {
        return current;
    }

    s32 GetStatus() const {
        if (forced >= 0) {
            return forced;
        }
        return *reinterpret_cast<const s32*>(
            reinterpret_cast<const u8*>(this) + index * 0x28 + 0x30);
    }
};

// The obstacle manager with the flag that asks for a rebuild of the lane
struct RPBowObstacleMgr : public RPBowChallengeDataManager {
    bool needsReset; // at 0x14
};

// The lane's sound object, as this unit uses it
struct RPBowLaneSoundBase {
    u8 _00[0x78];
};

struct RPBowLaneSound : public RPBowLaneSoundBase {
    virtual void VF_0x8();
    virtual void VF_0xC();
    virtual void VF_0x10();
    virtual void VF_0x14();
    virtual void VF_0x18();
    virtual void VF_0x1C();
    virtual void VF_0x20();
    virtual void VF_0x24();
    virtual void VF_0x28();
    virtual void VF_0x2C();
    virtual void VF_0x30();
    virtual void VF_0x34();
    virtual void VF_0x38();
    virtual void VF_0x3C();
    virtual void VF_0x40();
    virtual void VF_0x44();
    virtual void VF_0x48();
    virtual void VF_0x4C();
    virtual void VF_0x50();
    virtual void VF_0x54();
    virtual void VF_0x58();
    virtual void VF_0x5C();
    virtual void VF_0x60(int arg0, int arg1); // at 0x60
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
static inline nw4r::math::MTX34 GetPinMtx(const RPBowLane* pLane, int i, int count) {
    if (i >= count) {
        nw4r::math::MTX34 mtx;
        PSMTXIdentity(mtx);
        return mtx;
    }
    return GetBodyMtx(*pLane->pPinManager->pPinBodies[i]);
}

struct RPBowStartScene {
    u8 _00[0x4];
    RPBowSequenceUi* pUi;              // at 0x4
    RPBowObjManager* pObjMgr;          // at 0x8
    RPBowPlayer* pHolder;         // at 0xC
    RPBowCamera* pCamTransform; // at 0x10
    RPBowLaneStatusView* pStatus;      // at 0x14
    RPBowSequenceAim* pModeOwner;         // at 0x18
    RPBowLane* pLane;                // at 0x1C
    void* pModeHolder;                 // at 0x20
    RPBowObstacleMgr* pObstacleMgr;    // at 0x24
    RPBowSequenceControllers* pControllers; // at 0x28
    RPSportsBaseScene* pModeVal;       // at 0x2C
    RPBowLaneSnapshot snapshots[30];   // at 0x30
    RPBowSequenceActor* pActor;        // at 0x1C7D0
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
    u8 keepPose;   // at 0x1C7EE
    u8 _1C7EF;
    f32 value1C7F0; // at 0x1C7F0
    f32 value1C7F4; // at 0x1C7F4
    s32 value1C7F8; // at 0x1C7F8
    u8 restart;    // at 0x1C7FC
    u8 _1C7FD[0x3];
    s32 idleCount; // at 0x1C800
    int skipCount; // at 0x1C804
    u8 wasBlocked; // at 0x1C808
    u8 streamStopped; // at 0x1C809

    void ChangeMode(int next) {
        mode = next;
        step = -1;
    }

    // The lane that is dist lanes to one side of the current one
    int GetSideLane(int side, int dist) const {
        if (side == 0) {
            return dist + pStatus->current;
        }
        return pStatus->current - dist;
    }

    RPBowLaneSnapshot& CurrentSnapshot() { return snapshots[pStatus->GetCurrent()]; }
};

extern "C" void fn_8031F28C(RPBowPlayer* pHolder, int arg);
extern "C" nw4r::math::MTX34 fn_8031EFE4(RPBowPlayer* pHolder);
extern "C" bool fn_80347AC4(RPBowSequenceControllers* pController);
extern "C" int fn_80347B0C(RPBowSequenceControllers* pController);
extern "C" nw4r::math::VEC3 fn_8031FCB4(const RPBowAimCircle* pCircle);
extern "C" void fn_8031B3F4(RPBowCamera* pCam);
extern "C" void fn_80315990(u8 paused);
extern "C" void fn_80342D00(void* pLane);
extern "C" void fn_8032F6F8(RPBowSequenceUi* pUi);
extern "C" nw4r::math::MTX34 fn_803415D8(RPBowLane* pLane, PhysicsBody* pBody);
extern "C" void fn_80342E9C(RPBowStartScene* pScene);
extern "C" void fn_803433E4(RPBowStartScene* pScene);
extern "C" void fn_80343F84(RPBowStartScene* pScene);
extern "C" void fn_80344400(RPBowStartScene* pScene);

extern "C" void fn_80347C9C(RPBowSequenceControllers* pCtrl, s32 playerNo);
extern "C" void fn_80345D88(RPBowStartScene* pScene, u8 pos);
void UpdatePinHitState(PinStatus* pOut, RPBowChallengeDataManager* pMgr, u32 status, u32 pos);
extern "C" void fn_80347BA8(RPBowSequenceControllers* pCtrl);
extern "C" void fn_803305D8(void* pGameMode);
extern "C" void fn_8032F6A4(void* pGameMode, void* pModeVal, void* pMode);
extern "C" void fn_803231A4(void* pOwner, void* pController, void* pHolder,
                            void* pLane, void* pData, u8 flag, f32 value);

void fn_80324994(PinStatus* pPinStatus, RPBowLane* pLaneContext);
extern "C" void fn_80344650(RPBowStartScene* pScene, s32 status, u32 pos, int arg);
extern "C" void fn_8034588C(RPBowStartScene* pScene);

// Records whether a throw cleared the lane, and moves to the next frame
inline void RPBowLaneStatusView::RecordThrow(const PinStatus& rResult) {
    RPBowFrameRecord* pFrame = &frames[index];
    u8 cleared = 0;
    if (rResult.getStandingPinCount() == 0) {
        cleared = 1;
    }
    if (option) {
        cleared = 1;
    }

    pFrame->results[pFrame->throwCount] = cleared;
    pFrame->throwCount++;
    flagB0 = 0;
    flagAD = 0;
    flagAC = 0;

    if (cleared) {
        if (++pFrame->clears == limit) {
            flagAD = 0;
            flagAF = 0;
            flagB0 = 1;
            flagAC = 1;
            index++;
        } else {
            flagAD = 1;
        }
    } else if (++pFrame->misses == 5) {
        flagAD = 0;
        flagAF = 0;
        flagAC = 1;
        index++;
    }

    flagAF = cleared;
}

// Counts the standing pins of a copy of the status
static inline int CountPins(PinStatus pins) {
    return pins.getStandingPinCount();
}

extern "C" {

/**
 * @brief Sets up the game flow and creates its sound actor
 */
void fn_80346440(RPBowStartScene* pScene, RPSportsBaseScene* pBaseScene,
                 RPBowSequenceControllers* pControllers,
                 RPBowObjManager* pObjMgr, RPBowSequenceUi* pUi,
                 RPBowPlayer* pPlayer, RPBowCamera* pCamera,
                 RPBowLaneStatusView* pStatus, RPBowSequenceAim* pAim,
                 RPBowLane* pLane, void* pModeHolder,
                 RPBowObstacleMgr* pObstacleMgr, bool special) {
    pScene->pObjMgr = pObjMgr;
    pScene->pUi = pUi;
    pScene->pHolder = pPlayer;
    pScene->pCamTransform = pCamera;
    pScene->pStatus = pStatus;
    pScene->pModeOwner = pAim;
    pScene->pLane = pLane;
    pScene->pModeHolder = pModeHolder;
    pScene->pObstacleMgr = pObstacleMgr;
    pScene->pControllers = pControllers;
    pScene->pModeVal = pBaseScene;
    pScene->special = special;
    pScene->pActor = new RPBowSequenceActor();
}

/**
 * @brief Sets up a new game on the lane
 */
void fn_803460FC(RPBowStartScene* pScene, int, u8 option, u8* pPositions,
                 u8 statusOption, s32 forced, s32 limit, bool restart) {
    if (RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer() == 0) {
        fn_80347BA8(pScene->pControllers);
    }

    static_cast<RPBowLaneNagitaoshi*>(pScene->pLane)->powerThrowsPinManager =
        reinterpret_cast<RPBowPinModelNagitaoshi*>(pScene->pObstacleMgr);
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
    s32 currentNo = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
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

    pScene->pStatus->playerNo = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
    pScene->angle = (pScene->pStatus->GetStatus() & 1) ? 17.5f : 0.0f;
    fn_80344650(pScene, pScene->pStatus->GetStatus(), *pPositions, 1);

    fn_803305D8(pScene->pUi);
    fn_8032F6A4(pScene->pUi, pScene->pModeVal, pScene->pStatus);
    fn_803231A4(pScene->pModeOwner, pScene->pControllers, pScene->pModeHolder,
                pScene->pLane, pScene->pHolder, *pPositions, pScene->angle);

    pScene->pCamTransform->resetCameraTransform();
    pScene->pCamTransform->transitionStyle = pScene->special;
    pScene->option = option;
    pScene->pCamTransform->ctSub.offsetX = pScene->angle;

    for (int i = 0; i < 4; i++) {
        pScene->pObjMgr->setLaneGroupVisibility(i, pPositions[i]);
    }

    pScene->pPositions = pPositions;
    pScene->flag1C7ED = 0;
    pScene->pObjMgr->setAlternateMode(0);
    pScene->pObjMgr->bDrawPropsActive = 1;
    pScene->pLane->field_0x2074 = pScene->special ? -5.0f : -9999.0f;
    pScene->value1C7F4 = 0.0f;
    pScene->value1C7F0 = 0.0f;
    pScene->value1C7F8 = -1;
    pScene->restart = restart;

    fn_80347C9C(pScene->pControllers, RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer());
    pScene->pHolder->mCurrentGroup = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
    RPBowBallModel* pBall = pScene->pObjMgr->entities.balls[0];
    s32 playerNo = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
    pBall->index = pScene->pControllers->directions[playerNo];
    pScene->started = 1;
}

void fn_803460F8() {}

/**
 * @brief Saves the pin and obstacle poses of every lane
 */
void fn_80345D88(RPBowStartScene* pScene, u8 pos) {
    for (int lane = 0; lane < 20; lane++) {
        pScene->pLane->laneXOffset = 0.0f;
        pScene->pObstacleMgr->resetLaneObstacles(lane, pos, 0.0f);
        pScene->pObstacleMgr->updateObstacleCollisionBounds();

        PinStatus pins;
        UpdatePinHitState(&pins, pScene->pObstacleMgr, lane, pos);
        pScene->pLane->fn_80327330(&pins);

        pScene->snapshots[lane].pinCount = 0;
        for (int i = 0; i < 10; i++) {
            RPBowLane* pLane = pScene->pLane;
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
 * @brief Saves the current lane's standing pins and obstacles
 */
void fn_8034588C(RPBowStartScene* pScene) {
    int n = 0;
    for (int i = 0; i < 10; i++) {
        RPBowLane* pLane = pScene->pLane;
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

// Gives the score to the current player and shows the results
static inline void FinishTraining(RPBowStartScene* pScene) {
    RPSportsScore score;
    score.SetValue(0, static_cast<u16>(pScene->pStatus->frames[0].clears));
    int playerNo = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
    RPSportsPlayerMgr::GetInstance()->SetScore(score, playerNo);
    pScene->pModeVal->StartTrainingResult();
}

// Tells whether the camera follows a throw
static inline BOOL IsThrowView(const RPBowCamera* pCam) {
    int state = pCam->state;
    if (state >= 3 && state <= 6) {
        return TRUE;
    }
    if (state >= 10 && state <= 17) {
        return TRUE;
    }
    return FALSE;
}

// Indices of the entity groups in the object manager
enum {
    ENTITY_PIN_MODEL = 4,
    ENTITY_GATE = 47,
    ENTITY_GATE_END = 111
};

// The object manager's entities as one list. This is a macro because an inline
// function changes the register allocation.
#define ENTITIES(p) (reinterpret_cast<void**>(&(p)->pObjMgr->entities))

static inline RPBowGate* GetGate(RPBowObjManager* pObjMgr, int idx) {
    return reinterpret_cast<RPBowGate**>(&pObjMgr->entities)[idx];
}

/**
 * @brief Runs one frame of the game flow
 *
 * @return Whether the game has ended
 */
BOOL fn_80344A6C(RPBowStartScene* pScene) {
    f32 offsets[32];
    nw4r::math::MTX34 gateMtx;
    nw4r::math::MTX34 savedPinMtx;
    nw4r::math::MTX34 savedGateMtx;
    nw4r::math::MTX34 hiddenMtx;

    bool needsReset = pScene->pObstacleMgr->needsReset;
    pScene->pObstacleMgr->needsReset = false;
    if (needsReset) {
        s32 status = pScene->pStatus->GetStatus();
        s32 currentNo = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
        fn_80344650(pScene, status, pScene->pPositions[currentNo], 0);
    }

    pScene->pHolder->mSubData.mOffsetZ = gBowlingPhysicsData.field_1C;
    pScene->pModeOwner->ballSize = gBowlingPhysicsData.field_1C;
    pScene->pLane->laneStateTarget = fn_80347B0C(pScene->pControllers);
    pScene->pUi->remote = fn_80347B0C(pScene->pControllers);

    BOOL active = FALSE;
    if (pScene->pModeVal->GetWipeText3D()->IsSceneEnd() ||
        pScene->pModeVal->GetWipeText3D()->IsSceneCovered()) {
        active = TRUE;
    }

    if (active) {
        switch (pScene->mode) {
        case 0:
            fn_80344400(pScene);
            break;
        case 1:
            fn_80343F84(pScene);
            break;
        case 2:
            fn_803433E4(pScene);
            break;
        case 3:
            if (pScene->step == 0) {
                pScene->pUi->SetFailHint(true);
                pScene->skipCount = 0;
                RPSndAudioMgr::GetInstance()->startSystemSe(0x87);
            }

            if (pScene->step > 65) {
                if (fn_80347AC4(pScene->pControllers)) {
                    pScene->pUi->SetFailHint(false);
                    if (pScene->skipCount == 0) {
                        RPSndAudioMgr::GetInstance()->startSystemSe(0x88);
                    }
                    pScene->skipCount++;
                }

                RPBowSequenceUi* pUi = pScene->pUi;
                if (pUi->done) {
                    pScene->ChangeMode(2);
                    pUi->SetFailHint(false);
                }
            }

            pScene->pCamTransform->fn_8031B3C0();
            fn_8031F28C(pScene->pHolder, 0);
            break;
        case 4:
            fn_80342E9C(pScene);
            break;
        case 7:
            if (pScene->step == 0) {
                fn_8032AE9C(reinterpret_cast<RPBowSkillRecord*>(pScene->pStatus));
                if (pScene->restart) {
                    FinishTraining(pScene);
                } else if (RPSportsStaticMem::instance() != NULL) {
                    RPSportsStaticMem::instance()->SetCurrentPhysicalScore(
                        static_cast<u16>(pScene->pStatus->field_0xDC));
                    RPSportsStaticMem::instance()->ChangePhysicalScene();
                }
            }
            break;
        case 8: {
            if (pScene->step == 0) {
                pScene->pUi->SetTrainingEndHint(true);
                fn_80347C9C(pScene->pControllers, 0);
            }

            BOOL end = FALSE;
            if (fn_80347AC4(pScene->pControllers) && pScene->step > 120) {
                end = TRUE;
            }

            if (end) {
                pScene->pUi->SetTrainingEndHint(false);
                pScene->ChangeMode(9);
            }
            break;
        }
        case 5:
            if (pScene->step == 0) {
                pScene->pUi->SetCompleteHint(true);
            }
            if (pScene->step == 150) {
                pScene->pUi->SetCompleteHint(false);
            }
            if (pScene->step == 180) {
                pScene->ChangeMode(6);
            }
            break;
        case 6:
            if (pScene->step == 0) {
                pScene->pUi->SetResultHint(true);
            } else if (pScene->pUi->done) {
                pScene->pUi->SetResultHint(false);
                pScene->ChangeMode(7);
            }
            break;
        }

        pScene->step++;
    } else {
        pScene->pCamTransform->fn_8031B3C0();
        fn_8031F28C(pScene->pHolder, 0);
    }

    if (pScene->mode <= 6) {
        if (pScene->special) {
            pScene->pActor->StartSound(0x3C);
        } else {
            pScene->pActor->StartSound(0x3A);
        }
    }

    if (pScene->mode == 7 || pScene->mode == 8) {
        fn_80315990(1);
    } else {
        fn_80315990(0);
    }

    if (!pScene->flag1C7ED) {
        fn_80342D00(pScene->pLane);
    }

    if (pScene->value1C7F8 >= 0) {
        for (int i = 0; i < pScene->snapshots[pScene->value1C7F8].pinCount; i++) {
            nw4r::math::MTX34 mtx = fn_803415D8(
                pScene->pLane,
                &pScene->snapshots[pScene->value1C7F8].pinBodies[i]);
            pScene->snapshots[pScene->value1C7F8].pinMtx[i] = mtx;
        }
    }

    RPBowBallModel* pBall = pScene->pObjMgr->entities.balls[0];
    f32 size = gBowlingPhysicsData.field_110;
    nw4r::math::MTX34 ballMtx = pScene->pLane->throwContext.ballMtx;
    pBall->mtx = ballMtx;
    pBall->field_0x74 = size;
    pBall->alpha = pScene->pCamTransform->fn_8031B388();

    pScene->pCamTransform->ctSub.vec0 =
        fn_8031FCB4(reinterpret_cast<const RPBowAimCircle*>(pScene->pHolder)) -
        nw4r::math::VEC3(pScene->angle, 0.0f, 0.0f);

    RPBowLane* pLane = pScene->pLane;
    RPBowCamera* pCam = pScene->pCamTransform;
    pCam->ctSub.target = nw4r::math::VEC3(
        pLane->throwContext.ballMtx._03, pLane->throwContext.ballMtx._13,
        pLane->throwContext.ballMtx._23);
    fn_8031B3F4(pScene->pCamTransform);

    int slot;
    if (IsThrowView(pScene->pCamTransform)) {
        slot = pScene->angle < 0.1f ? 0 : 2;
    } else {
        slot = -1;
    }
    pScene->pObjMgr->entities.alleyModels->mCurrentSlotIndex = slot;

    int modelNo = 0;
    int pinNo = 0;
    nw4r::math::MTX34* pView = pScene->pObjMgr->processCamera(
        pScene->pCamTransform->projection, pScene->pCamTransform);

    for (int i = 0; i < 10; i++) {
        const RPBowLane* pLane = pScene->pLane;
        int count = pLane->pinCount;
        if (i >= count ? false : pLane->pPinManager->pPinBodies[i]->isActive) {
            RPBowPinModel* pModel = static_cast<RPBowPinModel*>(ENTITIES(pScene)[modelNo + ENTITY_PIN_MODEL]);
            if ((i >= count ? false : pLane->pPinManager->pPinBodies[i]->isActive) &&
                modelNo < 7) {
                nw4r::math::MTX34 mtx;
                nw4r::math::MTX34* pMtx =
                    GetPinMtx(pLane, i, count, &mtx);
                u32 near = IsThrowView(pScene->pCamTransform);
                pModel->calculatePinTransforms(
                    pinNo, pScene->pLane->VF_0x14(), pView, pMtx,
                    reinterpret_cast<nw4r::math::MTX34*>(near));
                if (++pinNo == 10) {
                    pinNo = 0;
                    modelNo++;
                }
            }
        }
    }
    static_cast<RPBowPinModel*>(ENTITIES(pScene)[modelNo + ENTITY_PIN_MODEL])->hideExcessPins(pinNo);
    pinNo = 0;
    modelNo++;

    int gateNo = ENTITY_GATE;
    for (int i = 0; i < 48; i++) {
        ObstacleInstance* pInst = &pScene->pObstacleMgr->obstacles[i];
        if (pInst->active) {
            const PhysicsBodyState& st = pInst->body.state;
            SetPinMtx(gateMtx, st.basisX.x, st.basisY.x, st.basisZ.x, st.position.x,
                      st.basisX.y, st.basisY.y, st.basisZ.y, st.position.y,
                      st.basisX.z, st.basisY.z, st.basisZ.z, st.position.z);
            GetGate(pScene->pObjMgr, gateNo)->updateBlurTransform(&gateMtx, pInst->baseScale);
            gateNo++;
        }
    }

    f32 rightShift = 17.23f;
    f32 leftShift = 16.47f;
    int current = pScene->pStatus->current;
    int first = current - 11;
    int last = current + 11;
    f32 offset = 6.0f * -(rightShift + leftShift);
    if (current & 1) {
        offset += rightShift;
    }
    for (int i = first; i < last; i++) {
        if ((i - first) & 1) {
            offset += leftShift;
        } else {
            offset += rightShift;
        }
        offsets[i + 16] = offset;
    }

    for (int dist = 1; dist < 11; dist++) {
        for (int side = 0; side < 2; side++) {
            int lane = pScene->GetSideLane(side, dist);

            if (lane >= 0 && lane < 20) {
                for (int i = 0; i < pScene->snapshots[lane].pinCount; i++) {
                    RPBowPinModel* pModel =
                        static_cast<RPBowPinModel*>(ENTITIES(pScene)[modelNo + ENTITY_PIN_MODEL]);
                    if (modelNo < 7) {
                        savedPinMtx = pScene->snapshots[lane].pinMtx[i];
                        savedPinMtx._03 += offsets[lane + 16];
                        pModel->calculatePinTransforms(
                            pinNo, pScene->pLane->VF_0x14(), pView, &savedPinMtx, NULL);
                        if (++pinNo == 10) {
                            pinNo = 0;
                            modelNo++;
                        }
                    }
                }

                if (lane != pScene->pStatus->current - 1 &&
                    lane != pScene->pStatus->current + 1) {
                    for (int i = 0; i < pScene->snapshots[lane].obstacleCount; i++) {
                        if (gateNo < ENTITY_GATE_END) {
                            RPBowGate* pGate = GetGate(pScene->pObjMgr, gateNo);
                            gateNo++;
                            savedGateMtx = pScene->snapshots[lane].obstacleMtx[i];
                            savedGateMtx._03 += offsets[lane + 16];
                            pGate->updateBlurTransform(
                                &savedGateMtx, pScene->snapshots[lane].obstacleScale[i]);
                        }
                    }
                }
            }
        }
    }

    for (; modelNo < 7; modelNo++) {
        static_cast<RPBowPinModel*>(ENTITIES(pScene)[modelNo + ENTITY_PIN_MODEL])->hideExcessPins(pinNo);
        pinNo = 0;
    }

    for (; gateNo < ENTITY_GATE_END; gateNo++) {
        // A scale of zero hides the gate, so the matrix does not matter
        GetGate(pScene->pObjMgr, gateNo)->updateBlurTransform(&hiddenMtx, 0.0f);
    }

    pScene->pObjMgr->renderEntities(pScene->pCamTransform->projection,
                                    pScene->pCamTransform);
    fn_8032F6F8(pScene->pUi);
    return pScene->mode == 9;
}

/**
 * @brief Runs debug actions for the scene
 */
void fn_803449B8(RPBowStartScene* pScene, u32 state, int action) {
    if (action == 2) {
        pScene->pObjMgr->updateRenderModeAlpha(
            state, pScene->pCamTransform->fn_8031B3C0());
    }

    if (state == 1 && action == 6) {
        pScene->pObjMgr->updateAllEntities();
        fn_803415A4(pScene->pLane);
        if (pScene->mode == 2) {
            fn_80320EF8(pScene->pModeOwner);
        }
    }

    if (state == 4 && action == 3) {
        fn_8032F514(pScene->pUi);
        fn_80320EFC(pScene->pModeOwner);
    }
}

// The obstacles of a neighbouring lane follow those of the current one
static inline ObstacleInstance* GetSide(RPBowChallengeDataManager* pMgr, int side) {
    return &pMgr->obstacles[(side + 1) * 16];
}

/**
 * @brief Places the neighbouring lanes' obstacles and resets the pins
 *
 * TODO: Near-match (two swapped pairs). In the obstacle loop, i++ is scheduled
 * before the load of mtx._13, and after it in the original.
 */
void fn_80344650(RPBowStartScene* pScene, s32 status, u32 pos, int arg) {
    pScene->pLane->laneXOffset = pScene->angle;
    pScene->pObstacleMgr->resetLaneObstacles(status, pos, pScene->angle);

    f32 rightShift = 17.23f;
    f32 leftShift = 16.47f;
    ObstacleInstance* pInst;
    for (int side = 0; side < 2; side++) {
        pInst = GetSide(pScene->pObstacleMgr, side);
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

                pInst[i].body.fn_80329088(10.0f, 0.5f, 1.0f, 0.0f);
                pInst[i].body.state.position = nw4r::math::VEC3(mtx._03, mtx._13, mtx._23);
                pInst[i].body.state.basisX = nw4r::math::VEC3(mtx._00, mtx._10, mtx._20);
                pInst[i].body.state.basisY = nw4r::math::VEC3(mtx._01, mtx._11, mtx._21);
                pInst[i].body.state.basisZ = nw4r::math::VEC3(mtx._02, mtx._12, mtx._22);
                pInst[i].baseScale = pScene->snapshots[lane].obstacleScale[i];
                pInst[i].active = 1;
            }
        }
    }

    pScene->pObstacleMgr->updateObstacleCollisionBounds();
    // The lane status at 0x20CC is not named in the header yet
    *reinterpret_cast<s32*>(static_cast<RPBowLaneNagitaoshi*>(pScene->pLane)->pad_0x20CC) = status;

    PinStatus pins;
    UpdatePinHitState(&pins, pScene->pObstacleMgr, status, pos);
    pScene->pLane->fn_80327330(&pins);
    pScene->pLane->resetPinSetterState(0);
    RPBowLane* pLane = pScene->pLane;
    pLane->field_1EC4 = 0;
    pLane->field_1EC0 = 0;

    PinStatus copy;
    PinStatus hit;
    UpdatePinHitState(&hit, pScene->pObstacleMgr, status, pos);
    copy = hit;
    pScene->pStatus->SetPins(copy);

    if (arg) {
        pScene->pHolder->reset(0, 1);
    } else {
        pScene->pHolder->reset(1, 0);
    }
}

/**
 * @brief Starts a throw turn and keeps the ball matrix in step
 */
void fn_80344400(RPBowStartScene* pScene) {
    if (pScene->step == 0) {
        pScene->angle = (pScene->pStatus->GetStatus() & 1) ? 17.5f : 0.0f;
        pScene->pCamTransform->ctSub.offsetX = pScene->angle;

        RPBowLaneStatusView* pStatus = pScene->pStatus;
        pStatus->current = pStatus->GetStatus();

        RPBowCamera* pCam = pScene->pCamTransform;
        if (pCam->state != 2) {
            pCam->state = (BowlingCameraStates)2;
            pCam->counter = -1;
            pCam->animFinished = false;
        }

        pScene->pHolder->reset(0, 1);
        pScene->pLane->throwContext.throwState = 0;
        RPBowSequenceUi* pStartUi = pScene->pUi;
        pStartUi->visible = 1;
        pStartUi->done = 0;
        fn_80347C9C(pScene->pControllers, RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer());
        pScene->pHolder->mCurrentGroup = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
        RPBowBallModel* pBall = pScene->pObjMgr->entities.balls[0];
        s32 playerNo = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
        pBall->index = pScene->pControllers->directions[playerNo];
        fn_80345D88(pScene, pScene->pPositions[RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer()]);
        pScene->started = 1;
        pScene->pObjMgr->entities.alleyModels->mSceneFlags = 8;
    }

    RPBowSequenceUi* pUi = pScene->pUi;
    if (pUi->done) {
        pUi->visible = 0;
        pUi->done = 0;
        pScene->mode = 1;
        pScene->step = -1;
        pScene->pObjMgr->entities.alleyModels->mSceneFlags = 1;
    }

    pScene->pCamTransform->fn_8031B3C0();
    fn_8031F28C(pScene->pHolder, 0);
    pScene->pLane->throwContext.ballMtx = fn_8031EFE4(pScene->pHolder);
}

// Shows a lane
static inline void StartStageView(RPBowCamera* pCam, int stage) {
    SetCamState(pCam, 7);
    pCam->trainingLaneIndex = stage;
}

/**
 * @brief Shows the lane of the next throw
 */
void fn_80343F84(RPBowStartScene* pScene) {
    if (pScene->step == 0) {
        pScene->angle = (pScene->pStatus->GetStatus() & 1) ? 17.5f : 0.0f;
        pScene->pCamTransform->ctSub.offsetX = pScene->angle;

        RPBowLaneStatusView* pStatus = pScene->pStatus;
        pStatus->current = pStatus->GetStatus();

        StartStageView(pScene->pCamTransform, pScene->pStatus->GetStatus());
        pScene->pUi->SetNextLaneHint(true);
        s32 status = pScene->pStatus->GetStatus();
        s32 currentNo = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
        fn_80344650(pScene, status, pScene->pPositions[currentNo], 1);
        pScene->value1C7F4 = 0.0f;
        pScene->value1C7F0 = 0.0f;

        fn_80347C9C(pScene->pControllers, RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer());
        pScene->pHolder->mCurrentGroup = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
        RPBowBallModel* pBall = GetBall(pScene->pObjMgr, 0);
        s32 playerNo = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
        pBall->index = pScene->pControllers->directions[playerNo];

        if (pScene->special) {
            RPSndAudioMgr::GetInstance()->startWaveSound("FANFARE_Training_Kabeyoke");
        } else {
            RPSndAudioMgr::GetInstance()->startWaveSound("FANFARE_Training_SpareGet");
        }
    }

    BOOL done = FALSE;
    if (fn_80347AC4(pScene->pControllers) && pScene->step > 10) {
        RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
            "SE_TR_Common_Sports_DemoSkipButton",
            fn_80347B0C(pScene->pControllers));
        RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
            "SE_TR_Common_Sports_DemoSkipButton_TVSP",
            fn_80347B0C(pScene->pControllers));
        done = TRUE;
    }

    if (pScene->step == 600) {
        done = TRUE;
    }

    if (done) {
        pScene->ChangeMode(2);
        pScene->pUi->SetNextLaneHint(false);
        pScene->pUi->SetScoreHint(false);
    }

    pScene->pCamTransform->fn_8031B3C0();
    fn_8031F28C(pScene->pHolder, 0);
    pScene->pLane->throwContext.ballMtx = fn_8031EFE4(pScene->pHolder);
}

/**
 * @brief Runs the aim step of a throw turn
 */
void fn_803433E4(RPBowStartScene* pScene) {
    if (pScene->step == 0) {
        SetCamState(pScene->pCamTransform, 3);
        fn_80347C9C(pScene->pControllers, RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer());
        fn_803231A4(pScene->pModeOwner, pScene->pControllers,
                    pScene->pModeHolder, pScene->pLane, pScene->pHolder,
                    pScene->pPositions[RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer()],
                    pScene->angle);

        pScene->pModeOwner->SetPose(pScene->value1C7F0 + pScene->angle,
                                    pScene->value1C7F4);

        s32 status = pScene->pStatus->GetStatus();
        s32 currentNo = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
        fn_80344650(pScene, status, pScene->pPositions[currentNo], 0);

        if (pScene->started) {
            pScene->pUi->SetWaitHint(1);
            pScene->pControllers->enabled = 0;
        } else {
            pScene->pUi->SetTurnHint(1);
            pScene->pUi->SetAimHint(1);
            if (pScene->special) {
                RPSndAudioMgr::GetInstance()->startStreamOnce(0x41);
            } else {
                RPSndAudioMgr::GetInstance()->startStreamOnce(0x43);
            }
            RPSndAudioMgr::GetInstance()->stopWaveSound(0x19);
        }

        pScene->idleCount = 0;
        pScene->streamStopped = 0;
    } else if (pScene->started) {
        RPBowSequenceUi* pUi = pScene->pUi;
        if (pUi->done) {
            pUi->SetWaitHint(0);
            pScene->pUi->SetTurnHint(1);
            pScene->pUi->SetAimHint(1);
            pScene->pControllers->enabled = 1;
            pScene->started = 0;
            RPSndAudioMgr::GetInstance()->stopWaveSound(0x19);
        }
    }

    fn_80322B68(pScene->pModeOwner, FALSE, -1.0f, -1.0f);

    RPBowSequenceAim* pAim = pScene->pModeOwner;
    pScene->value1C7F0 = pAim->position - pScene->angle;
    pScene->value1C7F4 = pAim->rotation;
    pScene->pHolder->mSubData.mRotY = pAim->rotation;
    CamFields(pScene->pCamTransform)->rotation = pScene->pModeOwner->rotation;
    pScene->pHolder->mSubData.mOffsetX = pScene->pModeOwner->position;
    CamFields(pScene->pCamTransform)->position =
        pScene->pModeOwner->position - pScene->angle;
    CamFields(pScene->pCamTransform)->fast = pScene->pModeOwner->fast;
    pScene->pUi->fast = pScene->pModeOwner->fast;

    if (!pScene->started) {
        pScene->pUi->SetAimHint(pScene->pModeOwner->fast == 0);
        pScene->pUi->SetTurnHint(pScene->pModeOwner->fast == 0);
    }

    if (pScene->pCamTransform->fn_8031B3C0() > 0.02f || pScene->step < 10) {
        pScene->pCamTransform->fn_8031B3C0();
        fn_8031F28C(pScene->pHolder, 0);
    }

    fn_8032212C(pScene->pModeOwner);

    pAim = pScene->pModeOwner;
    if (pAim->locked) {
        SetCamState(pScene->pCamTransform, 4);
        pScene->pUi->SetModeHint(0, 0);
        pScene->pModeVal->SetPauseEnable(FALSE);
    } else if (!pScene->started) {
        pScene->pUi->SetModeHint(1, pAim->turnMode == 1);
    }

    if (pScene->pModeOwner->thrown) {
        pScene->pUi->SetAimHint(0);
        pScene->pUi->SetTurnHint(0);
        if (pScene->pModeOwner->released) {
            RPBowCamera* pCam = pScene->pCamTransform;
            SetCamState(pCam, 5);
            CamFields(pCam)->follow = 0;
            pScene->mode = 3;
            pScene->step = -1;
            pScene->pModeVal->SetPauseEnable(TRUE);
        } else {
            RPBowSequenceCamera* pCam = CamFields(pScene->pCamTransform);
            pCam->blend = 1.0f;
            pCam->target = -1;
        }
    }

    if (pScene->pLane->throwContext.pad_0xE0[0x18]) {
        pScene->pModeVal->SetPauseEnable(TRUE);
        pScene->mode = 3;
        pScene->step = -1;
    }

    RPBowThrowLine* pGuide = pScene->pObjMgr->entities.trajectoryGuide;
    if (pScene->step == 0) {
        pGuide->reset();
    }

    pAim = pScene->pModeOwner;
    SetGuideAim(pGuide, pAim->GetPosition(), pAim->GetRotation(),
                pAim->turnMode == 1, pAim->IsFast(), pScene->angle, 6.8f);
    pGuide->mIsVisible = !pScene->pModeOwner->locked && !pScene->started;

    if (pScene->pModeOwner->thrown) {
        pScene->pUi->SetIdleHint(0);
    } else {
        pScene->idleCount++;
        pScene->pUi->ready = fn_80322114(pScene->pModeOwner);

        if ((int)fn_80347A80(pScene->pControllers) == 0) {
            if (pScene->pModeOwner->fast) {
                pScene->idleCount = 0;
            }

            if (pScene->idleCount > 40 && !pScene->pModeOwner->locked &&
                !pScene->started) {
                pScene->pUi->SetIdleHint(1);
            } else {
                pScene->pUi->SetIdleHint(0);
            }
        } else if (!pScene->pUi->idleHint) {
            if (HasInput(pScene->pControllers)) {
                pScene->idleCount = 0;
            }
            if (pScene->idleCount == 300) {
                pScene->pUi->SetIdleHint(1);
            }
        } else if (pScene->idleCount > 390) {
            if (HasInput(pScene->pControllers)) {
                pScene->pUi->SetIdleHint(0);
                pScene->idleCount = 0;
            }
        }
    }

    if (!pScene->streamStopped &&
        (pScene->pLane->throwContext.pad_0xE0[0x19] ||
         pScene->pLane->throwContext.flag_0xA9)) {
        RPSndAudioMgr::GetInstance()->stopStream(5);
        pScene->streamStopped = 1;
    }

    if (pScene->pLane->fn_80324B10()) {
        pScene->pModeVal->SetPauseEnable(TRUE);
        if (!pScene->streamStopped) {
            RPSndAudioMgr::GetInstance()->stopStream(5);
        }

        nw4r::math::MTX34& rBall = pScene->pLane->throwContext.ballMtx;
        nw4r::math::VEC3 ballPos(rBall._03, rBall._13, rBall._23);
        pScene->keepPose = ballPos.z > -180.0f;
        if (pScene->pStatus->option) {
            pScene->keepPose = 0;
        }

        pScene->pUi->SetWaitHint(0);
        pScene->pUi->SetTurnHint(0);
        pScene->pUi->SetAimHint(0);
        pScene->mode = 4;
        pScene->step = -1;

        PinStatus pins;
        PinStatus result;
        fn_80324994(&result, pScene->pLane);
        pins = result;
        pScene->pStatus->RecordThrow(pins);
        if (!pScene->keepPose) {
            fn_8034588C(pScene);
        }
    }
}

static inline void ResetThrow(RPBowLane* pLane) {
    pLane->throwContext.pad_0xAC[0] = 1;
    pLane->throwContext.field_0x58 = 0;
    pLane->throwContext.field_0x104 = 0;
}

static inline nw4r::math::VEC3 GetBallPos(const RPBowLane* pLane) {
    const nw4r::math::MTX34& rBall = pLane->throwContext.ballMtx;
    return nw4r::math::VEC3(rBall._03, rBall._13, rBall._23);
}

/**
 * @brief Shows the result of a throw and lets the player skip it
 */
void fn_80342E9C(RPBowStartScene* pScene) {
    if (pScene->step == 0) {
        if (!pScene->keepPose) {
            ResetThrow(pScene->pLane);
        }
        pScene->pUi->SetScoreHint(true);
        pScene->wasBlocked = 0;
    }

    pScene->pLane->resetPinSetterState(0);

    BOOL done = FALSE;
    if (pScene->keepPose) {
        if (pScene->step == 0) {
            pScene->pUi->SetMissHint(true);
        }
        if (pScene->step > 180) {
            done = TRUE;
        }
    } else {
        if (pScene->pStatus->flagAF) {
            if (pScene->step == 0) {
                if (!pScene->special) {
                    SetCamState(pScene->pCamTransform, 17);
                } else {
                    SetCamState(pScene->pCamTransform, 16);
                }
                ResetThrow(pScene->pLane);
            } else if (pScene->pLane->throwContext.pad_0xE0[0x19]) {
                pScene->pUi->SetClearHint(true);
            }
        } else if (pScene->step == 0) {
            if (!pScene->special) {
                SetCamState(pScene->pCamTransform, 17);
            } else {
                SetCamState(pScene->pCamTransform, 16);
            }
            ResetThrow(pScene->pLane);
            pScene->pUi->SetMissHint(true);
        }

        if (pScene->pLane->fn_80324B10() && pScene->step > 120) {
            done = TRUE;
        }

        nw4r::math::VEC3 ballPos = GetBallPos(pScene->pLane);
        int blocked = pScene->pObstacleMgr->checkObstacleCollision(
            pScene->pStatus->current, &ballPos);
        pScene->pLane->throwContext.pad_0xD0[0] = blocked;

        if (pScene->wasBlocked && !blocked && pScene->pStatus->flagAF) {
            nw4r::math::VEC3 passPos = GetBallPos(pScene->pLane);
            if (pScene->pObstacleMgr->checkObstaclePassed(
                    pScene->pStatus->current, &passPos)) {
                pScene->pUi->SetClearHint(true);
            }
        }

        if (!pScene->wasBlocked && blocked) {
            static_cast<RPBowLaneSound*>(pScene->pLane->unkPtr_0x1C)->VF_0x60(0, 0);
        }
        pScene->wasBlocked = blocked;
    }

    if (pScene->option) {
        done = FALSE;
    }

    if (pScene->step > 5 && fn_80347AC4(pScene->pControllers)) {
        RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
            "SE_TR_Common_Sports_DemoSkipButton",
            fn_80347B0C(pScene->pControllers));
        RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
            "SE_TR_Common_Sports_DemoSkipButton_TVSP",
            fn_80347B0C(pScene->pControllers));
        done = TRUE;
    }

    if (done) {
        if (pScene->pStatus->flagAC) {
            if (pScene->pStatus->flagB0) {
                pScene->ChangeMode(5);
            } else {
                pScene->ChangeMode(6);
            }
        } else if (pScene->pStatus->flagAD) {
            pScene->ChangeMode(1);
        } else {
            pScene->ChangeMode(2);
        }

        pScene->pUi->SetScoreHint(false);
        pScene->pUi->SetUnusedHint(false);
        pScene->pUi->SetClearHint(false);
        pScene->pUi->SetMissHint(false);
        pScene->flag1C7ED = 0;
    }
}

} // extern "C"

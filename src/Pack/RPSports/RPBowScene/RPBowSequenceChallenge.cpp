#include <Pack/RPSports/RPBowScene/RPBowSequenceChallenge.h>
#include <Pack/RPSports/RPBowScene/RPBowCamera.h>
#include <Pack/RPSports/RPBowScene/RPBowChallengeDataManager.h>
#include <Pack/RPSports/RPBowScene/RPBowField.h>
#include <Pack/RPSports/RPBowScene/RPBowGate.h>
#include <Pack/RPSports/RPBowScene/RPBowLane.h>
#include <Pack/RPSports/RPBowScene/RPBowLaneChallenge.h>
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

extern "C" void RPBowLaneChallengeDebugDraw(void* pLane);
extern "C" void fn_80320EF8(void* pLaneData);
extern "C" void RPBowDirectorDrawDebug(void* pGameMode);
extern "C" void RPBowCtrlDrawDebug(void* pLaneData);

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

    void SetPins(PinStatus p) { pins = p; }
    inline void RecordThrow(PinStatus result);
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

// The lane that is dist lanes to one side of the current one
static inline int GetSideLane(const RPBowSequenceChallenge* pScene, int side, int dist) {
    if (side == 0) {
        return dist + pScene->pStatus->current;
    }
    return pScene->pStatus->current - dist;
}

// The poses of the current lane
static inline RPBowLaneSnapshot& CurrentSnapshot(RPBowSequenceChallenge* pScene) {
return pScene->snapshots[pScene->pStatus->GetCurrent()];
}

extern "C" void fn_8031F28C(RPBowPlayer* pHolder, int arg);
extern "C" nw4r::math::MTX34 fn_8031EFE4(RPBowPlayer* pHolder);
extern "C" bool RPBowRemoteIsTriggerSkip(RPBowSequenceControllers* pController);
extern "C" int RPBowRemoteGetChannelFlag(RPBowSequenceControllers* pController);
extern "C" nw4r::math::VEC3 fn_8031FCB4(const RPBowAimCircle* pCircle);
extern "C" void RPBowCameraUpdate(RPBowCamera* pCam);
extern "C" void fn_80315990(u8 paused);
extern "C" void RPBowLaneChallengeUpdate(void* pLane);
extern "C" void RPBowDirectorUpdate(RPBowSequenceUi* pUi);
extern "C" nw4r::math::MTX34 RPBowLaneChallengeStepPin(RPBowLane* pLane, PhysicsBody* pBody);
extern "C" void fn_80342E9C(RPBowSequenceChallenge* pScene);
extern "C" void fn_803433E4(RPBowSequenceChallenge* pScene);
extern "C" void fn_80343F84(RPBowSequenceChallenge* pScene);
extern "C" void fn_80344400(RPBowSequenceChallenge* pScene);

extern "C" void RPBowRemoteSetPlayer(RPBowSequenceControllers* pCtrl,
                                     s32 playerNo);
extern "C" void fn_80345D88(RPBowSequenceChallenge* pScene, u8 pos);
PinStatus GetStagePins(RPBowChallengeDataManager* pMgr, u32 status, u32 pos);
extern "C" void RPBowRemoteSelectBalls(RPBowSequenceControllers* pCtrl);
extern "C" void RPBowDirectorReset(void* pGameMode);
extern "C" void RPBowDirectorSetChallengeScore(void* pGameMode, void* pModeVal,
                                               void* pMode);
extern "C" void RPBowCtrlReset(void* pOwner, void* pController, void* pHolder,
                               void* pLane, void* pData, u8 flag, f32 value);

PinStatus RPBowLaneGetStandingPins(RPBowLane* pLaneContext);
extern "C" void fn_80344650(RPBowSequenceChallenge* pScene, s32 status, u32 pos, int arg);
extern "C" void fn_8034588C(RPBowSequenceChallenge* pScene);

// Records whether a throw cleared the lane, and moves to the next frame
inline void RPBowLaneStatusView::RecordThrow(PinStatus result) {
    RPBowFrameRecord* pFrame = &frames[index];
    u8 cleared = 0;
    if (result.getStandingPinCount() == 0) {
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

/**
 * @brief Sets up the game flow and creates its sound actor
 */
extern "C" void fn_80346440(RPBowSequenceChallenge* pScene, RPSportsBaseScene* pBaseScene,
                 RPBowSequenceControllers* pControllers,
                 RPBowObjManager* pObjMgr, RPBowSequenceUi* pUi,
                 RPBowPlayer* pPlayer, RPBowCamera* pCamera,
                 RPBowLaneStatusView* pStatus, RPBowSequenceAim* pAim,
                 RPBowLaneChallenge* pLane, void* pModeHolder,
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
void RPBowSequenceChallenge::StartGame(int, u8 debugStop, u8* pPositions,
                                       u8 allStrike, int stage, int limit,
                                       bool training) {
    if (RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer() == 0) {
        RPBowRemoteSelectBalls(pControllers);
    }

    pLane->mpObstacleMgr = pObstacleMgr;
    fn_80345D88(this, *pPositions);

    if (training) {
        mode = 0;
        step = -1;
    } else {
        mode = 1;
        step = -1;
    }
    step = 0;

    RPBowLaneStatusView* pStatus;
    bool special;
    s32 direction;
    s32 currentNo = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
    direction = pControllers->ballTypes[currentNo];
    pStatus = this->pStatus;
    special = this->special;
    pStatus->kind = 4;
    pStatus->index = 0;
    std::memset(pStatus->work, 0, sizeof(pStatus->work));
    pStatus->flagAC = 0;
    pStatus->flagAD = 0;
    pStatus->flagAF = 0;
    pStatus->current = pStatus->GetStatus();
    pStatus->option = allStrike;
    pStatus->forced = stage;
    pStatus->limit = limit >= 0 ? limit + 1 : 20;
    pStatus->current = pStatus->GetStatus();
    pStatus->flagD4 = special;
    pStatus->playerNo = 0;
    pStatus->direction = direction;

    this->pStatus->playerNo = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
    angle = (this->pStatus->GetStatus() & 1) ? 17.5f : 0.0f;
    fn_80344650(this, this->pStatus->GetStatus(), *pPositions, 1);

    RPBowDirectorReset(pUi);
    RPBowDirectorSetChallengeScore(pUi, pModeVal, this->pStatus);
    RPBowCtrlReset(pModeOwner, pControllers, pModeHolder,
                   pLane, pHolder, *pPositions, angle);

    pCamTransform->resetCameraTransform();
    pCamTransform->isSpinControl = this->special;
    option = debugStop;
    pCamTransform->ctSub.offsetX = angle;

    for (int i = 0; i < 4; i++) {
        pObjMgr->setLaneGroupVisibility(i, pPositions[i]);
    }

    this->pPositions = pPositions;
    flag1C7ED = 0;
    pObjMgr->setAlternateMode(0);
    pObjMgr->bDrawPropsActive = 1;
    pLane->replaySaveZ = this->special ? -5.0f : -9999.0f;
    value1C7F4 = 0.0f;
    value1C7F0 = 0.0f;
    value1C7F8 = -1;
    restart = training;

    RPBowRemoteSetPlayer(pControllers,
                         RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer());
    pHolder->mCurrentGroup = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
    RPBowBallModel* pBall = pObjMgr->entities.balls[0];
    s32 playerNo = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
    pBall->index = pControllers->ballTypes[playerNo];
    started = 1;
}

void RPBowSequenceChallenge::EndGame() {}

/**
 * @brief Saves the pin and obstacle poses of every lane
 */
void fn_80345D88(RPBowSequenceChallenge* pScene, u8 pos) {
    for (int lane = 0; lane < 20; lane++) {
        pScene->pLane->laneXOffset = 0.0f;
        pScene->pObstacleMgr->resetLaneObstacles(lane, pos, 0.0f);
        pScene->pObstacleMgr->updateObstacleCollisionBounds();

        PinStatus pins = GetStagePins(pScene->pObstacleMgr, lane, pos);
        pScene->pLane->SetPins(&pins);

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
void fn_8034588C(RPBowSequenceChallenge* pScene) {
    int n = 0;
    for (int i = 0; i < 10; i++) {
        RPBowLane* pLane = pScene->pLane;
        int count = pLane->pinCount;
        if (i >= count ? false : pLane->pPinManager->pPinBodies[i]->isActive) {
            CurrentSnapshot(pScene).pinMtx[n] = GetPinMtx(pLane, i, count);
            CurrentSnapshot(pScene).pinMtx[n]._03 -= pScene->angle;

            nw4r::math::MTX34 mtx = CurrentSnapshot(pScene).pinMtx[n];
            CurrentSnapshot(pScene).pinBodies[n] =
                *pScene->pLane->pPinManager->pPinBodies[i];
            CurrentSnapshot(pScene).pinBodies[n].state.position =
                nw4r::math::VEC3(mtx._03, mtx._13, mtx._23);
            CurrentSnapshot(pScene).pinBodies[n].state.basisX =
                nw4r::math::VEC3(mtx._00, mtx._10, mtx._20);
            CurrentSnapshot(pScene).pinBodies[n].state.basisY =
                nw4r::math::VEC3(mtx._01, mtx._11, mtx._21);
            CurrentSnapshot(pScene).pinBodies[n].state.basisZ =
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
            CurrentSnapshot(pScene).obstacleScale[m] = pInst->baseScale;
            CurrentSnapshot(pScene).obstacleMtx[m] = mtx;
            CurrentSnapshot(pScene).obstacleMtx[m]._03 -= pScene->angle;
            m++;
        }
    }
}

// Gives the score to the current player and shows the results
static inline void FinishTraining(RPBowSequenceChallenge* pScene) {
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
BOOL RPBowSequenceChallenge::Update() {
    f32 offsets[32];
    nw4r::math::MTX34 gateMtx;
    nw4r::math::MTX34 savedPinMtx;
    nw4r::math::MTX34 savedGateMtx;
    nw4r::math::MTX34 hiddenMtx;

    bool needsReset = pObstacleMgr->needsReset;
    pObstacleMgr->needsReset = false;
    if (needsReset) {
        s32 status = pStatus->GetStatus();
        s32 currentNo = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
        fn_80344650(this, status, pPositions[currentNo], 0);
    }

    pHolder->mSubData.mOffsetZ = gBowlingPhysicsData.field_1C;
    pModeOwner->startZ = gBowlingPhysicsData.field_1C;
    this->pLane->remoteFlag = RPBowRemoteGetChannelFlag(pControllers);
    this->pUi->channelFlag = RPBowRemoteGetChannelFlag(pControllers);

    BOOL active = FALSE;
    if (pModeVal->GetWipeText3D()->IsSceneEnd() ||
        pModeVal->GetWipeText3D()->IsSceneCovered()) {
        active = TRUE;
    }

    if (active) {
        switch (mode) {
        case 0:
            fn_80344400(this);
            break;
        case 1:
            fn_80343F84(this);
            break;
        case 2:
            fn_803433E4(this);
            break;
        case 3:
            if (step == 0) {
                this->pUi->SetShowTutorial(true);
                skipCount = 0;
                RPSndAudioMgr::GetInstance()->startSystemSe(0x87);
            }

            if (step > 65) {
                if (RPBowRemoteIsTriggerSkip(pControllers)) {
                    this->pUi->SetShowTutorial(false);
                    if (skipCount == 0) {
                        RPSndAudioMgr::GetInstance()->startSystemSe(0x88);
                    }
                    skipCount++;
                }

                RPBowSequenceUi* pUi = this->pUi;
                if (pUi->done) {
                    ChangeMode(2);
                    pUi->SetShowTutorial(false);
                }
            }

            pCamTransform->GetPlayerAlpha();
            fn_8031F28C(pHolder, 0);
            break;
        case 4:
            fn_80342E9C(this);
            break;
        case 7:
            if (step == 0) {
                fn_8032AE9C(reinterpret_cast<RPBowSkillRecord*>(pStatus));
                if (restart) {
                    FinishTraining(this);
                } else if (RPSportsStaticMem::instance() != NULL) {
                    RPSportsStaticMem::instance()->SetCurrentPhysicalScore(
                        static_cast<u16>(pStatus->field_0xDC));
                    RPSportsStaticMem::instance()->ChangePhysicalScene();
                }
            }
            break;
        case 8: {
            if (step == 0) {
                this->pUi->SetChallengeEnd(true);
                RPBowRemoteSetPlayer(pControllers, 0);
            }

            BOOL end = FALSE;
            if (RPBowRemoteIsTriggerSkip(pControllers) && step > 120) {
                end = TRUE;
            }

            if (end) {
                this->pUi->SetChallengeEnd(false);
                ChangeMode(9);
            }
            break;
        }
        case 5:
            if (step == 0) {
                this->pUi->SetShowChallengeClear(true);
            }
            if (step == 150) {
                this->pUi->SetShowChallengeClear(false);
            }
            if (step == 180) {
                ChangeMode(6);
            }
            break;
        case 6:
            if (step == 0) {
                this->pUi->SetShowFinishCaption(true);
            } else if (this->pUi->done) {
                this->pUi->SetShowFinishCaption(false);
                ChangeMode(7);
            }
            break;
        }

        step++;
    } else {
        pCamTransform->GetPlayerAlpha();
        fn_8031F28C(pHolder, 0);
    }

    if (mode <= 6) {
        if (special) {
            pActor->holdSound(0x3CUL);
        } else {
            pActor->holdSound(0x3AUL);
        }
    }

    if (mode == 7 || mode == 8) {
        fn_80315990(1);
    } else {
        fn_80315990(0);
    }

    if (!flag1C7ED) {
        RPBowLaneChallengeUpdate(this->pLane);
    }

    if (value1C7F8 >= 0) {
        for (int i = 0; i < snapshots[value1C7F8].pinCount; i++) {
            nw4r::math::MTX34 mtx = RPBowLaneChallengeStepPin(
                this->pLane,
                &snapshots[value1C7F8].pinBodies[i]);
            snapshots[value1C7F8].pinMtx[i] = mtx;
        }
    }

    RPBowBallModel* pBall = pObjMgr->entities.balls[0];
    f32 size = gBowlingPhysicsData.field_110;
    nw4r::math::MTX34 ballMtx = this->pLane->throwContext.ballMtx;
    pBall->mtx = ballMtx;
    pBall->radius = size;
    pBall->alpha = pCamTransform->GetBallAlpha();

    pCamTransform->ctSub.playerPos =
        fn_8031FCB4(reinterpret_cast<const RPBowAimCircle*>(pHolder)) -
        nw4r::math::VEC3(angle, 0.0f, 0.0f);

    RPBowLane* pLane = this->pLane;
    RPBowCamera* pCam = pCamTransform;
    pCam->ctSub.ballPos = nw4r::math::VEC3(
        pLane->throwContext.ballMtx._03, pLane->throwContext.ballMtx._13,
        pLane->throwContext.ballMtx._23);
    RPBowCameraUpdate(pCamTransform);

    int slot;
    if (IsThrowView(pCamTransform)) {
        slot = angle < 0.1f ? 0 : 2;
    } else {
        slot = -1;
    }
    pObjMgr->entities.alleyModels->mCurrentSlotIndex = slot;

    int modelNo = 0;
    int pinNo = 0;
    nw4r::math::MTX34* pView = pObjMgr->processCamera(
        pCamTransform->projection, pCamTransform);

    for (int i = 0; i < 10; i++) {
        const RPBowLane* pLane = this->pLane;
        int count = pLane->pinCount;
        if (i >= count ? false : pLane->pPinManager->pPinBodies[i]->isActive) {
            RPBowPinModel* pModel = static_cast<RPBowPinModel*>(ENTITIES(this)[modelNo + ENTITY_PIN_MODEL]);
            if ((i >= count ? false : pLane->pPinManager->pPinBodies[i]->isActive) &&
                modelNo < 7) {
                nw4r::math::MTX34 mtx;
                nw4r::math::MTX34* pMtx =
                    GetPinMtx(pLane, i, count, &mtx);
                u32 near = IsThrowView(pCamTransform);
                pModel->calculatePinTransforms(
                    pinNo, this->pLane->GetPinCenterHeight(), pView, pMtx,
                    reinterpret_cast<nw4r::math::MTX34*>(near));
                if (++pinNo == 10) {
                    pinNo = 0;
                    modelNo++;
                }
            }
        }
    }
    static_cast<RPBowPinModel*>(ENTITIES(this)[modelNo + ENTITY_PIN_MODEL])->hideExcessPins(pinNo);
    pinNo = 0;
    modelNo++;

    int gateNo = ENTITY_GATE;
    for (int i = 0; i < 48; i++) {
        ObstacleInstance* pInst = &pObstacleMgr->obstacles[i];
        if (pInst->active) {
            const PhysicsBodyState& st = pInst->body.state;
            SetPinMtx(gateMtx, st.basisX.x, st.basisY.x, st.basisZ.x, st.position.x,
                      st.basisX.y, st.basisY.y, st.basisZ.y, st.position.y,
                      st.basisX.z, st.basisY.z, st.basisZ.z, st.position.z);
            GetGate(pObjMgr, gateNo)->SetTransform(&gateMtx, pInst->baseScale);
            gateNo++;
        }
    }

    f32 rightShift = 17.23f;
    f32 leftShift = 16.47f;
    int current = pStatus->current;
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
            int lane = GetSideLane(this, side, dist);

            if (lane >= 0 && lane < 20) {
                for (int i = 0; i < snapshots[lane].pinCount; i++) {
                    RPBowPinModel* pModel =
                        static_cast<RPBowPinModel*>(ENTITIES(this)[modelNo + ENTITY_PIN_MODEL]);
                    if (modelNo < 7) {
                        savedPinMtx = snapshots[lane].pinMtx[i];
                        savedPinMtx._03 += offsets[lane + 16];
                        pModel->calculatePinTransforms(
                            pinNo, this->pLane->GetPinCenterHeight(), pView, &savedPinMtx, NULL);
                        if (++pinNo == 10) {
                            pinNo = 0;
                            modelNo++;
                        }
                    }
                }

                if (lane != pStatus->current - 1 &&
                    lane != pStatus->current + 1) {
                    for (int i = 0; i < snapshots[lane].obstacleCount; i++) {
                        if (gateNo < ENTITY_GATE_END) {
                            RPBowGate* pGate = GetGate(pObjMgr, gateNo);
                            gateNo++;
                            savedGateMtx = snapshots[lane].obstacleMtx[i];
                            savedGateMtx._03 += offsets[lane + 16];
                            pGate->SetTransform(
                                &savedGateMtx, snapshots[lane].obstacleScale[i]);
                        }
                    }
                }
            }
        }
    }

    for (; modelNo < 7; modelNo++) {
        static_cast<RPBowPinModel*>(ENTITIES(this)[modelNo + ENTITY_PIN_MODEL])->hideExcessPins(pinNo);
        pinNo = 0;
    }

    for (; gateNo < ENTITY_GATE_END; gateNo++) {
        // A scale of zero hides the gate, so the matrix does not matter
        GetGate(pObjMgr, gateNo)->SetTransform(&hiddenMtx, 0.0f);
    }

    pObjMgr->renderEntities(pCamTransform->projection,
                                    pCamTransform);
    RPBowDirectorUpdate(this->pUi);
    return mode == 9;
}

/**
 * @brief Runs debug actions for the scene
 */
void RPBowSequenceChallenge::DebugAction(u32 state, int action) {
    if (action == 2) {
        pObjMgr->updateRenderModeAlpha(
            state, pCamTransform->GetPlayerAlpha());
    }

    if (state == 1 && action == 6) {
        pObjMgr->updateAllEntities();
        RPBowLaneChallengeDebugDraw(pLane);
        if (mode == 2) {
            fn_80320EF8(pModeOwner);
        }
    }

    if (state == 4 && action == 3) {
        RPBowDirectorDrawDebug(pUi);
        RPBowCtrlDrawDebug(pModeOwner);
    }
}

// The obstacles of a neighbouring lane follow those of the current one
static inline ObstacleInstance* GetSide(RPBowChallengeDataManager* pMgr, int side) {
    return &pMgr->obstacles[(side + 1) * 16];
}

/**
 * @brief Places the neighbouring lanes' obstacles and resets the pins
 */
void fn_80344650(RPBowSequenceChallenge* pScene, s32 status, u32 pos, int arg) {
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
                f32 x = mtx._03 + offset;
                mtx._03 = x;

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
    pScene->pLane->mStage = status;

    PinStatus pins = GetStagePins(pScene->pObstacleMgr, status, pos);
    pScene->pLane->SetPins(&pins);
    pScene->pLane->resetPinSetterState(0);
    RPBowLane* pLane = pScene->pLane;
    pLane->replayCount = 0;
    pLane->replaySlot = 0;

    pScene->pStatus->SetPins(GetStagePins(pScene->pObstacleMgr, status, pos));

    if (arg) {
        pScene->pHolder->reset(0, 1);
    } else {
        pScene->pHolder->reset(1, 0);
    }
}

/**
 * @brief Starts a throw turn and keeps the ball matrix in step
 */
void fn_80344400(RPBowSequenceChallenge* pScene) {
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
        pStartUi->showChallengeIntro = 1;
        pStartUi->done = 0;
        RPBowRemoteSetPlayer(
            pScene->pControllers,
            RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer());
        pScene->pHolder->mCurrentGroup = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
        RPBowBallModel* pBall = pScene->pObjMgr->entities.balls[0];
        s32 playerNo = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
        pBall->index = pScene->pControllers->ballTypes[playerNo];
        fn_80345D88(pScene, pScene->pPositions[RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer()]);
        pScene->started = 1;
        pScene->pObjMgr->entities.alleyModels->mSceneFlags = 8;
    }

    RPBowSequenceUi* pUi = pScene->pUi;
    if (pUi->done) {
        pUi->showChallengeIntro = 0;
        pUi->done = 0;
        pScene->mode = 1;
        pScene->step = -1;
        pScene->pObjMgr->entities.alleyModels->mSceneFlags = 1;
    }

    pScene->pCamTransform->GetPlayerAlpha();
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
void fn_80343F84(RPBowSequenceChallenge* pScene) {
    if (pScene->step == 0) {
        pScene->angle = (pScene->pStatus->GetStatus() & 1) ? 17.5f : 0.0f;
        pScene->pCamTransform->ctSub.offsetX = pScene->angle;

        RPBowLaneStatusView* pStatus = pScene->pStatus;
        pStatus->current = pStatus->GetStatus();

        StartStageView(pScene->pCamTransform, pScene->pStatus->GetStatus());
        pScene->pUi->SetShowChallengeStage(true);
        s32 status = pScene->pStatus->GetStatus();
        s32 currentNo = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
        fn_80344650(pScene, status, pScene->pPositions[currentNo], 1);
        pScene->value1C7F4 = 0.0f;
        pScene->value1C7F0 = 0.0f;

        RPBowRemoteSetPlayer(
            pScene->pControllers,
            RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer());
        pScene->pHolder->mCurrentGroup = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
        RPBowBallModel* pBall = GetBall(pScene->pObjMgr, 0);
        s32 playerNo = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
        pBall->index = pScene->pControllers->ballTypes[playerNo];

        if (pScene->special) {
            RPSndAudioMgr::GetInstance()->startWaveSound("FANFARE_Training_Kabeyoke");
        } else {
            RPSndAudioMgr::GetInstance()->startWaveSound("FANFARE_Training_SpareGet");
        }
    }

    BOOL done = FALSE;
    if (RPBowRemoteIsTriggerSkip(pScene->pControllers) && pScene->step > 10) {
        RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
            "SE_TR_Common_Sports_DemoSkipButton",
            RPBowRemoteGetChannelFlag(pScene->pControllers));
        RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
            "SE_TR_Common_Sports_DemoSkipButton_TVSP",
            RPBowRemoteGetChannelFlag(pScene->pControllers));
        done = TRUE;
    }

    if (pScene->step == 600) {
        done = TRUE;
    }

    if (done) {
        pScene->ChangeMode(2);
        pScene->pUi->SetShowChallengeStage(false);
        pScene->pUi->SetThrowResult(false);
    }

    pScene->pCamTransform->GetPlayerAlpha();
    fn_8031F28C(pScene->pHolder, 0);
    pScene->pLane->throwContext.ballMtx = fn_8031EFE4(pScene->pHolder);
}

/**
 * @brief Runs the aim step of a throw turn
 */
void fn_803433E4(RPBowSequenceChallenge* pScene) {
    if (pScene->step == 0) {
        SetCamState(pScene->pCamTransform, 3);
        RPBowRemoteSetPlayer(
            pScene->pControllers,
            RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer());
        RPBowCtrlReset(pScene->pModeOwner, pScene->pControllers,
                       pScene->pModeHolder, pScene->pLane, pScene->pHolder,
                       pScene->pPositions[RPSportsPlayerMgr::GetInstance()
                                              ->GetCurrentPlayer()],
                       pScene->angle);

        pScene->pModeOwner->SetPose(pScene->value1C7F0 + pScene->angle,
                                    pScene->value1C7F4);

        s32 status = pScene->pStatus->GetStatus();
        s32 currentNo = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
        fn_80344650(pScene, status, pScene->pPositions[currentNo], 0);

        if (pScene->started) {
            pScene->pUi->SetShowStartCaption(1);
            pScene->pControllers->enabled = 0;
        } else {
            pScene->pUi->SetShowCount(1);
            pScene->pUi->SetShowPins(1);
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
            pUi->SetShowStartCaption(0);
            pScene->pUi->SetShowCount(1);
            pScene->pUi->SetShowPins(1);
            pScene->pControllers->enabled = 1;
            pScene->started = 0;
            RPSndAudioMgr::GetInstance()->stopWaveSound(0x19);
        }
    }

    RPBowCtrlUpdateAim(pScene->pModeOwner, FALSE, -1.0f, -1.0f);

    RPBowSequenceAim* pAim = pScene->pModeOwner;
    pScene->value1C7F0 = pAim->position - pScene->angle;
    pScene->value1C7F4 = pAim->rotation;
    pScene->pHolder->mSubData.mRotY = pAim->rotation;
    CamFields(pScene->pCamTransform)->aimRotation = pScene->pModeOwner->rotation;
    pScene->pHolder->mSubData.mOffsetX = pScene->pModeOwner->position;
    CamFields(pScene->pCamTransform)->aimPosition =
        pScene->pModeOwner->position - pScene->angle;
    CamFields(pScene->pCamTransform)->isZoomed = pScene->pModeOwner->isZoomed;
    pScene->pUi->isAimZoomed = pScene->pModeOwner->isZoomed;

    if (!pScene->started) {
        pScene->pUi->SetShowPins(pScene->pModeOwner->isZoomed == 0);
        pScene->pUi->SetShowCount(pScene->pModeOwner->isZoomed == 0);
    }

    if (pScene->pCamTransform->GetPlayerAlpha() > 0.02f || pScene->step < 10) {
        pScene->pCamTransform->GetPlayerAlpha();
        fn_8031F28C(pScene->pHolder, 0);
    }

    RPBowCtrlUpdateSwing(pScene->pModeOwner);

    pAim = pScene->pModeOwner;
    if (pAim->isSwingStarted) {
        SetCamState(pScene->pCamTransform, 4);
        pScene->pUi->SetShowMoveExplain(0, 0);
        pScene->pModeVal->SetPauseEnable(FALSE);
    } else if (!pScene->started) {
        pScene->pUi->SetShowMoveExplain(1, pAim->turnMode == 1);
    }

    if (pScene->pModeOwner->isThrown) {
        pScene->pUi->SetShowPins(0);
        pScene->pUi->SetShowCount(0);
        if (pScene->pModeOwner->isMisthrown) {
            RPBowCamera* pCam = pScene->pCamTransform;
            SetCamState(pCam, 5);
            CamFields(pCam)->followBallBehind = 0;
            pScene->mode = 3;
            pScene->step = -1;
            pScene->pModeVal->SetPauseEnable(TRUE);
        } else {
            RPBowSequenceCamera* pCam = CamFields(pScene->pCamTransform);
            pCam->thrown = 1.0f;
            pCam->followFovStage = -1;
        }
    }

    if (pScene->pLane->throwContext.isBallReturned) {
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
                pAim->turnMode == 1, pAim->IsZoomed(), pScene->angle, 6.8f);
    pGuide->mIsVisible = !pScene->pModeOwner->isSwingStarted && !pScene->started;

    if (pScene->pModeOwner->isThrown) {
        pScene->pUi->SetShowGuidance(0);
    } else {
        pScene->idleCount++;
        pScene->pUi->isSwingReady = RPBowCtrlIsReady(pScene->pModeOwner);

        if ((int)RPBowRemoteGetSkillLevel(pScene->pControllers) == 0) {
            if (pScene->pModeOwner->isZoomed) {
                pScene->idleCount = 0;
            }

            if (pScene->idleCount > 40 && !pScene->pModeOwner->isSwingStarted &&
                !pScene->started) {
                pScene->pUi->SetShowGuidance(1);
            } else {
                pScene->pUi->SetShowGuidance(0);
            }
        } else if (!pScene->pUi->showGuidance) {
            if (HasInput(pScene->pControllers)) {
                pScene->idleCount = 0;
            }
            if (pScene->idleCount == 300) {
                pScene->pUi->SetShowGuidance(1);
            }
        } else if (pScene->idleCount > 390) {
            if (HasInput(pScene->pControllers)) {
                pScene->pUi->SetShowGuidance(0);
                pScene->idleCount = 0;
            }
        }
    }

    if (!pScene->streamStopped &&
        (pScene->pLane->throwContext.isPinHit ||
         pScene->pLane->throwContext.isBackWallSoundPlayed)) {
        RPSndAudioMgr::GetInstance()->stopStream(5);
        pScene->streamStopped = 1;
    }

    if (pScene->pLane->IsThrowOver()) {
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

        pScene->pUi->SetShowStartCaption(0);
        pScene->pUi->SetShowCount(0);
        pScene->pUi->SetShowPins(0);
        pScene->mode = 4;
        pScene->step = -1;

        pScene->pStatus->RecordThrow(RPBowLaneGetStandingPins(pScene->pLane));
        if (!pScene->keepPose) {
            fn_8034588C(pScene);
        }
    }
}

static inline void ResetThrow(RPBowLane* pLane) {
    pLane->throwContext.isReplayRequested = 1;
    pLane->throwContext.isOver = 0;
    pLane->throwContext.switchSteps = 0;
}

static inline nw4r::math::VEC3 GetBallPos(const RPBowLane* pLane) {
    const nw4r::math::MTX34& rBall = pLane->throwContext.ballMtx;
    return nw4r::math::VEC3(rBall._03, rBall._13, rBall._23);
}

/**
 * @brief Shows the result of a throw and lets the player skip it
 */
void fn_80342E9C(RPBowSequenceChallenge* pScene) {
    if (pScene->step == 0) {
        if (!pScene->keepPose) {
            ResetThrow(pScene->pLane);
        }
        pScene->pUi->SetThrowResult(true);
        pScene->wasBlocked = 0;
    }

    pScene->pLane->resetPinSetterState(0);

    BOOL done = FALSE;
    if (pScene->keepPose) {
        if (pScene->step == 0) {
            pScene->pUi->SetShowMiss(true);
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
            } else if (pScene->pLane->throwContext.isPinHit) {
                pScene->pUi->SetShowNiceThrow(true);
            }
        } else if (pScene->step == 0) {
            if (!pScene->special) {
                SetCamState(pScene->pCamTransform, 17);
            } else {
                SetCamState(pScene->pCamTransform, 16);
            }
            ResetThrow(pScene->pLane);
            pScene->pUi->SetShowMiss(true);
        }

        if (pScene->pLane->IsThrowOver() && pScene->step > 120) {
            done = TRUE;
        }

        nw4r::math::VEC3 ballPos = GetBallPos(pScene->pLane);
        int blocked = pScene->pObstacleMgr->isBallNearObstacle(
            pScene->pStatus->current, &ballPos);
        pScene->pLane->throwContext.isSlowMotion = blocked;

        if (pScene->wasBlocked && !blocked && pScene->pStatus->flagAF) {
            nw4r::math::VEC3 passPos = GetBallPos(pScene->pLane);
            if (pScene->pObstacleMgr->hasBallPassedObstacles(
                    pScene->pStatus->current, &passPos)) {
                pScene->pUi->SetShowNiceThrow(true);
            }
        }

        if (!pScene->wasBlocked && blocked) {
            static_cast<RPBowLaneSound*>(pScene->pLane->pSoundObject)->VF_0x60(0, 0);
        }
        pScene->wasBlocked = blocked;
    }

    if (pScene->option) {
        done = FALSE;
    }

    if (pScene->step > 5 && RPBowRemoteIsTriggerSkip(pScene->pControllers)) {
        RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
            "SE_TR_Common_Sports_DemoSkipButton",
            RPBowRemoteGetChannelFlag(pScene->pControllers));
        RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
            "SE_TR_Common_Sports_DemoSkipButton_TVSP",
            RPBowRemoteGetChannelFlag(pScene->pControllers));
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

        pScene->pUi->SetThrowResult(false);
        pScene->pUi->SetShowPerfect(false);
        pScene->pUi->SetShowNiceThrow(false);
        pScene->pUi->SetShowMiss(false);
        pScene->flag1C7ED = 0;
    }
}


#include <Pack/RPSports/RPBowScene/RPBowCamera.h>
#include <Pack/RPSports/RPBowScene/RPBowChallengeDataManager.h>
#include <Pack/RPSports/RPBowScene/RPBowField.h>
#include <Pack/RPSports/RPBowScene/RPBowGameModeState.h>
#include <Pack/RPSports/RPBowScene/RPBowLane.h>
#include <Pack/RPSports/RPBowScene/RPBowLaneNagitaoshi.h>
#include <Pack/RPSports/RPBowScene/RPBowObjManager.h>
#include <Pack/RPSports/RPBowScene/RPBowPhysics.h>
#include <Pack/RPSports/RPBowScene/RPBowPinStatus.h>
#include <Pack/RPSports/RPBowScene/RPBowThrowLine.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsBaseScene.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>

#include <cstring>
#include <RPSports/RPSportsCommon/RPSportsPlayer.h>
#include <RPSports/RPSportsCommon/RPSportsPlayerMgr.h>

// NOTE: No official symbols exist for this unit. Names are guesses.
// TODO: Only the empty functions are decompiled.


extern "C" void fn_803460F8() {}

// The scene parts the debug handler touches
struct RPBowDebugSceneB {
    u8 _00[0x4];
    void* pGameMode;                     // at 0x4
    RPBowObjManager* pObjMgr;    // at 0x8
    u8 _0C[0x4];
    RPBowCamera* pCamTransform; // at 0x10
    u8 _14[0x4];
    void* pLaneData;                     // at 0x18
    void* pLane;                         // at 0x1C
    u8 _20[0x1C7B4];
    int mode; // at 0x1C7D4
};

extern "C" void fn_8031641C(RPBowObjManager* pMgr, u32 state, f32 rate);
extern "C" void fn_803415A4(void* pLane);
extern "C" void fn_80320EF8(void* pLaneData);
extern "C" void fn_8032F514(void* pGameMode);
extern "C" void fn_80320EFC(void* pLaneData);

// The lane status the start step reads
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
    u8 _00[0x3];
    bool aimHint; // at 0x3
    u8 _04[0x2];
    u8 idleHint;  // at 0x6
    u8 _07[0xB];
    u8 visible;   // at 0x12
    bool turnHint; // at 0x13
    u8 _14[0x8];
    u8 waitHint;  // at 0x1C
    u8 _1D[0x4];
    u8 modeHint;  // at 0x21
    u8 done;      // at 0x22
    u8 _23[0x2];
    bool turnMode; // at 0x25
    u8 _26[0x6];
    u8 fast;      // at 0x2C
    u8 _2D[0x2];
    u8 ready;     // at 0x2F

    void SetAimHint(bool value) {
        aimHint = value;
        done = 0;
    }
    void SetTurnHint(bool value) {
        turnHint = value;
        done = 0;
    }
    void SetWaitHint(bool value) {
        waitHint = value;
        done = 0;
    }
    void SetIdleHint(bool value) {
        idleHint = value;
        done = 0;
    }
    void SetModeHint(bool value, bool mode) {
        modeHint = value;
        turnMode = mode;
        done = 0;
    }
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
    u8 _08[0x4];
    RPBowThrowLine* pGuide; // at 0xC
    u8 _10[0x20];
    RPBowStartPlayer* pPlayer; // at 0x30
};

struct RPBowStartHolder {
    u8 _00[0x8];
    s32 playerNo; // at 0x8
    u8 _0C[0x3C];
    f32 rotation; // at 0x48
    f32 position; // at 0x4C
};

struct RPBowStartControllers {
    u8 _00[0x8];
    u8 enabled; // at 0x8
    u8 _09[0x3];
    s32 directions[4]; // at 0xC
};

// The aim state (BowlerContext) as this unit uses it
struct RPBowStartAim {
    u8 _00[0x4EC];
    f32 rotation;  // at 0x4EC
    f32 position;  // at 0x4F0
    int turnMode;  // at 0x4F4
    u8 locked;     // at 0x4F8
    u8 thrown;     // at 0x4F9
    u8 released;   // at 0x4FA
    u8 _4FB[0x11];
    u8 fast;       // at 0x50C

    void SetPose(f32 pos, f32 rot) {
        position = pos;
        rotation = rot;
    }
};

// Fields of the camera transform this unit writes
struct RPBowStartCamera {
    u8 _00[0x194];
    f32 blend;      // at 0x194
    f32 position;   // at 0x198
    f32 rotation;   // at 0x19C
    s32 target;     // at 0x1A0
    u8 _1A4[0x4];
    u8 fast;        // at 0x1A8
    u8 _1A9[0x19F];
    u8 follow;      // at 0x348
};

static inline void SetCamState(RPBowCamera* pCam, int state) {
    if (pCam->state != state) {
        pCam->state = (BowlingCameraStates)state;
        pCam->counter = -1;
        pCam->animFinished = false;
    }
}

static inline RPBowStartCamera* CamFields(RPBowCamera* pCam) {
    return reinterpret_cast<RPBowStartCamera*>(pCam);
}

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
    union {
        RPBowStartUi* pUi;             // at 0x4
        void* pGameMode;
    };
    RPBowStartObjects* pObjects;       // at 0x8
    RPBowStartHolder* pHolder;         // at 0xC
    RPBowCamera* pCamTransform; // at 0x10
    RPBowLaneStatusView* pStatus;      // at 0x14
    RPBowStartAim* pModeOwner;         // at 0x18
    RPBowLane* pLane;                // at 0x1C
    void* pModeHolder;                 // at 0x20
    RPBowChallengeDataManager* pObstacleMgr; // at 0x24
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
    u8 keepPose;   // at 0x1C7EE
    u8 _1C7EF;
    f32 value1C7F0; // at 0x1C7F0
    f32 value1C7F4; // at 0x1C7F4
    s32 value1C7F8; // at 0x1C7F8
    u8 restart;    // at 0x1C7FC
    u8 _1C7FD[0x3];
    s32 idleCount; // at 0x1C800
    u8 _1C804[0x5];
    u8 streamStopped; // at 0x1C809

    RPBowLaneSnapshot& CurrentSnapshot() { return snapshots[pStatus->current]; }
};

extern "C" void fn_8031FDC4(RPBowStartHolder* pHolder, int alternate, u8 flag);
extern "C" void fn_8031F28C(RPBowStartHolder* pHolder, int arg);
extern "C" void fn_8031EFE4(nw4r::math::MTX34* pOutMtx, RPBowStartHolder* pHolder);
extern "C" void fn_80347C9C(RPBowStartControllers* pCtrl, s32 playerNo);
extern "C" void fn_80345D88(RPBowStartScene* pScene, u8 pos);
void UpdatePinHitState(PinStatus* pOut, RPBowChallengeDataManager* pMgr, u32 status, u32 pos);
extern "C" void fn_80347BA8(RPBowStartControllers* pCtrl);
extern "C" void fn_803305D8(void* pGameMode);
extern "C" void fn_8032F6A4(void* pGameMode, void* pModeVal, void* pMode);
extern "C" void fn_803231A4(void* pOwner, void* pController, void* pHolder,
                            void* pLane, void* pData, u8 flag, f32 value);
extern "C" void fn_80316B08(RPBowObjManager* pMgr, int idx, u8 value);

extern "C" void fn_80322B68(RPBowStartAim* pAim, BOOL checkLane, f32 moveLimit,
                            f32 turnLimit);
extern "C" void fn_8032212C(RPBowStartAim* pAim);
extern "C" bool fn_80322114(RPBowStartAim* pAim);
extern "C" f32 fn_80347A80(RPBowStartControllers* pCtrl);
extern "C" bool fn_803479A8(RPBowStartControllers* pCtrl);
extern "C" bool fn_80347898(RPBowStartControllers* pCtrl);
extern "C" bool fn_80347808(RPBowStartControllers* pCtrl);
extern "C" bool fn_803477C0(RPBowStartControllers* pCtrl);
extern "C" bool fn_80347778(RPBowStartControllers* pCtrl);
extern "C" bool fn_803478E0(RPBowStartControllers* pCtrl);
extern "C" bool fn_80347A38(RPBowStartControllers* pCtrl);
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

// Points the trajectory guide along the current aim
static inline void SetGuideAim(RPBowThrowLine* pGuide, f32 x, f32 angle,
                               bool turning, u8 fast, f32 center) {
    pGuide->mStartX = x;
    pGuide->mAngle = angle;
    pGuide->mActiveModelIndex = !turning;
    *reinterpret_cast<u8*>(&pGuide->unk_0x5C) = fast;
    pGuide->mLimitCenter = center;
    pGuide->mLimitWidth = 6.8f;
}

// Counts the standing pins of a copy of the status
static inline int CountPins(PinStatus pins) {
    return pins.getStandingPinCount();
}

// Tells whether the player touched the controller
static inline bool HasInput(RPBowStartControllers* pCtrl) {
    bool input;
    if (fn_80347A80(pCtrl) > 250.0f) {
        input = true;
    } else {
        input = false;
        if (fn_803479A8(pCtrl) || fn_80347898(pCtrl) || fn_80347808(pCtrl) ||
            fn_803477C0(pCtrl) || fn_80347778(pCtrl) || fn_803478E0(pCtrl) ||
            fn_80347A38(pCtrl)) {
            input = true;
        }
    }
    return input;
}

extern "C" {

/**
 * @brief Runs the aim step of a throw turn
 *
 * TODO: Near-match. In the trajectory guide setup the aim state and the flag
 * swap registers, and the first input check swaps r29 and r30.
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
        RPBowStartUi* pUi = pScene->pUi;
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

    RPBowStartAim* pAim = pScene->pModeOwner;
    pScene->value1C7F0 = pAim->position - pScene->angle;
    pScene->value1C7F4 = pAim->rotation;
    pScene->pHolder->rotation = pAim->rotation;
    CamFields(pScene->pCamTransform)->rotation = pScene->pModeOwner->rotation;
    pScene->pHolder->position = pScene->pModeOwner->position;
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
        static_cast<RPSportsBaseScene*>(pScene->pModeVal)
            ->SetPauseEnable(FALSE);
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
            static_cast<RPSportsBaseScene*>(pScene->pModeVal)
                ->SetPauseEnable(TRUE);
        } else {
            RPBowStartCamera* pCam = CamFields(pScene->pCamTransform);
            pCam->blend = 1.0f;
            pCam->target = -1;
        }
    }

    if (pScene->pLane->throwContext.pad_0xE0[0x18]) {
        static_cast<RPSportsBaseScene*>(pScene->pModeVal)
            ->SetPauseEnable(TRUE);
        pScene->mode = 3;
        pScene->step = -1;
    }

    RPBowThrowLine* pGuide = pScene->pObjects->pGuide;
    if (pScene->step == 0) {
        pGuide->reset();
    }

    pAim = pScene->pModeOwner;
    u8 visible = 0;
    SetGuideAim(pGuide, pAim->position, pAim->rotation, pAim->turnMode == 1,
                pAim->fast, pScene->angle);
    if (!pScene->pModeOwner->locked && !pScene->started) {
        visible = 1;
    }
    pGuide->mIsVisible = visible;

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
        static_cast<RPSportsBaseScene*>(pScene->pModeVal)
            ->SetPauseEnable(TRUE);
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

        fn_8031FDC4(pScene->pHolder, 0, 1);
        pScene->pLane->throwContext.throwState = 0;
        RPBowStartUi* pStartUi = pScene->pUi;
        pStartUi->visible = 1;
        pStartUi->done = 0;
        fn_80347C9C(pScene->pControllers, RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer());
        pScene->pHolder->playerNo = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
        RPBowStartPlayer* pPlayer = pScene->pObjects->pPlayer;
        s32 playerNo = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
        pPlayer->direction = pScene->pControllers->directions[playerNo];
        fn_80345D88(pScene, pScene->pPositions[RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer()]);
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
    pScene->pObstacleMgr->resetLaneObstacles(status, pos, pScene->angle);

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

    fn_803305D8(pScene->pGameMode);
    fn_8032F6A4(pScene->pGameMode, pScene->pModeVal, pScene->pStatus);
    fn_803231A4(pScene->pModeOwner, pScene->pControllers, pScene->pModeHolder,
                pScene->pLane, pScene->pHolder, *pPositions, pScene->angle);

    pScene->pCamTransform->resetCameraTransform();
    pScene->pCamTransform->transitionStyle = pScene->special;
    pScene->option = option;
    pScene->pCamTransform->ctSub.offsetX = pScene->angle;

    for (int i = 0; i < 4; i++) {
        fn_80316B08(reinterpret_cast<RPBowObjManager*>(pScene->pObjects),
                    i, pPositions[i]);
    }

    pScene->pPositions = pPositions;
    pScene->flag1C7ED = 0;
    reinterpret_cast<RPBowObjManager*>(pScene->pObjects)->setAlternateMode(0);
    reinterpret_cast<RPBowObjManager*>(pScene->pObjects)->bDrawPropsActive = 1;
    pScene->pLane->field_0x2074 = pScene->special ? -5.0f : -9999.0f;
    pScene->value1C7F4 = 0.0f;
    pScene->value1C7F0 = 0.0f;
    pScene->value1C7F8 = -1;
    pScene->restart = restart;

    fn_80347C9C(pScene->pControllers, RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer());
    pScene->pHolder->playerNo = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
    RPBowStartPlayer* pPlayer = pScene->pObjects->pPlayer;
    s32 playerNo = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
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
        pScene->pObjMgr->updateAllEntities();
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


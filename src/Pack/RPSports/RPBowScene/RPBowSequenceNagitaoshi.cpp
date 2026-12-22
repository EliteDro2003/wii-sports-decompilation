#include <Pack/RPSports/RPBowScene/RPBowBallModel.h>
#include <Pack/RPSports/RPBowScene/RPBowCamera.h>
#include <Pack/RPSports/RPBowScene/RPBowField.h>
#include <Pack/RPSports/RPBowScene/RPBowLane.h>
#include <Pack/RPSports/RPBowScene/RPBowLaneNagitaoshi.h>
#include <Pack/RPSports/RPBowScene/RPBowObjManager.h>
#include <Pack/RPSports/RPBowScene/RPBowPhysics.h>
#include <Pack/RPSports/RPBowScene/RPBowPinModelNagitaoshi.h>
#include <Pack/RPSports/RPBowScene/RPBowPinStatus.h>
#include <Pack/RPSports/RPBowScene/RPBowPlayer.h>
#include <Pack/RPSports/RPBowScene/RPBowScoreManager.h>
#include <Pack/RPSports/RPBowScene/RPBowSequenceCommon.h>
#include <Pack/RPSports/RPBowScene/RPBowThrowLine.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsBaseScene.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayer.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayerMgr.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsScore.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsStaticMem.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsWipeText3D.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>

#include <cstring>

// NOTE: No official symbols exist for this unit. Names are guesses.
// The functions are written in reverse address order (-inline deferred).

struct RPBowAimCircle;

// Power Throws tuning data
extern "C" BowlingPhysicsData lbl_804BCE80;
BowlingPhysicsData lbl_804BCE80;

// The throws of one player. The pins grow by one row per throw.
struct RPBowStageFrame {
    int throwNum;         // at 0x0
    PinStatus throws[10]; // at 0x4
    int total;            // at 0xCC
    int stage;            // at 0xD0
    u8 strikes[0xC];      // at 0xD4
};

// The score state of the current game
class RPBowStageScore {
public:
    virtual int VF_0x8();   // at 0x8
    virtual int VF_0xC();   // at 0xC
    virtual BOOL VF_0x10(); // at 0x10
    virtual BOOL VF_0x14(); // at 0x14
    virtual BOOL VF_0x18(); // at 0x18

    int field_0x4;             // at 0x4
    int frame;                 // at 0x8
    RPBowStageFrame frames[4]; // at 0xC
    PinStatus pins;            // at 0x38C
    PinStatus lastPins;        // at 0x3A0
    PinStatus prevPins;        // at 0x3B4
    bool isGameOver;           // at 0x3C8
    bool isNextStage;          // at 0x3C9
    u8 isAllStrike;            // at 0x3CA
    int fixedStage;            // at 0x3CC
    u8 isStrike;               // at 0x3D0
    u8 field_0x3D1;            // at 0x3D1
    int downNum;               // at 0x3D4
    int player;                // at 0x3D8
    int direction;             // at 0x3DC
    f32 field_0x3E0;           // at 0x3E0

    int GetStage() {
        if (fixedStage >= 0) {
            return fixedStage;
        }
        return frames[frame].stage;
    }

    inline void Reset(u8 allStrike, int stage, int dir);
    inline void RecordThrow(PinStatus& rPins);
};

// The Power Throws lane as this unit uses it
struct RPBowStageLane : public RPBowLane {
    u8 _2080[0x8B8];
    PinStatus result;  // at 0x2938
    int rowNum;        // at 0x294C
    u8 field_0x2950;   // at 0x2950
    u8 field_0x2951;   // at 0x2951
    u8 _2952[0x86];
    u8 field_0x29D8;   // at 0x29D8

    void ClearThrow() {
        field_0x2951 = 0;
        field_0x2950 = 0;
    }
};

// The Power Throws game flow
struct RPBowStageSequence {
    void* vtable;                            // at 0x0
    RPBowSequenceUi* pUi;                    // at 0x4
    RPBowObjManager* pObjMgr;                // at 0x8
    RPBowPlayer* pPlayer;                    // at 0xC
    RPBowCamera* pCamera;                    // at 0x10
    RPBowStageScore* pScore;                 // at 0x14
    RPBowSequenceAim* pAim;                  // at 0x18
    RPBowStageLane* pLane;                   // at 0x1C
    void* pSwing;                            // at 0x20
    RPBowSequenceControllers* pControllers;  // at 0x24
    RPSportsBaseScene* pScene;               // at 0x28
    RPBowSequenceActor* pActor;              // at 0x2C
    u8 streamStopped;                        // at 0x30
    int mode;                                // at 0x34
    int timer;                               // at 0x38
    u8 field_0x3C;                           // at 0x3C
    u8* pPositions;                          // at 0x40
    int field_0x44;                          // at 0x44
    int field_0x48;                          // at 0x48
    int field_0x4C;                          // at 0x4C
    u8 started;                              // at 0x50
    bool field_0x51;                         // at 0x51
    u8 isNormalGame;                         // at 0x52
    f32 aimPosition;                         // at 0x54
    f32 aimRotation;                         // at 0x58
    int idleCount;                           // at 0x5C
    bool field_0x60;                         // at 0x60
    bool field_0x61;                         // at 0x61
    int skipCount;                           // at 0x64
    int endCount;                            // at 0x68

    void ChangeMode(int next) {
        mode = next;
        timer = -1;
    }
};

extern "C" {
void fn_803381DC(void* pLane);
void fn_80320EF8(void* pLaneData);
void fn_8032F514(void* pGameMode);
void fn_80320EFC(void* pLaneData);
void fn_80347BA8(RPBowSequenceControllers* pControllers);
void fn_803305D8(void* pGameMode);
void fn_8032F6DC(void* pGameMode, void* pArg, RPBowStageScore* pScore);
void fn_803231A4(void* pLaneData, void* pPlayers, void* pArg20, void* pLane,
                 void* pArgC, u8 flag, f32 value);
bool fn_80347AC4(RPBowSequenceControllers* pController);
int fn_80347B0C(RPBowSequenceControllers* pController);
void fn_80347C9C(RPBowSequenceControllers* pCtrl, s32 playerNo);
void fn_8031F28C(RPBowPlayer* pPlayer, int arg);
nw4r::math::MTX34 fn_8031EFE4(RPBowPlayer* pPlayer);
nw4r::math::VEC3 fn_8031FCB4(const RPBowAimCircle* pCircle);
void fn_8031B3F4(RPBowCamera* pCam);
void fn_80315990(u8 paused);
void fn_8033A558(void* pLane);
void fn_8032F6F8(RPBowSequenceUi* pUi);

void fn_80335DB0(RPBowStageSequence* pSeq);
void fn_803363D0(RPBowStageSequence* pSeq);
void fn_80337204(RPBowStageSequence* pSeq);
}
void fn_80324994(PinStatus* pPinStatus, RPBowLane* pLaneContext);

/**
 * @brief Sets up the game flow and creates its sound actor
 */
extern "C" void fn_803380DC(RPBowStageSequence* pSeq, RPSportsBaseScene* pScene,
                            RPBowSequenceControllers* pControllers,
                            RPBowObjManager* pObjMgr, RPBowSequenceUi* pUi,
                            RPBowPlayer* pPlayer, RPBowCamera* pCamera,
                            RPBowStageScore* pScore, RPBowSequenceAim* pAim,
                            RPBowStageLane* pLane, void* pSwing) {
    pSeq->pObjMgr = pObjMgr;
    pSeq->pUi = pUi;
    pSeq->pPlayer = pPlayer;
    pSeq->pCamera = pCamera;
    pSeq->pScore = pScore;
    pSeq->pAim = pAim;
    pSeq->pLane = pLane;
    pSeq->pSwing = pSwing;
    pSeq->pControllers = pControllers;
    pSeq->pScene = pScene;
    pSeq->pActor = new RPBowSequenceActor();
}

static inline void ResetPins(PinStatus& rPins) {
    rPins.pinBits[0] = -1;
    rPins.pinBits[1] = -1;
    rPins.pinBits[2] = -1;
    rPins.pinBits[3] = -1;
    rPins.pinCount = 10;
}

static inline void SetPins(PinStatus& rPins, int num) {
    rPins.pinBits[3] = -1;
    rPins.pinBits[2] = -1;
    rPins.pinBits[1] = -1;
    rPins.pinBits[0] = -1;
    rPins.pinCount = num;
}

inline void RPBowStageScore::Reset(u8 allStrike, int stage, int dir) {
    field_0x4 = 4;
    frame = 0;
    std::memset(frames, 0, sizeof(frames));
    isAllStrike = allStrike;
    SetPins(pins, 10);
    ResetPins(prevPins);
    isGameOver = false;
    isNextStage = false;
    ResetPins(lastPins);
    fixedStage = stage;
    player = 0;
    direction = dir;
}

/**
 * @brief Starts a game in this mode
 */
extern "C" void fn_80337EA4(RPBowStageSequence* pSeq, s32 /* arg1 */, u8 arg2,
                            u8* pPositions, u8 allStrike, s32 stage,
                            s32 /* arg6 */, bool isNormalGame) {
    if (RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer() == 0) {
        fn_80347BA8(pSeq->pControllers);
    }

    if (stage >= 10) {
        stage = 9;
    }

    if (isNormalGame) {
        pSeq->ChangeMode(0);
    } else {
        pSeq->ChangeMode(1);
    }
    pSeq->timer = 0;

    pSeq->pScore->Reset(allStrike, stage,
               pSeq->pControllers->directions[RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer()]);

    pSeq->pScore->player = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
    pSeq->pLane->rowNum = 3;
    pSeq->pLane->fn_80327330(&pSeq->pScore->pins);
    pSeq->pLane->resetPinSetterState(0);
    fn_803305D8(pSeq->pUi);
    fn_8032F6DC(pSeq->pUi, pSeq->pScene, pSeq->pScore);
    fn_803231A4(pSeq->pAim, pSeq->pControllers, pSeq->pSwing, pSeq->pLane,
                pSeq->pPlayer, *pPositions, 0.0f);
    pSeq->pCamera->resetCameraTransform();
    pSeq->field_0x3C = arg2;

    for (int i = 0; i < 4; i++) {
        pSeq->pObjMgr->setLaneGroupVisibility(i, pPositions[i]);
    }

    pSeq->pPositions = pPositions;
    pSeq->field_0x44 = 3;
    pSeq->field_0x48 = 0;
    pSeq->field_0x4C = 0;
    pSeq->pObjMgr->setAlternateMode(1);
    pSeq->pObjMgr->bDrawGroupB = 0;
    pSeq->pObjMgr->entities.alleyModels->mSceneFlags = 2;
    pSeq->field_0x51 = 0;
    pSeq->isNormalGame = isNormalGame;
    pSeq->aimRotation = 0.0f;
    pSeq->aimPosition = 0.0f;
    pSeq->endCount = 0;
    pSeq->pLane->throwContext.flag_0xFB = 0;
    pSeq->started = 1;
}

extern "C" void fn_80337EA0() {}

extern "C" f32 fn_80337E90() {
    return lbl_804BCE80.field_90;
}

// Gives the score to the current player and shows the results
static inline void FinishTraining(RPBowStageSequence* pSeq) {
    RPSportsScore score;
    score.SetValue(0, static_cast<u16>(pSeq->pScore->frames[0].total));
    int playerNo = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
    RPSportsPlayerMgr::GetInstance()->SetScore(score, playerNo);
    pSeq->pScene->StartTrainingResult();
}

// Fills a matrix from twelve values (arguments are evaluated last to first)
static inline void SetPinMtx(nw4r::math::MTX34& m, f32 _00, f32 _01, f32 _02,
                             f32 _03, f32 _10, f32 _11, f32 _12, f32 _13,
                             f32 _20, f32 _21, f32 _22, f32 _23) {
    m._00 = _00;
    m._01 = _01;
    m._02 = _02;
    m._03 = _03;
    m._10 = _10;
    m._11 = _11;
    m._12 = _12;
    m._13 = _13;
    m._20 = _20;
    m._21 = _21;
    m._22 = _22;
    m._23 = _23;
}

// Fills pOut with pin i's pose, or the identity if the pin does not exist
static inline nw4r::math::MTX34* GetPinMtx(const RPBowLane* pLane, int i,
                                           int num,
                                           nw4r::math::MTX34* pOut) {
    if (i >= num) {
        nw4r::math::MTX34 identity;
        PSMTXIdentity(identity);
        *pOut = identity;
        return pOut;
    }
    const PhysicsBodyState& st = pLane->pPinManager->pPinBodies[i]->state;
    SetPinMtx(*pOut, st.basisX.x, st.basisY.x, st.basisZ.x, st.position.x,
              st.basisX.y, st.basisY.y, st.basisZ.y, st.position.y,
              st.basisX.z, st.basisY.z, st.basisZ.z, st.position.z);
    return pOut;
}

/**
 * @brief Runs one frame of the game flow
 *
 * @return Whether the game has ended
 */
extern "C" BOOL fn_8033763C(RPBowStageSequence* pSeq) {
    nw4r::math::MTX34 pinMtx;

    pSeq->pPlayer->mSubData.mOffsetZ = gBowlingPhysicsData.field_1C;
    pSeq->pAim->ballSize = gBowlingPhysicsData.field_1C;
    pSeq->pLane->laneStateTarget = fn_80347B0C(pSeq->pControllers);
    pSeq->pUi->remote = fn_80347B0C(pSeq->pControllers);

    BOOL active = FALSE;
    if (pSeq->pScene->GetWipeText3D()->IsSceneEnd() ||
        pSeq->pScene->GetWipeText3D()->IsSceneCovered()) {
        active = TRUE;
    }

    pSeq->pLane->throwContext.flag_0xFB = 0;
    if (active) {
        switch (pSeq->mode) {
        case 1:
            fn_80337204(pSeq);
            break;
        case 0:
            if (pSeq->timer == 0) {
                SetCamState(pSeq->pCamera, 2);
                pSeq->pPlayer->reset(0, 1);
                pSeq->pLane->throwContext.throwState = 0;
                pSeq->pUi->SetStartHint(true);
                fn_80347C9C(pSeq->pControllers, RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer());
                pSeq->pPlayer->mCurrentGroup = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
                RPBowBallModel* pBall = pSeq->pObjMgr->entities.balls[0];
                s32 playerNo = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
                pBall->index = pSeq->pControllers->directions[playerNo];
                pSeq->started = 1;
            }

            if (pSeq->pUi->done) {
                pSeq->pUi->SetStartHint(false);
                pSeq->ChangeMode(1);
            }

            pSeq->pCamera->fn_8031B3C0();
            fn_8031F28C(pSeq->pPlayer, 0);
            pSeq->pLane->throwContext.ballMtx = fn_8031EFE4(pSeq->pPlayer);
            break;
        case 2:
            fn_803363D0(pSeq);
            break;
        case 3:
            if (pSeq->timer == 0) {
                pSeq->pUi->SetFailHint(true);
                pSeq->skipCount = 0;
                RPSndAudioMgr::GetInstance()->startSystemSe(0x87);
            }

            if (pSeq->timer > 65) {
                if (fn_80347AC4(pSeq->pControllers)) {
                    pSeq->pUi->SetFailHint(false);
                    if (pSeq->skipCount == 0) {
                        RPSndAudioMgr::GetInstance()->startSystemSe(0x88);
                    }
                    pSeq->skipCount++;
                }

                RPBowSequenceUi* pUi = pSeq->pUi;
                if (pUi->done) {
                    pSeq->ChangeMode(2);
                    pUi->SetFailHint(false);
                }
            }

            pSeq->pCamera->fn_8031B3C0();
            fn_8031F28C(pSeq->pPlayer, 0);
            break;
        case 4:
            fn_80335DB0(pSeq);
            break;
        case 6:
            if (pSeq->timer == 0) {
                fn_8032AE54(reinterpret_cast<RPBowSkillRecord*>(pSeq->pScore));
                if (pSeq->isNormalGame) {
                    FinishTraining(pSeq);
                } else if (RPSportsStaticMem::instance() != NULL) {
                    RPSportsStaticMem::instance()->SetCurrentPhysicalScore(
                        static_cast<u16>(pSeq->pScore->field_0x3E0));
                    RPSportsStaticMem::instance()->ChangePhysicalScene();
                }
            }
            break;
        case 7: {
            if (pSeq->timer == 0) {
                pSeq->pUi->SetEndHint(true);
                fn_80347C9C(pSeq->pControllers, 0);
            }

            BOOL end = FALSE;
            if (fn_80347AC4(pSeq->pControllers) && pSeq->timer > 120) {
                end = TRUE;
            }

            if (end) {
                pSeq->pUi->SetEndHint(false);
                pSeq->ChangeMode(8);
            }
            break;
        }
        case 5:
            if (pSeq->timer == 0) {
                pSeq->pUi->SetResultHint(true);
            } else if (pSeq->pUi->done) {
                pSeq->pUi->SetResultHint(false);
                pSeq->ChangeMode(6);
            }
            break;
        }

        pSeq->timer++;
    } else {
        pSeq->pCamera->fn_8031B3C0();
        fn_8031F28C(pSeq->pPlayer, 0);
    }

    if (pSeq->mode <= 5) {
        pSeq->pActor->StartSound(0x3B);
    }

    if (pSeq->mode == 6 || pSeq->mode == 7) {
        fn_80315990(1);
    } else {
        fn_80315990(0);
    }

    fn_8033A558(pSeq->pLane);

    RPBowPinModelNagitaoshi* pPins =
        static_cast<RPBowPinModelNagitaoshi*>(pSeq->pObjMgr->entities.primaryProp);
    int count = 0;
    for (int i = 0; i < 100; i++) {
        const RPBowLane* pLane = pSeq->pLane;
        int num = pLane->pinCount;
        if (i >= num ? false : pLane->pPinManager->pPinBodies[i]->isActive) {
            const nw4r::math::MTX34* pMtx = GetPinMtx(pLane, i, num, &pinMtx);
            pPins->transformMatrix(count, pMtx, pSeq->pLane->VF_0x14());
            count++;
        }
    }
    pPins->clearMatrices(count);

    RPBowBallModel* pBall = pSeq->pObjMgr->entities.balls[0];
    f32 size = gBowlingPhysicsData.field_110;
    nw4r::math::MTX34 ballMtx = pSeq->pLane->throwContext.ballMtx;
    pBall->mtx = ballMtx;
    pBall->field_0x74 = size;
    pBall->alpha = pSeq->pCamera->fn_8031B388();

    pSeq->pCamera->ctSub.vec0 =
        fn_8031FCB4(reinterpret_cast<const RPBowAimCircle*>(pSeq->pPlayer));

    RPBowLane* pLane = pSeq->pLane;
    RPBowCamera* pCam = pSeq->pCamera;
    pCam->ctSub.target = nw4r::math::VEC3(
        pLane->throwContext.ballMtx._03, pLane->throwContext.ballMtx._13,
        pLane->throwContext.ballMtx._23);
    fn_8031B3F4(pSeq->pCamera);

    pSeq->pObjMgr->entities.alleyModels->mBumperPosition =
        0.5f * lbl_804BCE80.field_14;
    pSeq->pObjMgr->renderEntities(pSeq->pCamera->projection, pSeq->pCamera);
    fn_8032F6F8(pSeq->pUi);
    return pSeq->mode == 8;
}

/**
 * @brief Runs debug actions for the scene
 */
extern "C" void fn_8033758C(RPBowStageSequence* pSeq, u32 state, int action) {
    if (action == 2) {
        pSeq->pObjMgr->updateRenderModeAlpha(state, pSeq->pCamera->fn_8031B3C0());
    }

    if (state == 1 && action == 6) {
        pSeq->pObjMgr->updateAllEntities();
        fn_803381DC(pSeq->pLane);
        if (pSeq->mode == 2) {
            fn_80320EF8(pSeq->pAim);
        }
    }

    if (state == 4 && action == 3) {
        fn_8032F514(pSeq->pUi);
        fn_80320EFC(pSeq->pAim);
    }
}

// Shows the pins of a stage
static inline void StartStageView(RPBowCamera* pCam, int stage) {
    SetCamState(pCam, 8);
    pCam->powerThrowStage = stage;
}

/**
 * @brief Shows how many pins the next throw has to hit
 */
extern "C" void fn_80337204(RPBowStageSequence* pSeq) {
    if (pSeq->timer == 0) {
        StartStageView(pSeq->pCamera, pSeq->pScore->GetStage());
        pSeq->pUi->SetStageHint(true);
        pSeq->pPlayer->reset(1, 0);
        pSeq->pLane->rowNum = pSeq->pScore->GetStage() + 3;
        pSeq->pLane->fn_80327330(&pSeq->pScore->pins);
        pSeq->pLane->resetPinSetterState(0);
        fn_80347C9C(pSeq->pControllers, RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer());
        pSeq->pPlayer->mCurrentGroup = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
        RPBowBallModel* pBall = pSeq->pObjMgr->entities.balls[0];
        s32 playerNo = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
        pBall->index = pSeq->pControllers->directions[playerNo];
        RPSndAudioMgr::GetInstance()->startWaveSound("FANFARE_Training_Nagitaoshi");
    }

    BOOL done = FALSE;
    if (fn_80347AC4(pSeq->pControllers) && pSeq->timer > 10) {
        RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
            "SE_TR_Common_Sports_DemoSkipButton",
            fn_80347B0C(pSeq->pControllers));
        RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
            "SE_TR_Common_Sports_DemoSkipButton_TVSP",
            fn_80347B0C(pSeq->pControllers));
        done = TRUE;
    }

    if (pSeq->timer == 600) {
        done = TRUE;
    }

    if (done) {
        pSeq->ChangeMode(2);
        pSeq->pUi->SetStageHint(false);
        pSeq->pUi->SetScoreHint(false);
    }

    pSeq->pCamera->fn_8031B3C0();
    fn_8031F28C(pSeq->pPlayer, 0);
    pSeq->pLane->throwContext.ballMtx = fn_8031EFE4(pSeq->pPlayer);
}

// Records a throw and sets up the pins for the next one
inline void RPBowStageScore::RecordThrow(PinStatus& rPins) {
    RPBowStageFrame* pFrame = &frames[frame];
    if (isAllStrike) {
        rPins.pinBits[3] = 0;
        rPins.pinBits[2] = 0;
        rPins.pinBits[1] = 0;
        rPins.pinBits[0] = 0;
    }

    pFrame->throws[pFrame->throwNum] = rPins;
    pFrame->throwNum++;
    lastPins = rPins;
    pins = rPins;
    isStrike = 0;
    field_0x3D1 = 0;

    if (rPins.getStandingPinCount() == 0) {
        isStrike = 1;
    }

    downNum = rPins.pinCount - rPins.getStandingPinCount();
    pFrame->total += downNum;
    if (isStrike) {
        pFrame->total += downNum;
    }

    pFrame->strikes[pFrame->throwNum - 1] = isStrike;
    isNextStage = false;
    isGameOver = false;

    if (pFrame->throwNum == 10) {
        SetPins(pins, 10);
        ResetPins(prevPins);
        isNextStage = false;
        isGameOver = true;
        frame++;
    } else {
        pFrame->stage++;
        isNextStage = true;
        int num = 0;
        for (int row = 1; row <= pFrame->stage + 4; row++) {
            num += row;
        }
        SetPins(pins, num);
    }

    prevPins = pins;
}

/**
 * @brief Runs the aim step of a throw turn
 */
extern "C" void fn_803363D0(RPBowStageSequence* pSeq) {
    if (pSeq->timer == 0) {
        SetCamState(pSeq->pCamera, 3);
        s32 currentNo = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
        fn_803231A4(pSeq->pAim, pSeq->pControllers, pSeq->pSwing, pSeq->pLane,
                    pSeq->pPlayer, pSeq->pPositions[currentNo], 0.0f);
        pSeq->pAim->SetPose(pSeq->aimPosition, pSeq->aimRotation);
        pSeq->pPlayer->reset(1, 0);
        pSeq->pLane->rowNum = pSeq->pScore->GetStage() + 3;
        pSeq->pLane->fn_80327330(&pSeq->pScore->pins);
        pSeq->pLane->resetPinSetterState(0);
        RPBowLane* pLane = pSeq->pLane;
        pLane->field_1EC4 = 0;
        pLane->field_1EC0 = 0;
        pSeq->pLane->field_0x29D8 = 1;
        fn_80347C9C(pSeq->pControllers, RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer());
        pSeq->idleCount = 0;

        if (pSeq->started) {
            pSeq->pUi->SetWaitHint(1);
            pSeq->pControllers->enabled = 0;
        } else {
            pSeq->pUi->SetThrowHint(1);
            RPSndAudioMgr::GetInstance()->startStreamOnce(0x42);
            RPSndAudioMgr::GetInstance()->stopWaveSound(0x19);
        }

        pSeq->pLane->ClearThrow();
        CamFields(pSeq->pCamera)->field_0x234 = 0;
        pSeq->streamStopped = 0;

        PinStatus none;
        none.pinCount = 10;
        none.pinBits[3] = 0;
        none.pinBits[2] = 0;
        none.pinBits[1] = 0;
        none.pinBits[0] = 0;
        pSeq->pLane->result = none;
    } else if (pSeq->started) {
        RPBowSequenceUi* pUi = pSeq->pUi;
        if (pUi->done) {
            pUi->SetWaitHint(0);
            pSeq->pUi->SetThrowHint(1);
            pSeq->pControllers->enabled = 1;
            pSeq->started = 0;
            RPSndAudioMgr::GetInstance()->stopWaveSound(0x19);
        }
    }

    fn_80322B68(pSeq->pAim, TRUE, 0.5f * lbl_804BCE80.field_14, 0.6f);

    RPBowSequenceAim* pAim = pSeq->pAim;
    pSeq->aimPosition = pAim->position;
    pSeq->aimRotation = pAim->rotation;
    pSeq->pPlayer->mSubData.mRotY = pAim->rotation;
    CamFields(pSeq->pCamera)->rotation = pSeq->pAim->rotation;
    pSeq->pPlayer->mSubData.mOffsetX = pSeq->pAim->position;
    CamFields(pSeq->pCamera)->position = pSeq->pAim->position;
    CamFields(pSeq->pCamera)->fast = pSeq->pAim->fast;
    pSeq->pUi->fast = pSeq->pAim->fast;

    if (!pSeq->started) {
        pSeq->pUi->SetThrowHint(pSeq->pAim->fast == 0);
    }

    if (pSeq->pCamera->fn_8031B3C0() > 0.02f || pSeq->timer < 10) {
        pSeq->pCamera->fn_8031B3C0();
        fn_8031F28C(pSeq->pPlayer, 0);
    }

    fn_8032212C(pSeq->pAim);

    pAim = pSeq->pAim;
    if (pAim->locked) {
        SetCamState(pSeq->pCamera, 4);
        pSeq->pUi->SetModeHint(0, 0);
        pSeq->pScene->SetPauseEnable(FALSE);
    } else if (!pSeq->started) {
        pSeq->pUi->SetModeHint(1, pAim->turnMode == 1);
    }

    if (pSeq->pAim->thrown) {
        pSeq->pUi->SetAimHint(0);
        pSeq->pUi->SetTurnMark(0);
        if (pSeq->pAim->released) {
            RPBowCamera* pCam = pSeq->pCamera;
            SetCamState(pCam, 5);
            CamFields(pCam)->follow = 0;
            pSeq->ChangeMode(3);
            pSeq->pScene->SetPauseEnable(TRUE);
        } else {
            int stage = pSeq->pScore->GetStage();
            RPBowSequenceCamera* pCam = CamFields(pSeq->pCamera);
            pCam->blend = 1.0f;
            pCam->target = stage;
        }
        pSeq->pUi->SetThrowHint(0);
    }

    RPBowThrowLine* pGuide = pSeq->pObjMgr->entities.trajectoryGuide;
    if (pSeq->timer == 0) {
        pGuide->reset();
    }

    pAim = pSeq->pAim;
    SetGuideAim(pGuide, pAim->GetPosition(), pAim->GetRotation(), pAim->turnMode == 1,
                pAim->fast, 0.0f, 0.5f * lbl_804BCE80.field_14);
    pGuide->mIsVisible = !pSeq->pAim->locked && !pSeq->started;

    if (pSeq->pAim->thrown) {
        pSeq->pUi->SetIdleHint(0);
    } else {
        pSeq->idleCount++;
        pSeq->pUi->ready = fn_80322114(pSeq->pAim);

        if ((int)fn_80347A80(pSeq->pControllers) == 0) {
            if (pSeq->pAim->fast) {
                pSeq->idleCount = 0;
            }

            if (pSeq->idleCount > 40 && !pSeq->pAim->locked && !pSeq->started) {
                pSeq->pUi->SetIdleHint(1);
            } else {
                pSeq->pUi->SetIdleHint(0);
            }
        } else if (!pSeq->pUi->idleHint) {
            if (HasInput(pSeq->pControllers)) {
                pSeq->idleCount = 0;
            }
            if (pSeq->idleCount == 300) {
                pSeq->pUi->SetIdleHint(1);
            }
        } else if (pSeq->idleCount > 390) {
            if (HasInput(pSeq->pControllers)) {
                pSeq->pUi->SetIdleHint(0);
                pSeq->idleCount = 0;
            }
        }
    }

    BOOL lost = FALSE;
    if (pSeq->pLane->throwContext.pad_0xE0[0x18]) {
        lost = TRUE;
        pSeq->pScene->SetPauseEnable(TRUE);
    }

    if (!pSeq->streamStopped) {
        ThrowContext& rThrow = pSeq->pLane->throwContext;
        if (rThrow.pad_0xE0[0x19] || rThrow.flag_0xA9 || rThrow.field_0x104) {
            RPSndAudioMgr::GetInstance()->stopStream(5);
            pSeq->streamStopped = 1;
        }
    }

    if (pSeq->pLane->fn_80324B10() || pSeq->pLane->field_0x2950 || lost) {
        pSeq->pScene->SetPauseEnable(TRUE);
        if (!pSeq->streamStopped) {
            RPSndAudioMgr::GetInstance()->stopStream(5);
        }

        pSeq->pUi->SetThrowHint(0);

        PinStatus pins;
        PinStatus result;
        fn_80324994(&result, pSeq->pLane);
        pins = result;
        pSeq->pScore->RecordThrow(pins);

        PinStatus last;
        fn_80324994(&last, pSeq->pLane);
        pSeq->pLane->result = last;

        pSeq->field_0x61 =
            (pSeq->pLane->field_0x2950 && !pSeq->pScore->VF_0x18()) || lost;

        pSeq->ChangeMode(4);
        pSeq->field_0x51 = false;
        if (pSeq->pScore->VF_0x10()) {
            pSeq->field_0x61 = false;
            pSeq->field_0x51 = true;
        }

        if (pSeq->field_0x51) {
            pSeq->pScene->GetWipeText3D()->StartScene(1, 1);
        }

        pSeq->aimRotation = 0.0f;
        pSeq->aimPosition = 0.0f;
    }

    if (pSeq->pLane->throwContext.field_0x104) {
        RPBowSequenceCamera* pCam = CamFields(pSeq->pCamera);
        if (pCam->field_0x234 == 0) {
            pCam->field_0x234 = 1;
        }
    }
}

static inline void ResetTrLane(RPBowStageLane* pLane) {
    pLane->throwContext.pad_0xAC[0] = 1;
    pLane->throwContext.field_0x58 = 0;
    pLane->throwContext.field_0x104 = 0;
}

/**
 * @brief Steps the training demo and lets the player skip it
 */
static inline int CountPins(const PinStatus* pPins) {
    int i;
    int num = 0;
    const PinStatus* p = pPins;
    for (i = 0; i < p->pinCount; i++) {
        if (p->pinBits[i / 30] & (1 << (i % 30))) {
            num++;
        }
    }
    return num;
}

extern "C" void fn_80335DB0(RPBowStageSequence* pSeq) {
    if (pSeq->timer == 0) {
        pSeq->pLane->field_0x29D8 = 0;
        if (!pSeq->field_0x61) {
            ResetTrLane(pSeq->pLane);
        }

        RPBowSequenceUi* pFlags = pSeq->pUi;
        pFlags->scoreHint = true;
        pFlags->done = false;
        pSeq->field_0x60 = false;

        if (!pSeq->pScore->VF_0x18()) {
            RPBowSequenceUi* pFlags = pSeq->pUi;
            pFlags->replayHint = true;
            pFlags->done = false;
            pSeq->field_0x60 = true;
        }

        RPBowStageLane* pLane = pSeq->pLane;
        pLane->field_0x2951 = 0;
        pLane->field_0x2950 = 0;
        pSeq->endCount = 0;
    }

    RPBowStageLane* pLane = pSeq->pLane;
    if ((pLane->throwContext.pad_0xE0[0x19] && pSeq->timer != 0 && !pSeq->field_0x60) ||
        pLane->throwContext.field_0x104 > 90) {
        RPBowSequenceUi* pFlags = pSeq->pUi;
        pFlags->replayHint = true;
        pFlags->done = false;

        if (pSeq->field_0x51) {
            RPBowSequenceUi* pFlags = pSeq->pUi;
            pFlags->strikeHint = true;
            pFlags->done = false;
        }
    }

    pSeq->pLane->resetPinSetterState(0);

    BOOL done = FALSE;
    if (pSeq->field_0x61) {
        if (pSeq->timer == 0) {
            RPBowSequenceUi* pFlags = pSeq->pUi;
            pFlags->perfectHint = true;
            pFlags->done = false;
            SetCamState(pSeq->pCamera, 6);
        }

        if (pSeq->timer > 180) {
            pSeq->endCount = 180;
        }
    } else if (CountPins(&pSeq->pScore->lastPins) == 0) {
        if (pSeq->timer == 0) {
            SetCamState(pSeq->pCamera, 14);
            ResetTrLane(pSeq->pLane);
            RPBowStageLane* pLane = pSeq->pLane;
            pLane->field_0x2951 = 0;
            pLane->field_0x2950 = 0;
            CamFields(pSeq->pCamera)->field_0x234 = 0;
        }

        if (pSeq->timer == 120) {
            ResetTrLane(pSeq->pLane);
            RPBowStageLane* pLane = pSeq->pLane;
            pLane->field_0x2951 = 0;
            pLane->field_0x2950 = 0;
            SetCamState(pSeq->pCamera, 15);
            CamFields(pSeq->pCamera)->field_0x234 = 0;
        }

        if (pSeq->timer == 240) {
            ResetTrLane(pSeq->pLane);
            RPBowStageLane* pLane = pSeq->pLane;
            pLane->field_0x2951 = 0;
            pLane->field_0x2950 = 0;
            SetCamState(pSeq->pCamera, 13);
            CamFields(pSeq->pCamera)->field_0x234 = 0;
        }

        if (pSeq->timer > 360 && pSeq->pLane->fn_80324B10() &&
            pSeq->endCount == 0) {
            pSeq->endCount = 1;
        }
    } else {
        if (pSeq->timer == 0) {
            SetCamState(pSeq->pCamera, 13);
            ResetTrLane(pSeq->pLane);
            RPBowStageLane* pLane = pSeq->pLane;
            pLane->field_0x2951 = 0;
            pLane->field_0x2950 = 0;
        }

        if (pSeq->timer > 120 && pSeq->pLane->fn_80324B10() &&
            pSeq->endCount == 0) {
            pSeq->endCount = 1;
        }
    }

    if (pSeq->endCount != 0) {
        if (++pSeq->endCount > 120) {
            done = TRUE;
        }
        pSeq->pLane->throwContext.flag_0xFB = 1;
    }

    if (pSeq->field_0x3C) {
        done = FALSE;
    }

    if (pSeq->timer > 5 && fn_80347AC4(pSeq->pControllers)) {
        RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
            "SE_TR_Common_Sports_DemoSkipButton",
            fn_80347B0C(pSeq->pControllers));
        RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
            "SE_TR_Common_Sports_DemoSkipButton_TVSP",
            fn_80347B0C(pSeq->pControllers));
        done = TRUE;
    }

    if (done) {
        if (pSeq->pScore->isGameOver) {
            pSeq->mode = 5;
            pSeq->timer = -1;
        } else if (pSeq->pScore->isNextStage) {
            pSeq->mode = 1;
            pSeq->timer = -1;
        } else {
            pSeq->mode = 2;
            pSeq->timer = -1;
        }

        pSeq->field_0x48++;

        RPBowSequenceUi* pFlags = pSeq->pUi;
        pFlags->scoreHint = false;
        pFlags->done = false;
        pFlags = pSeq->pUi;
        pFlags->strikeHint = false;
        pFlags->done = false;
        pFlags = pSeq->pUi;
        pFlags->field_0x17 = false;
        pFlags->done = false;
        pFlags = pSeq->pUi;
        pFlags->replayHint = false;
        pFlags->done = false;
        pFlags = pSeq->pUi;
        pFlags->perfectHint = false;
        pFlags->done = false;
    }

    if (pSeq->pLane->throwContext.field_0x104 != 0) {
        RPBowSequenceCamera* pCamera = CamFields(pSeq->pCamera);
        if (pCamera->field_0x234 == 0) {
            pCamera->field_0x234 = 1;
        }
    }
}

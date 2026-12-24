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
#include <Pack/RPSports/RPBowScene/RPBowSequenceNagitaoshi.h>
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
extern "C" BowlingPhysicsData gBowlingPhysicsDataNagitaoshi;
BowlingPhysicsData gBowlingPhysicsDataNagitaoshi;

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

    const PinStatus& GetLastPins() const {
        return lastPins;
    }

    inline void Reset(u8 allStrike, int stage, int dir);
    inline void RecordThrow(PinStatus result);
};

// Forgets the last throw
static inline void ClearThrow(RPBowLaneNagitaoshi* pLane) {
    pLane->hasTouchedPit = 0;
    pLane->hasLeftLane = 0;
}

extern "C" {
void RPBowLaneNagitaoshiDraw(void* pLane);
void fn_80320EF8(void* pLaneData);
void RPBowDirectorDrawDebug(void* pGameMode);
void RPBowCtrlDrawDebug(void* pLaneData);
void RPBowRemoteSelectBalls(RPBowSequenceControllers* pControllers);
void RPBowDirectorReset(void* pGameMode);
void RPBowDirectorSetNagitaoshiScore(void* pGameMode, void* pArg,
                                     RPBowStageScore* pScore);
void RPBowCtrlReset(void* pLaneData, void* pPlayers, void* pArg20, void* pLane,
                    void* pArgC, u8 flag, f32 value);
bool RPBowRemoteIsTriggerSkip(RPBowSequenceControllers* pController);
int RPBowRemoteGetChannelFlag(RPBowSequenceControllers* pController);
void RPBowRemoteSetPlayer(RPBowSequenceControllers* pCtrl, s32 playerNo);
void fn_8031F28C(RPBowPlayer* pPlayer, int arg);
nw4r::math::MTX34 fn_8031EFE4(RPBowPlayer* pPlayer);
nw4r::math::VEC3 fn_8031FCB4(const RPBowAimCircle* pCircle);
void RPBowCameraUpdate(RPBowCamera* pCam);
void fn_80315990(u8 paused);
void RPBowLaneNagitaoshiUpdate(void* pLane);
void RPBowDirectorUpdate(RPBowSequenceUi* pUi);

void RPBowSequenceNagitaoshiUpdateResult(RPBowSequenceNagitaoshi* pSeq);
void RPBowSequenceNagitaoshiUpdateThrow(RPBowSequenceNagitaoshi* pSeq);
void RPBowSequenceNagitaoshiUpdateStageView(RPBowSequenceNagitaoshi* pSeq);
}
PinStatus RPBowLaneGetStandingPins(RPBowLane* pLaneContext);

/**
 * @brief Sets up the game flow and creates its sound actor
 */
extern "C" void RPBowSequenceNagitaoshiInit(RPBowSequenceNagitaoshi* pSeq, RPSportsBaseScene* pScene,
                            RPBowSequenceControllers* pControllers,
                            RPBowObjManager* pObjMgr, RPBowSequenceUi* pUi,
                            RPBowPlayer* pPlayer, RPBowCamera* pCamera,
                            RPBowStageScore* pScore, RPBowSequenceAim* pAim,
                            RPBowLaneNagitaoshi* pLane, void* pSwing) {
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
void RPBowSequenceNagitaoshi::StartGame(int, u8 debugStop, u8* pPositions,
                                        u8 allStrike, int stage, int, bool training) {
    if (RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer() == 0) {
        RPBowRemoteSelectBalls(pControllers);
    }

    if (stage >= 10) {
        stage = 9;
    }

    if (training) {
        ChangeMode(0);
    } else {
        ChangeMode(1);
    }
    timer = 0;

    pScore->Reset(allStrike, stage,
               pControllers->ballTypes[RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer()]);

    pScore->player = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
    pLane->lastRow = 3;
    pLane->SetPins(&pScore->pins);
    pLane->resetPinSetterState(0);
    RPBowDirectorReset(pUi);
    RPBowDirectorSetNagitaoshiScore(pUi, pScene, pScore);
    RPBowCtrlReset(pAim, pControllers, pSwing, pLane,
                   pPlayer, *pPositions, 0.0f);
    pCamera->resetCameraTransform();
    field_0x3C = debugStop;

    for (int i = 0; i < 4; i++) {
        pObjMgr->setLaneGroupVisibility(i, pPositions[i]);
    }

    this->pPositions = pPositions;
    field_0x44 = 3;
    field_0x48 = 0;
    field_0x4C = 0;
    pObjMgr->setAlternateMode(1);
    pObjMgr->bDrawGroupB = 0;
    pObjMgr->entities.alleyModels->mSceneFlags = 2;
    field_0x51 = 0;
    isNormalGame = training;
    aimRotation = 0.0f;
    aimPosition = 0.0f;
    endCount = 0;
    pLane->throwContext.isEnding = 0;
    started = 1;
}

void RPBowSequenceNagitaoshi::EndGame() {}

/**
 * @brief Gets the height of a pin's center above the lane
 */
f32 RPBowLaneNagitaoshi::GetPinCenterHeight() {
    return gBowlingPhysicsDataNagitaoshi.field_90;
}

// Gives the score to the current player and shows the results
static inline void FinishTraining(RPBowSequenceNagitaoshi* pSeq) {
    RPSportsScore score;
    score.SetValue(0, static_cast<u16>(pSeq->pScore->frames[0].total));
    int playerNo = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
    RPSportsPlayerMgr::GetInstance()->SetScore(score, playerNo);
    pSeq->pScene->StartTrainingResult();
}

/**
 * @brief Runs one frame of the game flow
 *
 * @return Whether the game has ended
 */
BOOL RPBowSequenceNagitaoshi::Update() {
    nw4r::math::MTX34 pinMtx;

    pPlayer->mSubData.mOffsetZ = gBowlingPhysicsData.field_1C;
    pAim->startZ = gBowlingPhysicsData.field_1C;
    this->pLane->remoteFlag = RPBowRemoteGetChannelFlag(pControllers);
    this->pUi->channelFlag = RPBowRemoteGetChannelFlag(pControllers);

    BOOL active = FALSE;
    if (pScene->GetWipeText3D()->IsSceneEnd() ||
        pScene->GetWipeText3D()->IsSceneCovered()) {
        active = TRUE;
    }

    this->pLane->throwContext.isEnding = 0;
    if (active) {
        switch (mode) {
        case 1:
            RPBowSequenceNagitaoshiUpdateStageView(this);
            break;
        case 0:
            if (timer == 0) {
                SetCamState(pCamera, 2);
                pPlayer->reset(0, 1);
                this->pLane->throwContext.throwState = 0;
                this->pUi->SetShowNagitaoshiIntro(true);
                RPBowRemoteSetPlayer(
                    pControllers,
                    RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer());
                pPlayer->mCurrentGroup = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
                RPBowBallModel* pBall = pObjMgr->entities.balls[0];
                s32 playerNo = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
                pBall->index = pControllers->ballTypes[playerNo];
                started = 1;
            }

            if (this->pUi->done) {
                this->pUi->SetShowNagitaoshiIntro(false);
                ChangeMode(1);
            }

            pCamera->GetPlayerAlpha();
            fn_8031F28C(pPlayer, 0);
            this->pLane->throwContext.ballMtx = fn_8031EFE4(pPlayer);
            break;
        case 2:
            RPBowSequenceNagitaoshiUpdateThrow(this);
            break;
        case 3:
            if (timer == 0) {
                this->pUi->SetShowTutorial(true);
                skipCount = 0;
                RPSndAudioMgr::GetInstance()->startSystemSe(0x87);
            }

            if (timer > 65) {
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

            pCamera->GetPlayerAlpha();
            fn_8031F28C(pPlayer, 0);
            break;
        case 4:
            RPBowSequenceNagitaoshiUpdateResult(this);
            break;
        case 6:
            if (timer == 0) {
                fn_8032AE54(reinterpret_cast<RPBowSkillRecord*>(pScore));
                if (isNormalGame) {
                    FinishTraining(this);
                } else if (RPSportsStaticMem::instance() != NULL) {
                    RPSportsStaticMem::instance()->SetCurrentPhysicalScore(
                        static_cast<u16>(pScore->field_0x3E0));
                    RPSportsStaticMem::instance()->ChangePhysicalScene();
                }
            }
            break;
        case 7: {
            if (timer == 0) {
                this->pUi->SetNagitaoshiEnd(true);
                RPBowRemoteSetPlayer(pControllers, 0);
            }

            BOOL end = FALSE;
            if (RPBowRemoteIsTriggerSkip(pControllers) && timer > 120) {
                end = TRUE;
            }

            if (end) {
                this->pUi->SetNagitaoshiEnd(false);
                ChangeMode(8);
            }
            break;
        }
        case 5:
            if (timer == 0) {
                this->pUi->SetShowFinishCaption(true);
            } else if (this->pUi->done) {
                this->pUi->SetShowFinishCaption(false);
                ChangeMode(6);
            }
            break;
        }

        timer++;
    } else {
        pCamera->GetPlayerAlpha();
        fn_8031F28C(pPlayer, 0);
    }

    if (mode <= 5) {
        pActor->holdSound(0x3BUL);
    }

    if (mode == 6 || mode == 7) {
        fn_80315990(1);
    } else {
        fn_80315990(0);
    }

    RPBowLaneNagitaoshiUpdate(this->pLane);

    RPBowPinModelNagitaoshi* pPins =
        static_cast<RPBowPinModelNagitaoshi*>(pObjMgr->entities.primaryProp);
    int count = 0;
    for (int i = 0; i < 100; i++) {
        const RPBowLane* pLane = this->pLane;
        int num = pLane->pinCount;
        if (i >= num ? false : pLane->pPinManager->pPinBodies[i]->isActive) {
            const nw4r::math::MTX34* pMtx = GetPinMtx(pLane, i, num, &pinMtx);
            pPins->transformMatrix(count, pMtx, this->pLane->GetPinCenterHeight());
            count++;
        }
    }
    pPins->clearMatrices(count);

    RPBowBallModel* pBall = pObjMgr->entities.balls[0];
    f32 size = gBowlingPhysicsData.field_110;
    nw4r::math::MTX34 ballMtx = this->pLane->throwContext.ballMtx;
    pBall->mtx = ballMtx;
    pBall->radius = size;
    pBall->alpha = pCamera->GetBallAlpha();

    pCamera->ctSub.playerPos =
        fn_8031FCB4(reinterpret_cast<const RPBowAimCircle*>(pPlayer));

    RPBowLane* pLane = this->pLane;
    RPBowCamera* pCam = pCamera;
    pCam->ctSub.ballPos = nw4r::math::VEC3(
        pLane->throwContext.ballMtx._03, pLane->throwContext.ballMtx._13,
        pLane->throwContext.ballMtx._23);
    RPBowCameraUpdate(pCamera);

    pObjMgr->entities.alleyModels->mBumperPosition =
        0.5f * gBowlingPhysicsDataNagitaoshi.field_14;
    pObjMgr->renderEntities(pCamera->projection, pCamera);
    RPBowDirectorUpdate(this->pUi);
    return mode == 8;
}

/**
 * @brief Runs debug actions for the scene
 */
void RPBowSequenceNagitaoshi::DebugAction(u32 state, int action) {
    if (action == 2) {
        pObjMgr->updateRenderModeAlpha(state, pCamera->GetPlayerAlpha());
    }

    if (state == 1 && action == 6) {
        pObjMgr->updateAllEntities();
        RPBowLaneNagitaoshiDraw(pLane);
        if (mode == 2) {
            fn_80320EF8(pAim);
        }
    }

    if (state == 4 && action == 3) {
        RPBowDirectorDrawDebug(pUi);
        RPBowCtrlDrawDebug(pAim);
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
extern "C" void RPBowSequenceNagitaoshiUpdateStageView(RPBowSequenceNagitaoshi* pSeq) {
    if (pSeq->timer == 0) {
        StartStageView(pSeq->pCamera, pSeq->pScore->GetStage());
        pSeq->pUi->SetShowNagitaoshiStage(true);
        pSeq->pPlayer->reset(1, 0);
        pSeq->pLane->lastRow = pSeq->pScore->GetStage() + 3;
        pSeq->pLane->SetPins(&pSeq->pScore->pins);
        pSeq->pLane->resetPinSetterState(0);
        RPBowRemoteSetPlayer(
            pSeq->pControllers,
            RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer());
        pSeq->pPlayer->mCurrentGroup = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
        RPBowBallModel* pBall = GetBall(pSeq->pObjMgr, 0);
        s32 playerNo = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
        pBall->index = pSeq->pControllers->ballTypes[playerNo];
        RPSndAudioMgr::GetInstance()->startWaveSound("FANFARE_Training_Nagitaoshi");
    }

    BOOL done = FALSE;
    if (RPBowRemoteIsTriggerSkip(pSeq->pControllers) && pSeq->timer > 10) {
        RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
            "SE_TR_Common_Sports_DemoSkipButton",
            RPBowRemoteGetChannelFlag(pSeq->pControllers));
        RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
            "SE_TR_Common_Sports_DemoSkipButton_TVSP",
            RPBowRemoteGetChannelFlag(pSeq->pControllers));
        done = TRUE;
    }

    if (pSeq->timer == 600) {
        done = TRUE;
    }

    if (done) {
        pSeq->ChangeMode(2);
        pSeq->pUi->SetShowNagitaoshiStage(false);
        pSeq->pUi->SetThrowResult(false);
    }

    pSeq->pCamera->GetPlayerAlpha();
    fn_8031F28C(pSeq->pPlayer, 0);
    pSeq->pLane->throwContext.ballMtx = fn_8031EFE4(pSeq->pPlayer);
}

// Records a throw and sets up the pins for the next one
inline void RPBowStageScore::RecordThrow(PinStatus result) {
    RPBowStageFrame* pFrame = &frames[frame];
    if (isAllStrike) {
        result.pinBits[3] = 0;
        result.pinBits[2] = 0;
        result.pinBits[1] = 0;
        result.pinBits[0] = 0;
    }

    pFrame->throws[pFrame->throwNum] = result;
    pFrame->throwNum++;
    lastPins = result;
    pins = result;
    isStrike = 0;
    field_0x3D1 = 0;

    if (result.getStandingPinCount() == 0) {
        isStrike = 1;
    }

    downNum = result.pinCount - result.getStandingPinCount();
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
extern "C" void RPBowSequenceNagitaoshiUpdateThrow(RPBowSequenceNagitaoshi* pSeq) {
    if (pSeq->timer == 0) {
        SetCamState(pSeq->pCamera, 3);
        s32 currentNo = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
        RPBowCtrlReset(pSeq->pAim, pSeq->pControllers, pSeq->pSwing,
                       pSeq->pLane, pSeq->pPlayer, pSeq->pPositions[currentNo],
                       0.0f);
        pSeq->pAim->SetPose(pSeq->aimPosition, pSeq->aimRotation);
        pSeq->pPlayer->reset(1, 0);
        pSeq->pLane->lastRow = pSeq->pScore->GetStage() + 3;
        pSeq->pLane->SetPins(&pSeq->pScore->pins);
        pSeq->pLane->resetPinSetterState(0);
        RPBowLane* pLane = pSeq->pLane;
        pLane->replayCount = 0;
        pLane->replaySlot = 0;
        pSeq->pLane->isLiveThrow = 1;
        RPBowRemoteSetPlayer(
            pSeq->pControllers,
            RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer());
        pSeq->idleCount = 0;

        if (pSeq->started) {
            pSeq->pUi->SetShowStartCaption(1);
            pSeq->pControllers->enabled = 0;
        } else {
            pSeq->pUi->SetShowNagitaoshi(1);
            RPSndAudioMgr::GetInstance()->startStreamOnce(0x42);
            RPSndAudioMgr::GetInstance()->stopWaveSound(0x19);
        }

        ClearThrow(pSeq->pLane);
        CamFields(pSeq->pCamera)->shakeFrame = 0;
        pSeq->streamStopped = 0;

        PinStatus none;
        none.pinCount = 10;
        none.pinBits[3] = 0;
        none.pinBits[2] = 0;
        none.pinBits[1] = 0;
        none.pinBits[0] = 0;
        pSeq->pLane->replayStandingPins = none;
    } else if (pSeq->started) {
        RPBowSequenceUi* pUi = pSeq->pUi;
        if (pUi->done) {
            pUi->SetShowStartCaption(0);
            pSeq->pUi->SetShowNagitaoshi(1);
            pSeq->pControllers->enabled = 1;
            pSeq->started = 0;
            RPSndAudioMgr::GetInstance()->stopWaveSound(0x19);
        }
    }

    RPBowCtrlUpdateAim(pSeq->pAim, TRUE, 0.5f * gBowlingPhysicsDataNagitaoshi.field_14, 0.6f);

    RPBowSequenceAim* pAim = pSeq->pAim;
    pSeq->aimPosition = pAim->position;
    pSeq->aimRotation = pAim->rotation;
    pSeq->pPlayer->mSubData.mRotY = pAim->rotation;
    CamFields(pSeq->pCamera)->aimRotation = pSeq->pAim->rotation;
    pSeq->pPlayer->mSubData.mOffsetX = pSeq->pAim->position;
    CamFields(pSeq->pCamera)->aimPosition = pSeq->pAim->position;
    CamFields(pSeq->pCamera)->isZoomed = pSeq->pAim->isZoomed;
    pSeq->pUi->isAimZoomed = pSeq->pAim->isZoomed;

    if (!pSeq->started) {
        pSeq->pUi->SetShowNagitaoshi(pSeq->pAim->isZoomed == 0);
    }

    if (pSeq->pCamera->GetPlayerAlpha() > 0.02f || pSeq->timer < 10) {
        pSeq->pCamera->GetPlayerAlpha();
        fn_8031F28C(pSeq->pPlayer, 0);
    }

    RPBowCtrlUpdateSwing(pSeq->pAim);

    pAim = pSeq->pAim;
    if (pAim->isSwingStarted) {
        SetCamState(pSeq->pCamera, 4);
        pSeq->pUi->SetShowMoveExplain(0, 0);
        pSeq->pScene->SetPauseEnable(FALSE);
    } else if (!pSeq->started) {
        pSeq->pUi->SetShowMoveExplain(1, pAim->turnMode == 1);
    }

    if (pSeq->pAim->isThrown) {
        pSeq->pUi->SetShowPins(0);
        pSeq->pUi->SetShowShortScore(0);
        if (pSeq->pAim->isMisthrown) {
            RPBowCamera* pCam = pSeq->pCamera;
            SetCamState(pCam, 5);
            CamFields(pCam)->followBallBehind = 0;
            pSeq->ChangeMode(3);
            pSeq->pScene->SetPauseEnable(TRUE);
        } else {
            int stage = pSeq->pScore->GetStage();
            RPBowSequenceCamera* pCam = CamFields(pSeq->pCamera);
            pCam->thrown = 1.0f;
            pCam->followFovStage = stage;
        }
        pSeq->pUi->SetShowNagitaoshi(0);
    }

    RPBowThrowLine* pGuide = pSeq->pObjMgr->entities.trajectoryGuide;
    if (pSeq->timer == 0) {
        pGuide->reset();
    }

    pAim = pSeq->pAim;
    SetGuideAim(pGuide, pAim->GetPosition(), pAim->GetRotation(), pAim->turnMode == 1,
                pAim->IsZoomed(), 0.0f, 0.5f * gBowlingPhysicsDataNagitaoshi.field_14);
    pGuide->mIsVisible = !pSeq->pAim->isSwingStarted && !pSeq->started;

    if (pSeq->pAim->isThrown) {
        pSeq->pUi->SetShowGuidance(0);
    } else {
        pSeq->idleCount++;
        pSeq->pUi->isSwingReady = RPBowCtrlIsReady(pSeq->pAim);

        if ((int)RPBowRemoteGetSkillLevel(pSeq->pControllers) == 0) {
            if (pSeq->pAim->isZoomed) {
                pSeq->idleCount = 0;
            }

            if (pSeq->idleCount > 40 && !pSeq->pAim->isSwingStarted && !pSeq->started) {
                pSeq->pUi->SetShowGuidance(1);
            } else {
                pSeq->pUi->SetShowGuidance(0);
            }
        } else if (!pSeq->pUi->showGuidance) {
            if (HasInput(pSeq->pControllers)) {
                pSeq->idleCount = 0;
            }
            if (pSeq->idleCount == 300) {
                pSeq->pUi->SetShowGuidance(1);
            }
        } else if (pSeq->idleCount > 390) {
            if (HasInput(pSeq->pControllers)) {
                pSeq->pUi->SetShowGuidance(0);
                pSeq->idleCount = 0;
            }
        }
    }

    BOOL lost = FALSE;
    if (pSeq->pLane->throwContext.isBallReturned) {
        lost = TRUE;
        pSeq->pScene->SetPauseEnable(TRUE);
    }

    if (!pSeq->streamStopped) {
        ThrowContext& rThrow = pSeq->pLane->throwContext;
        if (rThrow.isPinHit || rThrow.isBackWallSoundPlayed || rThrow.switchSteps) {
            RPSndAudioMgr::GetInstance()->stopStream(5);
            pSeq->streamStopped = 1;
        }
    }

    if (pSeq->pLane->IsThrowOver() || pSeq->pLane->hasLeftLane || lost) {
        pSeq->pScene->SetPauseEnable(TRUE);
        if (!pSeq->streamStopped) {
            RPSndAudioMgr::GetInstance()->stopStream(5);
        }

        pSeq->pUi->SetShowNagitaoshi(0);

        pSeq->pScore->RecordThrow(RPBowLaneGetStandingPins(pSeq->pLane));
        pSeq->pLane->replayStandingPins = RPBowLaneGetStandingPins(pSeq->pLane);

        pSeq->field_0x61 =
            (pSeq->pLane->hasLeftLane && !pSeq->pScore->VF_0x18()) || lost;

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

    if (pSeq->pLane->throwContext.switchSteps) {
        RPBowSequenceCamera* pCam = CamFields(pSeq->pCamera);
        if (pCam->shakeFrame == 0) {
            pCam->shakeFrame = 1;
        }
    }
}

static inline void ResetTrLane(RPBowLaneNagitaoshi* pLane) {
    pLane->throwContext.isReplayRequested = 1;
    pLane->throwContext.isOver = 0;
    pLane->throwContext.switchSteps = 0;
}

/**
 * @brief Steps the training demo and lets the player skip it
 */
extern "C" void RPBowSequenceNagitaoshiUpdateResult(RPBowSequenceNagitaoshi* pSeq) {
    if (pSeq->timer == 0) {
        pSeq->pLane->isLiveThrow = 0;
        if (!pSeq->field_0x61) {
            ResetTrLane(pSeq->pLane);
        }

        RPBowSequenceUi* pFlags = pSeq->pUi;
        pFlags->isThrowResult = true;
        pFlags->done = false;
        pSeq->field_0x60 = false;

        if (!pSeq->pScore->VF_0x18()) {
            RPBowSequenceUi* pFlags = pSeq->pUi;
            pFlags->showDownNum = true;
            pFlags->done = false;
            pSeq->field_0x60 = true;
        }

        RPBowLaneNagitaoshi* pLane = pSeq->pLane;
        pLane->hasTouchedPit = 0;
        pLane->hasLeftLane = 0;
        pSeq->endCount = 0;
    }

    RPBowLaneNagitaoshi* pLane = pSeq->pLane;
    if ((pLane->throwContext.isPinHit && pSeq->timer != 0 && !pSeq->field_0x60) ||
        pLane->throwContext.switchSteps > 90) {
        RPBowSequenceUi* pFlags = pSeq->pUi;
        pFlags->showDownNum = true;
        pFlags->done = false;

        if (pSeq->field_0x51) {
            RPBowSequenceUi* pFlags = pSeq->pUi;
            pFlags->playStrike = true;
            pFlags->done = false;
        }
    }

    pSeq->pLane->resetPinSetterState(0);

    BOOL done = FALSE;
    if (pSeq->field_0x61) {
        if (pSeq->timer == 0) {
            RPBowSequenceUi* pFlags = pSeq->pUi;
            pFlags->showMiss = true;
            pFlags->done = false;
            SetCamState(pSeq->pCamera, 6);
        }

        if (pSeq->timer > 180) {
            pSeq->endCount = 180;
        }
    } else if (pSeq->pScore->GetLastPins().getStandingPinCount() == 0) {
        if (pSeq->timer == 0) {
            SetCamState(pSeq->pCamera, 14);
            ResetTrLane(pSeq->pLane);
            RPBowLaneNagitaoshi* pLane = pSeq->pLane;
            pLane->hasTouchedPit = 0;
            pLane->hasLeftLane = 0;
            CamFields(pSeq->pCamera)->shakeFrame = 0;
        }

        if (pSeq->timer == 120) {
            ResetTrLane(pSeq->pLane);
            RPBowLaneNagitaoshi* pLane = pSeq->pLane;
            pLane->hasTouchedPit = 0;
            pLane->hasLeftLane = 0;
            SetCamState(pSeq->pCamera, 15);
            CamFields(pSeq->pCamera)->shakeFrame = 0;
        }

        if (pSeq->timer == 240) {
            ResetTrLane(pSeq->pLane);
            RPBowLaneNagitaoshi* pLane = pSeq->pLane;
            pLane->hasTouchedPit = 0;
            pLane->hasLeftLane = 0;
            SetCamState(pSeq->pCamera, 13);
            CamFields(pSeq->pCamera)->shakeFrame = 0;
        }

        if (pSeq->timer > 360 && pSeq->pLane->IsThrowOver() &&
            pSeq->endCount == 0) {
            pSeq->endCount = 1;
        }
    } else {
        if (pSeq->timer == 0) {
            SetCamState(pSeq->pCamera, 13);
            ResetTrLane(pSeq->pLane);
            RPBowLaneNagitaoshi* pLane = pSeq->pLane;
            pLane->hasTouchedPit = 0;
            pLane->hasLeftLane = 0;
        }

        if (pSeq->timer > 120 && pSeq->pLane->IsThrowOver() &&
            pSeq->endCount == 0) {
            pSeq->endCount = 1;
        }
    }

    if (pSeq->endCount != 0) {
        if (++pSeq->endCount > 120) {
            done = TRUE;
        }
        pSeq->pLane->throwContext.isEnding = 1;
    }

    if (pSeq->field_0x3C) {
        done = FALSE;
    }

    if (pSeq->timer > 5 && RPBowRemoteIsTriggerSkip(pSeq->pControllers)) {
        RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
            "SE_TR_Common_Sports_DemoSkipButton",
            RPBowRemoteGetChannelFlag(pSeq->pControllers));
        RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
            "SE_TR_Common_Sports_DemoSkipButton_TVSP",
            RPBowRemoteGetChannelFlag(pSeq->pControllers));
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
        pFlags->isThrowResult = false;
        pFlags->done = false;
        pFlags = pSeq->pUi;
        pFlags->playStrike = false;
        pFlags->done = false;
        pFlags = pSeq->pUi;
        pFlags->showNiceThrow = false;
        pFlags->done = false;
        pFlags = pSeq->pUi;
        pFlags->showDownNum = false;
        pFlags->done = false;
        pFlags = pSeq->pUi;
        pFlags->showMiss = false;
        pFlags->done = false;
    }

    if (pSeq->pLane->throwContext.switchSteps != 0) {
        RPBowSequenceCamera* pCamera = CamFields(pSeq->pCamera);
        if (pCamera->shakeFrame == 0) {
            pCamera->shakeFrame = 1;
        }
    }
}

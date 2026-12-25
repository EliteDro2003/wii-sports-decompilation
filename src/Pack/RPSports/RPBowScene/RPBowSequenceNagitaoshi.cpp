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

#include <Pack/RPAudio/archive/rp_Bow_sound.h>

// NOTE: No official symbols exist for this unit. Names are guesses.
// The functions are written in reverse address order (-inline deferred).

enum {
    //! Throws of a game
    THROW_NUM = 10,
    //! Pins of the first throw
    FIRST_PIN_NUM = 10,

    // Frames

    //! A closes the tutorial only after this time
    TUTORIAL_MIN_FRAMES = 65,
    //! Longest time of the stage view
    STAGE_VIEW_FRAMES = 600,
    //! Time of the miss text when there is no replay
    MISS_FRAMES = 180,
    //! Shortest time of a replay. The first two of a strike last this long
    REPLAY_MIN_FRAMES = 120,
    //! Time after the end of the replay
    REPLAY_END_FRAMES = 120,
    //! Fade of the music at the end of a throw
    BGM_FADE_FRAMES = 5,
    //! Fade of the fanfare of the stage view
    FANFARE_FADE_FRAMES = 25
};

// Power Throws tuning data
extern "C" BowlingPhysicsData gBowlingPhysicsDataNagitaoshi;
BowlingPhysicsData gBowlingPhysicsDataNagitaoshi;

/**
 * @brief The throws of one player
 */
struct RPBowStageFrame {
    int throwNum;         // at 0x0
    PinStatus throws[10]; // at 0x4, pins that each throw left standing
    int total;            // at 0xCC, points
    int stage;            // at 0xD0, goes up after each throw but the last
    u8 strikes[0xC];      // at 0xD4, whether each throw left no pin
};

/**
 * @brief The score of the game, as this unit uses it
 * @details The same class as in RPBowScene.cpp. RPBowScene owns it.
 */
class RPBowStageScore {
public:
    virtual int GetPlayerNum();     // at 0x8
    virtual int GetCurrentPlayer(); // at 0xC
    virtual BOOL IsStrike();        // at 0x10
    virtual BOOL IsSpare();         // at 0x14
    virtual int GetDownNum();       // at 0x18

    int playerNum;              // at 0x4, always 4
    int recordNo;               // at 0x8, goes up when the game ends
    RPBowStageFrame records[4]; // at 0xC, only the first is used
    PinStatus pins;             // at 0x38C, pins of the next throw
    PinStatus lastPins;         // at 0x3A0, pins that the last throw left
    PinStatus prevPins;         // at 0x3B4, same as pins

    // Results of the last throw
    bool isGameOver;            // at 0x3C8
    bool isNextStage;           // at 0x3C9
    u8 isAllStrike;             // at 0x3CA, debug: every throw is a strike
    int fixedStage;             // at 0x3CC, debug: stage to play, or -1
    u8 isStrike;                // at 0x3D0
    u8 isSpare;                 // at 0x3D1, only cleared
    int downNum;                // at 0x3D4, pins that fell

    int playerNo;               // at 0x3D8
    int ballType;               // at 0x3DC, ball model of the player
    f32 fitnessScore;           // at 0x3E0, points for the fitness test

    int GetStage() {
        if (fixedStage >= 0) {
            return fixedStage;
        }
        return records[recordNo].stage;
    }

    const PinStatus& GetLastPins() const {
        return lastPins;
    }

    inline void Reset(u8 allStrike, int stage, int ballType);
    inline void RecordThrow(PinStatus result);
};

// Clears what the lane noted about the last throw
static inline void ClearThrow(RPBowLaneNagitaoshi* pLane) {
    pLane->hasTouchedPit = 0;
    pLane->hasLeftLane = 0;
}

extern "C" {
void RPBowLaneNagitaoshiDraw(void* pLane);
void fn_80320EF8(void* pAim); // Empty, purpose unknown
void RPBowDirectorDrawDebug(void* pUi);
void RPBowCtrlDrawDebug(void* pAim);
void RPBowRemoteSelectBalls(RPBowSequenceControllers* pControllers);
void RPBowDirectorReset(void* pUi);
void RPBowDirectorSetNagitaoshiScore(void* pUi, void* pScene,
                                     RPBowStageScore* pScore);
void RPBowCtrlReset(void* pAim, void* pControllers, void* pSwing, void* pLane,
                    void* pPlayer, u8 isRightHanded, f32 center);
bool RPBowRemoteIsTriggerSkip(RPBowSequenceControllers* pControllers);
int RPBowRemoteGetChannelFlag(RPBowSequenceControllers* pControllers);
void RPBowRemoteSetPlayer(RPBowSequenceControllers* pCtrl, s32 playerNo);
// Moves, animates and draws the player. The last argument is not used
void RPBowPlayerCalc(RPBowPlayer* pPlayer, f32 alpha, int arg);
// Gets the pose of the ball in the hand of the player
nw4r::math::MTX34 RPBowPlayerGetBallMtx(RPBowPlayer* pPlayer);
// Gets the point that the walk of the player has reached
nw4r::math::VEC3 RPBowPlayerGetWalkPos(const RPBowPlayer* pPlayer);
void RPBowCameraUpdate(RPBowCamera* pCam);
// Turns the sounds of the balls, the pins and the steps off (1) or on (0)
void RPBowSoundSetMute(u8 isMuted);
void RPBowLaneNagitaoshiUpdate(void* pLane);
void RPBowDirectorUpdate(RPBowSequenceUi* pUi);

void RPBowSequenceNagitaoshiUpdateResult(RPBowSequenceNagitaoshi* pSeq);
void RPBowSequenceNagitaoshiUpdateThrow(RPBowSequenceNagitaoshi* pSeq);
void RPBowSequenceNagitaoshiUpdateStageView(RPBowSequenceNagitaoshi* pSeq);
}
PinStatus RPBowLaneGetStandingPins(RPBowLane* pLane);

/**
 * @brief Gives the game flow the parts of the scene and creates its sound actor
 */
extern "C" void RPBowSequenceNagitaoshiInit(
    RPBowSequenceNagitaoshi* pSeq, RPSportsBaseScene* pScene,
    RPBowSequenceControllers* pControllers, RPBowObjManager* pObjMgr,
    RPBowSequenceUi* pUi, RPBowPlayer* pPlayer, RPBowCamera* pCamera,
    RPBowStageScore* pScore, RPBowSequenceAim* pAim, RPBowLaneNagitaoshi* pLane,
    void* pSwing) {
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

// Sets ten standing pins
static inline void ResetPins(PinStatus& rPins) {
    rPins.pinBits[0] = -1;
    rPins.pinBits[1] = -1;
    rPins.pinBits[2] = -1;
    rPins.pinBits[3] = -1;
    rPins.pinCount = 10;
}

// Sets num standing pins
static inline void SetPins(PinStatus& rPins, int num) {
    rPins.pinBits[3] = -1;
    rPins.pinBits[2] = -1;
    rPins.pinBits[1] = -1;
    rPins.pinBits[0] = -1;
    rPins.pinCount = num;
}

/**
 * @brief Clears the score for a new game, with the pins of the first throw
 */
inline void RPBowStageScore::Reset(u8 allStrike, int stage, int ballType) {
    playerNum = 4;
    recordNo = 0;
    std::memset(records, 0, sizeof(records));
    isAllStrike = allStrike;
    SetPins(pins, FIRST_PIN_NUM);
    ResetPins(prevPins);
    isGameOver = false;
    isNextStage = false;
    ResetPins(lastPins);
    fixedStage = stage;
    playerNo = 0;
    this->ballType = ballType;
}

/**
 * @brief Starts a game of the current player
 * @details The fitness test has no intro. It starts with the stage view.
 */
void RPBowSequenceNagitaoshi::StartGame(int, u8 debugStop, u8* pIsRightHanded,
                                        u8 allStrike, int stage, int,
                                        bool training) {
    // Choose the balls of all players before the first one plays
    if (RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer() == 0) {
        RPBowRemoteSelectBalls(pControllers);
    }

    if (stage >= THROW_NUM) {
        stage = THROW_NUM - 1;
    }

    if (training) {
        ChangeMode(EMode_Intro);
    } else {
        ChangeMode(EMode_StageView);
    }
    timer = 0;

    // Set up the first throw and the parts of the scene
    pScore->Reset(allStrike, stage,
                  pControllers->ballTypes[RPSportsPlayerMgr::GetInstance()
                                              ->GetCurrentPlayer()]);

    pScore->playerNo = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
    pLane->lastRow = 3;
    pLane->SetPins(&pScore->pins);
    pLane->ResetPinSetter(0);
    RPBowDirectorReset(pUi);
    RPBowDirectorSetNagitaoshiScore(pUi, pScene, pScore);
    RPBowCtrlReset(pAim, pControllers, pSwing, pLane, pPlayer, *pIsRightHanded,
                   0.0f);
    pCamera->resetCameraTransform();
    isDebugStop = debugStop;

    for (int i = 0; i < 4; i++) {
        pObjMgr->setPlayerHand(i, pIsRightHanded[i]);
    }

    this->pIsRightHanded = pIsRightHanded;
    field_0x44 = 3;
    throwCount = 0;
    field_0x4C = 0;
    pObjMgr->setPowerThrows(1);
    pObjMgr->bShowPinSetters = 0;
    pObjMgr->entities.pField->mSceneFlags =
        RPBowField::ESceneFlag_PowerThrows;
    isStrike = 0;
    isTraining = training;
    aimRotation = 0.0f;
    aimPosition = 0.0f;
    endCount = 0;
    pLane->throwContext.isEnding = 0;
    isWaitingStart = 1;
}

void RPBowSequenceNagitaoshi::EndGame() {}

/**
 * @brief Gets the height of a pin's center above the lane
 */
f32 RPBowLaneNagitaoshi::GetPinCenterHeight() {
    return gBowlingPhysicsDataNagitaoshi.pinCenterHeight;
}

// Gives the points to the current player as the score, and shows the results
static inline void FinishTraining(RPBowSequenceNagitaoshi* pSeq) {
    RPSportsScore score;
    score.SetValue(0, static_cast<u16>(pSeq->pScore->records[0].total));
    int playerNo = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
    RPSportsPlayerMgr::GetInstance()->SetScore(score, playerNo);
    pSeq->pScene->StartTrainingResult();
}

/**
 * @brief Runs one frame of the game flow
 * @details The mode stands still while a wipe closes or opens. The lane, the
 * camera and the models go on.
 *
 * @return Whether the game has ended
 */
BOOL RPBowSequenceNagitaoshi::Update() {
    nw4r::math::MTX34 pinMtx;

    pPlayer->mThrow.mStartZ = gBowlingPhysicsData.playerZ;
    pAim->startZ = gBowlingPhysicsData.playerZ;
    this->pLane->remoteFlag = RPBowRemoteGetChannelFlag(pControllers);
    this->pUi->channelFlag = RPBowRemoteGetChannelFlag(pControllers);

    // Run the mode, unless a wipe is closing or opening
    BOOL active = FALSE;
    if (pScene->GetWipeText3D()->IsSceneEnd() ||
        pScene->GetWipeText3D()->IsSceneCovered()) {
        active = TRUE;
    }

    this->pLane->throwContext.isEnding = 0;
    if (active) {
        switch (mode) {
        case EMode_StageView:
            RPBowSequenceNagitaoshiUpdateStageView(this);
            break;
        case EMode_Intro:
            if (timer == 0) {
                SetCamState(pCamera, BOWLING_CAMERA_STATE_TRAINING_RECORD);
                pPlayer->ResetThrow(0, 1);
                this->pLane->throwContext.throwState = 0;
                this->pUi->SetShowNagitaoshiIntro(true);
                RPBowRemoteSetPlayer(
                    pControllers,
                    RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer());
                pPlayer->mCurrentPlayer =
                    RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
                RPBowBallModel* pBall = pObjMgr->entities.balls[0];
                s32 playerNo =
                    RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
                pBall->index = pControllers->ballTypes[playerNo];
                isWaitingStart = 1;
            }

            if (this->pUi->done) {
                this->pUi->SetShowNagitaoshiIntro(false);
                ChangeMode(EMode_StageView);
            }

            RPBowPlayerCalc(pPlayer, pCamera->GetPlayerAlpha(), 0);
            this->pLane->throwContext.ballMtx = RPBowPlayerGetBallMtx(pPlayer);
            break;
        case EMode_Throw:
            RPBowSequenceNagitaoshiUpdateThrow(this);
            break;
        case EMode_FailedThrow:
            if (timer == 0) {
                this->pUi->SetShowTutorial(true);
                skipCount = 0;
                RPSndAudioMgr::GetInstance()->startSystemSe(
                    SE_TR_COMMON_win_OPEN);
            }

            if (timer > TUTORIAL_MIN_FRAMES) {
                if (RPBowRemoteIsTriggerSkip(pControllers)) {
                    this->pUi->SetShowTutorial(false);
                    if (skipCount == 0) {
                        RPSndAudioMgr::GetInstance()->startSystemSe(
                            SE_TR_COMMON_win_CLOSE);
                    }
                    skipCount++;
                }

                RPBowSequenceUi* pUi = this->pUi;
                if (pUi->done) {
                    ChangeMode(EMode_Throw);
                    pUi->SetShowTutorial(false);
                }
            }

            RPBowPlayerCalc(pPlayer, pCamera->GetPlayerAlpha(), 0);
            break;
        case EMode_ThrowResult:
            RPBowSequenceNagitaoshiUpdateResult(this);
            break;
        case EMode_GameResult:
            if (timer == 0) {
                RPBowScoreCalcSetNagitaoshiFitness(
                    reinterpret_cast<RPBowSkillRecord*>(pScore));
                if (isTraining) {
                    FinishTraining(this);
                } else if (RPSportsStaticMem::instance() != NULL) {
                    RPSportsStaticMem::instance()->SetCurrentPhysicalScore(
                        static_cast<u16>(pScore->fitnessScore));
                    RPSportsStaticMem::instance()->ChangePhysicalScene();
                }
            }
            break;
        case EMode_WaitEnd: {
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
                ChangeMode(EMode_End);
            }
            break;
        }
        case EMode_Finish:
            if (timer == 0) {
                this->pUi->SetShowFinishCaption(true);
            } else if (this->pUi->done) {
                this->pUi->SetShowFinishCaption(false);
                ChangeMode(EMode_GameResult);
            }
            break;
        }

        timer++;
    } else {
        RPBowPlayerCalc(pPlayer, pCamera->GetPlayerAlpha(), 0);
    }

    // Sounds of the room, until the result
    if (mode <= EMode_Finish) {
        pActor->holdSound(static_cast<u32>(SE_LV_NagitaoshiEnvSE));
    }

    if (mode == EMode_GameResult || mode == EMode_WaitEnd) {
        RPBowSoundSetMute(1);
    } else {
        RPBowSoundSetMute(0);
    }

    RPBowLaneNagitaoshiUpdate(this->pLane);

    // Draw the pins
    RPBowPinModelNagitaoshi* pPins =
        static_cast<RPBowPinModelNagitaoshi*>(pObjMgr->entities.pPins91);
    int count = 0;
    for (int i = 0; i < 100; i++) {
        const RPBowLane* pLane = this->pLane;
        int num = pLane->pinCount;
        if (i >= num ? false : pLane->pPinManager->pPinBodies[i]->isActive) {
            const nw4r::math::MTX34* pMtx = GetPinMtx(pLane, i, num, &pinMtx);
            pPins->transformMatrix(count, pMtx,
                                   this->pLane->GetPinCenterHeight());
            count++;
        }
    }
    pPins->clearMatrices(count);

    // Give the poses of the ball and of the player to the models and the camera
    RPBowBallModel* pBall = pObjMgr->entities.balls[0];
    f32 size = gBowlingPhysicsData.ballRadius;
    nw4r::math::MTX34 ballMtx = this->pLane->throwContext.ballMtx;
    pBall->mtx = ballMtx;
    pBall->radius = size;
    pBall->alpha = pCamera->GetBallAlpha();

    pCamera->ctSub.playerPos = RPBowPlayerGetWalkPos(pPlayer);

    RPBowLane* pLane = this->pLane;
    RPBowCamera* pCam = pCamera;
    pCam->ctSub.ballPos = nw4r::math::VEC3(
        pLane->throwContext.ballMtx._03, pLane->throwContext.ballMtx._13,
        pLane->throwContext.ballMtx._23);
    RPBowCameraUpdate(pCamera);

    pObjMgr->entities.pField->mBumperPosition =
        0.5f * gBowlingPhysicsDataNagitaoshi.laneWidth;
    pObjMgr->renderEntities(pCamera->projection, pCamera);
    RPBowDirectorUpdate(this->pUi);
    return mode == EMode_End;
}

/**
 * @brief Does the work of one drawing pass (see IRPBowSequence::UserDraw)
 *
 * @param state View that is drawn
 * @param action Drawing pass, an RPGrpRenderer::RenderPassState
 */
void RPBowSequenceNagitaoshi::UserDraw(u32 view, int pass) {
    if (pass == RPGrpRenderer::RENDERPASS_DRAWBEFORE) {
        pObjMgr->updateVisibility(view, pCamera->GetPlayerAlpha());
    }

    if (view == VIEW_SCENE && pass == RPGrpRenderer::RENDERPASS_3DOPA) {
        pObjMgr->updateAllEntities();
        RPBowLaneNagitaoshiDraw(pLane);
        if (mode == EMode_Throw) {
            fn_80320EF8(pAim);
        }
    }

    if (view == VIEW_DEBUG && pass == RPGrpRenderer::RENDERPASS_DRAW) {
        RPBowDirectorDrawDebug(pUi);
        RPBowCtrlDrawDebug(pAim);
    }
}

// Starts the camera animation that shows the pins of a stage
static inline void StartStageView(RPBowCamera* pCam, int stage) {
    SetCamState(pCam, BOWLING_CAMERA_STATE_POWER_THROWS_PIN_TRANSITION);
    pCam->powerThrowStage = stage;
}

/**
 * @brief Sets up the pins of the next throw and shows them, until the time is
 * up or the player skips it with A
 */
extern "C" void
RPBowSequenceNagitaoshiUpdateStageView(RPBowSequenceNagitaoshi* pSeq) {
    if (pSeq->timer == 0) {
        StartStageView(pSeq->pCamera, pSeq->pScore->GetStage());
        pSeq->pUi->SetShowNagitaoshiStage(true);
        pSeq->pPlayer->ResetThrow(1, 0);
        pSeq->pLane->lastRow = pSeq->pScore->GetStage() + 3;
        pSeq->pLane->SetPins(&pSeq->pScore->pins);
        pSeq->pLane->ResetPinSetter(0);
        RPBowRemoteSetPlayer(
            pSeq->pControllers,
            RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer());
        pSeq->pPlayer->mCurrentPlayer =
            RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
        RPBowBallModel* pBall = GetBall(pSeq->pObjMgr, 0);
        s32 playerNo = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
        pBall->index = pSeq->pControllers->ballTypes[playerNo];
        RPSndAudioMgr::GetInstance()->startWaveSound(
            "FANFARE_Training_Nagitaoshi");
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

    if (pSeq->timer == STAGE_VIEW_FRAMES) {
        done = TRUE;
    }

    if (done) {
        pSeq->ChangeMode(RPBowSequenceNagitaoshi::EMode_Throw);
        pSeq->pUi->SetShowNagitaoshiStage(false);
        pSeq->pUi->SetThrowResult(false);
    }

    RPBowPlayerCalc(pSeq->pPlayer, pSeq->pCamera->GetPlayerAlpha(), 0);
    pSeq->pLane->throwContext.ballMtx = RPBowPlayerGetBallMtx(pSeq->pPlayer);
}

/**
 * @brief Records a throw and sets up the pins of the next one
 *
 * @param result Pins that still stand
 */
inline void RPBowStageScore::RecordThrow(PinStatus result) {
    RPBowStageFrame* pRecord = &records[recordNo];
    if (isAllStrike) {
        result.pinBits[3] = 0;
        result.pinBits[2] = 0;
        result.pinBits[1] = 0;
        result.pinBits[0] = 0;
    }

    pRecord->throws[pRecord->throwNum] = result;
    pRecord->throwNum++;
    lastPins = result;
    pins = result;
    isStrike = 0;
    isSpare = 0;

    if (result.getStandingPinCount() == 0) {
        isStrike = 1;
    }

    // A strike counts double
    downNum = result.pinCount - result.getStandingPinCount();
    pRecord->total += downNum;
    if (isStrike) {
        pRecord->total += downNum;
    }

    pRecord->strikes[pRecord->throwNum - 1] = isStrike;
    isNextStage = false;
    isGameOver = false;

    if (pRecord->throwNum == THROW_NUM) {
        SetPins(pins, FIRST_PIN_NUM);
        ResetPins(prevPins);
        isNextStage = false;
        isGameOver = true;
        recordNo++;
    } else {
        pRecord->stage++;
        isNextStage = true;

        // The number of pins with one row more
        int num = 0;
        for (int row = 1; row <= pRecord->stage + 4; row++) {
            num += row;
        }
        SetPins(pins, num);
    }

    prevPins = pins;
}

/**
 * @brief Runs a throw, from the aim until the ball and the pins stop
 */
extern "C" void
RPBowSequenceNagitaoshiUpdateThrow(RPBowSequenceNagitaoshi* pSeq) {
    if (pSeq->timer == 0) {
        // Set up the pins and the aim. The aim starts in the middle, or where
        // the player left it before a failed throw.
        SetCamState(pSeq->pCamera, BOWLING_CAMERA_STATE_ADJUSTING_SHOT);
        s32 currentNo = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
        RPBowCtrlReset(pSeq->pAim, pSeq->pControllers, pSeq->pSwing,
                       pSeq->pLane, pSeq->pPlayer,
                       pSeq->pIsRightHanded[currentNo], 0.0f);
        pSeq->pAim->SetPose(pSeq->aimPosition, pSeq->aimRotation);
        pSeq->pPlayer->ResetThrow(1, 0);
        pSeq->pLane->lastRow = pSeq->pScore->GetStage() + 3;
        pSeq->pLane->SetPins(&pSeq->pScore->pins);
        pSeq->pLane->ResetPinSetter(0);
        RPBowLane* pLane = pSeq->pLane;
        pLane->replayCount = 0;
        pLane->replaySlot = 0;
        pSeq->pLane->isLiveThrow = 1;
        RPBowRemoteSetPlayer(
            pSeq->pControllers,
            RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer());
        pSeq->idleCount = 0;

        // The first throw waits for the start caption
        if (pSeq->isWaitingStart) {
            pSeq->pUi->SetShowStartCaption(1);
            pSeq->pControllers->enabled = 0;
        } else {
            pSeq->pUi->SetShowNagitaoshi(1);
            RPSndAudioMgr::GetInstance()->startStreamOnce(
                BGM_Training_Nagitaoshi);
            RPSndAudioMgr::GetInstance()->stopWaveSound(FANFARE_FADE_FRAMES);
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
    } else if (pSeq->isWaitingStart) {
        // Let the player start when the caption is over
        RPBowSequenceUi* pUi = pSeq->pUi;
        if (pUi->done) {
            pUi->SetShowStartCaption(0);
            pSeq->pUi->SetShowNagitaoshi(1);
            pSeq->pControllers->enabled = 1;
            pSeq->isWaitingStart = 0;
            RPSndAudioMgr::GetInstance()->stopWaveSound(FANFARE_FADE_FRAMES);
        }
    }

    // Move the aim, and give it to the player, the camera and the texts
    RPBowCtrlUpdateAim(pSeq->pAim, TRUE,
                       0.5f * gBowlingPhysicsDataNagitaoshi.laneWidth, 0.6f);

    RPBowSequenceAim* pAim = pSeq->pAim;
    pSeq->aimPosition = pAim->position;
    pSeq->aimRotation = pAim->rotation;
    pSeq->pPlayer->mThrow.mWalkAngle = pAim->rotation;
    CamFields(pSeq->pCamera)->aimRotation = pSeq->pAim->rotation;
    pSeq->pPlayer->mThrow.mStartX = pSeq->pAim->position;
    CamFields(pSeq->pCamera)->aimPosition = pSeq->pAim->position;
    CamFields(pSeq->pCamera)->isZoomed = pSeq->pAim->isZoomed;
    pSeq->pUi->isAimZoomed = pSeq->pAim->isZoomed;

    if (!pSeq->isWaitingStart) {
        pSeq->pUi->SetShowNagitaoshi(pSeq->pAim->isZoomed == 0);
    }

    if (pSeq->pCamera->GetPlayerAlpha() > 0.02f || pSeq->timer < 10) {
        RPBowPlayerCalc(pSeq->pPlayer, pSeq->pCamera->GetPlayerAlpha(), 0);
    }

    // Read the swing, which can throw the ball
    RPBowCtrlUpdateSwing(pSeq->pAim);

    pAim = pSeq->pAim;
    if (pAim->isSwingStarted) {
        SetCamState(pSeq->pCamera, BOWLING_CAMERA_STATE_THROWING);
        pSeq->pUi->SetShowMoveExplain(0, 0);
        pSeq->pScene->SetPauseEnable(FALSE);
    } else if (!pSeq->isWaitingStart) {
        pSeq->pUi->SetShowMoveExplain(1, pAim->turnMode == 1);
    }

    if (pSeq->pAim->isThrown) {
        pSeq->pUi->SetShowPins(0);
        pSeq->pUi->SetShowShortScore(0);
        if (pSeq->pAim->isMisthrown) {
            RPBowCamera* pCam = pSeq->pCamera;
            SetCamState(pCam, BOWLING_CAMERA_STATE_FAILED_TO_BOWL_ERROR);
            CamFields(pCam)->followBallBehind = 0;
            pSeq->ChangeMode(RPBowSequenceNagitaoshi::EMode_FailedThrow);
            pSeq->pScene->SetPauseEnable(TRUE);
        } else {
            int stage = pSeq->pScore->GetStage();
            RPBowSequenceCamera* pCam = CamFields(pSeq->pCamera);
            pCam->thrown = 1.0f;
            pCam->followFovStage = stage;
        }
        pSeq->pUi->SetShowNagitaoshi(0);
    }

    // Show the line of the throw until the swing starts
    RPBowThrowLine* pGuide = pSeq->pObjMgr->entities.pThrowLine;
    if (pSeq->timer == 0) {
        pGuide->Clear();
    }

    pAim = pSeq->pAim;
    SetGuideAim(pGuide, pAim->GetPosition(), pAim->GetRotation(),
                pAim->turnMode == 1, pAim->IsZoomed(), 0.0f,
                0.5f * gBowlingPhysicsDataNagitaoshi.laneWidth);
    pGuide->mIsVisible = !pSeq->pAim->isSwingStarted && !pSeq->isWaitingStart;

    // Show how to throw to a player who waits too long
    if (pSeq->pAim->isThrown) {
        pSeq->pUi->SetShowGuidance(0);
    } else {
        pSeq->idleCount++;
        pSeq->pUi->isSwingReady = RPBowCtrlIsReady(pSeq->pAim);

        if ((int)RPBowRemoteGetSkillLevel(pSeq->pControllers) == 0) {
            if (pSeq->pAim->isZoomed) {
                pSeq->idleCount = 0;
            }

            if (pSeq->idleCount > GUIDANCE_DELAY_BEGINNER &&
                !pSeq->pAim->isSwingStarted && !pSeq->isWaitingStart) {
                pSeq->pUi->SetShowGuidance(1);
            } else {
                pSeq->pUi->SetShowGuidance(0);
            }
        } else if (!pSeq->pUi->showGuidance) {
            if (HasInput(pSeq->pControllers)) {
                pSeq->idleCount = 0;
            }
            if (pSeq->idleCount == GUIDANCE_DELAY) {
                pSeq->pUi->SetShowGuidance(1);
            }
        } else if (pSeq->idleCount > GUIDANCE_MIN_COUNT) {
            if (HasInput(pSeq->pControllers)) {
                pSeq->pUi->SetShowGuidance(0);
                pSeq->idleCount = 0;
            }
        }
    }

    // The ball rolled back to the player, or did not get far
    BOOL lost = FALSE;
    if (pSeq->pLane->throwContext.isBallReturned) {
        lost = TRUE;
        pSeq->pScene->SetPauseEnable(TRUE);
    }

    // End the music when the ball gets to the pins or to the back wall, or hits
    // the hidden switch
    if (!pSeq->streamStopped) {
        ThrowContext& rThrow = pSeq->pLane->throwContext;
        if (rThrow.isPinHit || rThrow.isBackWallSoundPlayed ||
            rThrow.switchSteps) {
            RPSndAudioMgr::GetInstance()->stopStream(BGM_FADE_FRAMES);
            pSeq->streamStopped = 1;
        }
    }

    // Record the throw
    if (pSeq->pLane->IsThrowOver() || pSeq->pLane->hasLeftLane || lost) {
        pSeq->pScene->SetPauseEnable(TRUE);
        if (!pSeq->streamStopped) {
            RPSndAudioMgr::GetInstance()->stopStream(BGM_FADE_FRAMES);
        }

        pSeq->pUi->SetShowNagitaoshi(0);

        pSeq->pScore->RecordThrow(RPBowLaneGetStandingPins(pSeq->pLane));
        pSeq->pLane->replayStandingPins = RPBowLaneGetStandingPins(pSeq->pLane);

        pSeq->isReplayOff =
            (pSeq->pLane->hasLeftLane && !pSeq->pScore->GetDownNum()) || lost;

        pSeq->ChangeMode(RPBowSequenceNagitaoshi::EMode_ThrowResult);
        pSeq->isStrike = false;
        if (pSeq->pScore->IsStrike()) {
            pSeq->isReplayOff = false;
            pSeq->isStrike = true;
        }

        if (pSeq->isStrike) {
            pSeq->pScene->GetWipeText3D()->StartScene(
                VIEW_SCENE, RPSportsWipeScene::EType_Strike0);
        }

        pSeq->aimRotation = 0.0f;
        pSeq->aimPosition = 0.0f;
    }

    // Start the camera shake, which has a delay, once the hidden switch is hit
    if (pSeq->pLane->throwContext.switchSteps) {
        RPBowSequenceCamera* pCam = CamFields(pSeq->pCamera);
        if (pCam->shakeFrame == 0) {
            pCam->shakeFrame = 1;
        }
    }
}

// Starts the replay of the last throw from its beginning
static inline void RestartReplay(RPBowLaneNagitaoshi* pLane) {
    pLane->throwContext.isReplayRequested = 1;
    pLane->throwContext.isOver = 0;
    pLane->throwContext.switchSteps = 0;
}

/**
 * @brief Shows the result of a throw, then starts what comes next
 * @details The result is a replay. A strike gets three, each from another
 * camera. The number of fallen pins shows from the first hit of the replay, or
 * at once if no pin fell. A throw without a replay gets only the miss text and
 * the number. A skips all of it.
 */
extern "C" void
RPBowSequenceNagitaoshiUpdateResult(RPBowSequenceNagitaoshi* pSeq) {
    if (pSeq->timer == 0) {
        pSeq->pLane->isLiveThrow = 0;
        if (!pSeq->isReplayOff) {
            RestartReplay(pSeq->pLane);
        }

        RPBowSequenceUi* pUi = pSeq->pUi;
        pUi->isThrowResult = true;
        pUi->done = false;
        pSeq->isDownNumShown = false;

        if (!pSeq->pScore->GetDownNum()) {
            RPBowSequenceUi* pUi = pSeq->pUi;
            pUi->showDownNum = true;
            pUi->done = false;
            pSeq->isDownNumShown = true;
        }

        RPBowLaneNagitaoshi* pLane = pSeq->pLane;
        pLane->hasTouchedPit = 0;
        pLane->hasLeftLane = 0;
        pSeq->endCount = 0;
    }

    // Show the result when the replay gets to the pins, or some time after it
    // hits the hidden switch
    RPBowLaneNagitaoshi* pLane = pSeq->pLane;
    if ((pLane->throwContext.isPinHit && pSeq->timer != 0 &&
         !pSeq->isDownNumShown) ||
        pLane->throwContext.switchSteps > 90) {
        RPBowSequenceUi* pUi = pSeq->pUi;
        pUi->showDownNum = true;
        pUi->done = false;

        if (pSeq->isStrike) {
            RPBowSequenceUi* pUi = pSeq->pUi;
            pUi->playStrike = true;
            pUi->done = false;
        }
    }

    pSeq->pLane->ResetPinSetter(0);

    // Show the miss text or the replays, and count the time after them
    BOOL done = FALSE;
    if (pSeq->isReplayOff) {
        if (pSeq->timer == 0) {
            RPBowSequenceUi* pUi = pSeq->pUi;
            pUi->showMiss = true;
            pUi->done = false;
            SetCamState(pSeq->pCamera, BOWLING_CAMERA_STATE_COASTING);
        }

        if (pSeq->timer > MISS_FRAMES) {
            // More than REPLAY_END_FRAMES, so the result ends in this frame
            pSeq->endCount = 180;
        }
    } else if (pSeq->pScore->GetLastPins().getStandingPinCount() == 0) {
        if (pSeq->timer == 0) {
            SetCamState(pSeq->pCamera,
                        BOWLING_CAMERA_STATE_POWER_THROWS_STRIKE_REPLAY_1);
            RestartReplay(pSeq->pLane);
            RPBowLaneNagitaoshi* pLane = pSeq->pLane;
            pLane->hasTouchedPit = 0;
            pLane->hasLeftLane = 0;
            CamFields(pSeq->pCamera)->shakeFrame = 0;
        }

        if (pSeq->timer == REPLAY_MIN_FRAMES) {
            RestartReplay(pSeq->pLane);
            RPBowLaneNagitaoshi* pLane = pSeq->pLane;
            pLane->hasTouchedPit = 0;
            pLane->hasLeftLane = 0;
            SetCamState(pSeq->pCamera,
                        BOWLING_CAMERA_STATE_POWER_THROWS_STRIKE_REPLAY_2);
            CamFields(pSeq->pCamera)->shakeFrame = 0;
        }

        if (pSeq->timer == 2 * REPLAY_MIN_FRAMES) {
            RestartReplay(pSeq->pLane);
            RPBowLaneNagitaoshi* pLane = pSeq->pLane;
            pLane->hasTouchedPit = 0;
            pLane->hasLeftLane = 0;
            SetCamState(pSeq->pCamera,
                        BOWLING_CAMERA_STATE_POWER_THROWS_REPLAY);
            CamFields(pSeq->pCamera)->shakeFrame = 0;
        }

        if (pSeq->timer > 3 * REPLAY_MIN_FRAMES && pSeq->pLane->IsThrowOver() &&
            pSeq->endCount == 0) {
            pSeq->endCount = 1;
        }
    } else {
        if (pSeq->timer == 0) {
            SetCamState(pSeq->pCamera,
                        BOWLING_CAMERA_STATE_POWER_THROWS_REPLAY);
            RestartReplay(pSeq->pLane);
            RPBowLaneNagitaoshi* pLane = pSeq->pLane;
            pLane->hasTouchedPit = 0;
            pLane->hasLeftLane = 0;
        }

        if (pSeq->timer > REPLAY_MIN_FRAMES && pSeq->pLane->IsThrowOver() &&
            pSeq->endCount == 0) {
            pSeq->endCount = 1;
        }
    }

    if (pSeq->endCount != 0) {
        if (++pSeq->endCount > REPLAY_END_FRAMES) {
            done = TRUE;
        }
        pSeq->pLane->throwContext.isEnding = 1;
    }

    if (pSeq->isDebugStop) {
        done = FALSE;
    }

    // A skips the result
    if (pSeq->timer > 5 && RPBowRemoteIsTriggerSkip(pSeq->pControllers)) {
        RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
            "SE_TR_Common_Sports_DemoSkipButton",
            RPBowRemoteGetChannelFlag(pSeq->pControllers));
        RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
            "SE_TR_Common_Sports_DemoSkipButton_TVSP",
            RPBowRemoteGetChannelFlag(pSeq->pControllers));
        done = TRUE;
    }

    // Go on with the end of the game or the next throw
    if (done) {
        if (pSeq->pScore->isGameOver) {
            pSeq->mode = RPBowSequenceNagitaoshi::EMode_Finish;
            pSeq->timer = -1;
        } else if (pSeq->pScore->isNextStage) {
            pSeq->mode = RPBowSequenceNagitaoshi::EMode_StageView;
            pSeq->timer = -1;
        } else {
            pSeq->mode = RPBowSequenceNagitaoshi::EMode_Throw;
            pSeq->timer = -1;
        }

        pSeq->throwCount++;

        RPBowSequenceUi* pUi = pSeq->pUi;
        pUi->isThrowResult = false;
        pUi->done = false;
        pUi = pSeq->pUi;
        pUi->playStrike = false;
        pUi->done = false;
        pUi = pSeq->pUi;
        pUi->showNiceThrow = false;
        pUi->done = false;
        pUi = pSeq->pUi;
        pUi->showDownNum = false;
        pUi->done = false;
        pUi = pSeq->pUi;
        pUi->showMiss = false;
        pUi->done = false;
    }

    // Start the camera shake once the replay hits the hidden switch
    if (pSeq->pLane->throwContext.switchSteps != 0) {
        RPBowSequenceCamera* pCamera = CamFields(pSeq->pCamera);
        if (pCamera->shakeFrame == 0) {
            pCamera->shakeFrame = 1;
        }
    }
}

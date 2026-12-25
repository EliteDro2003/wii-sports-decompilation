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

#include <Pack/RPAudio/archive/rp_Bow_sound.h>

// NOTE: No official symbols exist for this unit. Names are guesses.
// The functions are written in reverse address order (-inline deferred).

//! X of the lane for the stages with an odd index. The others use X 0
#define ODD_STAGE_LANE_X 17.5f

//! A ball that stops closer to the player than this Z has not hit the pins
#define SHORT_THROW_Z -180.0f

//! Half the width of a lane with its gutters. The throw line ends there
#define THROW_LINE_WIDTH 6.8f

enum {
    //! Stages of a game
    STAGE_NUM = 20,
    //! Throws without a cleared stage that end the game
    MISS_MAX = 5,

    // Frames

    //! A closes the tutorial only after this time
    TUTORIAL_MIN_FRAMES = 65,
    //! Longest time of the stage view
    STAGE_VIEW_FRAMES = 600,
    //! Time of the miss text when there is no replay
    MISS_FRAMES = 180,
    //! Shortest time of a replay
    REPLAY_MIN_FRAMES = 120,
    //! Fade of the music at the end of a throw
    BGM_FADE_FRAMES = 5,
    //! Fade of the fanfare of the stage view
    FANFARE_FADE_FRAMES = 25
};

extern "C" void RPBowLaneChallengeDebugDraw(void* pLane);
extern "C" void fn_80320EF8(void* pAim); // Empty, purpose unknown
extern "C" void RPBowDirectorDrawDebug(void* pUi);
extern "C" void RPBowCtrlDrawDebug(void* pAim);

/**
 * @brief The throws of one player
 */
struct RPBowChallengeRecord {
    s32 missNum;      // at 0x0
    s32 throwNum;     // at 0x4
    u8 results[0x1C]; // at 0x8, whether each throw cleared its stage
    s32 clearNum;     // at 0x24, also the index of the stage
};

/**
 * @brief The score of the game, as this unit uses it
 * @details The same memory as RPBowChallengeScore in RPBowScene.cpp. RPBowScene
 * owns one for each of the two games.
 */
struct RPBowChallengeScoreView {
    u8 _00[0x4];
    s32 playerNum;                       // at 0x4, always 4
    s32 recordNo;                        // at 0x8, goes up when the game ends
    union {
        u8 work[0xA0];                   // at 0xC
        RPBowChallengeRecord records[4]; // at 0xC, only the first is used
    };
    // Results of the last throw
    u8 isGameOver;                       // at 0xAC
    u8 isNextStage;                      // at 0xAD
    u8 _AE;
    u8 isCleared;                        // at 0xAF, the throw cleared the stage
    u8 isAllCleared;                     // at 0xB0, no stage is left

    u8 isAllStrike;                      // at 0xB1, debug: every throw clears
    u8 _B2[0x2];
    s32 fixedStage;                      // at 0xB4, debug: stage to play, or -1
    s32 stageNum;                        // at 0xB8, stages of the game
    PinStatus pins;                      // at 0xBC, pins of the stage

    void SetPins(PinStatus p) { pins = p; }
    inline void RecordThrow(PinStatus result);
    s32 stage;                           // at 0xD0, stage in use
    bool isSpinControl;                  // at 0xD4, else Picking Up Spares
    u8 _D5[0x3];
    s32 playerNo;                        // at 0xD8
    f32 fitnessScore;                    // at 0xDC, points for the fitness test
    s32 ballType;                        // at 0xE0, ball model of the player

    s32 GetCurrentStage() const {
        return stage;
    }

    /**
     * @brief Gets the index of the stage to play next
     * @details RecordThrow moves it on before the result of the throw is shown.
     * GetCurrentStage follows when the next stage view starts.
     */
    s32 GetStage() const {
        if (fixedStage >= 0) {
            return fixedStage;
        }
        return *reinterpret_cast<const s32*>(
            reinterpret_cast<const u8*>(this) + recordNo * 0x28 + 0x30);
    }
};

// The obstacle manager with the flag that asks for a rebuild of the stage
struct RPBowObstacleMgr : public RPBowChallengeDataManager {
    bool needsReset; // at 0x14, no code that sets it is known
};

// The sound object of the lane (an RPSndStopObject), as this unit uses it.
// Only the last function is called here.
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
    virtual void StartSound(int id, int actor); // at 0x60
};

// Builds a body's pose as a matrix
static inline nw4r::math::MTX34 GetBodyMtx(const PhysicsBody& rBody) {
    const PhysicsBodyState& st = rBody.state;
    return nw4r::math::MTX34(
        st.basisX.x, st.basisY.x, st.basisZ.x, st.position.x, st.basisX.y,
        st.basisY.y, st.basisZ.y, st.position.y, st.basisX.z, st.basisY.z,
        st.basisZ.z, st.position.z);
}

// Gets a pin's pose, or the identity if the pin does not exist
static inline nw4r::math::MTX34 GetPinMtx(const RPBowLane* pLane, int i,
                                          int count) {
    if (i >= count) {
        nw4r::math::MTX34 mtx;
        PSMTXIdentity(mtx);
        return mtx;
    }
    return GetBodyMtx(*pLane->pPinManager->pPinBodies[i]);
}

// The stage whose lane is dist lanes to the right (side 0) or to the left of
// the current one. It can be out of range.
static inline int GetSideLane(const RPBowSequenceChallenge* pSeq, int side,
                              int dist) {
    if (side == 0) {
        return dist + pSeq->pScore->stage;
    }
    return pSeq->pScore->stage - dist;
}

// The saved poses of the current stage
static inline RPBowLaneSnapshot& CurrentSnapshot(RPBowSequenceChallenge* pSeq) {
    return pSeq->snapshots[pSeq->pScore->GetCurrentStage()];
}

// Moves, animates and draws the player. The last argument is not used
extern "C" void RPBowPlayerCalc(RPBowPlayer* pPlayer, f32 alpha, int arg);
// Gets the pose of the ball in the hand of the player
extern "C" nw4r::math::MTX34 RPBowPlayerGetBallMtx(RPBowPlayer* pPlayer);
extern "C" bool
RPBowRemoteIsTriggerSkip(RPBowSequenceControllers* pControllers);
extern "C" int
RPBowRemoteGetChannelFlag(RPBowSequenceControllers* pControllers);
// Gets the point that the walk of the player has reached
extern "C" nw4r::math::VEC3 RPBowPlayerGetWalkPos(const RPBowPlayer* pPlayer);
extern "C" void RPBowCameraUpdate(RPBowCamera* pCam);
// Turns the sounds of the balls, the pins and the steps off (1) or on (0)
extern "C" void RPBowSoundSetMute(u8 isMuted);
extern "C" void RPBowLaneChallengeUpdate(void* pLane);
extern "C" void RPBowDirectorUpdate(RPBowSequenceUi* pUi);
extern "C" nw4r::math::MTX34 RPBowLaneChallengeStepPin(RPBowLane* pLane,
                                                       PhysicsBody* pBody);
extern "C" void
RPBowSequenceChallengeUpdateResult(RPBowSequenceChallenge* pSeq);
extern "C" void RPBowSequenceChallengeUpdateThrow(RPBowSequenceChallenge* pSeq);
extern "C" void
RPBowSequenceChallengeUpdateStageView(RPBowSequenceChallenge* pSeq);
extern "C" void RPBowSequenceChallengeUpdateIntro(RPBowSequenceChallenge* pSeq);

extern "C" void RPBowRemoteSetPlayer(RPBowSequenceControllers* pCtrl,
                                     s32 playerNo);
extern "C" void
RPBowSequenceChallengeSaveAllStages(RPBowSequenceChallenge* pSeq,
                                    u8 isRightHanded);
PinStatus GetStagePins(RPBowChallengeDataManager* pMgr, u32 stage,
                       u32 isRightHanded);
extern "C" void RPBowRemoteSelectBalls(RPBowSequenceControllers* pCtrl);
extern "C" void RPBowDirectorReset(void* pUi);
extern "C" void RPBowDirectorSetChallengeScore(void* pUi, void* pScene,
                                               void* pScore);
extern "C" void RPBowCtrlReset(void* pAim, void* pControllers, void* pSwing,
                               void* pLane, void* pPlayer, u8 isRightHanded,
                               f32 center);

PinStatus RPBowLaneGetStandingPins(RPBowLane* pLane);
extern "C" void
RPBowSequenceChallengeSetupStage(RPBowSequenceChallenge* pSeq, s32 stage,
                                 u32 isRightHanded, int isWaiting);
extern "C" void RPBowSequenceChallengeSaveStage(RPBowSequenceChallenge* pSeq);

/**
 * @brief Records whether a throw cleared the stage, and what comes next
 *
 * @param result Pins that still stand
 */
inline void RPBowChallengeScoreView::RecordThrow(PinStatus result) {
    RPBowChallengeRecord* pRecord = &records[recordNo];
    u8 cleared = 0;
    if (result.getStandingPinCount() == 0) {
        cleared = 1;
    }
    if (isAllStrike) {
        cleared = 1;
    }

    pRecord->results[pRecord->throwNum] = cleared;
    pRecord->throwNum++;
    isAllCleared = 0;
    isNextStage = 0;
    isGameOver = 0;

    if (cleared) {
        if (++pRecord->clearNum == stageNum) {
            isNextStage = 0;
            isCleared = 0;
            isAllCleared = 1;
            isGameOver = 1;
            recordNo++;
        } else {
            isNextStage = 1;
        }
    } else if (++pRecord->missNum == MISS_MAX) {
        isNextStage = 0;
        isCleared = 0;
        isGameOver = 1;
        recordNo++;
    }

    isCleared = cleared;
}

// Counts the standing pins of a copy of the status
static inline int CountPins(PinStatus pins) {
    return pins.getStandingPinCount();
}

/**
 * @brief Gives the game flow the parts of the scene and creates its sound actor
 */
extern "C" void RPBowSequenceChallengeInit(
    RPBowSequenceChallenge* pSeq, RPSportsBaseScene* pBaseScene,
    RPBowSequenceControllers* pControllers, RPBowObjManager* pObjMgr,
    RPBowSequenceUi* pUi, RPBowPlayer* pPlayer, RPBowCamera* pCamera,
    RPBowChallengeScoreView* pScore, RPBowSequenceAim* pAim,
    RPBowLaneChallenge* pLane, void* pSwing, RPBowObstacleMgr* pObstacleMgr,
    bool isSpinControl) {
    pSeq->pObjMgr = pObjMgr;
    pSeq->pUi = pUi;
    pSeq->pPlayer = pPlayer;
    pSeq->pCamera = pCamera;
    pSeq->pScore = pScore;
    pSeq->pAim = pAim;
    pSeq->pLane = pLane;
    pSeq->pSwing = pSwing;
    pSeq->pObstacleMgr = pObstacleMgr;
    pSeq->pControllers = pControllers;
    pSeq->pScene = pBaseScene;
    pSeq->isSpinControl = isSpinControl;
    pSeq->pActor = new RPBowSequenceActor();
}

/**
 * @brief Starts a game of the current player
 * @details The fitness test has no intro. It starts with the stage view.
 */
void RPBowSequenceChallenge::StartGame(int, u8 debugStop, u8* pIsRightHanded,
                                       u8 allStrike, int stage, int limit,
                                       bool training) {
    // Choose the balls of all players before the first one plays
    if (RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer() == 0) {
        RPBowRemoteSelectBalls(pControllers);
    }

    // Save the stages, for the hand of the first player. The intro does it
    // again for the current player.
    pLane->mpObstacleMgr = pObstacleMgr;
    RPBowSequenceChallengeSaveAllStages(this, *pIsRightHanded);

    if (training) {
        mode = EMode_Intro;
        timer = -1;
    } else {
        mode = EMode_StageView;
        timer = -1;
    }
    timer = 0;

    // Clear the score
    RPBowChallengeScoreView* pScore;
    bool isSpinControl;
    s32 ballType;
    s32 currentNo = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
    ballType = pControllers->ballTypes[currentNo];
    pScore = this->pScore;
    isSpinControl = this->isSpinControl;
    pScore->playerNum = 4;
    pScore->recordNo = 0;
    std::memset(pScore->work, 0, sizeof(pScore->work));
    pScore->isGameOver = 0;
    pScore->isNextStage = 0;
    pScore->isCleared = 0;
    pScore->stage = pScore->GetStage();
    pScore->isAllStrike = allStrike;
    pScore->fixedStage = stage;
    pScore->stageNum = limit >= 0 ? limit + 1 : STAGE_NUM;
    pScore->stage = pScore->GetStage();
    pScore->isSpinControl = isSpinControl;
    pScore->playerNo = 0;
    pScore->ballType = ballType;

    this->pScore->playerNo =
        RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();

    // Set up the first stage and the parts of the scene
    laneX = (this->pScore->GetStage() & 1) ? ODD_STAGE_LANE_X : 0.0f;
    RPBowSequenceChallengeSetupStage(this, this->pScore->GetStage(),
                                     *pIsRightHanded, 1);

    RPBowDirectorReset(pUi);
    RPBowDirectorSetChallengeScore(pUi, pScene, this->pScore);
    RPBowCtrlReset(pAim, pControllers, pSwing, pLane, pPlayer, *pIsRightHanded,
                   laneX);

    pCamera->resetCameraTransform();
    pCamera->isSpinControl = this->isSpinControl;
    isDebugStop = debugStop;
    pCamera->ctSub.offsetX = laneX;

    for (int i = 0; i < 4; i++) {
        pObjMgr->setPlayerHand(i, pIsRightHanded[i]);
    }

    this->pIsRightHanded = pIsRightHanded;
    isLaneStopped = 0;
    pObjMgr->setPowerThrows(0);
    pObjMgr->bShowLanePins = 1;

    // In Spin Control the replay starts at the foul line, else shortly before
    // the ball gets to the pins (see RPBowLane::replaySaveZ)
    pLane->replaySaveZ = this->isSpinControl ? -5.0f : -9999.0f;
    aimRotation = 0.0f;
    aimPosition = 0.0f;
    movingPinStage = -1;
    isTraining = training;

    // Give the remote, the player and the ball to the current player
    RPBowRemoteSetPlayer(pControllers,
                         RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer());
    pPlayer->mCurrentPlayer =
        RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
    RPBowBallModel* pBall = pObjMgr->entities.balls[0];
    s32 playerNo = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
    pBall->index = pControllers->ballTypes[playerNo];
    isWaitingStart = 1;
}

void RPBowSequenceChallenge::EndGame() {}

/**
 * @brief Saves the pins and the obstacles of every stage in the snapshots
 * @details It sets up each stage for a moment on the lane in use. The caller
 * has to set up the real stage again.
 *
 * @param isRightHanded The stages are mirrored for a left-handed player
 */
void RPBowSequenceChallengeSaveAllStages(RPBowSequenceChallenge* pSeq,
                                         u8 isRightHanded) {
    for (int stage = 0; stage < STAGE_NUM; stage++) {
        pSeq->pLane->laneXOffset = 0.0f;
        pSeq->pObstacleMgr->resetLaneObstacles(stage, isRightHanded, 0.0f);
        pSeq->pObstacleMgr->updateObstacleCollisionBounds();

        PinStatus pins =
            GetStagePins(pSeq->pObstacleMgr, stage, isRightHanded);
        pSeq->pLane->SetPins(&pins);

        pSeq->snapshots[stage].pinCount = 0;
        for (int i = 0; i < ObstacleSet::PIN_NUM; i++) {
            RPBowLane* pLane = pSeq->pLane;
            int count = pLane->pinCount;
            if (i >= count ? false
                           : pLane->pPinManager->pPinBodies[i]->isActive) {
                pSeq->snapshots[stage].pinMtx[pSeq->snapshots[stage].pinCount] =
                    GetPinMtx(pLane, i, count);
                pSeq->snapshots[stage].pinCount++;
            }
        }

        pSeq->snapshots[stage].obstacleCount = 0;
        for (int i = 0; i < ObstacleSet::OBSTACLE_NUM; i++) {
            ObstacleInstance* pInst = &pSeq->pObstacleMgr->obstacles[i];
            if (pInst->active) {
                nw4r::math::MTX34 mtx = GetBodyMtx(pInst->body);
                pSeq->snapshots[stage]
                    .obstacleScale[pSeq->snapshots[stage].obstacleCount] =
                    pInst->baseScale;
                pSeq->snapshots[stage]
                    .obstacleMtx[pSeq->snapshots[stage].obstacleCount] = mtx;
                pSeq->snapshots[stage].obstacleCount++;
            }
        }
    }
}

/**
 * @brief Saves the pins and the obstacles of the current stage as the throw
 * left them
 * @details The pins are saved with their motion, so Update can let them fall on
 * after the lane has gone back for the replay.
 */
void RPBowSequenceChallengeSaveStage(RPBowSequenceChallenge* pSeq) {
    int n = 0;
    for (int i = 0; i < ObstacleSet::PIN_NUM; i++) {
        RPBowLane* pLane = pSeq->pLane;
        int count = pLane->pinCount;
        if (i >= count ? false : pLane->pPinManager->pPinBodies[i]->isActive) {
            // From the scene to the lane
            CurrentSnapshot(pSeq).pinMtx[n] = GetPinMtx(pLane, i, count);
            CurrentSnapshot(pSeq).pinMtx[n]._03 -= pSeq->laneX;

            nw4r::math::MTX34 mtx = CurrentSnapshot(pSeq).pinMtx[n];
            CurrentSnapshot(pSeq).pinBodies[n] =
                *pSeq->pLane->pPinManager->pPinBodies[i];
            CurrentSnapshot(pSeq).pinBodies[n].state.position =
                nw4r::math::VEC3(mtx._03, mtx._13, mtx._23);
            CurrentSnapshot(pSeq).pinBodies[n].state.basisX =
                nw4r::math::VEC3(mtx._00, mtx._10, mtx._20);
            CurrentSnapshot(pSeq).pinBodies[n].state.basisY =
                nw4r::math::VEC3(mtx._01, mtx._11, mtx._21);
            CurrentSnapshot(pSeq).pinBodies[n].state.basisZ =
                nw4r::math::VEC3(mtx._02, mtx._12, mtx._22);
            n++;
            pSeq->movingPinStage = pSeq->pScore->stage;
        }
    }

    int m = 0;
    for (int i = 0; i < ObstacleSet::OBSTACLE_NUM; i++) {
        ObstacleInstance* pInst = &pSeq->pObstacleMgr->obstacles[i];
        if (pInst->active) {
            nw4r::math::MTX34 mtx = GetBodyMtx(pInst->body);
            CurrentSnapshot(pSeq).obstacleScale[m] = pInst->baseScale;
            CurrentSnapshot(pSeq).obstacleMtx[m] = mtx;
            CurrentSnapshot(pSeq).obstacleMtx[m]._03 -= pSeq->laneX;
            m++;
        }
    }
}

// Gives the number of cleared stages to the current player as the score, and
// shows the results
static inline void FinishTraining(RPBowSequenceChallenge* pSeq) {
    RPSportsScore score;
    score.SetValue(0, static_cast<u16>(pSeq->pScore->records[0].clearNum));
    int playerNo = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
    RPSportsPlayerMgr::GetInstance()->SetScore(score, playerNo);
    pSeq->pScene->StartTrainingResult();
}

// Tests whether the camera shows the aim, a throw or a replay
static inline BOOL IsThrowView(const RPBowCamera* pCam) {
    int state = pCam->state;
    if (state >= BOWLING_CAMERA_STATE_ADJUSTING_SHOT &&
        state <= BOWLING_CAMERA_STATE_COASTING) {
        return TRUE;
    }
    if (state >= BOWLING_CAMERA_STATE_NORMAL_REPLAY &&
        state <= BOWLING_CAMERA_STATE_PICKING_UP_SPARES_REPLAY) {
        return TRUE;
    }
    return FALSE;
}

// Indices of the entity groups in the object manager
enum {
    ENTITY_PIN_MODEL = 4,
    ENTITY_GATE = 47,
    ENTITY_GATE_END = 111,

    //! Pin models. Each one draws up to PIN_MODEL_PINS pins
    PIN_MODEL_NUM = 7,
    PIN_MODEL_PINS = 10
};

// The object manager's entities as one list.
// MATCH: a macro, because an inline function changes the registers.
#define ENTITIES(p) (reinterpret_cast<void**>(&(p)->pObjMgr->entities))

static inline RPBowGate* GetGate(RPBowObjManager* pObjMgr, int idx) {
    return reinterpret_cast<RPBowGate**>(&pObjMgr->entities)[idx];
}

/**
 * @brief Runs one frame of the game flow
 * @details The mode stands still while a wipe closes or opens. The lane, the
 * camera and the models go on.
 *
 * It also draws the pins and the obstacles of the other lanes from the
 * snapshots, up to ten lanes to each side, until the pin models and the gates
 * run out.
 *
 * @bug While the current stage has an odd index, the lanes with an even index
 * are drawn 0.76 too far to the right: their offsets take the two spaces
 * between the lanes in the wrong order. The obstacles of the two lanes next to
 * the current one do not use these offsets, so the pins there do not match
 * their obstacles.
 *
 * @bug The loop that fills offsets also covers lanes that do not exist, up to
 * ten after the current one. From the seventh stage on it writes past the
 * array, and from the eleventh on over the registers r16 to r25 that the
 * function saved for its callers. None of them uses these registers, so it has
 * no effect.
 *
 * @return Whether the game has ended
 */
BOOL RPBowSequenceChallenge::Update() {
    f32 offsets[32];
    nw4r::math::MTX34 gateMtx;
    nw4r::math::MTX34 savedPinMtx;
    nw4r::math::MTX34 savedGateMtx;
    nw4r::math::MTX34 hiddenMtx;

    // Set up the stage again on request
    bool needsReset = pObstacleMgr->needsReset;
    pObstacleMgr->needsReset = false;
    if (needsReset) {
        s32 stage = pScore->GetStage();
        s32 currentNo = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
        RPBowSequenceChallengeSetupStage(this, stage, pIsRightHanded[currentNo],
                                         0);
    }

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

    if (active) {
        switch (mode) {
        case EMode_Intro:
            RPBowSequenceChallengeUpdateIntro(this);
            break;
        case EMode_StageView:
            RPBowSequenceChallengeUpdateStageView(this);
            break;
        case EMode_Throw:
            RPBowSequenceChallengeUpdateThrow(this);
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
            RPBowSequenceChallengeUpdateResult(this);
            break;
        case EMode_GameResult:
            if (timer == 0) {
                RPBowScoreCalcSetChallengeFitness(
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
                this->pUi->SetChallengeEnd(true);
                RPBowRemoteSetPlayer(pControllers, 0);
            }

            BOOL end = FALSE;
            if (RPBowRemoteIsTriggerSkip(pControllers) && timer > 120) {
                end = TRUE;
            }

            if (end) {
                this->pUi->SetChallengeEnd(false);
                ChangeMode(EMode_End);
            }
            break;
        }
        case EMode_AllCleared:
            if (timer == 0) {
                this->pUi->SetShowChallengeClear(true);
            }
            // The text closes half a second before the finish caption
            if (timer == 150) {
                this->pUi->SetShowChallengeClear(false);
            }
            if (timer == 180) {
                ChangeMode(EMode_Finish);
            }
            break;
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

    // Sounds of the alley, until the result
    if (mode <= EMode_Finish) {
        if (isSpinControl) {
            pActor->holdSound(static_cast<u32>(SE_LV_GateChallengeEnvSE));
        } else {
            pActor->holdSound(static_cast<u32>(SE_LV_TrialEnvSE));
        }
    }

    if (mode == EMode_GameResult || mode == EMode_WaitEnd) {
        RPBowSoundSetMute(1);
    } else {
        RPBowSoundSetMute(0);
    }

    if (!isLaneStopped) {
        RPBowLaneChallengeUpdate(this->pLane);
    }

    // Let the pins of an earlier throw fall on
    if (movingPinStage >= 0) {
        for (int i = 0; i < snapshots[movingPinStage].pinCount; i++) {
            nw4r::math::MTX34 mtx = RPBowLaneChallengeStepPin(
                this->pLane, &snapshots[movingPinStage].pinBodies[i]);
            snapshots[movingPinStage].pinMtx[i] = mtx;
        }
    }

    // Give the poses of the ball and of the player to the models and the camera
    RPBowBallModel* pBall = pObjMgr->entities.balls[0];
    f32 size = gBowlingPhysicsData.ballRadius;
    nw4r::math::MTX34 ballMtx = this->pLane->throwContext.ballMtx;
    pBall->mtx = ballMtx;
    pBall->radius = size;
    pBall->alpha = pCamera->GetBallAlpha();

    pCamera->ctSub.playerPos =
        RPBowPlayerGetWalkPos(pPlayer) - nw4r::math::VEC3(laneX, 0.0f, 0.0f);

    RPBowLane* pLane = this->pLane;
    RPBowCamera* pCam = pCamera;
    pCam->ctSub.ballPos = nw4r::math::VEC3(
        pLane->throwContext.ballMtx._03, pLane->throwContext.ballMtx._13,
        pLane->throwContext.ballMtx._23);
    RPBowCameraUpdate(pCamera);

    // Mark the lane in use in the alley. Lane slot 2 is at X 17.6.
    int slot;
    if (IsThrowView(pCamera)) {
        slot = laneX < 0.1f ? 0 : 2;
    } else {
        slot = -1;
    }
    pObjMgr->entities.pField->mCurrentSlotIndex = slot;

    // Draw the pins of the current lane
    int modelNo = 0;
    int pinNo = 0;
    nw4r::math::MTX34* pView = pObjMgr->updateClipper(
        pCamera->projection, pCamera);

    for (int i = 0; i < ObstacleSet::PIN_NUM; i++) {
        const RPBowLane* pLane = this->pLane;
        int count = pLane->pinCount;
        if (i >= count ? false : pLane->pPinManager->pPinBodies[i]->isActive) {
            RPBowPinModel* pModel = static_cast<RPBowPinModel*>(
                ENTITIES(this)[modelNo + ENTITY_PIN_MODEL]);
            if ((i >= count ? false
                            : pLane->pPinManager->pPinBodies[i]->isActive) &&
                modelNo < PIN_MODEL_NUM) {
                nw4r::math::MTX34 mtx;
                nw4r::math::MTX34* pMtx = GetPinMtx(pLane, i, count, &mtx);
                // Not a matrix: any value but 0 leaves a reflection that sticks
                // out of the floor where it is
                u32 isThrowView = IsThrowView(pCamera);
                pModel->calculatePinTransforms(
                    pinNo, this->pLane->GetPinCenterHeight(), pView, pMtx,
                    reinterpret_cast<nw4r::math::MTX34*>(isThrowView));
                if (++pinNo == PIN_MODEL_PINS) {
                    pinNo = 0;
                    modelNo++;
                }
            }
        }
    }
    static_cast<RPBowPinModel*>(ENTITIES(this)[modelNo + ENTITY_PIN_MODEL])
        ->hideExcessPins(pinNo);
    pinNo = 0;
    modelNo++;

    // Draw the obstacles of the current lane and of the lanes next to it
    int gateNo = ENTITY_GATE;
    for (int i = 0; i < RPBowChallengeDataManager::OBSTACLE_MAX; i++) {
        ObstacleInstance* pInst = &pObstacleMgr->obstacles[i];
        if (pInst->active) {
            const PhysicsBodyState& st = pInst->body.state;
            SetPinMtx(gateMtx, st.basisX.x, st.basisY.x, st.basisZ.x,
                      st.position.x, st.basisX.y, st.basisY.y, st.basisZ.y,
                      st.position.y, st.basisX.z, st.basisY.z, st.basisZ.z,
                      st.position.z);
            GetGate(pObjMgr, gateNo)->SetTransform(&gateMtx, pInst->baseScale);
            gateNo++;
        }
    }

    // Compute the X of the lanes around the current one. The spaces between the
    // lanes take turns: an even stage has the wide one to its right.
    f32 rightShift = 17.23f;
    f32 leftShift = 16.47f;
    int current = pScore->stage;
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

    // Draw the other lanes, the near ones first
    for (int dist = 1; dist < 11; dist++) {
        for (int side = 0; side < 2; side++) {
            int lane = GetSideLane(this, side, dist);

            if (lane >= 0 && lane < STAGE_NUM) {
                for (int i = 0; i < snapshots[lane].pinCount; i++) {
                    RPBowPinModel* pModel = static_cast<RPBowPinModel*>(
                        ENTITIES(this)[modelNo + ENTITY_PIN_MODEL]);
                    if (modelNo < PIN_MODEL_NUM) {
                        savedPinMtx = snapshots[lane].pinMtx[i];
                        savedPinMtx._03 += offsets[lane + 16];
                        pModel->calculatePinTransforms(
                            pinNo, this->pLane->GetPinCenterHeight(), pView,
                            &savedPinMtx, NULL);
                        if (++pinNo == PIN_MODEL_PINS) {
                            pinNo = 0;
                            modelNo++;
                        }
                    }
                }

                // The lanes next to the current one have real obstacles
                if (lane != pScore->stage - 1 &&
                    lane != pScore->stage + 1) {
                    for (int i = 0; i < snapshots[lane].obstacleCount; i++) {
                        if (gateNo < ENTITY_GATE_END) {
                            RPBowGate* pGate = GetGate(pObjMgr, gateNo);
                            gateNo++;
                            savedGateMtx = snapshots[lane].obstacleMtx[i];
                            savedGateMtx._03 += offsets[lane + 16];
                            pGate->SetTransform(
                                &savedGateMtx,
                                snapshots[lane].obstacleScale[i]);
                        }
                    }
                }
            }
        }
    }

    // Hide the models that are left
    for (; modelNo < PIN_MODEL_NUM; modelNo++) {
        static_cast<RPBowPinModel*>(ENTITIES(this)[modelNo + ENTITY_PIN_MODEL])
            ->hideExcessPins(pinNo);
        pinNo = 0;
    }

    for (; gateNo < ENTITY_GATE_END; gateNo++) {
        // A scale of zero hides the gate, so the matrix does not matter
        GetGate(pObjMgr, gateNo)->SetTransform(&hiddenMtx, 0.0f);
    }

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
void RPBowSequenceChallenge::UserDraw(u32 view, int pass) {
    if (pass == RPGrpRenderer::RENDERPASS_DRAWBEFORE) {
        pObjMgr->updateVisibility(view, pCamera->GetPlayerAlpha());
    }

    if (view == VIEW_SCENE && pass == RPGrpRenderer::RENDERPASS_3DOPA) {
        pObjMgr->updateAllEntities();
        RPBowLaneChallengeDebugDraw(pLane);
        if (mode == EMode_Throw) {
            fn_80320EF8(pAim);
        }
    }

    if (view == VIEW_DEBUG && pass == RPGrpRenderer::RENDERPASS_DRAW) {
        RPBowDirectorDrawDebug(pUi);
        RPBowCtrlDrawDebug(pAim);
    }
}

// Gets the obstacles of the lane to the left (side 0) or to the right (side 1).
// They follow those of the current lane.
static inline ObstacleInstance* GetSide(RPBowChallengeDataManager* pMgr,
                                        int side) {
    return &pMgr->obstacles[(side + 1) * ObstacleSet::OBSTACLE_NUM];
}

/**
 * @brief Sets up the lane for a stage: the obstacles, the pins and the player
 * @details It also places the obstacles of the lanes next to it, because the
 * ball can get there.
 *
 * @param isRightHanded The stage is mirrored for a left-handed player
 * @param isWaiting Whether the player waits. Otherwise they get ready to throw
 */
void RPBowSequenceChallengeSetupStage(RPBowSequenceChallenge* pSeq, s32 stage,
                                      u32 isRightHanded, int isWaiting) {
    pSeq->pLane->laneXOffset = pSeq->laneX;
    pSeq->pObstacleMgr->resetLaneObstacles(stage, isRightHanded, pSeq->laneX);

    // Place the obstacles of the stages before and after this one. An even
    // stage has the wide space between the lanes to its right, an odd one to
    // its left.
    f32 rightShift = 17.23f;
    f32 leftShift = 16.47f;
    ObstacleInstance* pInst;
    for (int side = 0; side < 2; side++) {
        pInst = GetSide(pSeq->pObstacleMgr, side);
        int lane;
        if (side == 0) {
            lane = stage - 1;
        } else {
            lane = stage + 1;
        }

        if (lane >= 0 && lane < STAGE_NUM) {
            for (int j = 0; j < ObstacleSet::OBSTACLE_NUM; j++) {
                pInst[j].active = 0;
            }

            for (int i = 0; i < pSeq->snapshots[lane].obstacleCount; i++) {
                nw4r::math::MTX34 mtx = pSeq->snapshots[lane].obstacleMtx[i];
                f32 offset;
                if ((stage & 1) == 0) {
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

                pInst[i].body.Init(10.0f, 0.5f, 1.0f, 0.0f);
                pInst[i].body.state.position =
                    nw4r::math::VEC3(mtx._03, mtx._13, mtx._23);
                pInst[i].body.state.basisX =
                    nw4r::math::VEC3(mtx._00, mtx._10, mtx._20);
                pInst[i].body.state.basisY =
                    nw4r::math::VEC3(mtx._01, mtx._11, mtx._21);
                pInst[i].body.state.basisZ =
                    nw4r::math::VEC3(mtx._02, mtx._12, mtx._22);
                pInst[i].baseScale = pSeq->snapshots[lane].obstacleScale[i];
                pInst[i].active = 1;
            }
        }
    }

    pSeq->pObstacleMgr->updateObstacleCollisionBounds();
    pSeq->pLane->mStage = stage;

    // Stand the pins up and forget the replay
    PinStatus pins = GetStagePins(pSeq->pObstacleMgr, stage, isRightHanded);
    pSeq->pLane->SetPins(&pins);
    pSeq->pLane->ResetPinSetter(0);
    RPBowLane* pLane = pSeq->pLane;
    pLane->replayCount = 0;
    pLane->replaySlot = 0;

    pSeq->pScore->SetPins(
        GetStagePins(pSeq->pObstacleMgr, stage, isRightHanded));

    if (isWaiting) {
        pSeq->pPlayer->ResetThrow(0, 1);
    } else {
        pSeq->pPlayer->ResetThrow(1, 0);
    }
}

/**
 * @brief Runs the intro, which shows the player's name and record
 * @details The director ends it by setting done.
 */
void RPBowSequenceChallengeUpdateIntro(RPBowSequenceChallenge* pSeq) {
    if (pSeq->timer == 0) {
        pSeq->laneX =
            (pSeq->pScore->GetStage() & 1) ? ODD_STAGE_LANE_X : 0.0f;
        pSeq->pCamera->ctSub.offsetX = pSeq->laneX;

        RPBowChallengeScoreView* pScore = pSeq->pScore;
        pScore->stage = pScore->GetStage();

        RPBowCamera* pCam = pSeq->pCamera;
        if (pCam->state != BOWLING_CAMERA_STATE_TRAINING_RECORD) {
            pCam->state = BOWLING_CAMERA_STATE_TRAINING_RECORD;
            pCam->counter = -1;
            pCam->animFinished = false;
        }

        // Show the player, who waits, and their record
        pSeq->pPlayer->ResetThrow(0, 1);
        pSeq->pLane->throwContext.throwState = 0;
        RPBowSequenceUi* pStartUi = pSeq->pUi;
        pStartUi->showChallengeIntro = 1;
        pStartUi->done = 0;

        // Give the remote, the player and the ball to the current player
        RPBowRemoteSetPlayer(
            pSeq->pControllers,
            RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer());
        pSeq->pPlayer->mCurrentPlayer =
            RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
        RPBowBallModel* pBall = pSeq->pObjMgr->entities.balls[0];
        s32 playerNo = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
        pBall->index = pSeq->pControllers->ballTypes[playerNo];
        RPBowSequenceChallengeSaveAllStages(
            pSeq, pSeq->pIsRightHanded[RPSportsPlayerMgr::GetInstance()
                                           ->GetCurrentPlayer()]);
        pSeq->isWaitingStart = 1;
        pSeq->pObjMgr->entities.pField->mSceneFlags =
            RPBowField::ESceneFlag_Lounge;
    }

    RPBowSequenceUi* pUi = pSeq->pUi;
    if (pUi->done) {
        pUi->showChallengeIntro = 0;
        pUi->done = 0;
        pSeq->mode = RPBowSequenceChallenge::EMode_StageView;
        pSeq->timer = -1;
        pSeq->pObjMgr->entities.pField->mSceneFlags =
            RPBowField::ESceneFlag_Lanes;
    }

    RPBowPlayerCalc(pSeq->pPlayer, pSeq->pCamera->GetPlayerAlpha(), 0);
    pSeq->pLane->throwContext.ballMtx = RPBowPlayerGetBallMtx(pSeq->pPlayer);
}

// Starts the camera animation that shows the pins of a stage
static inline void StartStageView(RPBowCamera* pCam, int stage) {
    SetCamState(pCam, BOWLING_CAMERA_STATE_LANE_TRANSITION);
    pCam->trainingLaneIndex = stage;
}

/**
 * @brief Moves to the next stage and shows its pins, until the time is up or
 * the player skips it with A
 */
void RPBowSequenceChallengeUpdateStageView(RPBowSequenceChallenge* pSeq) {
    if (pSeq->timer == 0) {
        pSeq->laneX =
            (pSeq->pScore->GetStage() & 1) ? ODD_STAGE_LANE_X : 0.0f;
        pSeq->pCamera->ctSub.offsetX = pSeq->laneX;

        RPBowChallengeScoreView* pScore = pSeq->pScore;
        pScore->stage = pScore->GetStage();

        StartStageView(pSeq->pCamera, pSeq->pScore->GetStage());
        pSeq->pUi->SetShowChallengeStage(true);
        s32 stage = pSeq->pScore->GetStage();
        s32 currentNo = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
        RPBowSequenceChallengeSetupStage(
            pSeq, stage, pSeq->pIsRightHanded[currentNo], 1);
        pSeq->aimRotation = 0.0f;
        pSeq->aimPosition = 0.0f;

        RPBowRemoteSetPlayer(
            pSeq->pControllers,
            RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer());
        pSeq->pPlayer->mCurrentPlayer =
            RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
        RPBowBallModel* pBall = GetBall(pSeq->pObjMgr, 0);
        s32 playerNo = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
        pBall->index = pSeq->pControllers->ballTypes[playerNo];

        if (pSeq->isSpinControl) {
            RPSndAudioMgr::GetInstance()->startWaveSound(
                "FANFARE_Training_Kabeyoke");
        } else {
            RPSndAudioMgr::GetInstance()->startWaveSound(
                "FANFARE_Training_SpareGet");
        }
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
        pSeq->ChangeMode(RPBowSequenceChallenge::EMode_Throw);
        pSeq->pUi->SetShowChallengeStage(false);
        pSeq->pUi->SetThrowResult(false);
    }

    RPBowPlayerCalc(pSeq->pPlayer, pSeq->pCamera->GetPlayerAlpha(), 0);
    pSeq->pLane->throwContext.ballMtx = RPBowPlayerGetBallMtx(pSeq->pPlayer);
}

/**
 * @brief Runs a throw, from the aim until the ball and the pins stop
 */
void RPBowSequenceChallengeUpdateThrow(RPBowSequenceChallenge* pSeq) {
    if (pSeq->timer == 0) {
        // Set up the stage and the aim. The aim starts where the last throw at
        // this stage left it.
        SetCamState(pSeq->pCamera, BOWLING_CAMERA_STATE_ADJUSTING_SHOT);
        RPBowRemoteSetPlayer(
            pSeq->pControllers,
            RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer());
        RPBowCtrlReset(pSeq->pAim, pSeq->pControllers, pSeq->pSwing,
                       pSeq->pLane, pSeq->pPlayer,
                       pSeq->pIsRightHanded[RPSportsPlayerMgr::GetInstance()
                                                ->GetCurrentPlayer()],
                       pSeq->laneX);

        pSeq->pAim->SetPose(pSeq->aimPosition + pSeq->laneX, pSeq->aimRotation);

        s32 stage = pSeq->pScore->GetStage();
        s32 currentNo = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
        RPBowSequenceChallengeSetupStage(
            pSeq, stage, pSeq->pIsRightHanded[currentNo], 0);

        // The first throw waits for the start caption
        if (pSeq->isWaitingStart) {
            pSeq->pUi->SetShowStartCaption(1);
            pSeq->pControllers->enabled = 0;
        } else {
            pSeq->pUi->SetShowCount(1);
            pSeq->pUi->SetShowPins(1);
            if (pSeq->isSpinControl) {
                RPSndAudioMgr::GetInstance()->startStreamOnce(
                    BGM_Training_Gatetoshi);
            } else {
                RPSndAudioMgr::GetInstance()->startStreamOnce(
                    BGM_Training_Spareget);
            }
            RPSndAudioMgr::GetInstance()->stopWaveSound(FANFARE_FADE_FRAMES);
        }

        pSeq->idleCount = 0;
        pSeq->streamStopped = 0;
    } else if (pSeq->isWaitingStart) {
        // Let the player start when the caption is over
        RPBowSequenceUi* pUi = pSeq->pUi;
        if (pUi->done) {
            pUi->SetShowStartCaption(0);
            pSeq->pUi->SetShowCount(1);
            pSeq->pUi->SetShowPins(1);
            pSeq->pControllers->enabled = 1;
            pSeq->isWaitingStart = 0;
            RPSndAudioMgr::GetInstance()->stopWaveSound(FANFARE_FADE_FRAMES);
        }
    }

    // Move the aim, and give it to the player, the camera and the texts
    RPBowCtrlUpdateAim(pSeq->pAim, FALSE, -1.0f, -1.0f);

    RPBowSequenceAim* pAim = pSeq->pAim;
    pSeq->aimPosition = pAim->position - pSeq->laneX;
    pSeq->aimRotation = pAim->rotation;
    pSeq->pPlayer->mThrow.mWalkAngle = pAim->rotation;
    CamFields(pSeq->pCamera)->aimRotation = pSeq->pAim->rotation;
    pSeq->pPlayer->mThrow.mStartX = pSeq->pAim->position;
    CamFields(pSeq->pCamera)->aimPosition = pSeq->pAim->position - pSeq->laneX;
    CamFields(pSeq->pCamera)->isZoomed = pSeq->pAim->isZoomed;
    pSeq->pUi->isAimZoomed = pSeq->pAim->isZoomed;

    if (!pSeq->isWaitingStart) {
        pSeq->pUi->SetShowPins(pSeq->pAim->isZoomed == 0);
        pSeq->pUi->SetShowCount(pSeq->pAim->isZoomed == 0);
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
        pSeq->pUi->SetShowCount(0);
        if (pSeq->pAim->isMisthrown) {
            RPBowCamera* pCam = pSeq->pCamera;
            SetCamState(pCam, BOWLING_CAMERA_STATE_FAILED_TO_BOWL_ERROR);
            CamFields(pCam)->followBallBehind = 0;
            pSeq->mode = RPBowSequenceChallenge::EMode_FailedThrow;
            pSeq->timer = -1;
            pSeq->pScene->SetPauseEnable(TRUE);
        } else {
            RPBowSequenceCamera* pCam = CamFields(pSeq->pCamera);
            pCam->thrown = 1.0f;
            pCam->followFovStage = -1;
        }
    }

    // The ball rolled back to the player, or did not get far
    if (pSeq->pLane->throwContext.isBallReturned) {
        pSeq->pScene->SetPauseEnable(TRUE);
        pSeq->mode = RPBowSequenceChallenge::EMode_FailedThrow;
        pSeq->timer = -1;
    }

    // Show the line of the throw until the swing starts
    RPBowThrowLine* pGuide = pSeq->pObjMgr->entities.pThrowLine;
    if (pSeq->timer == 0) {
        pGuide->Clear();
    }

    pAim = pSeq->pAim;
    SetGuideAim(pGuide, pAim->GetPosition(), pAim->GetRotation(),
                pAim->turnMode == 1, pAim->IsZoomed(), pSeq->laneX,
                THROW_LINE_WIDTH);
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

    // End the music when the ball gets to the pins or to the back wall
    if (!pSeq->streamStopped &&
        (pSeq->pLane->throwContext.isPinHit ||
         pSeq->pLane->throwContext.isBackWallSoundPlayed)) {
        RPSndAudioMgr::GetInstance()->stopStream(BGM_FADE_FRAMES);
        pSeq->streamStopped = 1;
    }

    // Record the throw
    if (pSeq->pLane->IsThrowOver()) {
        pSeq->pScene->SetPauseEnable(TRUE);
        if (!pSeq->streamStopped) {
            RPSndAudioMgr::GetInstance()->stopStream(BGM_FADE_FRAMES);
        }

        nw4r::math::MTX34& rBall = pSeq->pLane->throwContext.ballMtx;
        nw4r::math::VEC3 ballPos(rBall._03, rBall._13, rBall._23);
        pSeq->isReplayOff = ballPos.z > SHORT_THROW_Z;
        if (pSeq->pScore->isAllStrike) {
            pSeq->isReplayOff = 0;
        }

        pSeq->pUi->SetShowStartCaption(0);
        pSeq->pUi->SetShowCount(0);
        pSeq->pUi->SetShowPins(0);
        pSeq->mode = RPBowSequenceChallenge::EMode_ThrowResult;
        pSeq->timer = -1;

        pSeq->pScore->RecordThrow(RPBowLaneGetStandingPins(pSeq->pLane));
        if (!pSeq->isReplayOff) {
            RPBowSequenceChallengeSaveStage(pSeq);
        }
    }
}

// Starts the replay of the last throw from its beginning
static inline void RestartReplay(RPBowLane* pLane) {
    pLane->throwContext.isReplayRequested = 1;
    pLane->throwContext.isOver = 0;
    pLane->throwContext.switchSteps = 0;
}

static inline nw4r::math::VEC3 GetBallPos(const RPBowLane* pLane) {
    const nw4r::math::MTX34& rBall = pLane->throwContext.ballMtx;
    return nw4r::math::VEC3(rBall._03, rBall._13, rBall._23);
}

/**
 * @brief Shows the result of a throw, then starts what comes next
 * @details The result is a replay, in slow motion near an obstacle. A ball that
 * did not get to the pins gets only the miss text. A skips both.
 */
void RPBowSequenceChallengeUpdateResult(RPBowSequenceChallenge* pSeq) {
    if (pSeq->timer == 0) {
        if (!pSeq->isReplayOff) {
            RestartReplay(pSeq->pLane);
        }
        pSeq->pUi->SetThrowResult(true);
        pSeq->wasNearObstacle = 0;
    }

    pSeq->pLane->ResetPinSetter(0);

    // Show the miss text, or the replay with the text of the result
    BOOL done = FALSE;
    if (pSeq->isReplayOff) {
        if (pSeq->timer == 0) {
            pSeq->pUi->SetShowMiss(true);
        }
        if (pSeq->timer > MISS_FRAMES) {
            done = TRUE;
        }
    } else {
        if (pSeq->pScore->isCleared) {
            if (pSeq->timer == 0) {
                if (!pSeq->isSpinControl) {
                    SetCamState(pSeq->pCamera,
                                BOWLING_CAMERA_STATE_PICKING_UP_SPARES_REPLAY);
                } else {
                    SetCamState(pSeq->pCamera,
                                BOWLING_CAMERA_STATE_SPIN_CONTROL_REPLAY);
                }
                RestartReplay(pSeq->pLane);
            } else if (pSeq->pLane->throwContext.isPinHit) {
                pSeq->pUi->SetShowNiceThrow(true);
            }
        } else if (pSeq->timer == 0) {
            if (!pSeq->isSpinControl) {
                SetCamState(pSeq->pCamera,
                            BOWLING_CAMERA_STATE_PICKING_UP_SPARES_REPLAY);
            } else {
                SetCamState(pSeq->pCamera,
                            BOWLING_CAMERA_STATE_SPIN_CONTROL_REPLAY);
            }
            RestartReplay(pSeq->pLane);
            pSeq->pUi->SetShowMiss(true);
        }

        if (pSeq->pLane->IsThrowOver() && pSeq->timer > REPLAY_MIN_FRAMES) {
            done = TRUE;
        }

        // Slow down near an obstacle, and praise a good throw once the ball has
        // passed the last one
        nw4r::math::VEC3 ballPos = GetBallPos(pSeq->pLane);
        int isNearObstacle = pSeq->pObstacleMgr->isBallNearObstacle(
            pSeq->pScore->stage, &ballPos);
        pSeq->pLane->throwContext.isSlowMotion = isNearObstacle;

        if (pSeq->wasNearObstacle && !isNearObstacle &&
            pSeq->pScore->isCleared) {
            nw4r::math::VEC3 passPos = GetBallPos(pSeq->pLane);
            if (pSeq->pObstacleMgr->hasBallPassedObstacles(
                    pSeq->pScore->stage, &passPos)) {
                pSeq->pUi->SetShowNiceThrow(true);
            }
        }

        if (!pSeq->wasNearObstacle && isNearObstacle) {
            static_cast<RPBowLaneSound*>(pSeq->pLane->pSoundObject)
                ->StartSound(SE_TR_Training_Kabeyoke_Replay_WallEffect, 0);
        }
        pSeq->wasNearObstacle = isNearObstacle;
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

    // Go on with the end of the game, the next stage or the next throw
    if (done) {
        if (pSeq->pScore->isGameOver) {
            if (pSeq->pScore->isAllCleared) {
                pSeq->ChangeMode(RPBowSequenceChallenge::EMode_AllCleared);
            } else {
                pSeq->ChangeMode(RPBowSequenceChallenge::EMode_Finish);
            }
        } else if (pSeq->pScore->isNextStage) {
            pSeq->ChangeMode(RPBowSequenceChallenge::EMode_StageView);
        } else {
            pSeq->ChangeMode(RPBowSequenceChallenge::EMode_Throw);
        }

        pSeq->pUi->SetThrowResult(false);
        pSeq->pUi->SetShowPerfect(false);
        pSeq->pUi->SetShowNiceThrow(false);
        pSeq->pUi->SetShowMiss(false);
        pSeq->isLaneStopped = 0;
    }
}


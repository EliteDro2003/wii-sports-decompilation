#include <Pack/RPSports/RPBowScene/RPBowSequenceStandard.h>
#include <Pack/RPSports/RPBowScene/RPBowAudience.h>
#include <Pack/RPSports/RPBowScene/RPBowBallModel.h>
#include <Pack/RPSports/RPBowScene/RPBowCamera.h>
#include <Pack/RPSports/RPBowScene/RPBowField.h>
#include <Pack/RPSports/RPBowScene/RPBowGameModeState.h>
#include <Pack/RPSports/RPBowScene/RPBowLane.h>
#include <Pack/RPSports/RPBowScene/RPBowLaneManager.h>
#include <Pack/RPSports/RPBowScene/RPBowNPCManager.h>
#include <Pack/RPSports/RPBowScene/RPBowObjManager.h>
#include <Pack/RPSports/RPBowScene/RPBowPhysics.h>
#include <Pack/RPSports/RPBowScene/RPBowPlayer.h>
#include <Pack/RPSports/RPBowScene/RPBowScoreManager.h>
#include <Pack/RPSports/RPBowScene/RPBowSequenceCommon.h>
#include <Pack/RPSports/RPBowScene/RPBowThrowLine.h>
#include <Pack/RPSports/RPBowScene/RPBowWaitPlayer.h>
#include <Pack/RPSports/RPBowScene/RPBowSoundObject.h>
#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPUtility/RPUtlRandom.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsBaseScene.h>
#include <RPSports/RPSportsCommon/RPSportsLytSkillGraph.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsWipeText3D.h>
#include <RPSports/RPSportsCommon/RPSportsPlayer.h>
#include <RPSports/RPSportsCommon/RPSportsPlayerMgr.h>

#include <Pack/RPAudio/archive/rp_Bow_sound.h>
#include <Pack/RPGraphics/RPGrpRenderer.h>
#include <Pack/RPSports/RPBowScene/RPBowLayoutManager.h>

// NOTE: No official symbols exist for this unit. Names are guesses.

// A failed throw with a higher speed toward +Z went to the players behind
#define THROW_BACK_SPEED 1.7f

// startSound has an overload for each integer type
#define START_SOUND(id)                                                        \
    pSeq->pSound->startSound(static_cast<unsigned int>(id), 0)

// RPBowScene.cpp: debug setting, counts every spare as the pickup of a split
extern u8 gBowIsAllSplit;

// RPBowPinsetter.cpp
extern bool gBowShowRestingPinsetter;
extern bool gBowHideMainPinsetter;

// RPBowWaitPlayer.cpp, RPBowNPCPlayer.cpp and RPBowAudience.cpp
extern bool gBowWaitPlayerReflection;
extern u8 gBowNpcBackReflection;
extern u8 gBowNpcIdleVisible;
extern u8 gBowAudienceAtResult;

// RPBowIdleAnm.cpp: the action that every idle character reacts to. 1 is a jump
// with a spin
extern int gRPBowIdleAnmAction;
extern int gRPBowIdleAnmActionCount;

// One frame of a player's score card
struct RPBowScoreFrame {
    PinStatus throws[3]; // at 0x0, standing pins after each throw
    u8 isThrown[3];      // at 0x3C
    int score;           // at 0x40, of this frame alone
    u8 hasScore;         // at 0x44, off while later throws still count
    int total;           // at 0x48
};

/**
 * @brief The score of the whole game
 * @details The same class as in RPBowScene.cpp, which has the bodies of the
 * virtual functions. RPBowScene owns the object.
 */
class RPBowGameScore {
public:
    virtual int GetPlayerNum();     // at 0x8
    virtual int GetCurrentPlayer(); // at 0xC
    virtual BOOL IsStrike();        // at 0x10
    virtual BOOL IsSpare();         // at 0x14
    virtual int GetDownNum();       // at 0x18

    u8 _04[0x4];
    int frame;                     // at 0x8, of the next throw
    int throwNum;                  // at 0xC, of the next throw
    int player;                    // at 0x10, of the next throw
    int field_0x14;                // at 0x14, only set to 0
    int lastFrame;                 // at 0x18
    u8 isStrike;                   // at 0x1C, the last throw
    u8 isSpare;                    // at 0x1D, the last throw
    int downNum;                   // at 0x20, pins that the last throw hit
    u8 isAllStrike;                // at 0x24, debug setting
    u8 isPerfect;                  // at 0x25, the last throw ended such a game
    const u8* pIsRightHanded;      // at 0x28, one per player
    bool isNewBest[4];             // at 0x2C, one per player
    int strikeNum;                 // at 0x30, strikes in a row
    int playerNum;                 // at 0x34
    PinStatus pins;                // at 0x38, for the next throw
    PinStatus lastPins;            // at 0x4C, standing after the last throw
    f32 skillParams[5];            // at 0x60, see RPBowScoreCalc.cpp
    RPBowScoreFrame frames[4][11]; // at 0x74

    const PinStatus& GetLastPins() const {
        return lastPins;
    }

    inline void RecordThrow(PinStatus result);
};

PinStatus RPBowLaneGetStandingPins(RPBowLane* pLaneContext);

extern "C" {
// RPBowLane.cpp
int RPBowLaneCountFallenPins(RPBowLane* pLane);
void RPBowLaneCopyPinBits(PinStatus* pDst, const PinStatus* pSrc);
void RPBowLaneClearPinBits(PinStatus* pPins);
void RPBowLaneSetAllPinBits(PinStatus* pPins, int num);

// RPBowRemote.cpp
// MATCH: RPBowRemoteIsTriggerSkipActive has no parameter, but gets one here
void RPBowRemoteSelectBalls(RPBowSequenceControllers* pControllers);
void RPBowRemoteSetPlayer(RPBowSequenceControllers* pControllers, int player);
int RPBowRemoteGetChannelFlag(RPBowSequenceControllers* pControllers);
bool RPBowRemoteIsTriggerSkip(RPBowSequenceControllers* pControllers);
bool RPBowRemoteIsTriggerSkipActive(RPBowSequenceControllers* pControllers);

// RPBowPlayer.cpp
void RPBowPlayerCalc(RPBowPlayer* pPlayer, f32 alpha, int);
nw4r::math::MTX34 RPBowPlayerGetBallMtx(const RPBowPlayer* pPlayer);
nw4r::math::VEC3 RPBowPlayerGetWalkPos(const RPBowPlayer* pPlayer);

// RPBowCtrl.cpp
// MATCH: RPBowCtrlReset has the last two parameters the other way round. The
// registers are the same, but the caller must load the flag first
void RPBowCtrlReset(RPBowSequenceAim* pAim,
                    RPBowSequenceControllers* pControllers, void* pSwing,
                    RPBowLane* pLane, RPBowPlayer* pPlayer, u8 isRightHanded,
                    f32 center);
void RPBowCtrlDrawDebug(RPBowSequenceAim* pAim);
// Empty
void fn_80320EF8(RPBowSequenceAim* pAim);

// RPBowDirector.cpp
void RPBowDirectorReset(RPBowSequenceUi* pUi);
void RPBowDirectorSetStandardScore(RPBowSequenceUi* pUi,
                                   RPSportsBaseScene* pScene,
                                   RPBowGameScore* pScore);
void RPBowDirectorUpdate(RPBowSequenceUi* pUi);
void RPBowDirectorDrawDebug(RPBowSequenceUi* pUi);

BOOL RPBowLayoutManagerIsFinished(RPBowLayoutManager* pMgr, int layout);
void RPBowCameraUpdate(RPBowCamera* pCam);
void RPBowSoundSetMute(u8 isMuted);

void RPBowSequenceStandardUpdateIntro(RPBowSequenceStandard* pSeq);
void RPBowSequenceStandardUpdateNextPlayer(RPBowSequenceStandard* pSeq);
int PinStatusCountStanding(const PinStatus* pPins);
int PinStatusCountFallen(const PinStatus* pPins);
bool RPBowGameScoreIsSpareThrow(RPBowGameScore* pScore);
void RPBowSequenceStandardUpdateThrow(RPBowSequenceStandard* pSeq);
void RPBowSequenceStandardUpdateFailedThrow(RPBowSequenceStandard* pSeq);
void RPBowSequenceStandardUpdateReplay(RPBowSequenceStandard* pSeq);
void RPBowSequenceStandardUpdateResult(RPBowSequenceStandard* pSeq);
void RPBowSequenceStandardSetView(RPBowSequenceStandard* pSeq,
                                  bool isFacingPins);
void RPBowSequenceStandardUpdateGameOver(RPBowSequenceStandard* pSeq);
}

// RPBowLaneCountFallenPins is defined as a C function in RPBowLane.cpp
inline int RPBowSequenceStandard::CountFallenPins() {
    return ::RPBowLaneCountFallenPins(pLanes->pLanes[0]);
}

// What the game asks the director to show, with the names of the director
static inline RPBowDirectorFlags* GetFlags(RPBowSequenceStandard* pSeq) {
    return reinterpret_cast<RPBowDirectorFlags*>(pSeq->pUi);
}

static inline void SetShowSpare(RPBowDirectorFlags* pFlags, bool value,
                                bool isSplit) {
    pFlags->showSpare = value;
    pFlags->isSplit = isSplit;
    pFlags->done = false;
}

static inline int GetBallType(RPBowSequenceControllers* pControllers,
                              int player) {
    return pControllers->ballTypes[player];
}

static inline bool IsThrownBack(RPBowSequenceStandard* pSeq) {
    return pSeq->pLanes->pLanes[0]->throwContext.throwVelocity.z >
           THROW_BACK_SPEED;
}

static inline void RequestReplay(RPBowLane* pLane) {
    pLane->throwContext.isReplayRequested = true;
    pLane->throwContext.isOver = false;
    pLane->throwContext.switchSteps = 0;
}

// Starts the opening demo with one of its three views
static inline void SetCamDemo(RPBowCamera* pCam, int type) {
    SetCamState(pCam, BOWLING_CAMERA_STATE_NORMAL_INITIAL_DEMO);
    pCam->initialDemoType = type;
}

// Tells whether the camera shows a throw on the player's lane or its replay
static inline bool IsPlayerCamera(RPBowCamera* pCam) {
    if (pCam->state >= BOWLING_CAMERA_STATE_ADJUSTING_SHOT &&
        pCam->state <= BOWLING_CAMERA_STATE_COASTING) {
        return true;
    }

    if (pCam->state >= BOWLING_CAMERA_STATE_NORMAL_REPLAY &&
        pCam->state <= BOWLING_CAMERA_STATE_PICKING_UP_SPARES_REPLAY) {
        return true;
    }

    return false;
}

extern "C" {

/**
 * @brief Stores the scene parts that the game uses, and creates its sound
 * objects
 */
void RPBowSequenceStandardInit(
    RPBowSequenceStandard* pSeq, RPSportsBaseScene* pScene,
    RPBowSequenceControllers* pControllers, RPBowObjManager* pObjMgr,
    RPBowSequenceUi* pUi, RPBowPlayer* pPlayer, RPBowCamera* pCamera,
    RPBowGameScore* pScore, RPBowSequenceAim* pAim, RPBowLaneManager* pLanes,
    void* pSwing, RPBowNPCManager* pNpcs) {
    pSeq->pObjMgr = pObjMgr;
    pSeq->pUi = pUi;
    pSeq->pPlayer = pPlayer;
    pSeq->pCamera = pCamera;
    pSeq->pScore = pScore;
    pSeq->pAim = pAim;
    pSeq->pLanes = pLanes;
    pSeq->pSwing = pSwing;
    pSeq->pNpcs = pNpcs;
    pSeq->pControllers = pControllers;
    pSeq->pScene = pScene;
    pSeq->pActor = new RPBowSequenceActor();
    pSeq->pSound = new RPBowSoundObject();
}

/**
 * @brief Starts a new game with the opening demo
 */
void RPBowSequenceStandard::StartGame(int playerNum, u8 debugStop,
                                      u8* pIsRightHanded, u8 allStrike,
                                      int /* stage */, int limit,
                                      bool /* training */) {
    RPBowRemoteSelectBalls(pControllers);

    // Clear the score. The normal game has ten frames
    RPBowGameScore* pScore = this->pScore;
    mode = EMode_Intro;
    timer = 0;
    pScore->pIsRightHanded = pIsRightHanded;
    pScore->frame = 0;
    pScore->throwNum = 0;
    pScore->player = 0;
    pScore->field_0x14 = 0;
    pScore->pins.pinBits[0] = pScore->pins.pinBits[1] =
        pScore->pins.pinBits[2] = pScore->pins.pinBits[3] = 0xFFFFFFFF;
    pScore->pins.pinCount = 10;
    pScore->lastFrame = limit >= 0 ? limit : 9;
    pScore->isStrike = false;
    pScore->isSpare = false;
    pScore->downNum = 0;
    pScore->playerNum = playerNum;
    pScore->isAllStrike = allStrike;

    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 11; j++) {
            pScore->frames[i][j].isThrown[0] =
                pScore->frames[i][j].isThrown[1] =
                    pScore->frames[i][j].isThrown[2] =
                        pScore->frames[i][j].hasScore = false;
        }
    }

    // Reset the scene parts
    pLanes->resetLanePinsAndAnimations();
    RPBowDirectorReset(pUi);
    RPBowDirectorSetStandardScore(pUi, pScene, this->pScore);
    RPBowCtrlReset(pAim, pControllers, pSwing, pLanes->pLanes[0], pPlayer,
                   *pIsRightHanded, 0.0f);
    pNpcs->linkNpcLanes(pLanes, pObjMgr);
    pCamera->resetCameraTransform();
    isDebugStop = debugStop;

    for (int i = 0; i < playerNum; i++) {
        pObjMgr->setPlayerHand(i, pIsRightHanded[i]);
    }

    this->pIsRightHanded = pIsRightHanded;

    for (int i = 0; i < 4; i++) {
        pObjMgr->entities.pWaitPlayers[i]->ResetIdle();
    }

    for (int i = 0; i < 4; i++) {
        pObjMgr->entities.pAudiences[i]->reset();
    }

    pObjMgr->bShowPeople = 1;
    pObjMgr->bShowLanePins = 1;
    pObjMgr->setPowerThrows(0);
    isWipeStarted = false;
    isSplit = false;
    isFacingPins = true;
    aimRotation = 0.0f;
    aimPosition = 0.0f;
    pObjMgr->entities.balls[0]->index = pControllers->ballTypes[0];
    gBowHideMainPinsetter = false;
    gBowShowRestingPinsetter = false;
}

void RPBowSequenceStandard::EndGame() {}

/**
 * @brief Runs one frame of the game
 * @details While a scene wipe plays, the mode runs only in a frame in which the
 * wipe covers the screen. The other lanes, the camera and the layouts go on.
 *
 * @return Whether the game has ended. This never happens, because nothing sets
 * EMode_End
 */
BOOL RPBowSequenceStandard::Update() {
    // Set the values that the other parts need in every mode
    pPlayer->mThrow.mStartZ = gBowlingPhysicsData.playerZ;
    pAim->startZ = gBowlingPhysicsData.playerZ;
    pLanes->setRemoteFlag(RPBowRemoteGetChannelFlag(pControllers));
    pUi->channelFlag = RPBowRemoteGetChannelFlag(pControllers);
    BOOL active = FALSE;
    gBowWaitPlayerReflection = true;
    gBowNpcBackReflection = 1;
    gBowAudienceAtResult = 0;

    if (pScene->GetWipeText3D()->IsSceneEnd() ||
        pScene->GetWipeText3D()->IsSceneCovered()) {
        active = TRUE;
    }

    // Run the mode
    if (active) {
        switch (mode) {
        case EMode_Intro:
            RPBowSequenceStandardUpdateIntro(this);
            break;
        case EMode_NextPlayer:
            RPBowSequenceStandardUpdateNextPlayer(this);
            break;
        case EMode_Throw:
            RPBowSequenceStandardUpdateThrow(this);
            break;
        case EMode_FailedThrow:
            RPBowSequenceStandardUpdateFailedThrow(this);
            break;
        case EMode_Replay:
            RPBowSequenceStandardUpdateReplay(this);
            break;
        case EMode_Result:
            RPBowSequenceStandardUpdateResult(this);
            break;
        case EMode_Perfect:
            if (timer == 0) {
                RPBowDirectorFlags* pFlags = GetFlags(this);
                pFlags->showPerfect = true;
                pFlags->done = false;
            }

            if (timer == 180) {
                RPBowDirectorFlags* pFlags = GetFlags(this);
                pFlags->showPerfect = false;
                pFlags->done = false;
            }

            if (timer == 240) {
                RPBowGameScore* pScore = this->pScore;
                if (pScore->frame > pScore->lastFrame) {
                    ChangeMode(EMode_GameOver);
                } else {
                    ChangeMode(EMode_NextPlayer);
                    pScene->GetWipeText3D()->StartScene(
                        VIEW_SCENE, RPSportsWipeScene::EType_Replay);
                }
            }
            break;
        case EMode_SkillLevel:
            if (timer == 0) {
                int i;
                RPSportsPlayerMgr* pPlayerMgr =
                    RPSportsPlayerMgr::GetInstance();
                for (i = 0; i < pScore->GetPlayerNum(); i++) {
                    pPlayerMgr->GetPlayer(i)->AddStandardPlayCount(1);
                }

                RPBowDirectorFlags* pFlags = GetFlags(this);
                pFlags->startResult = true;
                pFlags->done = false;
            }

            gBowWaitPlayerReflection = false;
            gBowNpcBackReflection = 0;
            gBowAudienceAtResult = 1;
            break;
        case EMode_GameOver:
            RPBowSequenceStandardUpdateGameOver(this);
            break;
        }

        timer++;
    } else {
        RPBowPlayerCalc(pPlayer, pCamera->GetPlayerAlpha(), 0);
    }

    // Noise of the alley, and the sounds for the throws on the other lanes.
    // Both are off from the replay on
    if (mode < EMode_Replay) {
        if (isFacingPins || mode == EMode_Intro) {
            pActor->holdSound(static_cast<u32>(SE_LV_Kansei_Base));
        } else {
            pActor->holdSound(static_cast<u32>(SE_LV_Kansei_Base_BackView));
        }

        pNpcs->setResultSfxDisabled(0);
    } else {
        pNpcs->setResultSfxDisabled(1);
    }

    if (mode == EMode_Result || mode == EMode_SkillLevel) {
        RPBowSoundSetMute(1);
    } else {
        RPBowSoundSetMute(0);
    }

    // Update the lanes and the camera
    pNpcs->updateNpcs();
    pLanes->updateLanes();
    pLanes->updateBallsMdl(pObjMgr);
    pCamera->ctSub.playerPos = RPBowPlayerGetWalkPos(pPlayer);

    RPBowLane* pLane = pLanes->pLanes[0];
    RPBowCamera* pCam = pCamera;
    pCam->ctSub.ballPos = nw4r::math::VEC3(
        pLane->throwContext.ballMtx._03, pLane->throwContext.ballMtx._13,
        pLane->throwContext.ballMtx._23);
    RPBowCameraUpdate(pCamera);

    // Show what the camera looks at
    pObjMgr->entities.pField->mCurrentSlotIndex =
        IsPlayerCamera(pCamera) ? 0 : -1;

    if (mode == EMode_Result) {
        RPBowSequenceStandardSetView(
            this, pCamera->ctSub.isFacingPins || timer < 30);
    }

    if (mode == EMode_SkillLevel) {
        RPBowSequenceStandardSetView(this, pCamera->ctSub.isFacingPins);
    }

    if (mode == EMode_FailedThrow) {
        RPBowSequenceStandardSetView(
            this, pCamera->ctSub.isFacingPins || isBallReturned);
    }

    // Submit the objects for drawing, and show the layouts
    RPBowBallModel* pBall = pObjMgr->entities.balls[0];
    pBall->alpha = pCamera->GetBallAlpha();
    pLanes->updatePinModels(pCamera, pCamera->projection, pObjMgr,
                            IsPlayerCamera(pCamera));
    pObjMgr->renderEntities(pCamera->projection, pCamera);
    RPBowDirectorUpdate(pUi);
    return mode == EMode_End;
}

/**
 * @brief Shows the scene objects only in the 3D view, updates them, and prints
 * the debug text
 */
void RPBowSequenceStandard::UserDraw(u32 view, int pass) {
    if (pass == RPGrpRenderer::RENDERPASS_DRAWBEFORE) {
        pObjMgr->updateVisibility(view, pCamera->GetPlayerAlpha());
    }

    if (view == VIEW_SCENE && pass == RPGrpRenderer::RENDERPASS_3DOPA) {
        pObjMgr->updateAllEntities();
        pLanes->debugDrawLanes();
        if (mode == EMode_Throw) {
            fn_80320EF8(pAim);
        }
    }

    if (view == VIEW_DEBUG && pass == RPGrpRenderer::RENDERPASS_DRAW) {
        RPBowDirectorDrawDebug(pUi);
        RPBowCtrlDrawDebug(pAim);
        pNpcs->debugPrintStates();
    }
}

/**
 * @brief Runs one frame of the opening demo, which has one of three views
 * @details It ends after 300 frames or with A. Then it waits until the record
 * board has closed.
 */
void RPBowSequenceStandardUpdateIntro(RPBowSequenceStandard* pSeq) {
    if (pSeq->timer == 0) {
        pSeq->introType = RPUtlRandom::getU32() % 3;
        RPBowDirectorFlags* pFlags = GetFlags(pSeq);
        pFlags->showPlayerRecord = true;
        pFlags->done = false;

        SetCamDemo(pSeq->pCamera, pSeq->introType);

        pSeq->pPlayer->ResetThrow(0, 1);
        RPSndAudioMgr::GetInstance()->startWaveSound(
            BGM_CoursePresentationDemo_WS);
    }

    // The third view looks at the lounge
    if (pSeq->introType == 2) {
        RPBowSequenceStandardSetView(pSeq, false);
    } else {
        RPBowSequenceStandardSetView(pSeq, true);
    }

    if (pSeq->timer == 300) {
        RPBowDirectorFlags* pFlags = GetFlags(pSeq);
        pFlags->showPlayerRecord = false;
        pFlags->done = false;
    }

    if (pSeq->timer > 10 &&
        RPBowRemoteIsTriggerSkipActive(pSeq->pControllers)) {
        RPBowDirectorFlags* pFlags = GetFlags(pSeq);
        pFlags->showPlayerRecord = false;
        pFlags->done = false;
    }

    if (GetFlags(pSeq)->done) {
        pSeq->ChangeMode(RPBowSequenceStandard::EMode_NextPlayer);
        RPSndAudioMgr::GetInstance()->stopWaveSound(60);
        RPSndAudioMgr::GetInstance()->restartStream(BGM_Env);
    }

    // The player holds the ball
    RPBowPlayerCalc(pSeq->pPlayer, pSeq->pCamera->GetPlayerAlpha(), 0);
    pSeq->pLanes->pLanes[0]->throwContext.ballMtx =
        RPBowPlayerGetBallMtx(pSeq->pPlayer);
}

/**
 * @brief Runs one frame of the announcement of the next player, until its
 * layout has closed
 */
void RPBowSequenceStandardUpdateNextPlayer(RPBowSequenceStandard* pSeq) {
    if (pSeq->timer == 0) {
        SetCamState(pSeq->pCamera, BOWLING_CAMERA_STATE_NORMAL_PLAYER_SCORES);
        pSeq->pPlayer->ResetThrow(0, 1);
        pSeq->pLanes->pLanes[0]->throwContext.throwState =
            ThrowContext::EState_Idle;
        GetFlags(pSeq)->skipAnm = true;

        RPBowDirectorFlags* pFlags = GetFlags(pSeq);
        pFlags->showFullScore = true;
        pFlags->done = false;
        pFlags = GetFlags(pSeq);
        pFlags->showPlayerChange = true;
        pFlags->done = false;
        pFlags = GetFlags(pSeq);
        pFlags->field_0x5 = true;
        pFlags->done = false;

        RPBowRemoteSetPlayer(pSeq->pControllers,
                             pSeq->pScore->GetCurrentPlayer());
        pSeq->pPlayer->mCurrentPlayer = pSeq->pScore->GetCurrentPlayer();
        RPBowBallModel* pBall = pSeq->pObjMgr->entities.balls[0];
        pBall->index = GetBallType(pSeq->pControllers,
                                   pSeq->pScore->GetCurrentPlayer());
        RPBowSequenceStandardSetView(pSeq, false);
    }

    BOOL next = FALSE;
    if (pSeq->timer != 0 &&
        RPBowLayoutManagerIsFinished(
            gBowLayoutManager, RPBowLayoutManager::ELayout_PlayerChange)) {
        next = TRUE;
    }

    if (next) {
        pSeq->ChangeMode(RPBowSequenceStandard::EMode_Throw);
    }

    // The player holds the ball
    RPBowPlayerCalc(pSeq->pPlayer, pSeq->pCamera->GetPlayerAlpha(), 0);
    pSeq->pLanes->pLanes[0]->throwContext.ballMtx =
        RPBowPlayerGetBallMtx(pSeq->pPlayer);
}

int PinStatusCountStanding(const PinStatus* pPins) {
    int num = 0;
    for (int i = 0; i < pPins->pinCount; i++) {
        if (pPins->pinBits[i / 30] & (1 << (i % 30))) {
            num++;
        }
    }

    return num;
}

int PinStatusCountFallen(const PinStatus* pPins) {
    return pPins->pinCount - PinStatusCountStanding(pPins);
}

/**
 * @brief Checks whether the next throw is at the pins that the last one left
 * @details In the last frame, a player who has cleared the pins gets ten new
 * ones for the next throw.
 */
bool RPBowGameScoreIsSpareThrow(RPBowGameScore* pScore) {
    if (pScore->frame == pScore->lastFrame) {
        if (pScore->throwNum == 0) {
            return false;
        }

        if (pScore->throwNum == 1 &&
            PinStatusCountStanding(
                &pScore->frames[pScore->player][pScore->frame]
                     .throws[0]) == 0) {
            return false;
        }

        if (pScore->throwNum == 2 &&
            PinStatusCountStanding(
                &pScore->frames[pScore->player][pScore->frame]
                     .throws[1]) == 0) {
            return false;
        }

        return true;
    }

    return pScore->throwNum == 1;
}

/**
 * @brief Records a throw: updates the score card and the result of the throw,
 * and moves on to the next one
 *
 * @param result Pins that are still standing
 */
inline void RPBowGameScore::RecordThrow(PinStatus result) {
    BOOL isEnd = FALSE;
    if (isAllStrike) {
        RPBowLaneClearPinBits(&result);
    }

    RPBowLaneCopyPinBits(&pins, &result);
    RPBowLaneCopyPinBits(&lastPins, &result);
    isStrike = 0;
    isSpare = 0;
    strikeNum = 0;
    RPBowLaneCopyPinBits(&frames[player][frame].throws[throwNum], &result);
    frames[player][frame].isThrown[throwNum] = 1;

    // Work out the score of every frame that is complete
    for (int i = 0; i < 11; i++) {
        if (i == lastFrame) {
            // The last frame has a third throw after a strike or a spare
            int score = -1;
            if (frames[player][i].isThrown[0] &&
                PinStatusCountStanding(&frames[player][i].throws[0]) == 0) {
                if (frames[player][i].isThrown[1] &&
                    PinStatusCountStanding(&frames[player][i].throws[1]) == 0) {
                    if (frames[player][i].isThrown[2]) {
                        score =
                            PinStatusCountFallen(&frames[player][i].throws[2]) +
                            20;
                    }
                } else if (frames[player][i].isThrown[2]) {
                    score =
                        PinStatusCountFallen(&frames[player][i].throws[2]) + 10;
                }
            } else if (frames[player][i].isThrown[1]) {
                if (PinStatusCountStanding(&frames[player][i].throws[1]) == 0) {
                    if (frames[player][i].isThrown[2]) {
                        score =
                            PinStatusCountFallen(&frames[player][i].throws[2]) +
                            10;
                    }
                } else {
                    score = PinStatusCountFallen(&frames[player][i].throws[1]);
                }
            }

            if (score != -1) {
                frames[player][i].score = score;
                frames[player][i].hasScore = 1;
            }
        } else if (frames[player][i].isThrown[0] &&
                   PinStatusCountStanding(&frames[player][i].throws[0]) == 0) {
            // Strike: the next two throws count too
            int score = -1;
            if (frames[player][i + 1].isThrown[0] &&
                PinStatusCountStanding(&frames[player][i + 1].throws[0]) == 0) {
                if (i + 1 == lastFrame) {
                    if (frames[player][i + 1].isThrown[1]) {
                        score = PinStatusCountFallen(
                                    &frames[player][i + 1].throws[1]) +
                                20;
                    }
                } else if (frames[player][i + 2].isThrown[0]) {
                    score =
                        PinStatusCountFallen(&frames[player][i + 2].throws[0]) +
                        20;
                }
            } else if (frames[player][i + 1].isThrown[1]) {
                score =
                    PinStatusCountFallen(&frames[player][i + 1].throws[1]) + 10;
            }

            if (score != -1) {
                frames[player][i].score = score;
                frames[player][i].hasScore = 1;
            }
        } else if (frames[player][i].isThrown[1] &&
                   PinStatusCountStanding(&frames[player][i].throws[1]) == 0) {
            // Spare: the next throw counts too
            if (frames[player][i + 1].isThrown[0]) {
                frames[player][i].score =
                    PinStatusCountFallen(&frames[player][i + 1].throws[0]) + 10;
                frames[player][i].hasScore = 1;
            }
        } else if (frames[player][i].isThrown[1]) {
            frames[player][i].score =
                PinStatusCountFallen(&frames[player][i].throws[1]);
            frames[player][i].hasScore = 1;
        }
    }

    // Check whether the player's frame ends, and whether the game was perfect
    isPerfect = 0;
    if (frame == lastFrame) {
        if (throwNum == 1 &&
            PinStatusCountStanding(&frames[player][frame].throws[0]) != 0 &&
            PinStatusCountStanding(&frames[player][frame].throws[1]) != 0) {
            isEnd = TRUE;
        }

        if (throwNum == 2) {
            isEnd = TRUE;
        }

        if (frames[player][frame].isThrown[2]) {
            isPerfect = 1;
            for (int i = 0; i <= lastFrame; i++) {
                for (int j = 0; j < 3; j++) {
                    if (frames[player][i].isThrown[j] &&
                        PinStatusCountStanding(&frames[player][i].throws[j]) !=
                            0) {
                        isPerfect = 0;
                    }
                }
            }
        }
    } else {
        if (PinStatusCountStanding(&result) == 0 && throwNum == 0) {
            isEnd = TRUE;
        }

        if (throwNum == 1) {
            isEnd = TRUE;
        }
    }

    // Get the result of this throw. When the throw before it left no pin, it
    // was at ten new pins
    if (PinStatusCountStanding(&result) == 0) {
        if (throwNum == 0 ||
            PinStatusCountStanding(
                &frames[player][frame].throws[throwNum - 1]) == 0) {
            isStrike = 1;
        } else {
            isSpare = 1;
        }
        downNum = 10;
    } else if (throwNum == 0 ||
               PinStatusCountStanding(
                   &frames[player][frame].throws[throwNum - 1]) == 0) {
        downNum = PinStatusCountFallen(&result);
    } else {
        downNum =
            PinStatusCountFallen(&result) -
            PinStatusCountFallen(&frames[player][frame].throws[throwNum - 1]);
    }

    // Add up the frames
    int total = 0;
    for (int i = 0; i < 11; i++) {
        if (frames[player][i].hasScore) {
            total += frames[player][i].score;
            frames[player][i].total = total;
        }
    }

    // Count the strikes in a row
    strikeNum = 0;
    for (int i = 0; i < 11; i++) {
        for (int j = 0; j < 3; j++) {
            if (frames[player][i].isThrown[j]) {
                BOOL strike = FALSE;
                if (PinStatusCountStanding(&frames[player][i].throws[j]) == 0 &&
                    (j == 0 ||
                     PinStatusCountStanding(&frames[player][i].throws[j - 1]) ==
                         0)) {
                    strike = TRUE;
                }

                if (strike) {
                    strikeNum++;
                } else {
                    strikeNum = 0;
                }
            }
        }
    }

    // Move on to the next throw, player and frame
    if (isEnd) {
        throwNum = 0;
        if (++player == playerNum) {
            frame++;
            player = 0;
        }
    } else {
        throwNum++;
    }

    if (!RPBowGameScoreIsSpareThrow(this)) {
        RPBowLaneSetAllPinBits(&pins, 10);
    }
    field_0x14 = 0;
}

/**
 * @brief Shows a failed throw
 *
 * @param follow Whether the camera turns around, for a ball that went to the
 * players behind
 */
static inline void SetCamFollow(RPBowCamera* pCam, bool follow) {
    SetCamState(pCam, BOWLING_CAMERA_STATE_FAILED_TO_BOWL_ERROR);
    CamFields(pCam)->followBallBehind = follow;
}

/**
 * @brief Tests whether the pins are a split: the head pin is down and there is
 * an empty column between two standing pins
 * @details Two neighbors in a row count too, because the column between them
 * belongs to the rows in front and behind.
 */
static inline BOOL IsSplit(const PinStatus& rPins) {
    if (gBowIsAllSplit) {
        return TRUE;
    }

    if (rPins.pinBits[0] & 1) {
        return FALSE;
    }

    // The column of each pin, from the left. The pins of a row are two columns
    // apart
    int columns[10] = {3, 2, 4, 1, 3, 5, 0, 2, 4, 6};
    u32 bits = 0;
    for (int i = 0; i < rPins.pinCount; i++) {
        if (rPins.isStanding(i)) {
            bits |= 1 << columns[i];
        }
    }

    for (int i = 0; i < 5; i++) {
        if ((bits & (1 << i)) && !(bits & (1 << (i + 1)))) {
            for (int j = i + 2; j < 7; j++) {
                if (bits & (1 << j)) {
                    return TRUE;
                }
            }
        }
    }

    return FALSE;
}

/**
 * @brief Runs one frame of a throw: the aim, the swing and the rolling ball
 * @details When the ball has stopped or is gone, it records the throw and
 * starts a sound and maybe a wipe for the result.
 */
void RPBowSequenceStandardUpdateThrow(RPBowSequenceStandard* pSeq) {
    if (pSeq->timer == 0) {
        gBowHideMainPinsetter = false;
        gBowShowRestingPinsetter = false;
        SetCamState(pSeq->pCamera, BOWLING_CAMERA_STATE_ADJUSTING_SHOT);
        RPBowLane* pAimLane = pSeq->pLanes->pLanes[0];
        int player = pSeq->pScore->GetCurrentPlayer();
        RPBowCtrlReset(pSeq->pAim, pSeq->pControllers, pSeq->pSwing, pAimLane,
                       pSeq->pPlayer, pSeq->pIsRightHanded[player], 0.0f);
        pSeq->pAim->SetPose(pSeq->aimPosition, pSeq->aimRotation);
        pSeq->pPlayer->ResetThrow(1, 0);
        pSeq->pLanes->pLanes[0]->SetPins(&pSeq->pScore->pins);
        // After a spare throw, the pin setter sets up ten new pins
        pSeq->pLanes->pLanes[0]->ResetPinSetter(
            RPBowGameScoreIsSpareThrow(pSeq->pScore));
        RPBowLane* pLane = pSeq->pLanes->pLanes[0];
        pLane->replayCount = 0;
        pLane->replaySlot = 0;
        pSeq->pUi->SetShowPins(true);
        pSeq->pUi->skipAnm = true;
        pSeq->pUi->isSwingReady = 0;
        RPBowRemoteSetPlayer(pSeq->pControllers,
                             pSeq->pScore->GetCurrentPlayer());
        pSeq->idleCount = 0;
        pSeq->isMissSoundPlayed = 0;
        pSeq->isManyPinsSoundPlayed = 0;
        pSeq->isStrikeSoundPlayed = 0;
        pSeq->isLaughPlayed = 0;
        pSeq->pUi->SetShowPlayerChange(false);
        pSeq->pUi->SetShowFullScore(false);
        pSeq->pUi->SetField5(false);
        RPBowSequenceStandardSetView(pSeq, true);
        pSeq->isBallReturned = 0;
    } else {
        pSeq->pUi->skipAnm = false;
    }

    // Aim, and tell the player, the camera and the layouts about it
    RPBowCtrlUpdateAim(pSeq->pAim, FALSE, -1.0f, -1.0f);

    RPBowSequenceAim* pAim = pSeq->pAim;
    pSeq->aimPosition = pAim->position;
    pSeq->aimRotation = pAim->rotation;
    pSeq->pPlayer->mThrow.mWalkAngle = pAim->rotation;
    CamFields(pSeq->pCamera)->aimRotation = pSeq->pAim->rotation;
    pSeq->pPlayer->mThrow.mStartX = pSeq->pAim->position;
    CamFields(pSeq->pCamera)->aimPosition = pSeq->pAim->position;
    CamFields(pSeq->pCamera)->isZoomed = pSeq->pAim->isZoomed;
    pSeq->pUi->SetShowShortScore(pSeq->pAim->isZoomed == 0);
    pSeq->pUi->SetShowPins(pSeq->pAim->isZoomed == 0);
    pSeq->pUi->isAimZoomed = pSeq->pAim->isZoomed;

    if (pSeq->pCamera->GetPlayerAlpha() > 0.02f || pSeq->timer < 10) {
        RPBowPlayerCalc(pSeq->pPlayer, pSeq->pCamera->GetPlayerAlpha(), 0);
    }

    // Swing
    RPBowCtrlUpdateSwing(pSeq->pAim);

    pAim = pSeq->pAim;
    if (pAim->isSwingStarted) {
        SetCamState(pSeq->pCamera, BOWLING_CAMERA_STATE_THROWING);
        pSeq->pUi->SetShowMoveExplain(0, 0);
        pSeq->pScene->SetPauseEnable(FALSE);
    } else {
        pSeq->pUi->SetShowMoveExplain(1, pAim->turnMode == 1);
    }

    if (pSeq->pAim->isThrown) {
        pSeq->pUi->SetShowShortScore(0);
        pSeq->pUi->SetShowPins(0);
        if (pSeq->pAim->isMisthrown) {
            SetCamFollow(pSeq->pCamera, IsThrownBack(pSeq));
            pSeq->ChangeMode(RPBowSequenceStandard::EMode_FailedThrow);
            pSeq->pScene->SetPauseEnable(TRUE);
        } else {
            RPBowSequenceCamera* pCam = CamFields(pSeq->pCamera);
            pCam->thrown = 1.0f;
            pCam->followFovStage = -1;
        }
    }

    // The ball rolled back, or it never left the player
    if (pSeq->pLanes->pLanes[0]->throwContext.isBallReturned) {
        pSeq->ChangeMode(RPBowSequenceStandard::EMode_FailedThrow);
        pSeq->isBallReturned = 1;
        pSeq->pScene->SetPauseEnable(TRUE);
    }

    // The line on the lane shows the aim until the swing starts
    RPBowThrowLine* pGuide = pSeq->pObjMgr->entities.pThrowLine;
    if (pSeq->timer == 0) {
        pGuide->Clear();
    }

    pAim = pSeq->pAim;
    SetGuideAim(pGuide, pAim->GetPosition(), pAim->GetRotation(),
                pAim->turnMode == 1, pAim->IsZoomed(), 0.0f, 6.8f);
    // The header declares this flag as u8, but it is a bool
    *reinterpret_cast<bool*>(&pGuide->mIsVisible) = !pSeq->pAim->isSwingStarted;

    // Show the guidance after a time without an input. For a player with a
    // skill level below 1, only the zoomed aim restarts the count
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
                !pSeq->pAim->isSwingStarted) {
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

    // The audience reacts while the ball rolls. It does not cheer yet when the
    // throw is at the pins of the last one
    if (!pSeq->isMissSoundPlayed &&
        pSeq->pLanes->pLanes[0]->throwContext.isGutterBall) {
        RPSndAudioMgr::GetInstance()->startSystemSe(SE_TR_Kansei_gutter);
        pSeq->isMissSoundPlayed = 1;
    }

    if (!RPBowGameScoreIsSpareThrow(pSeq->pScore)) {
        if (!pSeq->isManyPinsSoundPlayed && pSeq->CountFallenPins() >= 7) {
            RPSndAudioMgr::GetInstance()->startSystemSe(SE_TR_Kansei_9_X);
            pSeq->isManyPinsSoundPlayed = 1;
        }

        if (!pSeq->isStrikeSoundPlayed && pSeq->CountFallenPins() >= 10) {
            RPSndAudioMgr::GetInstance()->startSystemSe(SE_TR_Kansei_Strike);
            START_SOUND(VOICE_TR_NiceStrike_MainLaneNPC);
            pSeq->isStrikeSoundPlayed = 1;
        }
    }

    if (!pSeq->isLaughPlayed &&
        pSeq->pLanes->pLanes[0]->throwContext.isBesideLane) {
        START_SOUND(SE_TR_KanseiWaraigoe);
        pSeq->isLaughPlayed = 1;
        pSeq->isMissSoundPlayed = 1;
    }

    // The voices come from the lounge
    pSeq->pSound->set3DPosition(nw4r::math::VEC3(0.0f, 0.0f, 60.0f));

    // The throw is over
    if (pSeq->pLanes->pLanes[0]->IsThrowOver()) {
        pSeq->pScene->SetPauseEnable(TRUE);
        pSeq->isSplit = 0;
        pSeq->pUi->SetShowPins(0);
        pSeq->pUi->SetShowShortScore(0);

        PinStatus prevPins = pSeq->pScore->lastPins;
        BOOL isSpareThrow = RPBowGameScoreIsSpareThrow(pSeq->pScore);

        pSeq->pScore->RecordThrow(
            RPBowLaneGetStandingPins(pSeq->pLanes->pLanes[0]));

        pSeq->ChangeMode(RPBowSequenceStandard::EMode_Replay);
        pSeq->isWipeStarted = 0;

        // A wipe leads to the replay of a strike or the pickup of a split
        if (!isSpareThrow &&
            pSeq->pScore->GetLastPins().getStandingPinCount() == 0) {
            if (pSeq->pScore->strikeNum >= 2) {
                pSeq->pScene->GetWipeText3D()->StartScene(
                    VIEW_SCENE, RPSportsWipeScene::EType_Strike1);
            } else {
                pSeq->pScene->GetWipeText3D()->StartScene(
                    VIEW_SCENE, RPSportsWipeScene::EType_Strike0);
            }
            pSeq->pUi->SetShowStrike(true);
            pSeq->isWipeStarted = 1;
        }

        if (isSpareThrow &&
            pSeq->pScore->GetLastPins().getStandingPinCount() == 0 &&
            IsSplit(prevPins)) {
            pSeq->pScene->GetWipeText3D()->StartScene(
                VIEW_SCENE, RPSportsWipeScene::EType_Replay);
            pSeq->isWipeStarted = 1;
        }

        // The audience reacts to the result. A strike had its sound already
        if (!isSpareThrow) {
            if (pSeq->pScore->GetLastPins().getStandingPinCount() >= 4 &&
                pSeq->pScore->GetLastPins().getStandingPinCount() <= 9) {
                RPSndAudioMgr::GetInstance()->startSystemSe(SE_TR_Kansei_X_1);
            }
        } else if (pSeq->pScore->GetLastPins().getStandingPinCount() == 0) {
            if (IsSplit(prevPins)) {
                RPSndAudioMgr::GetInstance()->startSystemSe(
                    SE_TR_Kansei_split);
                pSeq->isSplit = 1;
            } else {
                RPSndAudioMgr::GetInstance()->startSystemSe(
                    SE_TR_Kansei_spare);
            }
            START_SOUND(VOICE_TR_NiceSpare_MainLaneNPC);
        } else if (pSeq->pScore->GetLastPins().getStandingPinCount() !=
                   prevPins.getStandingPinCount()) {
            RPSndAudioMgr::GetInstance()->startSystemSe(
                SE_TR_Kansei_no_spare_but_get1over);
        } else if (!pSeq->isMissSoundPlayed) {
            RPSndAudioMgr::GetInstance()->startSystemSe(
                SE_TR_Kansei_no_spare_any_pin);
        }

        pSeq->aimRotation = 0.0f;
        pSeq->aimPosition = 0.0f;
    }
}

/**
 * @brief Runs one frame after a throw that failed: shows how to throw, until
 * the player presses A. Then the player throws again.
 */
void RPBowSequenceStandardUpdateFailedThrow(RPBowSequenceStandard* pSeq) {
    if (pSeq->timer == 0) {
        RPBowDirectorFlags* pFlags = GetFlags(pSeq);
        pFlags->showTutorial = true;
        pFlags->done = false;
        pSeq->skipCount = 0;
        RPSndAudioMgr::GetInstance()->startSystemSe(SE_TR_COMMON_win_OPEN);
    }

    // The others are surprised when the ball flies toward them
    if (pSeq->timer == 50 && IsThrownBack(pSeq)) {
        RPSndAudioMgr::GetInstance()->startSystemSe(SE_TR_Kansei_Bikkuri);
    }

    if (pSeq->timer == 80 && IsThrownBack(pSeq)) {
        gRPBowIdleAnmAction = 1;
        gRPBowIdleAnmActionCount++;
    }

    if (pSeq->timer > 65) {
        if (RPBowRemoteIsTriggerSkip(pSeq->pControllers)) {
            RPBowDirectorFlags* pFlags = GetFlags(pSeq);
            pFlags->showTutorial = false;
            pFlags->done = false;
            if (pSeq->skipCount == 0) {
                RPSndAudioMgr::GetInstance()->startSystemSe(
                    SE_TR_COMMON_win_CLOSE);
            }
            pSeq->skipCount++;
        }

        RPBowDirectorFlags* pFlags = GetFlags(pSeq);
        if (pFlags->done) {
            pSeq->ChangeMode(RPBowSequenceStandard::EMode_Throw);
            pFlags->showTutorial = false;
            pFlags->done = false;
        }
    }

    RPBowPlayerCalc(pSeq->pPlayer, pSeq->pCamera->GetPlayerAlpha(), 0);
}

/**
 * @brief Runs one frame of the replay of a throw, and shows its result
 * @details When no pin is left, the replay runs three times with different
 * views, the last time in slow motion. Else it runs once. A ends it early.
 */
void RPBowSequenceStandardUpdateReplay(RPBowSequenceStandard* pSeq) {
    if (pSeq->timer == 0) {
        SetCamState(pSeq->pCamera, BOWLING_CAMERA_STATE_NORMAL_REPLAY);
        RequestReplay(pSeq->pLanes->pLanes[0]);
        pSeq->isResultShown = false;

        // The result of a strike or a throw without a pin shows at once
        if (pSeq->pScore->IsStrike()) {
            RPBowDirectorFlags* pFlags = GetFlags(pSeq);
            pFlags->playStrike = true;
            pFlags->done = false;
            pSeq->isResultShown = true;
        } else if (!pSeq->pScore->GetDownNum()) {
            RPBowDirectorFlags* pFlags = GetFlags(pSeq);
            pFlags->showDownNum = true;
            pFlags->done = false;
            pSeq->isResultShown = true;
        }

        pSeq->replayCount = 0;
        pSeq->replayTimer = 0;
        RPBowDirectorFlags* pFlags = GetFlags(pSeq);
        pFlags->showReplay = true;
        pFlags->done = false;
        gBowShowRestingPinsetter = true;
        gBowHideMainPinsetter = true;
    }

    // Any other result shows once the ball hits a pin
    BOOL done = FALSE;
    if (pSeq->pLanes->pLanes[0]->throwContext.isPinHit && pSeq->timer != 0 &&
        !pSeq->isResultShown) {
        if (pSeq->pScore->IsSpare()) {
            // MATCH: GetFlags gives other registers here
            SetShowSpare(reinterpret_cast<RPBowDirectorFlags*>(pSeq->pUi), true,
                         pSeq->isSplit);
        } else {
            RPBowDirectorFlags* pFlags = GetFlags(pSeq);
            pFlags->showDownNum = true;
            pFlags->done = false;
        }
    }

    // Start the next replay, or end
    if (pSeq->pLanes->pLanes[0]->IsThrowOver()) {
        pSeq->replayCount++;
        PinStatus* pPins = &pSeq->pScore->lastPins;
        if (pPins->getStandingPinCount() == 0) {
            if (pSeq->replayCount == 1) {
                gBowHideMainPinsetter = false;
                RequestReplay(pSeq->pLanes->pLanes[0]);
                SetCamState(pSeq->pCamera,
                            BOWLING_CAMERA_STATE_NORMAL_STRIKE_SPLIT_REPLAY_1);
                pSeq->replayTimer = 0;
            }

            if (pSeq->replayCount == 2) {
                gBowHideMainPinsetter = true;
                RequestReplay(pSeq->pLanes->pLanes[0]);
                SetCamState(pSeq->pCamera,
                            BOWLING_CAMERA_STATE_NORMAL_STRIKE_SPLIT_REPLAY_2);
                pSeq->replayTimer = 0;
            }

            if (pSeq->replayCount >= 3 && pSeq->replayTimer > 180) {
                done = TRUE;
            }
        } else if (pSeq->replayTimer > 140) {
            done = TRUE;
        }
    }

    if (pSeq->replayCount >= 2) {
        pSeq->pLanes->pLanes[0]->throwContext.slowImpactFrames = 90;
    }

    // ANIMATION_REPLAY while replayCount is below 2, then
    // ANIMATION_REPLAY_STILL
    pSeq->replayTimer++;
    pSeq->pLanes->pLanes[0]->throwContext.animationMode =
        (pSeq->replayCount >= 2) + 1;

    if (pSeq->isDebugStop) {
        done = FALSE;
    }

    if (RPBowRemoteIsTriggerSkip(pSeq->pControllers)) {
        RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
            "SE_TR_Common_Sports_DemoSkipButton",
            RPBowRemoteGetChannelFlag(pSeq->pControllers));
        RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
            "SE_TR_Common_Sports_DemoSkipButton_TVSP",
            RPBowRemoteGetChannelFlag(pSeq->pControllers));
        // The sound for the next player waits until this is above 30
        GetFlags(pSeq)->counter = 0;
        done = TRUE;
    }

    // Choose what comes next
    if (done) {
        RPBowGameScore* pScore = pSeq->pScore;
        // MATCH: the first frame number must be read through pSeq again
        if (pScore->isPerfect) {
            pSeq->ChangeMode(RPBowSequenceStandard::EMode_Perfect);
        } else if (pSeq->pScore->frame > pScore->lastFrame) {
            pSeq->ChangeMode(RPBowSequenceStandard::EMode_GameOver);
        } else {
            if (RPBowGameScoreIsSpareThrow(pScore)) {
                pSeq->ChangeMode(RPBowSequenceStandard::EMode_Throw);
            } else {
                pSeq->ChangeMode(RPBowSequenceStandard::EMode_NextPlayer);
            }

            if (pSeq->isWipeStarted) {
                pSeq->pScene->GetWipeText3D()->StartScene(
                    VIEW_SCENE, RPSportsWipeScene::EType_Replay);
            }
        }

        RPBowDirectorFlags* pFlags = GetFlags(pSeq);
        pFlags->playStrike = false;
        pFlags->done = false;
        pFlags = GetFlags(pSeq);
        pFlags->showSpare = false;
        pFlags->isSplit = false;
        pFlags->done = false;
        pFlags = GetFlags(pSeq);
        pFlags->showDownNum = false;
        pFlags->done = false;
        pFlags = GetFlags(pSeq);
        pFlags->showReplay = false;
        pFlags->done = false;
        pSeq->pLanes->isPlayerLaneStopped = 0;
    }
}

/**
 * @brief Runs one frame of the final scorecard, and stores the results of the
 * players in the first frame
 */
void RPBowSequenceStandardUpdateResult(RPBowSequenceStandard* pSeq) {
    if (pSeq->timer == 0) {
        pSeq->pScene->SetPauseEnable(FALSE);
        gBowHideMainPinsetter = false;

        // New skill levels
        for (int i = 0; i < pSeq->pScore->GetPlayerNum(); i++) {
            f32 skill = RPBowScoreCalcGetSkill(
                reinterpret_cast<RPBowScoreManager*>(pSeq->pScore), i,
                pSeq->pScene->GetLytSkillGraph()->GetSkillLevel(i));
            pSeq->pScene->GetLytSkillGraph()->SetSkillLevel(i, skill);
        }

        // New records. 300 points are a perfect game
        for (int i = 0; i < pSeq->pScore->GetPlayerNum(); i++) {
            RPSportsPlayer* pRecord =
                RPSportsPlayerMgr::GetInstance()->GetPlayer(i);
            u16 best = pRecord->GetBowStandardBest();
            u16 score = pSeq->pScore->frames[i][pSeq->pScore->lastFrame].total;

            if (best <= score) {
                pRecord->SetBowStandardBest(score);
            }

            if (score == 300) {
                pRecord->mIsPerfectGame = true;
                if (pRecord->GetBowPerfectCount() < 0xFF) {
                    pRecord->SetBowPerfectCount(pRecord->GetBowPerfectCount() +
                                                1);
                }
            }

            if (best < score) {
                pSeq->pScore->isNewBest[i] = true;
            } else {
                pSeq->pScore->isNewBest[i] = false;
            }
        }

        // The lane as it is before a throw
        pSeq->pPlayer->ResetThrow(0, 1);

        RPBowLane* pLane = pSeq->pLanes->pLanes[0];
        PinStatus status;
        pLane->SetPins(&status);
        pSeq->pLanes->pLanes[0]->throwContext.throwState =
            ThrowContext::EState_Idle;
        pSeq->pLanes->pLanes[0]->ResetPinSetter(0);

        // The scorecard, the closing demo and the music
        RPBowDirectorFlags* pFlags = GetFlags(pSeq);
        pFlags->showScorecard = true;
        pFlags->done = false;
        GetFlags(pSeq)->skipAnm = true;
        pFlags = GetFlags(pSeq);
        pFlags->showFullScore = true;
        pFlags->done = false;

        SetCamState(pSeq->pCamera, BOWLING_CAMERA_STATE_NORMAL_FINAL_DEMO);

        RPSndAudioMgr::GetInstance()->stopStream(30);
        RPSndAudioMgr::GetInstance()->startStreamOnce(BGM_GameScoreDisp);
    }

    bool next = false;
    if (pSeq->timer != 0 && GetFlags(pSeq)->done) {
        next = true;
    }

    if (next) {
        RPBowDirectorFlags* pFlags = GetFlags(pSeq);
        pFlags->showScorecard = false;
        pFlags->done = false;
        pFlags = GetFlags(pSeq);
        pFlags->showFullScore = false;
        pFlags->done = false;
        pSeq->ChangeMode(RPBowSequenceStandard::EMode_SkillLevel);
    }

    if (pSeq->timer == 0) {
        RPBowPlayerCalc(pSeq->pPlayer, pSeq->pCamera->GetPlayerAlpha(), 0);
        pSeq->pLanes->pLanes[0]->throwContext.ballMtx =
            RPBowPlayerGetBallMtx(pSeq->pPlayer);
    }

    gBowWaitPlayerReflection = false;
    gBowNpcBackReflection = 0;
    gBowAudienceAtResult = 1;
}

/**
 * @brief Shows the side of the alley that the camera looks at
 *
 * @param isFacingPins Whether to show the lanes and the pins, or else the
 * lounge with the waiting players and the audience. The current player does
 * not wait
 */
void RPBowSequenceStandardSetView(RPBowSequenceStandard* pSeq,
                                  bool isFacingPins) {
    if (isFacingPins) {
        gBowNpcIdleVisible = 0;
        pSeq->pObjMgr->entities.pWaitPlayers[0]->isVisible = 0;
        pSeq->pObjMgr->entities.pWaitPlayers[1]->isVisible = 0;
        pSeq->pObjMgr->entities.pWaitPlayers[2]->isVisible = 0;
        pSeq->pObjMgr->entities.pWaitPlayers[3]->isVisible = 0;
        pSeq->pObjMgr->entities.pAudiences[0]->isVisible = false;
        pSeq->pObjMgr->entities.pAudiences[1]->isVisible = false;
        pSeq->pObjMgr->entities.pAudiences[2]->isVisible = false;
        pSeq->pObjMgr->entities.pAudiences[3]->isVisible = false;
        pSeq->pObjMgr->bShowPins = 1;
        pSeq->pObjMgr->entities.pField->mSceneFlags =
            RPBowField::ESceneFlag_Lanes | RPBowField::ESceneFlag_StaticPins;
    } else {
        gBowNpcIdleVisible = 1;
        for (int i = 0; i < 4; i++) {
            RPBowWaitPlayer* pWait = pSeq->pObjMgr->entities.pWaitPlayers[i];
            if (i != pSeq->pScore->GetCurrentPlayer()) {
                pWait->isVisible = 1;
            }
        }
        pSeq->pObjMgr->entities.pAudiences[0]->isVisible = true;
        pSeq->pObjMgr->entities.pAudiences[1]->isVisible = true;
        pSeq->pObjMgr->entities.pAudiences[2]->isVisible = true;
        pSeq->pObjMgr->entities.pAudiences[3]->isVisible = true;
        pSeq->pObjMgr->bShowPins = 0;
        pSeq->pObjMgr->entities.pField->mSceneFlags =
            RPBowField::ESceneFlag_Lounge;
    }

    pSeq->isFacingPins = isFacingPins;
}

/**
 * @brief Runs one frame of the game over text, then fades over to the results
 */
void RPBowSequenceStandardUpdateGameOver(RPBowSequenceStandard* pSeq) {
    if (pSeq->timer == 0) {
        RPBowDirectorFlags* pFlags = GetFlags(pSeq);
        pFlags->showGameOver = true;
        pFlags->done = false;
        RPSndAudioMgr::GetInstance()->stopStream(60);
        RPSndAudioMgr::GetInstance()->startWaveSound(BGM_Close);
        pSeq->exitTimer = 0;
    }

    // The text is over
    RPBowDirectorFlags* pFlags = GetFlags(pSeq);
    if (pFlags->done && pSeq->exitTimer == 0) {
        pSeq->exitTimer = 1;
        pFlags->showGameOver = false;
        pFlags->done = false;
    }

    if (pSeq->exitTimer != 0 && ++pSeq->exitTimer == 20) {
        RPBowDirectorFlags* pFlags = GetFlags(pSeq);
        pFlags->showGameOver = false;
        pFlags->done = false;
        pSeq->pScene->GetWipeText3D()->StartFade(VIEW_SCENE, 0);
        pSeq->ChangeMode(RPBowSequenceStandard::EMode_Result);
    }
}

} // extern "C"

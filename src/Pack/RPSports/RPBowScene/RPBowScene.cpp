#include <Pack/RPSports/RPBowScene/IRPBowSequence.h>
#include <Pack/RPSports/RPBowScene/RPBowPinStatus.h>

/**
 * @brief Interface of the score states
 * @details RPBowScene owns one state for each kind of game. The game flows fill
 * them in. RPBowGameModeState.h declares the same interface as IRPBowModeScore.
 */
class IRPBowScore {
public:
    virtual int GetPlayerNum() = 0;     // at 0x8
    virtual int GetCurrentPlayer() = 0; // at 0xC
    //! @brief Tells whether the last throw was a strike
    virtual BOOL IsStrike() { // at 0x10
        return 0;
    }
    //! @brief Tells whether the last throw was a spare
    virtual BOOL IsSpare() { // at 0x14
        return 0;
    }
    //! @brief Gets how many pins the last throw knocked down
    virtual int GetDownNum() { // at 0x18
        return 0;
    }
};

#include <Pack/RPSports/RPBowScene/RPBowScene.h>
#include <Pack/RPSports/RPBowScene/RPBowAccAnalyzer.h>
#include <Pack/RPSports/RPBowScene/RPBowCamera.h>
#include <Pack/RPSports/RPBowScene/RPBowObjManager.h>

// One frame of a player's score card
struct RPBowScoreFrame {
    PinStatus throws[3]; // at 0x0
    u8 isThrown[3];      // at 0x3C
    int score;           // at 0x40
    u8 hasScore;         // at 0x44
    int total;           // at 0x48
};

/**
 * @brief Score state of the normal game
 */
class RPBowGameScore : public IRPBowScore, public IRPSysHostIOSocket {
public:
    virtual int GetPlayerNum() { // at 0x8
        return playerNum;
    }
    virtual int GetCurrentPlayer() { // at 0xC
        return player;
    }
    virtual BOOL IsStrike() { // at 0x10
        return isStrike;
    }
    virtual BOOL IsSpare() { // at 0x14
        return isSpare;
    }
    virtual int GetDownNum() { // at 0x18
        return downNum;
    }

    int frame;                     // at 0x8
    int throwNum;                  // at 0xC
    int player;                    // at 0x10
    int field_0x14;                // at 0x14, unknown
    int lastFrame;                 // at 0x18
    u8 isStrike;                   // at 0x1C
    u8 isSpare;                    // at 0x1D
    int downNum;                   // at 0x20
    u8 isAllStrike;                // at 0x24, debug setting
    u8 isPerfect;                  // at 0x25
    const u8* pIsRightHand;        // at 0x28, one per player
    bool isNewBest[4];             // at 0x2C
    int strikeNum;                 // at 0x30, strikes in a row
    int playerNum;                 // at 0x34
    PinStatus pins;                // at 0x38
    PinStatus lastPins;            // at 0x4C
    f32 skillParams[5];            // at 0x60, see RPBowScoreCalc.cpp
    RPBowScoreFrame frames[4][11]; // at 0x74
    // total size: 0xD84
};

/**
 * @brief The aim and the throw of the current player
 * @details RPBowCtrl.cpp has the real layout, as RPBowAimState. The size counts
 * here, because the scene creates the object.
 */
class RPBowAim : public IRPSysHostIOSocket {
public:
    u8 _004[0x495];
    bool isCurveByPad; // at 0x499, debug setting
    u8 _49A[0x9E];
};

#include <Pack/RPSports/RPBowScene/RPBowSequenceChallenge.h>

/**
 * @brief The Spin Control game flow
 * @details The same as RPBowSequenceChallenge, but with its own vtable
 */
class RPBowSequenceGateChallenge : public RPBowSequenceChallenge {};

#include <Pack/RPSports/RPBowScene/RPBowLaneManager.h>
#include <Pack/RPSports/RPBowScene/RPBowNPCManager.h>

// The throws of one game. The pins grow by one row per throw.
struct RPBowStageFrame {
    int throwNum;         // at 0x0
    PinStatus throws[10]; // at 0x4
    int total;            // at 0xCC, pins, doubled for a strike
    int stage;            // at 0xD0
    u8 strikes[0xC];      // at 0xD4, whether each throw was a strike
};

/**
 * @brief Score state of Power Throws
 */
class RPBowStageScore : public IRPBowScore {
public:
    virtual int GetPlayerNum() { // at 0x8
        return playerNum;
    }
    virtual int GetCurrentPlayer() { // at 0xC
        return playerNo;
    }
    virtual BOOL IsStrike() { // at 0x10
        return isStrike;
    }
    virtual BOOL IsSpare() { // at 0x14
        return isSpare;
    }
    virtual int GetDownNum() { // at 0x18
        return downNum;
    }

    int playerNum;              // at 0x4, always 4
    int recordNo;               // at 0x8, goes up when the game ends
    RPBowStageFrame records[4]; // at 0xC, only the first is used
    PinStatus pins;             // at 0x38C, pins of the next throw
    PinStatus lastPins;         // at 0x3A0, pins that the last throw left
    PinStatus prevPins;         // at 0x3B4, same as pins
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
};

/**
 * @brief Base of the score state of Spin Control and Picking Up Spares
 * @details RPBowSequenceChallenge.cpp has the whole layout, as
 * RPBowChallengeScoreView. MATCH: the pins must be in a base class.
 */
class RPBowChallengeScoreBase : public IRPBowScore {
public:
    int playerNum;      // at 0x4, always 4
    int recordNo;       // at 0x8, goes up when the game ends
    u8 _0C[0xB0];       // at 0xC
    PinStatus pins;     // at 0xBC
    int stage;          // at 0xD0, stage in use
    bool isSpinControl; // at 0xD4
    int playerNo;       // at 0xD8
    f32 fitnessScore;   // at 0xDC, points for the fitness test
    int ballType;       // at 0xE0, ball model of the player
};

/**
 * @brief Score state of Spin Control and Picking Up Spares
 */
class RPBowChallengeScore : public RPBowChallengeScoreBase {
public:
    virtual int GetPlayerNum() { // at 0x8
        return playerNum;
    }
    virtual int GetCurrentPlayer() { // at 0xC
        return playerNo;
    }
    //! @brief Returns its argument. The purpose is unknown
    virtual int VF_0x1C(int arg) { // at 0x1C
        return arg;
    }
};

#include <Pack/RPSports/RPBowScene/RPBowCameraData.h>
#include <Pack/RPSports/RPBowScene/RPBowChallengeDataManager.h>
#include <Pack/RPSports/RPBowScene/RPBowDebugRecord.h>
#include <Pack/RPSports/RPBowScene/RPBowLane.h>
#include <Pack/RPSports/RPBowScene/RPBowLaneChallenge.h>
#include <Pack/RPSports/RPBowScene/RPBowLaneNagitaoshi.h>
#include <Pack/RPSports/RPBowScene/RPBowLayoutManager.h>
#include <Pack/RPSports/RPBowScene/RPBowPlayer.h>
#include <Pack/RPSports/RPBowScene/RPBowResourceManager.h>
#include <Pack/RPSports/RPBowScene/RPBowSequenceCommon.h>
#include <Pack/RPSports/RPBowScene/RPBowSequenceEditor.h>
#include <Pack/RPSports/RPBowScene/RPBowSequenceNagitaoshi.h>
#include <Pack/RPSports/RPBowScene/RPBowSequenceStandard.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsFxSetter.h>
#include <Pack/RPAudio.h>
#include <Pack/RPUtility.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsRenderUtility.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsStaticMem.h>
#include <egg/core/eggController.h>
#include <egg/core/eggDisposer.h>
#include <RPSports/RPSportsCommon/RPSportsPlayer.h>
#include <RPSports/RPSportsCommon/RPSportsPlayerMgr.h>
#include <cstdio>

/**
 * @brief The 3D sound range and the audio effects of the bowling alley
 */
class RPBowFxSetter : public RPSportsFxSetter {
public:
    virtual ~RPBowFxSetter() {}
    virtual void Apply(int type);
};

// NOTE: No official symbols exist for this unit. Names are guesses.

/**
 * @brief Host I/O of the Excel data (unit RPUtlExcelDataHostIO)
 * @details TODO: split RPUtlLytAnmSocket.h. It merges this class of 4 bytes
 * with the layout animation of RPUtlLayoutSimpleAnm.
 */
class RPUtlLytAnmSocket : public IRPSysHostIOSocket {
public:
    RPUtlLytAnmSocket(s32 arg0, u32 arg1, u32 arg2);
    virtual ~RPUtlLytAnmSocket(); // at 0x8
    virtual BOOL VF_0x14();       // at 0x14

    void Register(s32 arg0, const char* pName, void* pValue, s32 arg3);
};

// The owner of the swing analyzer (no members)
struct RPBowSwingOwner {};

// The obstacle manager with the flag that asks for a rebuild of the lane
struct RPBowObstacleMgr : public RPBowChallengeDataManager {
    bool needsReset; // at 0x14
};

// Debug setting: any pins count as a split
extern u8 gBowIsAllSplit;
u8 gBowIsAllSplit;

class RPSysMessage;

// Views of the renderer
enum EView {
    EView_Capture = 0, // Score frames, for a texture
    EView_3D = 1,
    EView_Layout = 2,
    EView_Front = 3, // Layout parts in front of the rest
    EView_Debug = 4,
    EView_Strike = 27 // Strike layout
};

void RPBowKColManagerInit(LaneBvhData* pBvhData, void* pArg1, void* pArg2);

extern "C" {
void RPUtlDrawText(f32 x, f32 y, const char* pText, u32 color, BOOL centerH,
                   f32 scale);
void RPBowObjManagerLoadResource(RPBowObjManager* pMgr);
void RPBowObjManagerCreate(RPBowObjManager* pMgr, RPBowScene* pScene,
                           bool isNormal, int playerNum);
void RPBowAccAnalyzerReset(RPBowAccAnalyzer* pAnalyzer);
void RPBowAccAnalyzerInit(RPBowAccAnalyzer* pAnalyzer, RPBowSwingOwner* pOwner);
void* RPBowResourceManagerGetFile(RPBowResourceManager* pMgr,
                                  const char* pName);
void RPBowResourceManagerLoad(RPBowResourceManager* pMgr);
void RPBowCtrlInit(RPBowAim* pMgr);
void RPBowLaneResetBuffer();
void RPBowScoreCalcInit(RPBowGameScore* pScore);
void RPBowSequenceStandardInit(IRPBowSequence* pSeq, RPSportsBaseScene* pScene,
                               RPBowSequenceControllers* pControllers,
                               RPBowObjManager* pObjMgr, RPBowSequenceUi* pUi,
                               RPBowPlayer* pPlayer, RPBowCamera* pCamera,
                               RPBowGameScore* pScore, RPBowAim* pAim,
                               RPBowLaneManager* pLanes,
                               RPBowAccAnalyzer* pSwing,
                               RPBowNPCManager* pNpcs);
void RPBowDirectorReset(RPBowSequenceUi* pUi);
void RPBowDirectorSetMessage(RPBowSequenceUi* pUi, RPSysMessage* pMessage);
void fn_8033082C();
void RPBowSequenceNagitaoshiInit(IRPBowSequence* pSeq,
                                 RPSportsBaseScene* pScene,
                                 RPBowSequenceControllers* pControllers,
                                 RPBowObjManager* pObjMgr, RPBowSequenceUi* pUi,
                                 RPBowPlayer* pPlayer, RPBowCamera* pCamera,
                                 RPBowStageScore* pScore, RPBowAim* pAim,
                                 RPBowLaneNagitaoshi* pLane,
                                 RPBowAccAnalyzer* pSwing);
void RPBowLaneNagitaoshiInit(RPBowLaneNagitaoshi* pLane,
                             RPBowPinsetter* pPinSetter);
int RPBowChallengeDataManagerGetFileSize(RPBowObstacleMgr* pMgr);
void RPBowChallengeDataManagerSetFile(RPBowObstacleMgr* pMgr, void* pFile);
void RPBowLaneChallengeInit(RPBowLaneChallenge* pLane,
                            RPBowPinsetter* pPinSetter);
void RPBowSequenceChallengeInit(IRPBowSequence* pSeq, RPSportsBaseScene* pScene,
                                RPBowSequenceControllers* pControllers,
                                RPBowObjManager* pObjMgr, RPBowSequenceUi* pUi,
                                RPBowPlayer* pPlayer, RPBowCamera* pCamera,
                                RPBowChallengeScore* pScore, RPBowAim* pAim,
                                RPBowLaneChallenge* pLane,
                                RPBowAccAnalyzer* pSwing,
                                RPBowObstacleMgr* pObstacleMgr, bool special);
void RPBowRemoteUpdateChannel(RPBowSequenceControllers* pControllers);
void RPBowRemoteInit(RPBowSequenceControllers* pControllers);
void RPBowIdleAnmInit();
void RPBowLayoutManagerUserDraw(RPBowLayoutManager* pSet, u32 view, int pass);
void RPBowLayoutManagerCalc(RPBowLayoutManager* pSet);
void RPBowLayoutManagerReset(RPBowLayoutManager* pSet);
void RPBowLayoutManagerLoadResource(RPBowLayoutManager* pSet,
                                    void* pLocalArchive, void* pStaticArchive,
                                    void* pMessage);
void RPBowLayoutManagerCreate(RPBowLayoutManager* pSet, u8 mainView,
                              u8 debugView, RPGrpScreen* pScreen,
                              u8 captureView, u8 strikeView, u8 frontView);
}

RPBowBallSnapshot::RPBowBallSnapshot() {
    // FLT_EPSILON
    values[4] = 1.1920929e-7f;
    values[5] = 1.1920929e-7f;
    values[6] = 0.0f;
    values[7] = 0.0f;
}

RPBowBallSnapshot::~RPBowBallSnapshot() {}

RPBowThrowSnapshot::RPBowThrowSnapshot() {}

RPBowThrowSnapshot::~RPBowThrowSnapshot() {}

/**
 * @brief Sets the reverb that fits the output mode
 */
static inline void
SetReverb(RPSndAudioMgr* pMgr, nw4r::snd::AuxBus bus,
          const nw4r::snd::FxReverbHi::ReverbHiParam* pParam) {
    if (nw4r::snd::detail::AxManager::GetInstance().GetOutputMode() ==
        nw4r::snd::OUTPUT_MODE_DPL2) {
        pMgr->setFxReverbHiDpl2(
            bus,
            reinterpret_cast<
                const nw4r::snd::FxReverbHiDpl2::ReverbHiDpl2Param*>(pParam));
    } else {
        pMgr->setFxReverbHi(bus, pParam);
    }
}

/**
 * @brief Sets the 3D sound range, the reverb and the chorus
 *
 * @param type Number of the setting. Only 0 exists
 */
void RPBowFxSetter::Apply(int type) {
    switch (type) {
    case 0: {
        RPSndAudioMgr::TAudioSound3DMgrArg param;
        param.maxPrioReduction = 32;
        param.interiorSize = 600.0f;
        param.maxVolumeDistance = 0.0f;
        param.unitDistance = 50.0f;
        mpAudioMgr->setParam3D(&param);

        SetReverb(mpAudioMgr, nw4r::snd::AUX_A,
                  EGG::AudioFxMgr::getDefaultFxReverbHi());

        EGG::AudioFxMgr& rFxMgr = *mpAudioMgr;
        rFxMgr.setFxChorus(nw4r::snd::AUX_B,
                           EGG::AudioFxMgr::getDefaultFxChorus());
        break;
    }
    }
}

/**
 * @brief Creates the screens, the views and every part of the scene
 */
void RPBowScene::OnConfigure() {
    // Training or the fitness test
    bool isTraining = false;
    if (RPSportsStaticMem::instance() != NULL &&
        (RPSportsStaticMem::instance()->GetMode() == 0 ||
         RPSportsStaticMem::instance()->GetMode() == 1)) {
        isTraining = true;
    }

    RPBowResourceManager::CreateInstance();

    // Screens and camera
    RPGrpScreen* pScreen3D = new RPGrpScreen();
    RPGrpScreen* pScreenDebug = new RPGrpScreen();
    RPGrpScreen* pScreenCC = new RPGrpScreen();
    RPGrpScreen* pScreenHalf = new RPGrpScreen(
        0.0f, 0.0f, RPGrpScreen::GetSizeXMax(),
        static_cast<u16>(RPGrpScreen::GetSizeYMax() / 2));
    pScreenCC->SetCanvasMode(RPGrpScreen::CANVAS_CC);
    pScreenHalf->SetCanvasMode(RPGrpScreen::CANVAS_CC);

    mpCameraData = new RPBowCameraData();
    mpCameraData->setupCameraNodes();

    mpCamera = new RPBowCamera();
    mpCamera->initCameraTransformConstants(
        reinterpret_cast<CameraProjection*>(pScreen3D), mpCameraData);

    // Layouts, model scenes and views
    RPGrpModelResManager::GetCurrent()->CreateResourceList(0x400);

    RPGrpModelManager* pModelMgr = RPGrpModelManager::GetCurrent();
    RPBowLayoutManager::CreateInstance();
    RPBowLayoutManagerCreate(gBowLayoutManager, EView_Layout, EView_Debug,
                             pScreenHalf, EView_Capture, EView_Strike,
                             EView_Front);

    pModelMgr->CreateModelScene(
        0, RPGrpDrawPathManager::EFlag_DrawPathLightMap |
               RPGrpDrawPathManager::EFlag_DrawPathShadowTexture |
               RPGrpDrawPathManager::EFlag_DrawPathXluSnap, 1);
    pModelMgr->CreateModelScene(1, 0, 1);

    getRenderer()->CreateView2D(EView_Capture, pScreenHalf);
    getRenderer()->CreateView3D(EView_3D, mpCamera, pScreen3D);
    getRenderer()->CreateView2D(EView_Layout, pScreenCC);
    getRenderer()->CreateView2D(EView_Front, pScreenCC);
    getRenderer()->CreateView2D(EView_Debug, pScreenDebug);
    getRenderer()->CreateView2D(EView_Strike, pScreenCC);
    getRenderer()->Configure();

    getRenderer()->GetView(EView_3D)->SetDrawScene(0);
    getRenderer()->GetView(EView_Layout)->SetDrawScene(1);
    mUnkD8 = false;

    // Swing, objects, requests to the layouts, aim and scores
    mpSwingOwner = new RPBowSwingOwner();
    mpAccAnalyzer = new RPBowAccAnalyzer();
    RPBowAccAnalyzerInit(mpAccAnalyzer, mpSwingOwner);

    int playerNum = 1;
    if (RPSportsPlayerMgr::GetInstance() != NULL) {
        playerNum = RPSportsPlayerMgr::GetInstance()->GetPlayerNum();
        if (playerNum < 1) {
            playerNum = 1;
        }
    }

    mpObjManager = new RPBowObjManager();
    RPBowObjManagerCreate(mpObjManager, this, !isTraining, playerNum);

    mpUi = static_cast<RPBowSequenceUi*>(operator new(0x84));
    fn_8033082C();

    mpAim = new RPBowAim();
    RPBowCtrlInit(mpAim);

    mpGameScore = new RPBowGameScore();
    mpStageScore = new RPBowStageScore();
    mpChallengeScore = new RPBowChallengeScore();
    mpTrialScore = new RPBowChallengeScore();
    RPBowScoreCalcInit(mpGameScore);

    mUnkD9 = false;
    RP_DEBUG_STUB_4::CreateInstance();
    RP_DEBUG_STUB_4::GetInstance()->Init(pScreenDebug);

    // Lanes: seven for the normal game. In a training scene, one for Power
    // Throws and one for the other two games
    mpLaneManager = NULL;
    mpLaneNagitaoshi = NULL;
    mpLaneChallenge = NULL;
    RPBowLaneResetBuffer();

    if (!isTraining) {
        mpLaneManager = new RPBowLaneManager();
        mpLaneManager->createLanes(mpObjManager);
    } else {
        mpLaneNagitaoshi = new RPBowLaneNagitaoshi();
        RPBowLaneNagitaoshiInit(mpLaneNagitaoshi,
                                mpObjManager->entities.setters[0]);

        mpLaneChallenge = new RPBowLaneChallenge();
        RPBowLaneChallengeInit(mpLaneChallenge,
                               mpObjManager->entities.setters[0]);
    }

    mpNpcManager = new RPBowNPCManager();
    mpNpcManager->initialize();

    // Game flows and their stages
    for (int i = 0; i < 2; i++) {
        mpObstacleMgrs[i] = new RPBowObstacleMgr();
    }

    mpSequences[ESequence_Standard] = new RPBowSequenceStandard();
    mpSequences[ESequence_Nagitaoshi] = new RPBowSequenceNagitaoshi();
    mpSequences[ESequence_Challenge] = new RPBowSequenceGateChallenge();
    mpSequences[ESequence_Trial] = new RPBowSequenceChallenge();
    mpSequences[ESequence_Editor] = new RPBowSequenceEditor();

    // Settings of the debug menu
    mIsRightHand[0] = true;
    mIsRightHand[1] = false;
    mIsRightHand[2] = true;
    mIsRightHand[3] = false;
    mPlayerNum = 1;
    mIsDebugStop = false;
    mIsAllStrike = false;
    mIsCurveByPad = true;
    mIsTraining = true;
    mStage = -1;
    mLastStage = -1;
    mUpdateNum = 1;
    mIsAllSplit = false;

    // Controllers and sound
    mpControllers = new RPBowSequenceControllers();
    RPBowRemoteInit(mpControllers);

    RPSndAudioMgr::GetInstance()->configureMiniGame(2);

    mpFxSetter = new RPBowFxSetter();
    mpFxSetter->Apply(0);
}

// Gives access to the texture manager of the light map draw path
struct RPBowLightMapView {
    u8 _00[0xC];
    EGG::LightTextureManager* pTextureMgr; // at 0xC
};

/**
 * @brief Loads the archives and hands the files to the scene parts
 */
void RPBowScene::OnLoadResource() {
    RPBowResourceManagerLoad(RPBowResourceManager::sInstance);

    RPGrpModelManager* pModelMgr = RPGrpModelManager::GetCurrent();
    RPSysKokeshiManager::CreateLightTexture(0);

    // Light maps
    void* pLightMap = RPBowResourceManagerGetFile(
        RPBowResourceManager::sInstance, "Environment/scene_Lm.plmap");
    reinterpret_cast<RPBowLightMapView*>(
        pModelMgr->GetDrawPathManager(0)->GetDrawPathLightMap())
        ->pTextureMgr->SetBinary(pLightMap);

    // Stages of Spin Control and Picking Up Spares
    RPBowChallengeDataManagerSetFile(
        mpObstacleMgrs[0],
        RPBowResourceManagerGetFile(RPBowResourceManager::sInstance,
                                    "GateChallengeData.bin"));
    RPBowChallengeDataManagerSetFile(
        mpObstacleMgrs[1],
        RPBowResourceManagerGetFile(RPBowResourceManager::sInstance,
                                    "TrialData.bin"));

    // Host I/O of the tuning values and the stages
    mpHostIO = new RPUtlLytAnmSocket(3, 0x1090, 0x4000);
    mpHostIO->Register(0, "BowExcelGlobal.bin",
                       RPBowResourceManager::sInstance->pGlobalFile, 0x2BE4);
    void* pGate = mpObstacleMgrs[0]->pFile;
    mpHostIO->Register(1, "GateChallengeData.bin", pGate,
                       RPBowChallengeDataManagerGetFileSize(mpObstacleMgrs[0]));
    void* pTrial = mpObstacleMgrs[1]->pFile;
    mpHostIO->Register(2, "TrialData.bin", pTrial,
                       RPBowChallengeDataManagerGetFileSize(mpObstacleMgrs[1]));
    // Effects, models, lights and sounds
    void* pEffect = RPBowResourceManagerGetFile(RPBowResourceManager::sInstance,
                                                "effect/sports_bowling.breff");
    void* pTexture = RPBowResourceManagerGetFile(
        RPBowResourceManager::sInstance, "effect/sports_bowling.breft");
    getEffectCreator()->setEffectResource(pEffect, pTexture);

    RPBowObjManagerLoadResource(mpObjManager);

    pModelMgr->GetLightManager(0)->SetBinary(RPBowResourceManagerGetFile(
        RPBowResourceManager::sInstance, "Environment/scene_Light.plight"));

    RPSndAudioMgr::GetInstance()->attachArchive("rp_Bow_sound.brsar", false);
    RPSndAudioMgr::GetInstance()->loadGroup(0u);

    // Collision of the lanes
    void* pFieldCol = RPBowResourceManagerGetFile(
        RPBowResourceManager::sInstance, "bwg_field_col.kcl");
    void* pField91Col = RPBowResourceManagerGetFile(
        RPBowResourceManager::sInstance, "bwg_field_91_col.kcl");
    if (mpLaneManager != NULL) {
        mpLaneManager->loadCollision(pFieldCol, pField91Col);
    }
    if (mpLaneNagitaoshi != NULL) {
        RPBowKColManagerInit(mpLaneNagitaoshi->pLaneBvhData, pFieldCol,
                             pField91Col);
    }
    if (mpLaneChallenge != NULL) {
        RPBowKColManagerInit(mpLaneChallenge->pLaneBvhData, pFieldCol,
                             pField91Col);
    }

    // Give each game flow the parts that it uses
    RPBowSequenceStandardInit(
        mpSequences[ESequence_Standard], this, mpControllers, mpObjManager,
        mpUi, mpObjManager->entities.pPlayer, mpCamera, mpGameScore, mpAim,
        mpLaneManager, mpAccAnalyzer, mpNpcManager);
    RPBowSequenceNagitaoshiInit(
        mpSequences[ESequence_Nagitaoshi], this, mpControllers, mpObjManager,
        mpUi, mpObjManager->entities.pPlayer, mpCamera, mpStageScore, mpAim,
        mpLaneNagitaoshi, mpAccAnalyzer);
    RPBowSequenceChallengeInit(
        mpSequences[ESequence_Challenge], this, mpControllers, mpObjManager,
        mpUi, mpObjManager->entities.pPlayer, mpCamera, mpChallengeScore, mpAim,
        mpLaneChallenge, mpAccAnalyzer, mpObstacleMgrs[0], true);
    RPBowSequenceChallengeInit(
        mpSequences[ESequence_Trial], this, mpControllers, mpObjManager, mpUi,
        mpObjManager->entities.pPlayer, mpCamera, mpTrialScore, mpAim,
        mpLaneChallenge, mpAccAnalyzer, mpObstacleMgrs[1], false);
    static_cast<RPBowSequenceEditor*>(mpSequences[ESequence_Editor])
        ->Init(mpObjManager, mpCameraData, mpCamera, mpCamera->projection,
               mpObjManager->entities.pPlayer, mpLaneNagitaoshi);

    RPBowIdleAnmInit();

    // Messages and layouts
    void* pMessage =
        RPSysResourceManager::GetMessageResource("sports_message.bmg");
    mpBowMessage = new RPSysMessage(pMessage);
    RPBowLayoutManagerLoadResource(
        gBowLayoutManager, RPBowResourceManager::sInstance->pLocalArc,
        RPSysResourceManager::GetInstance()->GetStaticLocalArchive(),
        mpBowMessage);
    RPBowDirectorSetMessage(mpUi, mpBowMessage);
}

/**
 * @brief Destroys the host I/O object and the singletons of the scene
 */
void RPBowScene::OnExit() {
    delete mpHostIO;
    RPBowResourceManager::DestroyInstance();
    RP_DEBUG_STUB_4::DestroyInstance();
    RPBowLayoutManager::DestroyInstance();
    RPSndAudioMgr::GetInstance()->changeScene();
}

/**
 * @brief Resets the scene and starts the game that the menus have chosen
 */
void RPBowScene::OnReset() {
    ResetParts();
    mpSequence = NULL;
    mUnkE8 = 3.4f;
    mMenuIndex = 0;

    if (RPSportsPlayerMgr::GetInstance() != NULL) {
        mPlayerNum = RPSportsPlayerMgr::GetInstance()->GetPlayerNum();
        if (mPlayerNum < 1) {
            mPlayerNum = 1;
        }
    }

    for (int i = 0; i < 4; i++) {
        RPSportsPlayer* pPlayer =
            RPSportsPlayerMgr::GetInstance()->GetPlayer(i);
        if (pPlayer != NULL) {
            mIsRightHand[i] = !pPlayer->GetHandPrimary();
        }
    }

    if (RPSportsStaticMem::instance() != NULL) {
        if (RPSportsStaticMem::instance()->GetMode() == 0 ||
            RPSportsStaticMem::instance()->GetMode() == 1) {
            mPlayerNum = 1;
            // MATCH: the first store of mIsTraining does nothing
            s32 mode = RPSportsStaticMem::instance()->GetMode();
            if (mode == 0) {
                mIsTraining = mode;
                mIsTraining = true;
            } else {
                mIsTraining = false;
            }

            // Event of the training
            switch (RPSportsStaticMem::instance()->mGame) {
            case 0:
                ChangeSequence(ESequence_Trial);
                break;
            case 1:
                ChangeSequence(ESequence_Nagitaoshi);
                break;
            case 2:
                ChangeSequence(ESequence_Challenge);
                break;
            }
        } else {
            ChangeSequence(ESequence_Standard);
        }
    }
}

/**
 * @brief Resets the scene parts for a new game
 */
void RPBowScene::ResetParts() {
    RPBowAccAnalyzerReset(mpAccAnalyzer);
    mpCamera->resetCameraTransform();
    mpObjManager->resetAllEntities();
    RPBowDirectorReset(mpUi);

    if (mpLaneNagitaoshi != NULL) {
        RPBowLane* pLane = mpLaneNagitaoshi;
        PinStatus status;

        pLane->SetPins(&status);
        mpLaneNagitaoshi->ResetPinSetter(0);
        mpLaneNagitaoshi->Reset();
    }

    if (mpLaneChallenge != NULL) {
        RPBowLane* pLane = mpLaneChallenge;
        PinStatus status;

        pLane->SetPins(&status);
        mpLaneChallenge->ResetPinSetter(0);
        mpLaneChallenge->Reset();
    }

    if (mpLaneManager != NULL) {
        mpLaneManager->resetLanePinsAndAnimations();
        mpLaneManager->resetLanes();
    }

    mpCameraData->resetCameraController();
    RPBowLayoutManagerReset(gBowLayoutManager);
}

/**
 * @brief Ends the current game flow and starts another with the settings of the
 * scene
 *
 * @param sequence New game flow (ESequence)
 */
void RPBowScene::ChangeSequence(s32 sequence) {
    mSequence = sequence;

    if (mpSequence != NULL) {
        mpSequence->EndGame();
        ResetParts();
        mpSequence = NULL;
    }

    if (sequence == ESequence_Standard) {
        mpSequence = mpSequences[ESequence_Standard];
        mpSequence->StartGame(mPlayerNum, mIsDebugStop,
                              reinterpret_cast<u8*>(mIsRightHand), mIsAllStrike,
                              mStage, mLastStage, mIsTraining);
    }

    if (sequence == ESequence_Nagitaoshi) {
        mpSequence = mpSequences[ESequence_Nagitaoshi];
        mpSequence->StartGame(mPlayerNum, mIsDebugStop,
                              reinterpret_cast<u8*>(mIsRightHand), mIsAllStrike,
                              mStage, mLastStage, mIsTraining);
    }

    if (sequence == ESequence_Challenge) {
        mpSequence = mpSequences[ESequence_Challenge];
        mpSequence->StartGame(mPlayerNum, mIsDebugStop,
                              reinterpret_cast<u8*>(mIsRightHand), mIsAllStrike,
                              mStage, mLastStage, mIsTraining);
    }

    if (sequence == ESequence_Trial) {
        mpSequence = mpSequences[ESequence_Trial];
        mpSequence->StartGame(mPlayerNum, mIsDebugStop,
                              reinterpret_cast<u8*>(mIsRightHand), mIsAllStrike,
                              mStage, mLastStage, mIsTraining);
    }

    if (sequence == ESequence_Editor) {
        mpSequence = mpSequences[ESequence_Editor];
        mpSequence->StartGame(mPlayerNum, mIsDebugStop,
                              reinterpret_cast<u8*>(mIsRightHand), mIsAllStrike,
                              mStage, mLastStage, mIsTraining);
    }

    gBowIsAllSplit = mIsAllSplit;
}

static inline bool* GetHand(bool* pHands, int menuIndex) {
    return &pHands[menuIndex - RPBowScene::EMenu_Hand0];
}

static inline bool IsTrigger(u32 button) {
    return EGG::CoreControllerMgr::instance()->getNthController(0)->downTrigger(
        button);
}

/**
 * @brief Runs the debug menu and the current game flow
 */
void RPBowScene::OnCalculate() {
    RPBowRemoteUpdateChannel(mpControllers);

    switch (mSequence) {
    case ESequence_None: {
        if (IsTrigger(EGG::cCORE_BUTTON_UP)) {
            mMenuIndex--;
        }
        if (IsTrigger(EGG::cCORE_BUTTON_DOWN)) {
            mMenuIndex++;
        }
        if (mMenuIndex < 0) {
            mMenuIndex = EMenu_AllSplit;
        }
        if (mMenuIndex > EMenu_AllSplit) {
            mMenuIndex = 0;
        }

        if (mMenuIndex < ESequence_Max && IsTrigger(EGG::cCORE_BUTTON_A)) {
            ChangeSequence(mMenuIndex);
        }

        if (mMenuIndex >= EMenu_Hand0 && mMenuIndex <= EMenu_Hand3 &&
            (IsTrigger(EGG::cCORE_BUTTON_A) ||
             IsTrigger(EGG::cCORE_BUTTON_LEFT) ||
             IsTrigger(EGG::cCORE_BUTTON_RIGHT))) {
            bool* pHand = GetHand(mIsRightHand, mMenuIndex);
            *pHand = !*pHand;
        }

        if (mMenuIndex == EMenu_DebugStop &&
            (IsTrigger(EGG::cCORE_BUTTON_A) ||
             IsTrigger(EGG::cCORE_BUTTON_LEFT) ||
             IsTrigger(EGG::cCORE_BUTTON_RIGHT))) {
            mIsDebugStop = !mIsDebugStop;
        }

        if (mMenuIndex == EMenu_AllStrike &&
            (IsTrigger(EGG::cCORE_BUTTON_A) ||
             IsTrigger(EGG::cCORE_BUTTON_LEFT) ||
             IsTrigger(EGG::cCORE_BUTTON_RIGHT))) {
            mIsAllStrike = !mIsAllStrike;
        }

        if (mMenuIndex == EMenu_CurveByPad &&
            (IsTrigger(EGG::cCORE_BUTTON_A) ||
             IsTrigger(EGG::cCORE_BUTTON_LEFT) ||
             IsTrigger(EGG::cCORE_BUTTON_RIGHT))) {
            mIsCurveByPad = !mIsCurveByPad;
        }

        if (mMenuIndex == EMenu_PlayerNum) {
            if (IsTrigger(EGG::cCORE_BUTTON_A) ||
                IsTrigger(EGG::cCORE_BUTTON_RIGHT)) {
                mPlayerNum++;
                if (mPlayerNum > 4) {
                    mPlayerNum = 1;
                }
            }
            if (IsTrigger(EGG::cCORE_BUTTON_LEFT)) {
                mPlayerNum--;
                if (mPlayerNum < 1) {
                    mPlayerNum = 4;
                }
            }
        }

        if (mMenuIndex == EMenu_Stage) {
            if (IsTrigger(EGG::cCORE_BUTTON_A) ||
                IsTrigger(EGG::cCORE_BUTTON_RIGHT)) {
                mStage++;
                if (mStage > 19) {
                    mStage = -1;
                }
            }
            if (IsTrigger(EGG::cCORE_BUTTON_LEFT)) {
                mStage--;
                if (mStage < -1) {
                    mStage = 19;
                }
            }
        }

        if (mMenuIndex == EMenu_LastStage) {
            if (IsTrigger(EGG::cCORE_BUTTON_A) ||
                IsTrigger(EGG::cCORE_BUTTON_RIGHT)) {
                mLastStage++;
                if (mLastStage > 29) {
                    mLastStage = -1;
                }
            }
            if (IsTrigger(EGG::cCORE_BUTTON_LEFT)) {
                mLastStage--;
                //! @bug This tests mStage, which is never below -1 here. So
                //! mLastStage does not go back to 19, but keeps falling. No
                //! known code opens the debug menu.
                if (mStage < -1) {
                    mLastStage = 19;
                }
            }
        }

        if (mMenuIndex == EMenu_Training &&
            (IsTrigger(EGG::cCORE_BUTTON_A) ||
             IsTrigger(EGG::cCORE_BUTTON_LEFT) ||
             IsTrigger(EGG::cCORE_BUTTON_RIGHT))) {
            mIsTraining = !mIsTraining;
        }

        if (mMenuIndex == EMenu_AllSplit &&
            (IsTrigger(EGG::cCORE_BUTTON_A) ||
             IsTrigger(EGG::cCORE_BUTTON_LEFT) ||
             IsTrigger(EGG::cCORE_BUTTON_RIGHT))) {
            mIsAllSplit = !mIsAllSplit;
        }
        break;
    }
    }

    if (mpSequence != NULL) {
        for (int i = 0; i < mUpdateNum; i++) {
            mpSequence->Update();
        }
    }

    mpAim->isCurveByPad = mIsCurveByPad;
    EGG::CoreControllerMgr::instance()->getNthController(3);
    RPSndAudioMgr::GetInstance()->updateListenerMatrix(
        0, mpCamera->GetViewMtx());
    RPBowLayoutManagerCalc(gBowLayoutManager);
}

// MATCH: the view goes through a u8
static inline void DrawLayouts(RPBowLayoutManager* pSet, u8 view, s32 pass) {
    RPBowLayoutManagerUserDraw(pSet, view, pass);
}

/**
 * @brief Draws the layouts, the debug menu and the debug output
 */
void RPBowScene::OnUserDraw() {
    RPBowLayoutManager* pLayoutMgr = gBowLayoutManager;
    DrawLayouts(pLayoutMgr, RPSportsRenderUtility::GetCurrentViewID(),
                RPSportsRenderUtility::GetDrawPass());

    if (RPSportsRenderUtility::GetDrawPass() ==
            RPGrpRenderer::RENDERPASS_DRAWBEFORE &&
        RPSportsRenderUtility::GetCurrentViewID() == EView_Debug) {
    }

    if (mSequence == ESequence_None) {
        // Debug menu, in the order of ESequence and EMenu
        const char* names[EMenu_Max] = {
            "試合",                       // Game
            "ナギタオシ",                 // Mowing down (Power Throws)
            "ゲートチャレンジ",           // Gate challenge (Spin Control)
            "トライアル",                 // Trial (Picking Up Spares)
            "デモカメラエディター",       // Demo camera editor
            "ステージ",                   // Stage
            "モード",                     // Mode
            "プレーヤー数",               // Number of players
            "デバッグモード",             // Debug mode
            "強制ステージクリア",         // Forced stage clear
            "チャレンジの最終面",         // Last stage of the challenge
            "パッドによるカーブ方向判定", // Curve direction by the pad
            "利き手１Ｐ",                 // Main hand of player 1
            "利き手２Ｐ",                 // Main hand of player 2
            "利き手３Ｐ",                 // Main hand of player 3
            "利き手４Ｐ",                 // Main hand of player 4
            "絶対スプリット",             // Always a split
        };

        if (RPSportsRenderUtility::GetCurrentViewID() == EView_Debug &&
            RPSportsRenderUtility::GetDrawPass() ==
                RPGrpRenderer::RENDERPASS_DRAW) {
            int y = 100;
            for (int i = 0; i < EMenu_Max; i++) {
                // Name, or dashes if the scene has no lane for the game
                if ((i == 0 && mpLaneManager == NULL) ||
                    (i == 1 && mpLaneNagitaoshi == NULL) ||
                    (i == 2 && mpLaneChallenge == NULL) ||
                    (i == 3 && mpLaneChallenge == NULL)) {
                    RPUtlDrawText(100.0f, y, "-----------", 0xFFFFFFFF, 0,
                                  1.0f);
                } else {
                    RPUtlDrawText(100.0f, y, names[i], 0xFFFFFFFF, 0, 1.0f);
                }

                if (i == mMenuIndex) {
                    RPUtlDrawText(75.0f, y, "*", 0xFFFFFFFF, 0, 1.0f);
                }

                // Value: right or left hand
                if (i >= EMenu_Hand0 && i <= EMenu_Hand3) {
                    if (mIsRightHand[i - EMenu_Hand0]) {
                        RPUtlDrawText(300.0f, y, "右", 0xFFFFFFFF, 0, 1.0f);
                    } else {
                        RPUtlDrawText(300.0f, y, "左", 0xFFFFFFFF, 0, 1.0f);
                    }
                }

                // From stage 1 in order, or one stage
                if (i == EMenu_Stage) {
                    if (mStage == -1) {
                        RPUtlDrawText(300.0f, y, "１面から順に", 0xFFFFFFFF, 0,
                                      1.0f);
                    } else {
                        char text[32];
                        std::sprintf(text, "%d面", mStage + 1);
                        RPUtlDrawText(300.0f, y, text, 0xFFFFFFFF, 0, 1.0f);
                    }
                }

                // Default, or one stage (to debug the end of the game)
                if (i == EMenu_LastStage) {
                    if (mLastStage == -1) {
                        RPUtlDrawText(
                            300.0f, y,
                            "デフォルト（クリアシーケンスのデバッグ用）",
                            0xFFFFFFFF, 0, 1.0f);
                    } else {
                        char text[32];
                        std::sprintf(text,
                                     "%d面（クリアシーケンスのデバッグ用）",
                                     mLastStage + 1);
                        RPUtlDrawText(300.0f, y, text, 0xFFFFFFFF, 0, 1.0f);
                    }
                }

                // On or off
                if (i == EMenu_DebugStop) {
                    if (mIsDebugStop) {
                        RPUtlDrawText(300.0f, y, "有効", 0xFFFFFFFF, 0, 1.0f);
                    } else {
                        RPUtlDrawText(300.0f, y, "無効", 0xFFFFFFFF, 0, 1.0f);
                    }
                }

                if (i == EMenu_AllStrike) {
                    if (mIsAllStrike) {
                        RPUtlDrawText(300.0f, y, "絶対クリア／絶対ストライク",
                                      0xFFFFFFFF, 0, 1.0f);
                    } else {
                        RPUtlDrawText(300.0f, y, "無効", 0xFFFFFFFF, 0, 1.0f);
                    }
                }

                if (i == EMenu_CurveByPad) {
                    if (mIsCurveByPad) {
                        RPUtlDrawText(350.0f, y, "有効", 0xFFFFFFFF, 0, 1.0f);
                    } else {
                        RPUtlDrawText(350.0f, y, "無効", 0xFFFFFFFF, 0, 1.0f);
                    }
                }

                // Number of players
                if (i == EMenu_PlayerNum) {
                    if (mPlayerNum == 1) {
                        RPUtlDrawText(300.0f, y, "１人", 0xFFFFFFFF, 0, 1.0f);
                    }
                    if (mPlayerNum == 2) {
                        RPUtlDrawText(300.0f, y, "２人", 0xFFFFFFFF, 0, 1.0f);
                    }
                    if (mPlayerNum == 3) {
                        RPUtlDrawText(300.0f, y, "３人", 0xFFFFFFFF, 0, 1.0f);
                    }
                    if (mPlayerNum == 4) {
                        RPUtlDrawText(300.0f, y, "４人", 0xFFFFFFFF, 0, 1.0f);
                    }
                }

                // Training or fitness test
                if (i == EMenu_Training) {
                    if (mIsTraining) {
                        RPUtlDrawText(300.0f, y, "トレーニング", 0xFFFFFFFF, 0,
                                      1.0f);
                    } else {
                        RPUtlDrawText(300.0f, y, "体力測定", 0xFFFFFFFF, 0,
                                      1.0f);
                    }
                }

                // On or off
                if (i == EMenu_AllSplit) {
                    if (mIsAllSplit) {
                        RPUtlDrawText(300.0f, y, "有効", 0xFFFFFFFF, 0, 1.0f);
                    } else {
                        RPUtlDrawText(300.0f, y, "無効", 0xFFFFFFFF, 0, 1.0f);
                    }
                }

                // Leave a gap between the game flows and the settings
                y += 20;
                if (i == ESequence_Editor) {
                    y += 10;
                }
            }
        }
    }

    // The drawing work of the game flow
    if (mpSequence != NULL) {
        s32 pass = RPSportsRenderUtility::GetDrawPass();
        u8 view = RPSportsRenderUtility::GetCurrentViewID();
        mpSequence->UserDraw(view, pass);
    }

    if (RPSportsRenderUtility::GetDrawPass() ==
            RPGrpRenderer::RENDERPASS_DRAW &&
        RPSportsRenderUtility::GetCurrentViewID() == EView_Debug) {
    }

    if (RPSportsRenderUtility::GetCurrentViewID() == EView_Debug &&
        RPSportsRenderUtility::GetDrawPass() ==
            RPGrpRenderer::RENDERPASS_DRAW) {
        if (mUnkD9) {
            RP_DEBUG_STUB_4::GetInstance()->Set(120, 30);
        }
        RP_DEBUG_STUB_4::GetInstance()->Update();
    }
}

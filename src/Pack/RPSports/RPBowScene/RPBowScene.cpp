#include <Pack/RPSports/RPBowScene/RPBowScene.h>

#include <Pack/RPSports/RPBowScene/IRPBowSequence.h>
#include <Pack/RPSports/RPBowScene/RPBowAccAnalyzer.h>
#include <Pack/RPSports/RPBowScene/RPBowCamera.h>
#include <Pack/RPSports/RPBowScene/RPBowCameraData.h>
#include <Pack/RPSports/RPBowScene/RPBowChallengeDataManager.h>
#include <Pack/RPSports/RPBowScene/RPBowDebugRecord.h>
#include <Pack/RPSports/RPBowScene/RPBowLane.h>
#include <Pack/RPSports/RPBowScene/RPBowLaneChallenge.h>
#include <Pack/RPSports/RPBowScene/RPBowLaneManager.h>
#include <Pack/RPSports/RPBowScene/RPBowLaneNagitaoshi.h>
#include <Pack/RPSports/RPBowScene/RPBowLayoutManager.h>
#include <Pack/RPSports/RPBowScene/RPBowNPCManager.h>
#include <Pack/RPSports/RPBowScene/RPBowObjManager.h>
#include <Pack/RPSports/RPBowScene/RPBowPinStatus.h>
#include <Pack/RPSports/RPBowScene/RPBowPlayer.h>
#include <Pack/RPSports/RPBowScene/RPBowResourceManager.h>
#include <Pack/RPSports/RPBowScene/RPBowSequenceChallenge.h>
#include <Pack/RPSports/RPBowScene/RPBowSequenceCommon.h>
#include <Pack/RPSports/RPBowScene/RPBowSequenceEditor.h>
#include <Pack/RPSports/RPBowScene/RPBowSequenceNagitaoshi.h>
#include <Pack/RPSports/RPBowScene/RPBowSequenceStandard.h>

#include <Pack/RPAudio.h>
#include <Pack/RPUtility.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsRenderUtility.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsStaticMem.h>
#include <egg/core/eggController.h>
#include <egg/core/eggDisposer.h>
#include <RPSports/RPSportsCommon/RPSportsPlayer.h>
#include <RPSports/RPSportsCommon/RPSportsPlayerMgr.h>

#include <cstdio>

// NOTE: No official symbols exist for this unit. It holds the bowling
// scene and many small virtual getters of its helper classes. Names are
// guesses.

/**
 * @brief Host I/O of the Excel data (unit RPUtlExcelDataHostIO)
 * @details TODO: RPUtlLytAnmSocket.h merges this 4-byte class with the layout
 * animation of RPUtlLayoutSimpleAnm. The scene allocates 4 bytes, so this unit
 * has its own declaration until the two are split.
 */
class RPUtlLytAnmSocket : public IRPSysHostIOSocket {
public:
    RPUtlLytAnmSocket(s32 arg0, u32 arg1, u32 arg2);
    virtual ~RPUtlLytAnmSocket(); // at 0x8
    virtual BOOL VF_0x14();       // at 0x14

    void Register(s32 arg0, const char* pName, void* pValue, s32 arg3);
};

/**
 * @brief Interface of the score states
 */
class IRPBowScore {
public:
    virtual int VF_0x8() = 0;  // at 0x8
    virtual int VF_0xC() = 0;  // at 0xC
    virtual BOOL VF_0x10() {   // at 0x10
        return 0;
    }
    virtual BOOL VF_0x14() {   // at 0x14
        return 0;
    }
    virtual int VF_0x18() {    // at 0x18
        return 0;
    }
};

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
    virtual ~RPBowGameScore() {}

    virtual int VF_0x8() { // at 0x8
        return playerNum;
    }
    virtual int VF_0xC() { // at 0xC
        return player;
    }
    virtual BOOL VF_0x10() { // at 0x10
        return isStrike;
    }
    virtual BOOL VF_0x14() { // at 0x14
        return isSpare;
    }
    virtual int VF_0x18() { // at 0x18
        return downNum;
    }

    int frame;                     // at 0x8
    int throwNum;                  // at 0xC
    int player;                    // at 0x10
    int field_0x14;                // at 0x14
    int lastFrame;                 // at 0x18
    u8 isStrike;                   // at 0x1C
    u8 isSpare;                    // at 0x1D
    int downNum;                   // at 0x20
    u8 isAllStrike;                // at 0x24
    u8 isPerfect;                  // at 0x25
    int field_0x28;                // at 0x28
    int field_0x2C;                // at 0x2C
    int strikeNum;                 // at 0x30
    int playerNum;                 // at 0x34
    PinStatus pins;                // at 0x38
    PinStatus lastPins;            // at 0x4C
    f32 skillParams[5];            // at 0x60
    RPBowScoreFrame frames[4][11]; // at 0x74
    // total size: 0xD84
};

// The throws of one player. The pins grow by one row per throw.
struct RPBowStageFrame {
    int throwNum;         // at 0x0
    PinStatus throws[10]; // at 0x4
    int total;            // at 0xCC
    int stage;            // at 0xD0
    u8 strikes[0xC];      // at 0xD4
};

/**
 * @brief Score state of Power Throws
 */
class RPBowStageScore : public IRPBowScore {
public:
    virtual int VF_0x8() { // at 0x8
        return field_0x4;
    }
    virtual int VF_0xC() { // at 0xC
        return player;
    }
    virtual BOOL VF_0x10() { // at 0x10
        return isStrike;
    }
    virtual BOOL VF_0x14() { // at 0x14
        return field_0x3D1;
    }
    virtual int VF_0x18() { // at 0x18
        return downNum;
    }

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
};

/**
 * @brief Base of the score state of Spin Control and Picking Up Spares
 * @details RPBowSequenceChallenge.cpp reads it as RPBowLaneStatusView. The
 * scene sets the vtable after the pins, which suggests this base class.
 */
class RPBowChallengeScoreBase : public IRPBowScore {
public:
    virtual int VF_0x8() { // at 0x8
        return kind;
    }
    virtual int VF_0xC() { // at 0xC
        return playerNo;
    }

    int kind;       // at 0x4
    int index;      // at 0x8
    u8 _0C[0xB0];   // at 0xC
    PinStatus pins; // at 0xBC
    int current;    // at 0xD0
    bool flagD4;    // at 0xD4
    int playerNo;   // at 0xD8
    f32 field_0xDC; // at 0xDC
    int direction;  // at 0xE0
};

/**
 * @brief Score state of Spin Control and Picking Up Spares
 */
class RPBowChallengeScore : public RPBowChallengeScoreBase {
public:
    virtual int VF_0x1C(int arg) { // at 0x1C
        return arg;
    }
};

/**
 * @brief The Spin Control game flow, with the gates (its own vtable has the
 * same functions as RPBowSequenceChallenge)
 */
class RPBowSequenceGateChallenge : public RPBowSequenceChallenge {};

// A sound effect setter shared by the sports scenes (its vtable,
// __vt__16RPSportsFxSetter, is in the Tennis split)
class RPSportsFxSetter : public EGG::Disposer {
public:
    RPSportsFxSetter() {
        pAudioMgr = RPSndAudioMgr::GetInstance();
        field_0x10 = -1;
    }
    virtual ~RPSportsFxSetter() {}
    virtual void Apply(int arg) = 0; // at 0xC

    int field_0x10;           // at 0x10
    RPSndAudioMgr* pAudioMgr; // at 0x14
};

// The bowling scene's sound effect setter
class RPBowFxSetter : public RPSportsFxSetter {
public:
    virtual ~RPBowFxSetter();
    virtual void Apply(int arg);
};

// The aim of the current player (scene offset 0xA0, 0x538 bytes; set up by
// fn_80323228). The name is a guess.
class RPBowSoundManager : public IRPSysHostIOSocket {
public:
    virtual ~RPBowSoundManager();

    u8 _004[0x495];
    bool isCurveByPad; // at 0x499
    u8 _49A[0x9E];
};

// The owner of the swing analyzer (no members)
struct RPBowSwingOwner {};

// The obstacle manager with the flag that asks for a rebuild of the lane
struct RPBowObstacleMgr : public RPBowChallengeDataManager {
    bool needsReset; // at 0x14
};

// Set while the all-split debug setting is on
extern u8 lbl_804BF998;
u8 lbl_804BF998;

struct RPBowLaneStatusView;
class RPSysMessage;

void fn_803295D0(LaneBvhData* pBvhData, void* pArg1, void* pArg2);

extern "C" {
void fn_801C38B8(const char* pText, u32 color, int center, f32 x, f32 y,
                 f32 scale);
void fn_80316C7C(RPBowObjManager* pMgr);
void fn_80318EB0(RPBowObjManager* pMgr, RPBowScene* pScene, bool isNormal,
                 int playerNum);
void fn_8031EB70(RPBowAccAnalyzer* pAnalyzer);
void fn_8031EBC8(RPBowAccAnalyzer* pAnalyzer, RPBowSwingOwner* pOwner);
void* fn_80320D9C(RPBowResourceManager* pMgr, const char* pName);
void fn_80320E00(RPBowResourceManager* pMgr);
void fn_80323228(RPBowSoundManager* pMgr);
void fn_80327E50();
void fn_8032B3AC(RPBowGameScore* pScore);
void fn_8032F2B8(IRPBowSequence* pSeq, RPSportsBaseScene* pScene,
                 RPBowSequenceControllers* pControllers,
                 RPBowObjManager* pObjMgr, RPBowSequenceUi* pUi,
                 RPBowPlayer* pPlayer, RPBowCamera* pCamera,
                 RPBowGameScore* pScore, RPBowSoundManager* pAim,
                 RPBowLaneManager* pLanes, RPBowAccAnalyzer* pSwing,
                 RPBowNPCManager* pNpcs);
void fn_803305D8(RPBowSequenceUi* pUi);
void fn_80330824(RPBowSequenceUi* pUi, RPSysMessage* pMessage);
void fn_8033082C();
void fn_803380DC(IRPBowSequence* pSeq, RPSportsBaseScene* pScene,
                 RPBowSequenceControllers* pControllers,
                 RPBowObjManager* pObjMgr, RPBowSequenceUi* pUi,
                 RPBowPlayer* pPlayer, RPBowCamera* pCamera,
                 RPBowStageScore* pScore, RPBowSoundManager* pAim,
                 RPBowLaneNagitaoshi* pLane, RPBowAccAnalyzer* pSwing);
void fn_8033AC68(RPBowLaneNagitaoshi* pLane, RPBowPinsetter* pPinSetter);
int fn_80340C34(RPBowObstacleMgr* pMgr);
void fn_80341390(RPBowObstacleMgr* pMgr, void* pFile);
void fn_80342D60(RPBowLaneChallenge* pLane, RPBowPinsetter* pPinSetter);
void fn_80346440(IRPBowSequence* pSeq, RPSportsBaseScene* pScene,
                 RPBowSequenceControllers* pControllers,
                 RPBowObjManager* pObjMgr, RPBowSequenceUi* pUi,
                 RPBowPlayer* pPlayer, RPBowCamera* pCamera,
                 RPBowChallengeScore* pScore, RPBowSoundManager* pAim,
                 RPBowLaneChallenge* pLane, RPBowAccAnalyzer* pSwing,
                 RPBowObstacleMgr* pObstacleMgr, bool special);
void fn_80347B58(RPBowSequenceControllers* pControllers);
void fn_80347CF8(RPBowSequenceControllers* pControllers);
void fn_8034D094();
void fn_8034F710(RPBowLayoutManager* pMgr, u32 scene, int pass);
void fn_8034F984(RPBowLayoutManager* pMgr);
void fn_8034FA68(RPBowLayoutManager* pMgr);
void fn_8034FAF4(RPBowLayoutManager* pMgr, void* pLoaderA, void* pLoaderB,
                 void* pArg);
void fn_8034FBE8(RPBowLayoutManager* pMgr, u8 scene0, u8 scene1,
                 RPGrpScreen* pScreen, u8 scene2, u8 scene3, u8 scene4);
}

ThrowPosState_A::~ThrowPosState_A() {}

LaneContextSubClassB::~LaneContextSubClassB() {}

LaneContextSubClassA::~LaneContextSubClassA() {}

/**
 * @brief Sets the two epsilon limits and clears the two values after them
 */
LaneContextSubClassA::LaneContextSubClassA() {
    unkFloats[4] = 1.1920929e-7f;
    unkFloats[5] = 1.1920929e-7f;
    unkFloats[6] = 0.0f;
    unkFloats[7] = 0.0f;
}

LaneContextSubClassB::LaneContextSubClassB() {}

RPBowCameraData::~RPBowCameraData() {}

RPBowNPCManager::~RPBowNPCManager() {}

RPBowLaneManager::~RPBowLaneManager() {}

RPBowObjManager::~RPBowObjManager() {}

RPBowAccAnalyzer::~RPBowAccAnalyzer() {}

RPBowSoundManager::~RPBowSoundManager() {}

RPBowFxSetter::~RPBowFxSetter() {}

RPBowScene::~RPBowScene() {}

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
 * @brief Sets the 3D sound range and the reverb and chorus of the alley
 */
void RPBowFxSetter::Apply(int arg) {
    switch (arg) {
    case 0: {
        RPSndAudioMgr::TAudioSound3DMgrArg param;
        param.maxPrioReduction = 32;
        param.interiorSize = 600.0f;
        param.maxVolumeDistance = 0.0f;
        param.unitDistance = 50.0f;
        pAudioMgr->setParam3D(&param);

        SetReverb(pAudioMgr, nw4r::snd::AUX_A,
                  EGG::AudioFxMgr::getDefaultFxReverbHi());

        EGG::AudioFxMgr& rFxMgr = *pAudioMgr;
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
    bool isTraining = false;
    if (RPSportsStaticMem::instance() != NULL &&
        (RPSportsStaticMem::instance()->GetMode() == 0 ||
         RPSportsStaticMem::instance()->GetMode() == 1)) {
        isTraining = true;
    }

    RPBowResourceManager::CreateInstance();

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

    RPGrpModelResManager::GetCurrent()->CreateResourceList(0x400);

    RPGrpModelManager* pModelMgr = RPGrpModelManager::GetCurrent();
    RPBowLayoutManager::CreateInstance();
    fn_8034FBE8(lbl_804BFA00, 2, 4, pScreenHalf, 0, 27, 3);

    pModelMgr->CreateModelScene(
        0, RPGrpDrawPathManager::EFlag_DrawPathLightMap |
               RPGrpDrawPathManager::EFlag_DrawPathShadowTexture |
               RPGrpDrawPathManager::EFlag_DrawPathXluSnap, 1);
    pModelMgr->CreateModelScene(1, 0, 1);

    getRenderer()->CreateView2D(0, pScreenHalf);
    getRenderer()->CreateView3D(1, mpCamera, pScreen3D);
    getRenderer()->CreateView2D(2, pScreenCC);
    getRenderer()->CreateView2D(3, pScreenCC);
    getRenderer()->CreateView2D(4, pScreenDebug);
    getRenderer()->CreateView2D(27, pScreenCC);
    getRenderer()->Configure();

    getRenderer()->GetView(1)->SetDrawScene(0);
    getRenderer()->GetView(2)->SetDrawScene(1);
    mUnkD8 = false;

    mpSwingOwner = new RPBowSwingOwner();
    mpAccAnalyzer = new RPBowAccAnalyzer();
    fn_8031EBC8(mpAccAnalyzer, mpSwingOwner);

    int playerNum = 1;
    if (RPSportsPlayerMgr::GetInstance() != NULL) {
        playerNum = RPSportsPlayerMgr::GetInstance()->GetPlayerNum();
        if (playerNum < 1) {
            playerNum = 1;
        }
    }

    mpObjManager = new RPBowObjManager();
    fn_80318EB0(mpObjManager, this, !isTraining, playerNum);

    mpUi = static_cast<RPBowSequenceUi*>(operator new(0x84));
    fn_8033082C();

    mpSoundManager = new RPBowSoundManager();
    fn_80323228(mpSoundManager);

    mpGameScore = new RPBowGameScore();
    mpStageScore = new RPBowStageScore();
    mpChallengeScore = new RPBowChallengeScore();
    mpTrialScore = new RPBowChallengeScore();
    fn_8032B3AC(mpGameScore);

    mUnkD9 = false;
    RP_DEBUG_STUB_4::CreateInstance();
    RP_DEBUG_STUB_4::GetInstance()->Init(pScreenDebug);

    mpLaneManager = NULL;
    mpLaneNagitaoshi = NULL;
    mpLaneChallenge = NULL;
    fn_80327E50();

    if (!isTraining) {
        mpLaneManager = new RPBowLaneManager();
        mpLaneManager->initializeLaneContexts(mpObjManager);
    } else {
        mpLaneNagitaoshi = new RPBowLaneNagitaoshi();
        fn_8033AC68(mpLaneNagitaoshi, mpObjManager->entities.setters[0]);

        mpLaneChallenge = new RPBowLaneChallenge();
        fn_80342D60(mpLaneChallenge, mpObjManager->entities.setters[0]);
    }

    mpNpcManager = new RPBowNPCManager();
    mpNpcManager->initialize();

    for (int i = 0; i < 2; i++) {
        mpObstacleMgrs[i] = new RPBowObstacleMgr();
    }

    mpSequences[ESequence_Standard] = new RPBowSequenceStandard();
    mpSequences[ESequence_Nagitaoshi] = new RPBowSequenceNagitaoshi();
    mpSequences[ESequence_Challenge] = new RPBowSequenceGateChallenge();
    mpSequences[ESequence_Trial] = new RPBowSequenceChallenge();
    mpSequences[ESequence_Editor] = new RPBowSequenceEditor();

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

    mpControllers = new RPBowSequenceControllers();
    fn_80347CF8(mpControllers);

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
    fn_80320E00(RPBowResourceManager::sInstance);

    RPGrpModelManager* pModelMgr = RPGrpModelManager::GetCurrent();
    RPSysKokeshiManager::CreateLightTexture(0);

    void* pLightMap =
        fn_80320D9C(RPBowResourceManager::sInstance,
                    "Environment/scene_Lm.plmap");
    reinterpret_cast<RPBowLightMapView*>(
        pModelMgr->GetDrawPathManager(0)->GetDrawPathLightMap())
        ->pTextureMgr->SetBinary(pLightMap);

    fn_80341390(mpObstacleMgrs[0],
                fn_80320D9C(RPBowResourceManager::sInstance, "GateChallengeData.bin"));
    fn_80341390(mpObstacleMgrs[1],
                fn_80320D9C(RPBowResourceManager::sInstance, "TrialData.bin"));

    mpHostIO = new RPUtlLytAnmSocket(3, 0x1090, 0x4000);
    mpHostIO->Register(0, "BowExcelGlobal.bin",
                       RPBowResourceManager::sInstance->pGlobalFile, 0x2BE4);
    void* pGate = mpObstacleMgrs[0]->unkPointers[1];
    mpHostIO->Register(1, "GateChallengeData.bin", pGate,
                       fn_80340C34(mpObstacleMgrs[0]));
    void* pTrial = mpObstacleMgrs[1]->unkPointers[1];
    mpHostIO->Register(2, "TrialData.bin", pTrial,
                       fn_80340C34(mpObstacleMgrs[1]));
    void* pEffect =
        fn_80320D9C(RPBowResourceManager::sInstance,
                    "effect/sports_bowling.breff");
    void* pTexture =
        fn_80320D9C(RPBowResourceManager::sInstance,
                    "effect/sports_bowling.breft");
    getEffectCreator()->setEffectResource(pEffect, pTexture);

    fn_80316C7C(mpObjManager);

    pModelMgr->GetLightManager(0)->SetBinary(
        fn_80320D9C(RPBowResourceManager::sInstance,
                    "Environment/scene_Light.plight"));

    RPSndAudioMgr::GetInstance()->attachArchive("rp_Bow_sound.brsar", false);
    RPSndAudioMgr::GetInstance()->loadGroup(0u);

    void* pFieldCol =
        fn_80320D9C(RPBowResourceManager::sInstance, "bwg_field_col.kcl");
    void* pField91Col =
        fn_80320D9C(RPBowResourceManager::sInstance, "bwg_field_91_col.kcl");
    if (mpLaneManager != NULL) {
        mpLaneManager->setupBallManagerLaneObjects(pFieldCol, pField91Col);
    }
    if (mpLaneNagitaoshi != NULL) {
        fn_803295D0(mpLaneNagitaoshi->pLaneBvhData, pFieldCol, pField91Col);
    }
    if (mpLaneChallenge != NULL) {
        fn_803295D0(mpLaneChallenge->pLaneBvhData, pFieldCol, pField91Col);
    }

    fn_8032F2B8(mpSequences[ESequence_Standard], this, mpControllers,
                mpObjManager, mpUi, mpObjManager->entities.laneData, mpCamera,
                mpGameScore, mpSoundManager, mpLaneManager, mpAccAnalyzer,
                mpNpcManager);
    fn_803380DC(mpSequences[ESequence_Nagitaoshi], this, mpControllers,
                mpObjManager, mpUi, mpObjManager->entities.laneData, mpCamera,
                mpStageScore, mpSoundManager, mpLaneNagitaoshi, mpAccAnalyzer);
    fn_80346440(mpSequences[ESequence_Challenge], this, mpControllers,
                mpObjManager, mpUi, mpObjManager->entities.laneData, mpCamera,
                mpChallengeScore, mpSoundManager, mpLaneChallenge,
                mpAccAnalyzer, mpObstacleMgrs[0], true);
    fn_80346440(mpSequences[ESequence_Trial], this, mpControllers,
                mpObjManager, mpUi, mpObjManager->entities.laneData, mpCamera,
                mpTrialScore, mpSoundManager, mpLaneChallenge, mpAccAnalyzer,
                mpObstacleMgrs[1], false);
    static_cast<RPBowSequenceEditor*>(mpSequences[ESequence_Editor])
        ->fn_8034C8D4(mpObjManager, mpCameraData, mpCamera,
                      mpCamera->projection, mpObjManager->entities.laneData,
                      mpLaneNagitaoshi);

    fn_8034D094();

    void* pMessage =
        RPSysResourceManager::GetMessageResource("sports_message.bmg");
    mpBowMessage = new RPSysMessage(pMessage);
    fn_8034FAF4(lbl_804BFA00, RPBowResourceManager::sInstance->pLocalArc,
                RPSysResourceManager::GetInstance()->GetStaticLocalArchive(),
                mpBowMessage);
    fn_80330824(mpUi, mpBowMessage);
}

/**
 * @brief Destroys the scene's singletons when the scene exits
 */
void RPBowScene::OnExit() {
    delete mpHostIO;
    RPBowResourceManager::DestroyInstance();
    RP_DEBUG_STUB_4::DestroyInstance();
    RPBowLayoutManager::DestroyInstance();
    RPSndAudioMgr::GetInstance()->changeScene();
}

/**
 * @brief Resets the scene and applies the game setup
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
        RPSportsPlayer* pPlayer = RPSportsPlayerMgr::GetInstance()->GetPlayer(i);
        if (pPlayer != NULL) {
            mIsRightHand[i] = !pPlayer->GetHandPrimary();
        }
    }

    if (RPSportsStaticMem::instance() != NULL) {
        if (RPSportsStaticMem::instance()->GetMode() == 0 ||
            RPSportsStaticMem::instance()->GetMode() == 1) {
            mPlayerNum = 1;
            // TODO: the instructions match, but the original keeps the mode in
            // r3 and this keeps it in r0. Testing for mode 1 in the else branch
            // fixes the register and adds two instructions.
            if (RPSportsStaticMem::instance()->GetMode() == 0) {
                mIsTraining = true;
            } else {
                mIsTraining = false;
            }

            switch (RPSportsStaticMem::instance()->mUnkC) {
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
    fn_8031EB70(mpAccAnalyzer);
    mpCamera->resetCameraTransform();
    mpObjManager->resetAllEntities();
    fn_803305D8(mpUi);

    if (mpLaneNagitaoshi != NULL) {
        RPBowLane* pLane = mpLaneNagitaoshi;
        PinStatus status;

        pLane->fn_80327330(&status);
        mpLaneNagitaoshi->resetPinSetterState(0);
        mpLaneNagitaoshi->fn_803277B4();
    }

    if (mpLaneChallenge != NULL) {
        RPBowLane* pLane = mpLaneChallenge;
        PinStatus status;

        pLane->fn_80327330(&status);
        mpLaneChallenge->resetPinSetterState(0);
        mpLaneChallenge->fn_803277B4();
    }

    if (mpLaneManager != NULL) {
        mpLaneManager->resetLanePinsAndAnimations();
        mpLaneManager->initializeBallManagerLanes();
    }

    mpCameraData->resetCameraController();
    fn_8034FA68(lbl_804BFA00);
}

/**
 * @brief Ends the current game flow and starts another
 */
void RPBowScene::ChangeSequence(s32 sequence) {
    mSequence = sequence;

    if (mpSequence != NULL) {
        mpSequence->VF_0x14();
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

    lbl_804BF998 = mIsAllSplit;
}

static inline bool* GetHand(bool* pHands, int menuIndex) {
    return &pHands[menuIndex - RPBowScene::EMenu_Hand0];
}

static inline bool IsTrigger(u32 button) {
    return EGG::CoreControllerMgr::instance()->getNthController(0)->downTrigger(
        button);
}

// Gives access to the camera count of the 3D sound part
// TODO: replace with a getter in eggAudio3DMgr.h
struct RPBowAudioMgrView {
    u8 _000[0x850];
    s32 cameraCount; // at 0x850
};

/**
 * @brief Sets the listener of a camera, if the camera exists
 */
static inline void SetListener(RPSndAudioMgr* pMgr, s32 cam,
                               const nw4r::math::MTX34& rMtx) {
    if (cam < reinterpret_cast<RPBowAudioMgrView*>(pMgr)->cameraCount) {
        pMgr->setListenerMatrix(cam, rMtx);
    }
}

/**
 * @brief Runs the debug menu or the current game flow
 */
void RPBowScene::OnCalculate() {
    fn_80347B58(mpControllers);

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
                // The original tests the other setting here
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

    mpSoundManager->isCurveByPad = mIsCurveByPad;
    EGG::CoreControllerMgr::instance()->getNthController(3);
    SetListener(RPSndAudioMgr::GetInstance(), 0, mpCamera->GetViewMtx());
    fn_8034F984(lbl_804BFA00);
}

static inline void DrawLayouts(RPBowLayoutManager* pMgr, u8 view, s32 pass) {
    fn_8034F710(pMgr, view, pass);
}

/**
 * @brief Draws the layouts, the debug menu and the debug output
 */
void RPBowScene::OnUserDraw() {
    RPBowLayoutManager* pLayoutMgr = lbl_804BFA00;
    DrawLayouts(pLayoutMgr, RPSportsRenderUtility::GetCurrentViewID(),
                RPSportsRenderUtility::GetDrawPass());

    if (RPSportsRenderUtility::GetDrawPass() == RPGrpRenderer::RENDERPASS_DRAWBEFORE &&
        RPSportsRenderUtility::GetCurrentViewID() == 4) {
    }

    if (mSequence == ESequence_None) {
        const char* names[EMenu_Max] = {
            "試合",
            "ナギタオシ",
            "ゲートチャレンジ",
            "トライアル",
            "デモカメラエディター",
            "ステージ",
            "モード",
            "プレーヤー数",
            "デバッグモード",
            "強制ステージクリア",
            "チャレンジの最終面",
            "パッドによるカーブ方向判定",
            "利き手１Ｐ",
            "利き手２Ｐ",
            "利き手３Ｐ",
            "利き手４Ｐ",
            "絶対スプリット",
        };

        if (RPSportsRenderUtility::GetCurrentViewID() == 4 &&
            RPSportsRenderUtility::GetDrawPass() ==
                RPGrpRenderer::RENDERPASS_DRAW) {
            int y = 100;
            for (int i = 0; i < EMenu_Max; i++) {
                if ((i == 0 && mpLaneManager == NULL) ||
                    (i == 1 && mpLaneNagitaoshi == NULL) ||
                    (i == 2 && mpLaneChallenge == NULL) ||
                    (i == 3 && mpLaneChallenge == NULL)) {
                    fn_801C38B8("-----------", 0xFFFFFFFF, 0, 100.0f, y, 1.0f);
                } else {
                    // TODO: 6 lines differ. The original loads the name after
                    // the stack store of the int to float conversion.
                    fn_801C38B8(names[i], 0xFFFFFFFF, 0, 100.0f, y, 1.0f);
                }

                if (i == mMenuIndex) {
                    fn_801C38B8("*", 0xFFFFFFFF, 0, 75.0f, y, 1.0f);
                }

                if (i >= EMenu_Hand0 && i <= EMenu_Hand3) {
                    if (mIsRightHand[i - EMenu_Hand0]) {
                        fn_801C38B8("右", 0xFFFFFFFF, 0, 300.0f, y, 1.0f);
                    } else {
                        fn_801C38B8("左", 0xFFFFFFFF, 0, 300.0f, y, 1.0f);
                    }
                }

                if (i == EMenu_Stage) {
                    if (mStage == -1) {
                        fn_801C38B8("１面から順に", 0xFFFFFFFF, 0, 300.0f, y,
                                    1.0f);
                    } else {
                        char text[32];
                        std::sprintf(text, "%d面", mStage + 1);
                        fn_801C38B8(text, 0xFFFFFFFF, 0, 300.0f, y, 1.0f);
                    }
                }

                if (i == EMenu_LastStage) {
                    if (mLastStage == -1) {
                        fn_801C38B8("デフォルト（クリアシーケンスのデバッグ用）",
                                    0xFFFFFFFF, 0, 300.0f, y, 1.0f);
                    } else {
                        char text[32];
                        std::sprintf(text,
                                     "%d面（クリアシーケンスのデバッグ用）",
                                     mLastStage + 1);
                        fn_801C38B8(text, 0xFFFFFFFF, 0, 300.0f, y, 1.0f);
                    }
                }

                if (i == EMenu_DebugStop) {
                    if (mIsDebugStop) {
                        fn_801C38B8("有効", 0xFFFFFFFF, 0, 300.0f, y, 1.0f);
                    } else {
                        fn_801C38B8("無効", 0xFFFFFFFF, 0, 300.0f, y, 1.0f);
                    }
                }

                if (i == EMenu_AllStrike) {
                    if (mIsAllStrike) {
                        fn_801C38B8("絶対クリア／絶対ストライク", 0xFFFFFFFF,
                                    0, 300.0f, y, 1.0f);
                    } else {
                        fn_801C38B8("無効", 0xFFFFFFFF, 0, 300.0f, y, 1.0f);
                    }
                }

                if (i == EMenu_CurveByPad) {
                    if (mIsCurveByPad) {
                        fn_801C38B8("有効", 0xFFFFFFFF, 0, 350.0f, y, 1.0f);
                    } else {
                        fn_801C38B8("無効", 0xFFFFFFFF, 0, 350.0f, y, 1.0f);
                    }
                }

                if (i == EMenu_PlayerNum) {
                    if (mPlayerNum == 1) {
                        fn_801C38B8("１人", 0xFFFFFFFF, 0, 300.0f, y, 1.0f);
                    }
                    if (mPlayerNum == 2) {
                        fn_801C38B8("２人", 0xFFFFFFFF, 0, 300.0f, y, 1.0f);
                    }
                    if (mPlayerNum == 3) {
                        fn_801C38B8("３人", 0xFFFFFFFF, 0, 300.0f, y, 1.0f);
                    }
                    if (mPlayerNum == 4) {
                        fn_801C38B8("４人", 0xFFFFFFFF, 0, 300.0f, y, 1.0f);
                    }
                }

                if (i == EMenu_Training) {
                    if (mIsTraining) {
                        fn_801C38B8("トレーニング", 0xFFFFFFFF, 0, 300.0f, y,
                                    1.0f);
                    } else {
                        fn_801C38B8("体力測定", 0xFFFFFFFF, 0, 300.0f, y, 1.0f);
                    }
                }

                if (i == EMenu_AllSplit) {
                    if (mIsAllSplit) {
                        fn_801C38B8("有効", 0xFFFFFFFF, 0, 300.0f, y, 1.0f);
                    } else {
                        fn_801C38B8("無効", 0xFFFFFFFF, 0, 300.0f, y, 1.0f);
                    }
                }

                y += 20;
                if (i == ESequence_Editor) {
                    y += 10;
                }
            }
        }
    }

    if (mpSequence != NULL) {
        s32 pass = RPSportsRenderUtility::GetDrawPass();
        u8 view = RPSportsRenderUtility::GetCurrentViewID();
        mpSequence->DebugAction(view, pass);
    }

    if (RPSportsRenderUtility::GetDrawPass() == RPGrpRenderer::RENDERPASS_DRAW &&
        RPSportsRenderUtility::GetCurrentViewID() == 4) {
    }

    if (RPSportsRenderUtility::GetCurrentViewID() == 4 &&
        RPSportsRenderUtility::GetDrawPass() == RPGrpRenderer::RENDERPASS_DRAW) {
        if (mUnkD9) {
            RP_DEBUG_STUB_4::GetInstance()->Set(120, 30);
        }
        RP_DEBUG_STUB_4::GetInstance()->Update();
    }
}

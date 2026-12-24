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

class RPBowLayoutSet;
extern "C" RPBowLayoutSet* gBowLayoutManager;

// NOTE: No official symbols exist for this unit. Names are guesses.

// A bit set that stores 30 flags per word
// One frame of a player's score card
struct RPBowFrame {
    u8 _00[0x18];
    PinStatus throws[2]; // at 0x18
    u8 _40[0xC];
};

// The score state the game manager keeps
struct RPBowScoreState {
    u8 _00[0x8];
    int frame;                   // at 0x8
    int throwNum;                // at 0xC
    int player;                  // at 0x10
    u8 _14[0x4];
    int lastFrame;               // at 0x18
    u8 _1C[0x40];
    RPBowFrame frames[][11];     // at 0x5C
};

extern u8 gBowIsAllSplit;

// One frame of a player's score card
struct RPBowScoreFrame {
    PinStatus throws[3]; // at 0x0
    u8 isThrown[3];      // at 0x3C
    int score;           // at 0x40
    u8 hasScore;         // at 0x44
    int total;           // at 0x48
};

// The score state of the whole game
class RPBowGameScore {
public:
    virtual int GetPlayerNum();     // at 0x8
    virtual int GetCurrentPlayer(); // at 0xC
    virtual BOOL IsStrike();        // at 0x10
    virtual BOOL IsSpare();         // at 0x14
    virtual BOOL GetDownNum();      // at 0x18

    int field_0x4;                 // at 0x4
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
    u8 _60[0x14];
    RPBowScoreFrame frames[4][11]; // at 0x74

    const PinStatus& GetLastPins() const {
        return lastPins;
    }

    inline void RecordThrow(PinStatus result);
};

// The sound object's virtual functions by slot
struct RPBowSoundBase {
    u8 _00[0x78];
};

struct RPBowSoundView : public RPBowSoundBase {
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
    virtual void SetPosition(const nw4r::math::VEC3& rPos); // at 0x48
    virtual void VF_0x4C();
    virtual void VF_0x50();
    virtual void VF_0x54();
    virtual void VF_0x58();
    virtual void VF_0x5C();
    virtual void StartSound(u32 id, int arg); // at 0x60
};

extern "C" int RPBowLaneCountFallenPins(RPBowLane* pLane);
// RPBowLane::ResetPinSetter. The header declares its flag as u8, but the
// code here only matches with bool.
extern "C" void ResetPinSetter__9RPBowLaneFb(RPBowLane* pLane,
                                             bool isSecondThrow);

// RPBowLaneCountFallenPins is defined as a C function in RPBowLane.cpp
inline int RPBowSequenceStandard::CountMovingPins() {
    return ::RPBowLaneCountFallenPins(pLanes->pLanes[0]);
}

inline RPBowSoundView* RPBowSequenceStandard::GetSound() {
    return reinterpret_cast<RPBowSoundView*>(pSound);
}

// The scene parts the debug handler touches
struct RPBowDebugSceneC {
    u8 _00[0x4];
    void* pGameMode;                     // at 0x4
    RPBowObjManager* pObjMgr;    // at 0x8
    u8 _0C[0x4];
    RPBowCamera* pCamTransform; // at 0x10
    u8 _14[0x4];
    void* pLaneData;                     // at 0x18
    RPBowLaneManager* pLanes;      // at 0x1C
    u8 _20[0x4];
    RPBowNPCManager* pContext;       // at 0x24
    u8 _28[0x14];
    int mode;                            // at 0x3C
};

// Gives the number of the player whose turn it is
class IRPBowTurnSource {
public:
    virtual void VF_0x8() = 0; // at 0x8
    virtual int GetPlayer() = 0; // at 0xC
};

// The parts of the game manager these functions touch
struct RPBowGameManagerC {
    u8 _00[0x8];
    RPBowObjManager* pObjMgr; // at 0x8
    u8 _0C[0x8];
    IRPBowTurnSource* pTurn;          // at 0x14
    u8 _18[0x5A];
    bool field_0x72;                  // at 0x72
};

// The input flags the intro handler clears
struct RPBowIntroInput {
    bool field_0x0;  // at 0x0
    bool field_0x1;  // at 0x1
    u8 _02[0x6];
    bool active;     // at 0x8
    bool field_0x9;  // at 0x9
    u8 _0A[0x18];
    bool pressed;    // at 0x22
    bool field_0x23; // at 0x23
};

// Holds the lane progress the intro waits for
struct RPBowIntroLaneState {
    u8 _00[0x1EFC];
    nw4r::math::MTX34 ballMtx; // at 0x1EFC
    u8 _1F2C[0xA8];
    f32 progress; // at 0x1FD4
};

struct RPBowIntroLanes {
    u8 _00[0x4];
    RPBowIntroLaneState* pState; // at 0x4
};

// The scene parts the intro handler touches
struct RPBowIntroSceneC {
    u8 _00[0x4];
    RPBowIntroInput* pInput;             // at 0x4
    u8 _08[0x4];
    void* pResult;                       // at 0xC
    RPBowCamera* pCamTransform; // at 0x10
    u8 _14[0x8];
    RPBowIntroLanes* pLanes;             // at 0x1C
    u8 _20[0x8];
    void* pController;                   // at 0x28
    u8 _2C[0x10];
    int mode;                            // at 0x3C
    int timer;                           // at 0x40
    u8 _44[0x24];
    int outroType;                       // at 0x68
    int skipCount;                       // at 0x6C
};

static inline bool IsLanePast(RPBowIntroSceneC* pScene) {
    return pScene->pLanes->pState->progress > 1.7f;
}

extern int gRPBowIdleAnmAction;
extern int gRPBowIdleAnmActionCount;

extern "C" bool RPBowRemoteIsTriggerSkip(void* pController);
extern "C" void RPBowPlayerCalc(void* pResult, int arg);
extern "C" bool RPBowRemoteIsTriggerSkipActive(void* pController);
extern "C" void RPBowPlayerGetBallMtx(nw4r::math::MTX34* pOutMtx,
                                      void* pHolder);
extern "C" void fn_8032B558(RPBowGameManagerC* pMgr, bool hide);

// One frame of the score card as the new-game reset sees it
struct RPBowResetFrame {
    u8 _00[0x8];
    u8 flagA; // at 0x8
    u8 flagB; // at 0x9
    u8 flagC; // at 0xA
    u8 _0B[0x5];
    u8 flagD; // at 0x10
    u8 _11[0x3B];
};

// The score state as the new-game reset sees it
struct RPBowScoreResetC {
    u8 _00[0x8];
    int frame;                       // at 0x8
    int throwNum;                    // at 0xC
    int player;                      // at 0x10
    int field_0x14;                  // at 0x14
    int lastFrame;                   // at 0x18
    u8 field_0x1C;                   // at 0x1C
    u8 field_0x1D;                   // at 0x1D
    int field_0x20;                  // at 0x20
    u8 field_0x24;                   // at 0x24
    const u8* pPlayerIds;            // at 0x28
    u8 _2C[0x8];
    int playerNum;                   // at 0x34
    int results[4];                  // at 0x38
    int field_0x48;                  // at 0x48
    u8 _4C[0x5C];
    RPBowResetFrame frames[4][11];   // at 0xA8
};

struct RPBowControllerSet;
struct RPBowModeOwner;
struct RPBowModeHolder;
struct UnkModeVal5;

// The game manager as the new-game reset sees it
struct RPBowGameManagerResetC {
    u8 _00[0x4];
    RPBowGameModeState* pModeState;      // at 0x4
    RPBowObjManager* pObjMgr;    // at 0x8
    void* field_0xC;                     // at 0xC
    RPBowCamera* pCamTransform; // at 0x10
    RPBowScoreResetC* pScore;            // at 0x14
    RPBowModeOwner* pOwner;              // at 0x18
    RPBowLaneManager* pLanes;      // at 0x1C
    RPBowModeHolder* pHolder;            // at 0x20
    RPBowNPCManager* pContext;       // at 0x24
    RPBowControllerSet* pControllers;    // at 0x28
    UnkModeVal5* pModeVal5;              // at 0x2C
    u8 _30[0xC];
    int mode;                            // at 0x3C
    int timer;                           // at 0x40
    u8 _44[0x8];
    u8 field_0x4C;                       // at 0x4C
    const u8* pPlayerIds;                // at 0x50
    u8 field_0x54;                       // at 0x54
    f32 field_0x58;                      // at 0x58
    f32 field_0x5C;                      // at 0x5C
    u8 _60[0x11];
    u8 field_0x71;                       // at 0x71
    u8 field_0x72;                       // at 0x72
};

extern bool gBowShowRestingPinsetter;
extern bool gBowHideMainPinsetter;

extern "C" void RPBowRemoteSelectBalls(RPBowControllerSet* pSet);
extern "C" void RPBowDirectorReset(RPBowGameModeState* pState);
extern "C" void RPBowDirectorSetStandardScore(RPBowGameModeState* pState,
                                              UnkModeVal5* pModeVal5,
                                              void* pMode);
// The flag comes before the float here: the caller loads it first.
// RPBow_80320EFC.cpp declares them the other way round; the registers are the same.
extern "C" void RPBowCtrlReset(RPBowModeOwner* pOwner, void* pController,
                               RPBowModeHolder* pHolder, void* p51C, void* p520,
                               u8 flag, f32 value);

// One frame of the score card as the results step sees it
struct RPBowResultFrame {
    u8 _00[0x48];
    int total; // at 0x48
};

// The score manager as the results step sees it
class RPBowScoreResultC {
public:
    virtual int GetPlayerNum(); // at 0x8

    u8 _04[0x14];
    int lastFrame;                  // at 0x18
    u8 _1C[0x10];
    bool isNewBest[4];              // at 0x2C
    u8 _30[0x44];
    RPBowResultFrame frames[4][11]; // at 0x74
};

// The skill tracker the results step updates
struct RPBowSkillHolder {
    u8 _00[0x68];
    RPSportsLytSkillGraph* pSkills; // at 0x68
};

// The scene parts the results step touches
struct RPBowResultSceneC {
    u8 _00[0x4];
    RPBowIntroInput* pInput;             // at 0x4
    u8 _08[0x4];
    void* pResult;                       // at 0xC
    RPBowCamera* pCamTransform; // at 0x10
    RPBowScoreResultC* pScore;           // at 0x14
    u8 _18[0x4];
    RPBowLaneManager* pLanes;      // at 0x1C
    u8 _20[0xC];
    RPBowSkillHolder* pSkill;            // at 0x2C
    u8 _30[0xC];
    int mode;                            // at 0x3C
    int timer;                           // at 0x40
};

extern bool lbl_804BF9E0;
extern u8 gBowNpcBackReflection;
extern u8 gBowAudienceAtResult;

// The input flags the roll step sets
struct RPBowRollInput {
    u8 _00[0x1E];
    bool field_0x1E; // at 0x1E
    bool field_0x1F; // at 0x1F
    bool field_0x20; // at 0x20
    u8 _21[0x1];
    bool pressed;    // at 0x22
    u8 _23[0x4];
    bool field_0x27; // at 0x27
    u8 _28[0x5];
    u8 field_0x2D;   // at 0x2D
    u8 _2E[0x2];
    int field_0x30;  // at 0x30

    void SetSpareHint(bool value, u8 split) {
        field_0x1F = value;
        field_0x2D = split;
        pressed = false;
    }
};

// The score manager as the roll step sees it
class RPBowScoreRollC {
public:
    virtual int GetPlayerNum();     // at 0x8
    virtual int GetCurrentPlayer(); // at 0xC
    virtual BOOL IsStrike();        // at 0x10
    virtual BOOL IsSpare();         // at 0x14
    virtual BOOL GetDownNum();      // at 0x18

    u8 _04[0x4];
    int frame;          // at 0x8
    int throwNum;       // at 0xC
    int player;         // at 0x10
    u8 _14[0x4];
    int lastFrame;      // at 0x18
    u8 _1C[0x9];
    bool isGameOver;    // at 0x25
    u8 _26[0x26];
    PinStatus pins;     // at 0x4C
};

// The lane state as the roll step sees it
struct RPBowRollLane {
    u8 _00[0x1F50];
    u8 field_0x1F50;  // at 0x1F50
    u8 _1F51[0x53];
    u8 field_0x1FA4;  // at 0x1FA4
    u8 _1FA5[0x3];
    int field_0x1FA8; // at 0x1FA8
    u8 _1FAC[0xC];
    int field_0x1FB8; // at 0x1FB8
    u8 _1FBC[0x35];
    u8 field_0x1FF1;  // at 0x1FF1
    u8 _1FF2[0xA];
    int field_0x1FFC; // at 0x1FFC
};

// The scene parts the roll step touches
struct RPBowRollSceneC {
    u8 _00[0x4];
    RPBowRollInput* pInput;              // at 0x4
    u8 _08[0x8];
    RPBowCamera* pCamTransform; // at 0x10
    RPBowScoreRollC* pScore;             // at 0x14
    u8 _18[0x4];
    RPBowLaneManager* pLanes;      // at 0x1C
    u8 _20[0x8];
    void* pController;                   // at 0x28
    RPBowSkillHolder* pSkill;            // at 0x2C
    u8 _30[0xC];
    int mode;                            // at 0x3C
    int timer;                           // at 0x40
    int rollCount;                       // at 0x44
    int rollTimer;                       // at 0x48
    u8 field_0x4C;                       // at 0x4C
    u8 _4D[0x7];
    u8 field_0x54;                       // at 0x54
    u8 _55[0xF];
    u8 field_0x64;                       // at 0x64
    u8 _65[0xC];
    u8 field_0x71;                       // at 0x71
};

static inline void SetCameraState(RPBowCamera* pCam, int state) {
    if (pCam->state != state) {
        pCam->state = (BowlingCameraStates)state;
        pCam->counter = -1;
        pCam->animFinished = false;
    }
}

static inline void ResetRollLane(RPBowRollLane* pLane) {
    pLane->field_0x1FA4 = 1;
    pLane->field_0x1F50 = 0;
    pLane->field_0x1FFC = 0;
}

extern "C" int RPBowRemoteGetChannelFlag(void* pController);
extern "C" void StartScene__18RPSportsWipeText3DFUci(void* p, int arg1, int arg2);
extern "C" bool fn_8032E2C4(RPBowScoreState* pState);
extern "C" int fn_8032E4B4(const PinStatus* pPins);

// The mode flags the main update sets
struct RPBowMainFlags {
    u8 _00[0x1];
    bool field_0x1;  // at 0x1
    u8 _02[0x2];
    bool field_0x4;  // at 0x4
    bool field_0x5;  // at 0x5
    u8 _06[0x4];
    bool field_0xA;  // at 0xA
    bool field_0xB;  // at 0xB
    u8 _0C[0xD];
    bool field_0x19; // at 0x19
    u8 _1A[0x8];
    bool pressed;    // at 0x22
    bool field_0x23; // at 0x23
    u8 _24[0x58];
    int field_0x7C;  // at 0x7C
};

// The controller directions, one per player
struct RPBowControllerDirs {
    u8 _00[0xC];
    int directions[4]; // at 0xC
};

struct RPBowMainHolder {
    u8 _00[0x8];
    int player;     // at 0x8
    u8 _0C[0x38];
    f32 field_0x44; // at 0x44
};

struct RPBowMainOwner {
    u8 _00[0x4E8];
    f32 field_0x4E8; // at 0x4E8
};

// The sound actor the main update starts the ambience on
class RPBowMainActor {
public:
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
    virtual void StartSound(u32 id); // at 0x4C
};

// The scene parts the main update touches
struct RPBowMainSceneC {
    u8 _00[0x4];
    RPBowMainFlags* pFlags;              // at 0x4
    RPBowObjManager* pObjMgr;    // at 0x8
    RPBowMainHolder* pHolder;            // at 0xC
    RPBowCamera* pCamTransform; // at 0x10
    RPBowScoreRollC* pScore;             // at 0x14
    RPBowMainOwner* pOwner;              // at 0x18
    RPBowLaneManager* pLanes;      // at 0x1C
    u8 _20[0x4];
    RPBowNPCManager* pContext;       // at 0x24
    void* pController;                   // at 0x28
    RPBowSkillHolder* pSkill;            // at 0x2C
    RPBowMainActor* pActor;              // at 0x30
    u8 _34[0x8];
    int mode;                            // at 0x3C
    int timer;                           // at 0x40
    u8 _44[0x2C];
    u8 field_0x70;                       // at 0x70
    u8 _71[0x1];
    u8 field_0x72;                       // at 0x72
    u8 _73[0x1];
    int exitTimer;                       // at 0x74
};

static inline int GetDirection(void* pControllers, int player) {
    return ((RPBowControllerDirs*)pControllers)->directions[player];
}

static inline bool IsPlayerCamera(RPBowCamera* pCam) {
    if (pCam->state >= 3 && pCam->state <= 6) {
        return true;
    }

    if (pCam->state >= 10 && pCam->state <= 17) {
        return true;
    }

    return false;
}

extern "C" void fn_8032E71C(RPBowIntroSceneC* pScene);
extern "C" void fn_8032C144(RPBowIntroSceneC* pScene);
extern "C" void fn_8032BA7C(RPBowRollSceneC* pScene);
extern "C" void fn_8032B6B4(RPBowResultSceneC* pScene);
extern "C" void fn_8032E528(RPBowMainSceneC* pScene);
extern "C" void fn_8032C39C(RPBowSequenceStandard* pSeq);
extern "C" void RPBowLaneCopyPinBits(PinStatus* pDst, const PinStatus* pSrc);
extern "C" void RPBowLaneClearPinBits(PinStatus* pPins);
extern "C" void RPBowLaneSetAllPinBits(PinStatus* pPins, int num);
extern "C" int fn_8032E43C(const PinStatus* pPins);
PinStatus RPBowLaneGetStandingPins(RPBowLane* pLaneContext);
extern "C" void StartFade__18RPSportsWipeText3DFUciRC8_GXColor(void* p, int arg1, int arg2, GXColor* pColor);
extern "C" void RPBowRemoteSetPlayer(void* pControllers, int player);
extern "C" BOOL RPBowLayoutManagerIsFinished(RPBowLayoutSet* pSet, int arg);
extern "C" void fn_8032B3D8(RPBowMainSceneC* pScene);
extern "C" void RPBowDirectorUpdate(RPBowMainFlags* pFlags);
extern "C" BOOL IsSceneEnd__18RPSportsWipeText3DFv(void* p);
extern "C" BOOL IsSceneCovered__18RPSportsWipeText3DFv(void* p);
extern "C" void fn_80315990(u8 paused);
extern "C" void RPBowCameraUpdate(RPBowCamera* pCam);
struct RPBowAimCircle;
extern "C" nw4r::math::VEC3
RPBowPlayerGetWalkPos(const RPBowAimCircle* pCircle);

extern u8 gBowNpcIdleVisible;

extern "C" void fn_80320EF8(void* pLaneData);
extern "C" void RPBowDirectorDrawDebug(void* pGameMode);
extern "C" void RPBowCtrlDrawDebug(void* pLaneData);

extern "C" {

/**
 * @brief Sets up the game flow and creates its sound objects
 */
void fn_8032F2B8(RPBowSequenceStandard* pSeq, RPSportsBaseScene* pScene,
                 RPBowSequenceControllers* pControllers,
                 RPBowObjManager* pObjMgr, RPBowSequenceUi* pUi,
                 RPBowPlayer* pPlayer, RPBowCamera* pCamera,
                 RPBowGameScore* pScore, RPBowSequenceAim* pAim,
                 RPBowLaneManager* pLanes, void* pSwing,
                 RPBowNPCManager* pNpcs) {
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
 * @brief Resets the game state for a new game
 */
void RPBowSequenceStandard::StartGame(int playerNum, u8 debugStop,
                                      u8* pPositions, u8 allStrike, int,
                                      int limit, bool) {
    RPBowGameManagerResetC* pMgr =
        reinterpret_cast<RPBowGameManagerResetC*>(this);
    RPBowRemoteSelectBalls(pMgr->pControllers);

    RPBowScoreResetC* pScore = pMgr->pScore;
    pMgr->mode = 0;
    pMgr->timer = 0;
    pScore->pPlayerIds = pPositions;
    pScore->frame = 0;
    pScore->throwNum = 0;
    pScore->player = 0;
    pScore->field_0x14 = 0;
    pScore->results[0] = pScore->results[1] = pScore->results[2] =
        pScore->results[3] = -1;
    pScore->field_0x48 = 10;
    pScore->lastFrame = limit >= 0 ? limit : 9;
    pScore->field_0x1C = 0;
    pScore->field_0x1D = 0;
    pScore->field_0x20 = 0;
    pScore->playerNum = playerNum;
    pScore->field_0x24 = allStrike;

    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 11; j++) {
            pScore->frames[i][j].flagA = pScore->frames[i][j].flagB =
                pScore->frames[i][j].flagC = pScore->frames[i][j].flagD = 0;
        }
    }

    pMgr->pLanes->resetLanePinsAndAnimations();
    RPBowDirectorReset(pMgr->pModeState);
    RPBowDirectorSetStandardScore(pMgr->pModeState, pMgr->pModeVal5,
                                  pMgr->pScore);
    RPBowCtrlReset(pMgr->pOwner, pMgr->pControllers, pMgr->pHolder,
                   pMgr->pLanes->pLanes[0], pMgr->field_0xC,
                   *pPositions, 0.0f);
    pMgr->pContext->linkNpcLanes(pMgr->pLanes, pMgr->pObjMgr);
    pMgr->pCamTransform->resetCameraTransform();
    pMgr->field_0x4C = debugStop;

    for (int i = 0; i < playerNum; i++) {
        pMgr->pObjMgr->setPlayerHand(i, pPositions[i]);
    }

    pMgr->pPlayerIds = pPositions;

    for (int i = 0; i < 4; i++) {
        pMgr->pObjMgr->entities.pWaitPlayers[i]->hideActiveBowler();
    }

    for (int i = 0; i < 4; i++) {
        pMgr->pObjMgr->entities.pAudiences[i]->reset();
    }

    pMgr->pObjMgr->bShowPeople = 1;
    pMgr->pObjMgr->bShowLanePins = 1;
    pMgr->pObjMgr->setPowerThrows(0);
    pMgr->field_0x54 = 0;
    pMgr->field_0x71 = 0;
    pMgr->field_0x72 = 1;
    pMgr->field_0x5C = 0.0f;
    pMgr->field_0x58 = 0.0f;
    pMgr->pObjMgr->entities.balls[0]->index =
        reinterpret_cast<const int*>(pMgr->pControllers)[3];
    gBowHideMainPinsetter = false;
    gBowShowRestingPinsetter = false;
}

void RPBowSequenceStandard::EndGame() {}

/**
 * @brief Runs one frame of the Bowling game mode
 *
 * @return Whether the game has ended
 */
BOOL RPBowSequenceStandard::Update() {
    RPBowMainSceneC* pScene = reinterpret_cast<RPBowMainSceneC*>(this);
    pScene->pHolder->field_0x44 = gBowlingPhysicsData.playerZ;
    pScene->pOwner->field_0x4E8 = gBowlingPhysicsData.playerZ;
    pScene->pLanes->setRemoteFlag(
        RPBowRemoteGetChannelFlag(pScene->pController));
    pScene->pFlags->field_0x7C = RPBowRemoteGetChannelFlag(pScene->pController);
    BOOL active = FALSE;
    lbl_804BF9E0 = true;
    gBowNpcBackReflection = 1;
    gBowAudienceAtResult = 0;

    if (IsSceneEnd__18RPSportsWipeText3DFv(((void**)pScene->pSkill)[0x6C / 4]) ||
        IsSceneCovered__18RPSportsWipeText3DFv(((void**)pScene->pSkill)[0x6C / 4])) {
        active = TRUE;
    }

    if (active) {
        switch (pScene->mode) {
        case 0:
            fn_8032E71C((RPBowIntroSceneC*)pScene);
            break;
        case 1:
            fn_8032E528(pScene);
            break;
        case 2:
            fn_8032C39C(reinterpret_cast<RPBowSequenceStandard*>(pScene));
            break;
        case 3:
            fn_8032C144((RPBowIntroSceneC*)pScene);
            break;
        case 4:
            fn_8032BA7C((RPBowRollSceneC*)pScene);
            break;
        case 5:
            fn_8032B6B4((RPBowResultSceneC*)pScene);
            break;
        case 6:
            if (pScene->timer == 0) {
                RPBowMainFlags* pFlags = pScene->pFlags;
                pFlags->field_0x19 = true;
                pFlags->pressed = false;
            }

            if (pScene->timer == 180) {
                RPBowMainFlags* pFlags = pScene->pFlags;
                pFlags->field_0x19 = false;
                pFlags->pressed = false;
            }

            if (pScene->timer == 240) {
                RPBowScoreRollC* pScore = pScene->pScore;
                if (pScore->frame > pScore->lastFrame) {
                    pScene->mode = 9;
                    pScene->timer = -1;
                } else {
                    pScene->mode = 1;
                    pScene->timer = -1;
                    StartScene__18RPSportsWipeText3DFUci(((void**)pScene->pSkill)[0x6C / 4], 1, 0);
                }
            }
            break;
        case 7:
            if (pScene->timer == 0) {
                int i;
                RPSportsPlayerMgr* pSaveMgr = RPSportsPlayerMgr::GetInstance();
                for (i = 0; i < pScene->pScore->GetPlayerNum(); i++) {
                    pSaveMgr->GetPlayer(i)->AddStandardPlayCount(1);
                }

                RPBowMainFlags* pFlags = pScene->pFlags;
                pFlags->field_0xA = true;
                pFlags->pressed = false;
            }

            lbl_804BF9E0 = false;
            gBowNpcBackReflection = 0;
            gBowAudienceAtResult = 1;
            break;
        case 9:
            fn_8032B3D8(pScene);
            break;
        }

        pScene->timer++;
    } else {
        pScene->pCamTransform->GetPlayerAlpha();
        RPBowPlayerCalc(pScene->pHolder, 0);
    }

    if (pScene->mode < 4) {
        if (pScene->field_0x72 || pScene->mode == 0) {
            pScene->pActor->StartSound(0x39);
        } else {
            pScene->pActor->StartSound(0x3D);
        }

        pScene->pContext->setResultSfxDisabled(0);
    } else {
        pScene->pContext->setResultSfxDisabled(1);
    }

    if (pScene->mode == 5 || pScene->mode == 7) {
        fn_80315990(1);
    } else {
        fn_80315990(0);
    }

    pScene->pContext->updateNpcs();
    pScene->pLanes->updateLanes();
    pScene->pLanes->updateBallsMdl(pScene->pObjMgr);
    pScene->pCamTransform->ctSub.playerPos =
        RPBowPlayerGetWalkPos((const RPBowAimCircle*)pScene->pHolder);

    RPBowLane* pLane = pScene->pLanes->pLanes[0];
    RPBowCamera* pCam = pScene->pCamTransform;
    pCam->ctSub.ballPos = nw4r::math::VEC3(
        pLane->throwContext.ballMtx._03, pLane->throwContext.ballMtx._13,
        pLane->throwContext.ballMtx._23);
    RPBowCameraUpdate(pScene->pCamTransform);

    pScene->pObjMgr->entities.pField->mCurrentSlotIndex =
        IsPlayerCamera(pScene->pCamTransform) ? 0 : -1;

    if (pScene->mode == 5) {
        fn_8032B558((RPBowGameManagerC*)pScene,
                    pScene->pCamTransform->ctSub.isFacingPins ||
                        pScene->timer < 30);
    }

    if (pScene->mode == 7) {
        fn_8032B558((RPBowGameManagerC*)pScene,
                    pScene->pCamTransform->ctSub.isFacingPins);
    }

    if (pScene->mode == 3) {
        fn_8032B558((RPBowGameManagerC*)pScene,
                    pScene->pCamTransform->ctSub.isFacingPins ||
                        pScene->field_0x70);
    }

    RPBowBallModel* pBall = pScene->pObjMgr->entities.balls[0];
    pBall->alpha = pScene->pCamTransform->GetBallAlpha();
    pScene->pLanes->updatePinModels(pScene->pCamTransform,
                                    pScene->pCamTransform->projection,
                                    pScene->pObjMgr,
                                    IsPlayerCamera(pScene->pCamTransform));
    pScene->pObjMgr->renderEntities(pScene->pCamTransform->projection,
                                    pScene->pCamTransform);
    RPBowDirectorUpdate(pScene->pFlags);
    return pScene->mode == 8;
}

/**
 * @brief Runs debug actions for the scene
 */
void RPBowSequenceStandard::DebugAction(u32 state, int action) {
    RPBowDebugSceneC* pScene = reinterpret_cast<RPBowDebugSceneC*>(this);
    if (action == 2) {
        pScene->pObjMgr->updateVisibility(
            state, pScene->pCamTransform->GetPlayerAlpha());
    }

    if (state == 1 && action == 6) {
        pScene->pObjMgr->updateAllEntities();
        pScene->pLanes->debugDrawLanes();
        if (pScene->mode == 2) {
            fn_80320EF8(pScene->pLaneData);
        }
    }

    if (state == 4 && action == 3) {
        RPBowDirectorDrawDebug(pScene->pGameMode);
        RPBowCtrlDrawDebug(pScene->pLaneData);
        pScene->pContext->debugPrintStates();
    }
}

/**
 * @brief Steps the outro sequence and lets the player skip it
 */
void fn_8032E71C(RPBowIntroSceneC* pScene) {
    if (pScene->timer == 0) {
        pScene->outroType = RPUtlRandom::getU32() % 3;
        RPBowIntroInput* pInput = pScene->pInput;
        pInput->field_0x0 = true;
        pInput->pressed = false;

        RPBowCamera* pCam = pScene->pCamTransform;
        int type = pScene->outroType;
        if (pCam->state != 0) {
            pCam->state = (BowlingCameraStates)0;
            pCam->counter = -1;
            pCam->animFinished = false;
        }
        pCam->initialDemoType = type;

        reinterpret_cast<RPBowPlayer*>(pScene->pResult)->ResetThrow(0, 1);
        RPSndAudioMgr::GetInstance()->startWaveSound(0x4A);
    }

    if (pScene->outroType == 2) {
        fn_8032B558(reinterpret_cast<RPBowGameManagerC*>(pScene), false);
    } else {
        fn_8032B558(reinterpret_cast<RPBowGameManagerC*>(pScene), true);
    }

    if (pScene->timer == 300) {
        RPBowIntroInput* pInput = pScene->pInput;
        pInput->field_0x0 = false;
        pInput->pressed = false;
    }

    if (pScene->timer > 10 &&
        RPBowRemoteIsTriggerSkipActive(pScene->pController)) {
        RPBowIntroInput* pInput = pScene->pInput;
        pInput->field_0x0 = false;
        pInput->pressed = false;
    }

    if (pScene->pInput->pressed) {
        pScene->mode = 1;
        pScene->timer = -1;
        RPSndAudioMgr::GetInstance()->stopWaveSound(60);
        RPSndAudioMgr::GetInstance()->restartStream(0x3E);
    }

    pScene->pCamTransform->GetPlayerAlpha();
    RPBowPlayerCalc(pScene->pResult, 0);
    nw4r::math::MTX34 mtx;
    RPBowPlayerGetBallMtx(&mtx, pScene->pResult);
    pScene->pLanes->pState->ballMtx = mtx;
}

/**
 * @brief Sets up the next player's turn and waits to start the throw
 */
void fn_8032E528(RPBowMainSceneC* pScene) {
    if (pScene->timer == 0) {
        SetCameraState(pScene->pCamTransform, 1);
        reinterpret_cast<RPBowPlayer*>(pScene->pHolder)->ResetThrow(0, 1);
        pScene->pLanes->pLanes[0]->throwContext.throwState = 0;
        pScene->pFlags->field_0x23 = true;

        RPBowMainFlags* pFlags = pScene->pFlags;
        pFlags->field_0x1 = true;
        pFlags->pressed = false;
        pFlags = pScene->pFlags;
        pFlags->field_0x4 = true;
        pFlags->pressed = false;
        pFlags = pScene->pFlags;
        pFlags->field_0x5 = true;
        pFlags->pressed = false;

        RPBowRemoteSetPlayer(pScene->pController,
                             pScene->pScore->GetCurrentPlayer());
        pScene->pHolder->player = pScene->pScore->GetCurrentPlayer();
        RPBowBallModel* pBall = pScene->pObjMgr->entities.balls[0];
        pBall->index = GetDirection(pScene->pController,
                                    pScene->pScore->GetCurrentPlayer());
        fn_8032B558((RPBowGameManagerC*)pScene, false);
    }

    BOOL next = FALSE;
    if (pScene->timer != 0 &&
        RPBowLayoutManagerIsFinished(gBowLayoutManager, 2)) {
        next = TRUE;
    }

    if (next) {
        pScene->mode = 2;
        pScene->timer = -1;
    }

    pScene->pCamTransform->GetPlayerAlpha();
    RPBowPlayerCalc(pScene->pHolder, 0);
    nw4r::math::MTX34 mtx;
    RPBowPlayerGetBallMtx(&mtx, pScene->pHolder);
    pScene->pLanes->pLanes[0]->throwContext.ballMtx = mtx;
}

/**
 * @brief Counts the set flags
 */
int fn_8032E4B4(const PinStatus* pPins) {
    int num = 0;
    for (int i = 0; i < pPins->pinCount; i++) {
        if (pPins->pinBits[i / 30] & (1 << (i % 30))) {
            num++;
        }
    }

    return num;
}

/**
 * @brief Counts the clear flags
 */
int fn_8032E43C(const PinStatus* pPins) {
    return pPins->pinCount - fn_8032E4B4(pPins);
}

/**
 * @brief Checks whether the current throw follows an earlier one in the frame.
 * In the last frame, it also needs flags set in the earlier throw.
 */
bool fn_8032E2C4(RPBowScoreState* pState) {
    if (pState->frame == pState->lastFrame) {
        if (pState->throwNum == 0) {
            return false;
        }

        if (pState->throwNum == 1 &&
            fn_8032E4B4(&pState->frames[pState->player][pState->frame]
                             .throws[0]) == 0) {
            return false;
        }

        if (pState->throwNum == 2 &&
            fn_8032E4B4(&pState->frames[pState->player][pState->frame]
                             .throws[1]) == 0) {
            return false;
        }

        return true;
    }

    return pState->throwNum == 1;
}

// Records a throw, updates the score card and moves on to the next throw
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

    for (int i = 0; i < 11; i++) {
        if (i == lastFrame) {
            int score = -1;
            if (frames[player][i].isThrown[0] &&
                fn_8032E4B4(&frames[player][i].throws[0]) == 0) {
                if (frames[player][i].isThrown[1] &&
                    fn_8032E4B4(&frames[player][i].throws[1]) == 0) {
                    if (frames[player][i].isThrown[2]) {
                        score = fn_8032E43C(&frames[player][i].throws[2]) + 20;
                    }
                } else if (frames[player][i].isThrown[2]) {
                    score = fn_8032E43C(&frames[player][i].throws[2]) + 10;
                }
            } else if (frames[player][i].isThrown[1]) {
                if (fn_8032E4B4(&frames[player][i].throws[1]) == 0) {
                    if (frames[player][i].isThrown[2]) {
                        score = fn_8032E43C(&frames[player][i].throws[2]) + 10;
                    }
                } else {
                    score = fn_8032E43C(&frames[player][i].throws[1]);
                }
            }

            if (score != -1) {
                frames[player][i].score = score;
                frames[player][i].hasScore = 1;
            }
        } else if (frames[player][i].isThrown[0] &&
                   fn_8032E4B4(&frames[player][i].throws[0]) == 0) {
            int score = -1;
            if (frames[player][i + 1].isThrown[0] &&
                fn_8032E4B4(&frames[player][i + 1].throws[0]) == 0) {
                if (i + 1 == lastFrame) {
                    if (frames[player][i + 1].isThrown[1]) {
                        score = fn_8032E43C(&frames[player][i + 1].throws[1]) + 20;
                    }
                } else if (frames[player][i + 2].isThrown[0]) {
                    score = fn_8032E43C(&frames[player][i + 2].throws[0]) + 20;
                }
            } else if (frames[player][i + 1].isThrown[1]) {
                score = fn_8032E43C(&frames[player][i + 1].throws[1]) + 10;
            }

            if (score != -1) {
                frames[player][i].score = score;
                frames[player][i].hasScore = 1;
            }
        } else if (frames[player][i].isThrown[1] &&
                   fn_8032E4B4(&frames[player][i].throws[1]) == 0) {
            if (frames[player][i + 1].isThrown[0]) {
                frames[player][i].score =
                    fn_8032E43C(&frames[player][i + 1].throws[0]) + 10;
                frames[player][i].hasScore = 1;
            }
        } else if (frames[player][i].isThrown[1]) {
            frames[player][i].score = fn_8032E43C(&frames[player][i].throws[1]);
            frames[player][i].hasScore = 1;
        }
    }

    isPerfect = 0;
    if (frame == lastFrame) {
        if (throwNum == 1 && fn_8032E4B4(&frames[player][frame].throws[0]) != 0 &&
            fn_8032E4B4(&frames[player][frame].throws[1]) != 0) {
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
                        fn_8032E4B4(&frames[player][i].throws[j]) != 0) {
                        isPerfect = 0;
                    }
                }
            }
        }
    } else {
        if (fn_8032E4B4(&result) == 0 && throwNum == 0) {
            isEnd = TRUE;
        }

        if (throwNum == 1) {
            isEnd = TRUE;
        }
    }

    if (fn_8032E4B4(&result) == 0) {
        if (throwNum == 0 ||
            fn_8032E4B4(&frames[player][frame].throws[throwNum - 1]) == 0) {
            isStrike = 1;
        } else {
            isSpare = 1;
        }
        downNum = 10;
    } else if (throwNum == 0 ||
               fn_8032E4B4(&frames[player][frame].throws[throwNum - 1]) == 0) {
        downNum = fn_8032E43C(&result);
    } else {
        downNum = fn_8032E43C(&result) -
                  fn_8032E43C(&frames[player][frame].throws[throwNum - 1]);
    }

    int total = 0;
    for (int i = 0; i < 11; i++) {
        if (frames[player][i].hasScore) {
            total += frames[player][i].score;
            frames[player][i].total = total;
        }
    }

    strikeNum = 0;
    for (int i = 0; i < 11; i++) {
        for (int j = 0; j < 3; j++) {
            if (frames[player][i].isThrown[j]) {
                BOOL strike = FALSE;
                if (fn_8032E4B4(&frames[player][i].throws[j]) == 0 &&
                    (j == 0 || fn_8032E4B4(&frames[player][i].throws[j - 1]) == 0)) {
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

    if (isEnd) {
        throwNum = 0;
        if (++player == playerNum) {
            frame++;
            player = 0;
        }
    } else {
        throwNum++;
    }

    if (!fn_8032E2C4(reinterpret_cast<RPBowScoreState*>(this))) {
        RPBowLaneSetAllPinBits(&pins, 10);
    }
    field_0x14 = 0;
}

static inline void SetCamFollow(RPBowCamera* pCam, bool follow) {
    SetCamState(pCam, 5);
    CamFields(pCam)->followBallBehind = follow;
}

// Tells whether the head pin is down and the standing pins have a gap
static inline BOOL IsSplit(const PinStatus& rPins) {
    if (gBowIsAllSplit) {
        return TRUE;
    }

    if (rPins.pinBits[0] & 1) {
        return FALSE;
    }

    // The column of each pin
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
 * @brief Runs the aim step of a throw turn
 */
void fn_8032C39C(RPBowSequenceStandard* pSeq) {
    if (pSeq->timer == 0) {
        gBowHideMainPinsetter = false;
        gBowShowRestingPinsetter = false;
        SetCamState(pSeq->pCamera, 3);
        RPBowLane* pAimLane = pSeq->pLanes->pLanes[0];
        int player = pSeq->pScore->GetCurrentPlayer();
        RPBowCtrlReset(reinterpret_cast<RPBowModeOwner*>(pSeq->pAim),
                       pSeq->pControllers,
                       reinterpret_cast<RPBowModeHolder*>(pSeq->pSwing),
                       pAimLane, pSeq->pPlayer, pSeq->pPositions[player], 0.0f);
        pSeq->pAim->SetPose(pSeq->aimPosition, pSeq->aimRotation);
        pSeq->pPlayer->ResetThrow(1, 0);
        pSeq->pLanes->pLanes[0]->SetPins(&pSeq->pScore->pins);
        ResetPinSetter__9RPBowLaneFb(
            pSeq->pLanes->pLanes[0],
            fn_8032E2C4(reinterpret_cast<RPBowScoreState*>(pSeq->pScore)));
        RPBowLane* pLane = pSeq->pLanes->pLanes[0];
        pLane->replayCount = 0;
        pLane->replaySlot = 0;
        pSeq->pUi->SetShowPins(true);
        pSeq->pUi->skipAnm = true;
        pSeq->pUi->isSwingReady = 0;
        RPBowRemoteSetPlayer(pSeq->pControllers,
                             pSeq->pScore->GetCurrentPlayer());
        pSeq->idleCount = 0;
        pSeq->field_0x38 = 0;
        pSeq->field_0x55 = 0;
        pSeq->field_0x56 = 0;
        pSeq->field_0x57 = 0;
        pSeq->pUi->SetShowPlayerChange(false);
        pSeq->pUi->SetShowFullScore(false);
        pSeq->pUi->SetField5(false);
        fn_8032B558(reinterpret_cast<RPBowGameManagerC*>(pSeq), true);
        pSeq->field_0x70 = 0;
    } else {
        pSeq->pUi->skipAnm = false;
    }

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
        pSeq->pCamera->GetPlayerAlpha();
        RPBowPlayerCalc(pSeq->pPlayer, 0);
    }

    RPBowCtrlUpdateSwing(pSeq->pAim);

    pAim = pSeq->pAim;
    if (pAim->isSwingStarted) {
        SetCamState(pSeq->pCamera, 4);
        pSeq->pUi->SetShowMoveExplain(0, 0);
        pSeq->pScene->SetPauseEnable(FALSE);
    } else {
        pSeq->pUi->SetShowMoveExplain(1, pAim->turnMode == 1);
    }

    if (pSeq->pAim->isThrown) {
        pSeq->pUi->SetShowShortScore(0);
        pSeq->pUi->SetShowPins(0);
        if (pSeq->pAim->isMisthrown) {
            SetCamFollow(
                pSeq->pCamera,
                pSeq->pLanes->pLanes[0]->throwContext.throwVelocity.z > 1.7f);
            pSeq->ChangeMode(3);
            pSeq->pScene->SetPauseEnable(TRUE);
        } else {
            RPBowSequenceCamera* pCam = CamFields(pSeq->pCamera);
            pCam->thrown = 1.0f;
            pCam->followFovStage = -1;
        }
    }

    if (pSeq->pLanes->pLanes[0]->throwContext.isBallReturned) {
        pSeq->ChangeMode(3);
        pSeq->field_0x70 = 1;
        pSeq->pScene->SetPauseEnable(TRUE);
    }

    RPBowThrowLine* pGuide = pSeq->pObjMgr->entities.pThrowLine;
    if (pSeq->timer == 0) {
        pGuide->reset();
    }

    pAim = pSeq->pAim;
    SetGuideAim(pGuide, pAim->GetPosition(), pAim->GetRotation(),
                pAim->turnMode == 1, pAim->IsZoomed(), 0.0f, 6.8f);
    // The header declares this flag as u8, but it is a bool
    *reinterpret_cast<bool*>(&pGuide->mIsVisible) = !pSeq->pAim->isSwingStarted;

    if (pSeq->pAim->isThrown) {
        pSeq->pUi->SetShowGuidance(0);
    } else {
        pSeq->idleCount++;
        pSeq->pUi->isSwingReady = RPBowCtrlIsReady(pSeq->pAim);

        if ((int)RPBowRemoteGetSkillLevel(pSeq->pControllers) == 0) {
            if (pSeq->pAim->isZoomed) {
                pSeq->idleCount = 0;
            }

            if (pSeq->idleCount > 40 && !pSeq->pAim->isSwingStarted) {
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

    if (!pSeq->field_0x38 && pSeq->pLanes->pLanes[0]->throwContext.isGutterBall) {
        RPSndAudioMgr::GetInstance()->startSystemSe(0x34);
        pSeq->field_0x38 = 1;
    }

    if (!fn_8032E2C4(reinterpret_cast<RPBowScoreState*>(pSeq->pScore))) {
        if (!pSeq->field_0x55 && pSeq->CountMovingPins() >= 7) {
            RPSndAudioMgr::GetInstance()->startSystemSe(0x31);
            pSeq->field_0x55 = 1;
        }

        if (!pSeq->field_0x56 && pSeq->CountMovingPins() >= 10) {
            RPSndAudioMgr::GetInstance()->startSystemSe(0x2F);
            pSeq->GetSound()->StartSound(0x54, 0);
            pSeq->field_0x56 = 1;
        }
    }

    if (!pSeq->field_0x57 && pSeq->pLanes->pLanes[0]->throwContext.isBesideLane) {
        pSeq->GetSound()->StartSound(0x37, 0);
        pSeq->field_0x57 = 1;
        pSeq->field_0x38 = 1;
    }

    pSeq->GetSound()->SetPosition(nw4r::math::VEC3(0.0f, 0.0f, 60.0f));

    if (pSeq->pLanes->pLanes[0]->IsThrowOver()) {
        pSeq->pScene->SetPauseEnable(TRUE);
        pSeq->isSplit = 0;
        pSeq->pUi->SetShowPins(0);
        pSeq->pUi->SetShowShortScore(0);

        PinStatus prevPins = pSeq->pScore->lastPins;
        BOOL isSecond = fn_8032E2C4(reinterpret_cast<RPBowScoreState*>(pSeq->pScore));

        pSeq->pScore->RecordThrow(RPBowLaneGetStandingPins(pSeq->pLanes->pLanes[0]));

        pSeq->ChangeMode(4);
        pSeq->field_0x54 = 0;

        if (!isSecond && pSeq->pScore->GetLastPins().getStandingPinCount() == 0) {
            if (pSeq->pScore->strikeNum >= 2) {
                pSeq->pScene->GetWipeText3D()->StartScene(1, 2);
            } else {
                pSeq->pScene->GetWipeText3D()->StartScene(1, 1);
            }
            pSeq->pUi->SetShowStrike(true);
            pSeq->field_0x54 = 1;
        }

        if (isSecond && pSeq->pScore->GetLastPins().getStandingPinCount() == 0 &&
            IsSplit(prevPins)) {
            pSeq->pScene->GetWipeText3D()->StartScene(1, 0);
            pSeq->field_0x54 = 1;
        }

        if (!isSecond) {
            if (pSeq->pScore->GetLastPins().getStandingPinCount() >= 4 &&
                pSeq->pScore->GetLastPins().getStandingPinCount() <= 9) {
                RPSndAudioMgr::GetInstance()->startSystemSe(0x32);
            }
        } else if (pSeq->pScore->GetLastPins().getStandingPinCount() == 0) {
            if (IsSplit(prevPins)) {
                RPSndAudioMgr::GetInstance()->startSystemSe(0x33);
                pSeq->isSplit = 1;
            } else {
                RPSndAudioMgr::GetInstance()->startSystemSe(0x30);
            }
            pSeq->GetSound()->StartSound(0x55, 0);
        } else if (pSeq->pScore->GetLastPins().getStandingPinCount() !=
                   prevPins.getStandingPinCount()) {
            RPSndAudioMgr::GetInstance()->startSystemSe(0x36);
        } else if (!pSeq->field_0x38) {
            RPSndAudioMgr::GetInstance()->startSystemSe(0x35);
        }

        pSeq->aimRotation = 0.0f;
        pSeq->aimPosition = 0.0f;
    }
}

/**
 * @brief Steps the intro sequence and lets the player skip it
 */
void fn_8032C144(RPBowIntroSceneC* pScene) {
    if (pScene->timer == 0) {
        RPBowIntroInput* pInput = pScene->pInput;
        pInput->active = true;
        pInput->pressed = false;
        pScene->skipCount = 0;
        RPSndAudioMgr::GetInstance()->startSystemSe(0x87);
    }

    if (pScene->timer == 50 && IsLanePast(pScene)) {
        RPSndAudioMgr::GetInstance()->startSystemSe(0x38);
    }

    if (pScene->timer == 80 && IsLanePast(pScene)) {
        gRPBowIdleAnmAction = 1;
        gRPBowIdleAnmActionCount++;
    }

    if (pScene->timer > 65) {
        if (RPBowRemoteIsTriggerSkip(pScene->pController)) {
            RPBowIntroInput* pInput = pScene->pInput;
            pInput->active = false;
            pInput->pressed = false;
            if (pScene->skipCount == 0) {
                RPSndAudioMgr::GetInstance()->startSystemSe(0x88);
            }
            pScene->skipCount++;
        }

        RPBowIntroInput* pInput = pScene->pInput;
        if (pInput->pressed) {
            pScene->mode = 2;
            pScene->timer = -1;
            pInput->active = false;
            pInput->pressed = false;
        }
    }

    pScene->pCamTransform->GetPlayerAlpha();
    RPBowPlayerCalc(pScene->pResult, 0);
}

/**
 * @brief Steps the roll: waits for the pins, moves the camera and picks the
 * next mode
 */
void fn_8032BA7C(RPBowRollSceneC* pScene) {
    if (pScene->timer == 0) {
        SetCameraState(pScene->pCamTransform, 10);
        ResetRollLane((RPBowRollLane*)pScene->pLanes->pLanes[0]);
        pScene->field_0x64 = 0;

        if (pScene->pScore->IsStrike()) {
            RPBowRollInput* pInput = pScene->pInput;
            pInput->field_0x1E = true;
            pInput->pressed = false;
            pScene->field_0x64 = 1;
        } else if (!pScene->pScore->GetDownNum()) {
            RPBowRollInput* pInput = pScene->pInput;
            pInput->field_0x20 = true;
            pInput->pressed = false;
            pScene->field_0x64 = 1;
        }

        pScene->rollCount = 0;
        pScene->rollTimer = 0;
        RPBowRollInput* pInput = pScene->pInput;
        pInput->field_0x27 = true;
        pInput->pressed = false;
        gBowShowRestingPinsetter = true;
        gBowHideMainPinsetter = true;
    }

    BOOL done = FALSE;
    if (((RPBowRollLane*)pScene->pLanes->pLanes[0])->field_0x1FF1 &&
        pScene->timer != 0 && !pScene->field_0x64) {
        if (pScene->pScore->IsSpare()) {
            pScene->pInput->SetSpareHint(true, pScene->field_0x71);
        } else {
            RPBowRollInput* pInput = pScene->pInput;
            pInput->field_0x20 = true;
            pInput->pressed = false;
        }
    }

    if (pScene->pLanes->pLanes[0]->IsThrowOver()) {
        pScene->rollCount++;
        PinStatus* pPins = &pScene->pScore->pins;
        if (pPins->getStandingPinCount() == 0) {
            if (pScene->rollCount == 1) {
                gBowHideMainPinsetter = false;
                ResetRollLane((RPBowRollLane*)pScene->pLanes->pLanes[0]);
                SetCameraState(pScene->pCamTransform, 11);
                pScene->rollTimer = 0;
            }

            if (pScene->rollCount == 2) {
                gBowHideMainPinsetter = true;
                ResetRollLane((RPBowRollLane*)pScene->pLanes->pLanes[0]);
                SetCameraState(pScene->pCamTransform, 12);
                pScene->rollTimer = 0;
            }

            if (pScene->rollCount >= 3 && pScene->rollTimer > 180) {
                done = TRUE;
            }
        } else if (pScene->rollTimer > 140) {
            done = TRUE;
        }
    }

    if (pScene->rollCount >= 2) {
        ((RPBowRollLane*)pScene->pLanes->pLanes[0])->field_0x1FA8 = 90;
    }

    pScene->rollTimer++;
    ((RPBowRollLane*)pScene->pLanes->pLanes[0])->field_0x1FB8 =
        (pScene->rollCount >= 2) + 1;

    if (pScene->field_0x4C) {
        done = FALSE;
    }

    if (RPBowRemoteIsTriggerSkip(pScene->pController)) {
        RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
            "SE_TR_Common_Sports_DemoSkipButton",
            RPBowRemoteGetChannelFlag(pScene->pController));
        RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
            "SE_TR_Common_Sports_DemoSkipButton_TVSP",
            RPBowRemoteGetChannelFlag(pScene->pController));
        pScene->pInput->field_0x30 = 0;
        done = TRUE;
    }

    if (done) {
        RPBowScoreRollC* pScore = pScene->pScore;
        // Both frame numbers are read as RPBowScoreState, like fn_8032E2C4 does.
        // Other types or one shared pointer give other registers.
        if (pScore->isGameOver) {
            pScene->mode = 6;
            pScene->timer = -1;
        } else if (reinterpret_cast<RPBowScoreState*>(pScene->pScore)->frame >
                   reinterpret_cast<RPBowScoreState*>(pScore)->lastFrame) {
            pScene->mode = 9;
            pScene->timer = -1;
        } else {
            if (fn_8032E2C4(reinterpret_cast<RPBowScoreState*>(pScore))) {
                pScene->mode = 2;
                pScene->timer = -1;
            } else {
                pScene->mode = 1;
                pScene->timer = -1;
            }

            if (pScene->field_0x54) {
                StartScene__18RPSportsWipeText3DFUci(((void**)pScene->pSkill)[0x6C / 4], 1, 0);
            }
        }

        RPBowRollInput* pInput = pScene->pInput;
        pInput->field_0x1E = false;
        pInput->pressed = false;
        pInput = pScene->pInput;
        pInput->field_0x1F = false;
        pInput->field_0x2D = 0;
        pInput->pressed = false;
        pInput = pScene->pInput;
        pInput->field_0x20 = false;
        pInput->pressed = false;
        pInput = pScene->pInput;
        pInput->field_0x27 = false;
        pInput->pressed = false;
        pScene->pLanes->isPlayerLaneStopped = 0;
    }
}

/**
 * @brief Shows the results, saves the best scores and lets the player go on
 */
void fn_8032B6B4(RPBowResultSceneC* pScene) {
    if (pScene->timer == 0) {
        reinterpret_cast<RPSportsBaseScene*>(pScene->pSkill)
            ->SetPauseEnable(FALSE);
        gBowHideMainPinsetter = false;

        for (int i = 0; i < pScene->pScore->GetPlayerNum(); i++) {
            pScene->pSkill->pSkills->SetSkillLevel(
                i, RPBowScoreCalcGetSkill(
                       reinterpret_cast<RPBowScoreManager*>(pScene->pScore), i,
                       pScene->pSkill->pSkills->GetSkillLevel(i)));
        }

        for (int i = 0; i < pScene->pScore->GetPlayerNum(); i++) {
            RPSportsPlayer* pRecord = RPSportsPlayerMgr::GetInstance()->GetPlayer(i);
            u16 best = pRecord->GetBowStandardBest();
            u16 score =
                pScene->pScore->frames[i][pScene->pScore->lastFrame].total;

            if (best <= score) {
                pRecord->SetBowStandardBest(score);
            }

            if (score == 300) {
                pRecord->mIsPerfectGame = true;
                if (pRecord->GetBowPerfectCount() < 0xFF) {
                    pRecord->SetBowPerfectCount(pRecord->GetBowPerfectCount() + 1);
                }
            }

            if (best < score) {
                pScene->pScore->isNewBest[i] = true;
            } else {
                pScene->pScore->isNewBest[i] = false;
            }
        }

        reinterpret_cast<RPBowPlayer*>(pScene->pResult)->ResetThrow(0, 1);

        RPBowLane* pLane = pScene->pLanes->pLanes[0];
        PinStatus status;
        pLane->SetPins(&status);
        pScene->pLanes->pLanes[0]->throwContext.throwState = 0;
        pScene->pLanes->pLanes[0]->ResetPinSetter(0);

        RPBowIntroInput* pInput = pScene->pInput;
        pInput->field_0x9 = true;
        pInput->pressed = false;
        pScene->pInput->field_0x23 = true;
        pInput = pScene->pInput;
        pInput->field_0x1 = true;
        pInput->pressed = false;

        RPBowCamera* pCam = pScene->pCamTransform;
        if (pCam->state != 9) {
            pCam->state = (BowlingCameraStates)9;
            pCam->counter = -1;
            pCam->animFinished = false;
        }

        RPSndAudioMgr::GetInstance()->stopStream(30);
        RPSndAudioMgr::GetInstance()->startStreamOnce(0x3F);
    }

    bool skip = false;
    if (pScene->timer != 0 && pScene->pInput->pressed) {
        skip = true;
    }

    if (skip) {
        RPBowIntroInput* pInput = pScene->pInput;
        pInput->field_0x9 = false;
        pInput->pressed = false;
        pInput = pScene->pInput;
        pInput->field_0x1 = false;
        pInput->pressed = false;
        pScene->mode = 7;
        pScene->timer = -1;
    }

    if (pScene->timer == 0) {
        pScene->pCamTransform->GetPlayerAlpha();
        RPBowPlayerCalc(pScene->pResult, 0);
        nw4r::math::MTX34 mtx;
        RPBowPlayerGetBallMtx(&mtx, pScene->pResult);
        pScene->pLanes->pLanes[0]->throwContext.ballMtx = mtx;
    }

    lbl_804BF9E0 = false;
    gBowNpcBackReflection = 0;
    gBowAudienceAtResult = 1;
}

/**
 * @brief Shows or hides the player lane NPCs and background NPCs
 */
void fn_8032B558(RPBowGameManagerC* pMgr, bool hide) {
    if (hide) {
        gBowNpcIdleVisible = 0;
        pMgr->pObjMgr->entities.pWaitPlayers[0]->isVisible = 0;
        pMgr->pObjMgr->entities.pWaitPlayers[1]->isVisible = 0;
        pMgr->pObjMgr->entities.pWaitPlayers[2]->isVisible = 0;
        pMgr->pObjMgr->entities.pWaitPlayers[3]->isVisible = 0;
        pMgr->pObjMgr->entities.pAudiences[0]->isVisible = false;
        pMgr->pObjMgr->entities.pAudiences[1]->isVisible = false;
        pMgr->pObjMgr->entities.pAudiences[2]->isVisible = false;
        pMgr->pObjMgr->entities.pAudiences[3]->isVisible = false;
        pMgr->pObjMgr->bShowPins = 1;
        pMgr->pObjMgr->entities.pField->mSceneFlags = 5;
    } else {
        gBowNpcIdleVisible = 1;
        for (int i = 0; i < 4; i++) {
            RPBowWaitPlayer* pNpc = pMgr->pObjMgr->entities.pWaitPlayers[i];
            if (i != pMgr->pTurn->GetPlayer()) {
                pNpc->isVisible = 1;
            }
        }
        pMgr->pObjMgr->entities.pAudiences[0]->isVisible = true;
        pMgr->pObjMgr->entities.pAudiences[1]->isVisible = true;
        pMgr->pObjMgr->entities.pAudiences[2]->isVisible = true;
        pMgr->pObjMgr->entities.pAudiences[3]->isVisible = true;
        pMgr->pObjMgr->bShowPins = 0;
        pMgr->pObjMgr->entities.pField->mSceneFlags = 8;
    }

    pMgr->field_0x72 = hide;
}

/**
 * @brief Shows the final scores and fades out once the player confirms
 */
void fn_8032B3D8(RPBowMainSceneC* pScene) {
    if (pScene->timer == 0) {
        RPBowMainFlags* pFlags = pScene->pFlags;
        pFlags->field_0xB = true;
        pFlags->pressed = false;
        RPSndAudioMgr::GetInstance()->stopStream(60);
        RPSndAudioMgr::GetInstance()->startWaveSound(0x49);
        pScene->exitTimer = 0;
    }

    RPBowMainFlags* pFlags = pScene->pFlags;
    if (pFlags->pressed && pScene->exitTimer == 0) {
        pScene->exitTimer = 1;
        pFlags->field_0xB = false;
        pFlags->pressed = false;
    }

    if (pScene->exitTimer != 0 && ++pScene->exitTimer == 20) {
        RPBowMainFlags* pFlags = pScene->pFlags;
        pFlags->field_0xB = false;
        pFlags->pressed = false;
        GXColor color = {255, 255, 255, 255};
        StartFade__18RPSportsWipeText3DFUciRC8_GXColor(((void**)pScene->pSkill)[0x6C / 4], 1, 0, &color);
        pScene->mode = 5;
        pScene->timer = -1;
    }
}

} // extern "C"

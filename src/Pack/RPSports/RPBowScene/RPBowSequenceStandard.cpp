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
#include <Pack/RPSports/RPBowScene/RPBowScoreManager.h>
#include <Pack/RPSports/RPBowScene/RPBowWaitPlayer.h>
#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPUtility/RPUtlRandom.h>

/**
 * @brief Unused table. The values look like pin columns in rack order.
 */
extern const int lbl_80392B30[10];
const int lbl_80392B30[10] = {3, 2, 4, 1, 3, 5, 0, 2, 4, 6};

class RPBowLayoutSet;
extern "C" RPBowLayoutSet* lbl_804BFA00;

// TODO: Only a few small functions are decompiled.

// A bit set that stores 30 flags per word
struct RPBowFlagSet {
    u32 words[4]; // at 0x0
    int count;    // at 0x10
};

// One frame of a player's score card
struct RPBowFrame {
    u8 _00[0x18];
    RPBowFlagSet throws[2]; // at 0x18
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

extern int lbl_804BF9F0;
extern int lbl_804BF9F4;

extern "C" bool fn_80347AC4(void* pController);
extern "C" void fn_8031F28C(void* pResult, int arg);
extern "C" bool fn_80347AB4(void* pController);
extern "C" void fn_8031FDC4(void* pHolder, int alternate, u8 flag);
extern "C" void fn_8031EFE4(nw4r::math::MTX34* pOutMtx, void* pHolder);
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

extern bool gGameStateFlag1_804BF9E8;
extern bool gGameStateFlag2_804BF9E9;

extern "C" void fn_80347BA8(RPBowControllerSet* pSet);
extern "C" void fn_803305D8(RPBowGameModeState* pState);
extern "C" void fn_8032F6C0(RPBowGameModeState* pState, UnkModeVal5* pModeVal5,
                            void* pMode);
// The flag comes before the float here: the caller loads it first.
// RPBow_80320EFC.cpp declares them the other way round; the registers are the same.
extern "C" void fn_803231A4(RPBowModeOwner* pOwner, void* pController,
                            RPBowModeHolder* pHolder, void* p51C, void* p520,
                            u8 flag, f32 value);
extern "C" void fn_80316B08(RPBowObjManager* pMgr, int idx, u8 value);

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
    void* pSkills; // at 0x68
};

// A player's saved Bowling record
struct RPBowSaveRecord {
    u8 _00[0x3A];
    bool hasPerfectGame; // at 0x3A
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

extern "C" void fn_801EE518(RPBowSkillHolder* pHolder, int arg);
extern "C" f32 fn_801EFA00(void* pSkills, int playerIdx);
extern "C" void fn_801EF944(void* pSkills, int playerIdx, f32 skill);
extern "C" void* lbl_804BF740;
extern "C" RPBowSaveRecord* fn_801F9390(void* pMgr, s32 playerNo);
extern "C" u16 fn_801F7E54(RPBowSaveRecord* pRecord);
extern "C" void fn_801F7E38(RPBowSaveRecord* pRecord, u16 score);
extern "C" u8 fn_801F7E1C(RPBowSaveRecord* pRecord);
extern "C" void fn_801F7E00(RPBowSaveRecord* pRecord, u8 num);
extern bool lbl_804BF9E0;
extern u8 lbl_804BF9D9;
extern u8 lbl_804BF9F8;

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
};

// The score manager as the roll step sees it
class RPBowScoreRollC {
public:
    virtual int VF_0x8();   // at 0x8
    virtual int VF_0xC();   // at 0xC
    virtual BOOL VF_0x10(); // at 0x10
    virtual BOOL VF_0x14(); // at 0x14
    virtual BOOL VF_0x18(); // at 0x18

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

extern "C" int fn_80347B0C(void* pController);
extern "C" void StartScene__18RPSportsWipeText3DFUci(void* p, int arg1, int arg2);
extern "C" BOOL fn_8032E2C4(RPBowScoreState* pState);
extern "C" int fn_8032E4B4(const RPBowFlagSet* pSet);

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
extern "C" void fn_8032C39C(RPBowMainSceneC* pScene);
extern "C" void StartFade__18RPSportsWipeText3DFUciRC8_GXColor(void* p, int arg1, int arg2, GXColor* pColor);
extern "C" void fn_80347C9C(void* pControllers, int player);
extern "C" BOOL fn_8034F570(RPBowLayoutSet* pSet, int arg);
extern "C" void fn_8032B3D8(RPBowMainSceneC* pScene);
extern "C" void fn_8032F6F8(RPBowMainFlags* pFlags);
extern "C" BOOL IsSceneEnd__18RPSportsWipeText3DFv(void* p);
extern "C" BOOL IsSceneCovered__18RPSportsWipeText3DFv(void* p);
extern "C" void fn_801F813C(RPBowSaveRecord* pRecord, int arg);
extern "C" void fn_80315990(u8 paused);
extern "C" void fn_8031B3F4(RPBowCamera* pCam);
extern "C" void fn_8031663C(RPBowObjManager* pMgr, CameraProjection* pProj,
                            RPBowCamera* pCam);
struct RPBowAimCircle;
extern "C" nw4r::math::VEC3 fn_8031FCB4(const RPBowAimCircle* pCircle);

extern u8 lbl_804BF9D8;

extern "C" void fn_8031641C(RPBowObjManager* pMgr, u32 state, f32 rate);
extern "C" void fn_80320EF8(void* pLaneData);
extern "C" void fn_8032F514(void* pGameMode);
extern "C" void fn_80320EFC(void* pLaneData);

extern "C" {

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

        fn_8031FDC4(pScene->pResult, 0, 1);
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

    if (pScene->timer > 10 && fn_80347AB4(pScene->pController)) {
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

    pScene->pCamTransform->fn_8031B3C0();
    fn_8031F28C(pScene->pResult, 0);
    nw4r::math::MTX34 mtx;
    fn_8031EFE4(&mtx, pScene->pResult);
    pScene->pLanes->pState->ballMtx = mtx;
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

/**
 * @brief Sets up the next player's turn and waits to start the throw
 */
void fn_8032E528(RPBowMainSceneC* pScene) {
    if (pScene->timer == 0) {
        SetCameraState(pScene->pCamTransform, 1);
        fn_8031FDC4(pScene->pHolder, 0, 1);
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

        fn_80347C9C(pScene->pController, pScene->pScore->VF_0xC());
        pScene->pHolder->player = pScene->pScore->VF_0xC();
        RPBowBallModel* pBall = pScene->pObjMgr->entities.balls[0];
        pBall->index = GetDirection(pScene->pController, pScene->pScore->VF_0xC());
        fn_8032B558((RPBowGameManagerC*)pScene, false);
    }

    BOOL next = FALSE;
    if (pScene->timer != 0 && fn_8034F570(lbl_804BFA00, 2)) {
        next = TRUE;
    }

    if (next) {
        pScene->mode = 2;
        pScene->timer = -1;
    }

    pScene->pCamTransform->fn_8031B3C0();
    fn_8031F28C(pScene->pHolder, 0);
    nw4r::math::MTX34 mtx;
    fn_8031EFE4(&mtx, pScene->pHolder);
    pScene->pLanes->pLanes[0]->throwContext.ballMtx = mtx;
}

/**
 * @brief Runs one frame of the Bowling game mode
 *
 * @return Whether the game has ended
 */
BOOL fn_8032EB10(RPBowMainSceneC* pScene) {
    pScene->pHolder->field_0x44 = gBowlingPhysicsData.field_1C;
    pScene->pOwner->field_0x4E8 = gBowlingPhysicsData.field_1C;
    pScene->pLanes->setLaneUnknownState(fn_80347B0C(pScene->pController));
    pScene->pFlags->field_0x7C = fn_80347B0C(pScene->pController);
    BOOL active = FALSE;
    lbl_804BF9E0 = true;
    lbl_804BF9D9 = 1;
    lbl_804BF9F8 = 0;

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
            fn_8032C39C(pScene);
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
                void* pSaveMgr = lbl_804BF740;
                for (i = 0; i < pScene->pScore->VF_0x8(); i++) {
                    fn_801F813C(fn_801F9390(pSaveMgr, i), 1);
                }

                RPBowMainFlags* pFlags = pScene->pFlags;
                pFlags->field_0xA = true;
                pFlags->pressed = false;
            }

            lbl_804BF9E0 = false;
            lbl_804BF9D9 = 0;
            lbl_804BF9F8 = 1;
            break;
        case 9:
            fn_8032B3D8(pScene);
            break;
        }

        pScene->timer++;
    } else {
        pScene->pCamTransform->fn_8031B3C0();
        fn_8031F28C(pScene->pHolder, 0);
    }

    if (pScene->mode < 4) {
        if (pScene->field_0x72 || pScene->mode == 0) {
            pScene->pActor->StartSound(0x39);
        } else {
            pScene->pActor->StartSound(0x3D);
        }

        pScene->pContext->setNpcStateFlags(0);
    } else {
        pScene->pContext->setNpcStateFlags(1);
    }

    if (pScene->mode == 5 || pScene->mode == 7) {
        fn_80315990(1);
    } else {
        fn_80315990(0);
    }

    pScene->pContext->updateNpcs();
    pScene->pLanes->updateBallsPhysics();
    pScene->pLanes->updateBallsMdl(pScene->pObjMgr);
    pScene->pCamTransform->ctSub.vec0 =
        fn_8031FCB4((const RPBowAimCircle*)pScene->pHolder);

    RPBowLane* pLane = pScene->pLanes->pLanes[0];
    RPBowCamera* pCam = pScene->pCamTransform;
    pCam->ctSub.target = nw4r::math::VEC3(
        pLane->throwContext.ballMtx._03, pLane->throwContext.ballMtx._13,
        pLane->throwContext.ballMtx._23);
    fn_8031B3F4(pScene->pCamTransform);

    pScene->pObjMgr->entities.alleyModels->mCurrentSlotIndex =
        IsPlayerCamera(pScene->pCamTransform) ? 0 : -1;

    if (pScene->mode == 5) {
        fn_8032B558((RPBowGameManagerC*)pScene,
                    pScene->pCamTransform->ctSub.unk_0xD8 ||
                        pScene->timer < 30);
    }

    if (pScene->mode == 7) {
        fn_8032B558((RPBowGameManagerC*)pScene,
                    pScene->pCamTransform->ctSub.unk_0xD8);
    }

    if (pScene->mode == 3) {
        fn_8032B558((RPBowGameManagerC*)pScene,
                    pScene->pCamTransform->ctSub.unk_0xD8 ||
                        pScene->field_0x70);
    }

    RPBowBallModel* pBall = pScene->pObjMgr->entities.balls[0];
    pBall->alpha = pScene->pCamTransform->fn_8031B388();
    pScene->pLanes->updateLaneItems(pScene->pCamTransform,
                                    pScene->pCamTransform->projection,
                                    pScene->pObjMgr,
                                    IsPlayerCamera(pScene->pCamTransform));
    fn_8031663C(pScene->pObjMgr, pScene->pCamTransform->projection,
                pScene->pCamTransform);
    fn_8032F6F8(pScene->pFlags);
    return pScene->mode == 8;
}

/**
 * @brief Resets the game state for a new game
 */
void fn_8032EFFC(RPBowGameManagerResetC* pMgr, int playerNum, u8 arg2,
                 const u8* pPlayerIds, u8 arg4, int, int lastFrame) {
    fn_80347BA8(pMgr->pControllers);

    RPBowScoreResetC* pScore = pMgr->pScore;
    pMgr->mode = 0;
    pMgr->timer = 0;
    pScore->pPlayerIds = pPlayerIds;
    pScore->frame = 0;
    pScore->throwNum = 0;
    pScore->player = 0;
    pScore->field_0x14 = 0;
    pScore->results[0] = pScore->results[1] = pScore->results[2] =
        pScore->results[3] = -1;
    pScore->field_0x48 = 10;
    pScore->lastFrame = lastFrame >= 0 ? lastFrame : 9;
    pScore->field_0x1C = 0;
    pScore->field_0x1D = 0;
    pScore->field_0x20 = 0;
    pScore->playerNum = playerNum;
    pScore->field_0x24 = arg4;

    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 11; j++) {
            pScore->frames[i][j].flagA = pScore->frames[i][j].flagB =
                pScore->frames[i][j].flagC = pScore->frames[i][j].flagD = 0;
        }
    }

    pMgr->pLanes->resetLanePinsAndAnimations();
    fn_803305D8(pMgr->pModeState);
    fn_8032F6C0(pMgr->pModeState, pMgr->pModeVal5, pMgr->pScore);
    fn_803231A4(pMgr->pOwner, pMgr->pControllers, pMgr->pHolder,
                pMgr->pLanes->pLanes[0], pMgr->field_0xC,
                *pPlayerIds, 0.0f);
    pMgr->pContext->linkNpcLanes(pMgr->pLanes, pMgr->pObjMgr);
    pMgr->pCamTransform->resetCameraTransform();
    pMgr->field_0x4C = arg2;

    for (int i = 0; i < playerNum; i++) {
        fn_80316B08(pMgr->pObjMgr, i, pPlayerIds[i]);
    }

    pMgr->pPlayerIds = pPlayerIds;

    for (int i = 0; i < 4; i++) {
        pMgr->pObjMgr->entities.playerLaneNpcs[i]->hideActiveBowler();
    }

    for (int i = 0; i < 4; i++) {
        pMgr->pObjMgr->entities.backgroundNpcs[i]->reset();
    }

    pMgr->pObjMgr->bDrawGroupA = 1;
    pMgr->pObjMgr->bDrawPropsActive = 1;
    pMgr->pObjMgr->setAlternateMode(0);
    pMgr->field_0x54 = 0;
    pMgr->field_0x71 = 0;
    pMgr->field_0x72 = 1;
    pMgr->field_0x5C = 0.0f;
    pMgr->field_0x58 = 0.0f;
    pMgr->pObjMgr->entities.balls[0]->index =
        reinterpret_cast<const int*>(pMgr->pControllers)[3];
    gGameStateFlag2_804BF9E9 = false;
    gGameStateFlag1_804BF9E8 = false;
}

/**
 * @brief Runs debug actions for the scene
 */
void fn_8032EA58(RPBowDebugSceneC* pScene, u32 state, int action) {
    if (action == 2) {
        fn_8031641C(pScene->pObjMgr, state,
                    pScene->pCamTransform->fn_8031B3C0());
    }

    if (state == 1 && action == 6) {
        pScene->pObjMgr->updateAllEntities();
        pScene->pLanes->tickNpcLanes();
        if (pScene->mode == 2) {
            fn_80320EF8(pScene->pLaneData);
        }
    }

    if (state == 4 && action == 3) {
        fn_8032F514(pScene->pGameMode);
        fn_80320EFC(pScene->pLaneData);
        pScene->pContext->debugPrintStates();
    }
}

/**
 * @brief Shows or hides the player lane NPCs and background NPCs
 */
void fn_8032B558(RPBowGameManagerC* pMgr, bool hide) {
    if (hide) {
        lbl_804BF9D8 = 0;
        pMgr->pObjMgr->entities.playerLaneNpcs[0]->isVisible = 0;
        pMgr->pObjMgr->entities.playerLaneNpcs[1]->isVisible = 0;
        pMgr->pObjMgr->entities.playerLaneNpcs[2]->isVisible = 0;
        pMgr->pObjMgr->entities.playerLaneNpcs[3]->isVisible = 0;
        pMgr->pObjMgr->entities.backgroundNpcs[0]->isVisible = false;
        pMgr->pObjMgr->entities.backgroundNpcs[1]->isVisible = false;
        pMgr->pObjMgr->entities.backgroundNpcs[2]->isVisible = false;
        pMgr->pObjMgr->entities.backgroundNpcs[3]->isVisible = false;
        pMgr->pObjMgr->bDrawGroupC = 1;
        pMgr->pObjMgr->entities.alleyModels->mSceneFlags = 5;
    } else {
        lbl_804BF9D8 = 1;
        for (int i = 0; i < 4; i++) {
            RPBowWaitPlayer* pNpc = pMgr->pObjMgr->entities.playerLaneNpcs[i];
            if (i != pMgr->pTurn->GetPlayer()) {
                pNpc->isVisible = 1;
            }
        }
        pMgr->pObjMgr->entities.backgroundNpcs[0]->isVisible = true;
        pMgr->pObjMgr->entities.backgroundNpcs[1]->isVisible = true;
        pMgr->pObjMgr->entities.backgroundNpcs[2]->isVisible = true;
        pMgr->pObjMgr->entities.backgroundNpcs[3]->isVisible = true;
        pMgr->pObjMgr->bDrawGroupC = 0;
        pMgr->pObjMgr->entities.alleyModels->mSceneFlags = 8;
    }

    pMgr->field_0x72 = hide;
}

/**
 * @brief Shows the results, saves the best scores and lets the player go on
 */
void fn_8032B6B4(RPBowResultSceneC* pScene) {
    if (pScene->timer == 0) {
        fn_801EE518(pScene->pSkill, 0);
        gGameStateFlag2_804BF9E9 = false;

        for (int i = 0; i < pScene->pScore->GetPlayerNum(); i++) {
            fn_801EF944(pScene->pSkill->pSkills, i,
                        fn_8032AFE4(reinterpret_cast<RPBowScoreManager*>(pScene->pScore), i,
                                    fn_801EFA00(pScene->pSkill->pSkills, i)));
        }

        for (int i = 0; i < pScene->pScore->GetPlayerNum(); i++) {
            RPBowSaveRecord* pRecord = fn_801F9390(lbl_804BF740, i);
            u16 best = fn_801F7E54(pRecord);
            u16 score =
                pScene->pScore->frames[i][pScene->pScore->lastFrame].total;

            if (best <= score) {
                fn_801F7E38(pRecord, score);
            }

            if (score == 300) {
                pRecord->hasPerfectGame = true;
                if (fn_801F7E1C(pRecord) < 0xFF) {
                    fn_801F7E00(pRecord, fn_801F7E1C(pRecord) + 1);
                }
            }

            if (best < score) {
                pScene->pScore->isNewBest[i] = true;
            } else {
                pScene->pScore->isNewBest[i] = false;
            }
        }

        fn_8031FDC4(pScene->pResult, 0, 1);

        RPBowLane* pLane = pScene->pLanes->pLanes[0];
        PinStatus status;
        status.pinBits[0] = status.pinBits[1] = status.pinBits[2] =
            status.pinBits[3] = -1;
        status.pinCount = 10;
        pLane->fn_80327330(&status);
        pScene->pLanes->pLanes[0]->throwContext.throwState = 0;
        pScene->pLanes->pLanes[0]->resetPinSetterState(0);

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
        pScene->pCamTransform->fn_8031B3C0();
        fn_8031F28C(pScene->pResult, 0);
        nw4r::math::MTX34 mtx;
        fn_8031EFE4(&mtx, pScene->pResult);
        pScene->pLanes->pLanes[0]->throwContext.ballMtx = mtx;
    }

    lbl_804BF9E0 = false;
    lbl_804BF9D9 = 0;
    lbl_804BF9F8 = 1;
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

        if (pScene->pScore->VF_0x10()) {
            RPBowRollInput* pInput = pScene->pInput;
            pInput->field_0x1E = true;
            pInput->pressed = false;
            pScene->field_0x64 = 1;
        } else if (!pScene->pScore->VF_0x18()) {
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
        gGameStateFlag1_804BF9E8 = true;
        gGameStateFlag2_804BF9E9 = true;
    }

    BOOL done = FALSE;
    if (((RPBowRollLane*)pScene->pLanes->pLanes[0])->field_0x1FF1 &&
        pScene->timer != 0 && !pScene->field_0x64) {
        if (pScene->pScore->VF_0x14()) {
            RPBowRollInput* pInput = pScene->pInput;
            u8 value = pScene->field_0x71;
            pInput->field_0x1F = true;
            pInput->field_0x2D = value;
            pInput->pressed = false;
        } else {
            RPBowRollInput* pInput = pScene->pInput;
            pInput->field_0x20 = true;
            pInput->pressed = false;
        }
    }

    if (pScene->pLanes->pLanes[0]->fn_80324B10()) {
        pScene->rollCount++;
        PinStatus* pPins = &pScene->pScore->pins;
        if (pPins->getStandingPinCount() == 0) {
            if (pScene->rollCount == 1) {
                gGameStateFlag2_804BF9E9 = false;
                ResetRollLane((RPBowRollLane*)pScene->pLanes->pLanes[0]);
                SetCameraState(pScene->pCamTransform, 11);
                pScene->rollTimer = 0;
            }

            if (pScene->rollCount == 2) {
                gGameStateFlag2_804BF9E9 = true;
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

    if (fn_80347AC4(pScene->pController)) {
        RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
            "SE_TR_Common_Sports_DemoSkipButton",
            fn_80347B0C(pScene->pController));
        RPSndAudioMgr::GetInstance()->startSystemSeWithRemote(
            "SE_TR_Common_Sports_DemoSkipButton_TVSP",
            fn_80347B0C(pScene->pController));
        pScene->pInput->field_0x30 = 0;
        done = TRUE;
    }

    if (done) {
        RPBowScoreRollC* pScore = pScene->pScore;
        if (pScore->isGameOver) {
            pScene->mode = 6;
            pScene->timer = -1;
        } else if (pScore->frame > pScore->lastFrame) {
            pScene->mode = 9;
            pScene->timer = -1;
        } else {
            if (fn_8032E2C4((RPBowScoreState*)pScore)) {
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
        pScene->pLanes->field_0x21 = 0;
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
        lbl_804BF9F0 = 1;
        lbl_804BF9F4++;
    }

    if (pScene->timer > 65) {
        if (fn_80347AC4(pScene->pController)) {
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

    pScene->pCamTransform->fn_8031B3C0();
    fn_8031F28C(pScene->pResult, 0);
}

void fn_8032EFF8() {}

int fn_8032E4B4(const RPBowFlagSet* pSet);

/**
 * @brief Checks whether the current throw follows an earlier one in the frame.
 * In the last frame, it also needs flags set in the earlier throw.
 */
BOOL fn_8032E2C4(RPBowScoreState* pState) {
    if (pState->frame == pState->lastFrame) {
        if (pState->throwNum == 0) {
            return FALSE;
        }

        if (pState->throwNum == 1 &&
            fn_8032E4B4(&pState->frames[pState->player][pState->frame]
                             .throws[0]) == 0) {
            return FALSE;
        }

        if (pState->throwNum == 2 &&
            fn_8032E4B4(&pState->frames[pState->player][pState->frame]
                             .throws[1]) == 0) {
            return FALSE;
        }

        return TRUE;
    }

    return pState->throwNum == 1;
}

/**
 * @brief Counts the set flags
 */
int fn_8032E4B4(const RPBowFlagSet* pSet) {
    int num = 0;
    for (int i = 0; i < pSet->count; i++) {
        if (pSet->words[i / 30] & (1 << (i % 30))) {
            num++;
        }
    }

    return num;
}

/**
 * @brief Counts the clear flags
 */
int fn_8032E43C(const RPBowFlagSet* pSet) {
    return pSet->count - fn_8032E4B4(pSet);
}

} // extern "C"

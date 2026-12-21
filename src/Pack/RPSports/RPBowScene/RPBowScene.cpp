#include <Pack/RPSports/RPBowScene/RPBowScene.h>

#include <Pack/RPSports/RPBowScene/RPBowAccAnalyzer.h>
#include <Pack/RPSports/RPBowScene/RPBowCamera.h>
#include <Pack/RPSports/RPBowScene/RPBowCameraData.h>
#include <Pack/RPSports/RPBowScene/RPBowDebugRecord.h>
#include <Pack/RPSports/RPBowScene/RPBowLane.h>
#include <Pack/RPSports/RPBowScene/RPBowLaneManager.h>
#include <Pack/RPSports/RPBowScene/RPBowNPCManager.h>
#include <Pack/RPSports/RPBowScene/RPBowObjManager.h>
#include <Pack/RPSports/RPBowScene/RPBowResourceManager.h>

#include <Pack/RPAudio.h>
#include <Pack/RPUtility.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsStaticMem.h>
#include <egg/core/eggDisposer.h>

// NOTE: No official symbols exist for this unit. It holds the bowling
// scene and many small virtual getters of its helper classes. Names are
// guesses.
// TODO: Only the small functions are decompiled. The getters' classes are
// not identified, so local structs model the fields they read.

// Set while the game is paused (read by the sound helpers)
extern "C" u8 lbl_804BF9A4;

// The interface of RPBowGetterA (vtable __vt__13IRPBowGetterA). The five
// getters below fill its slots.
class IRPBowGetterA {
public:
    virtual void* GetField34() = 0;
    virtual void* GetField10() = 0;
    virtual u8 GetField1C() = 0;
    virtual u8 GetField1D() = 0;
    virtual void* GetField20() = 0;
};

// A 0xD84-byte scene part (class not identified)
class RPBowGetterA : public IRPBowGetterA, public IRPSysHostIOSocket {
public:
    virtual ~RPBowGetterA();

    u8 _08[0x8];
    void* field_0x10; // at 0x10
    u8 _14[0x8];
    u8 field_0x1C;    // at 0x1C
    u8 field_0x1D;    // at 0x1D
    u8 _1E[0x2];
    void* field_0x20; // at 0x20
    u8 _24[0x10];
    void* field_0x34; // at 0x34
};

struct RPBowGetterB {
    u8 _00[0x4];
    void* field_0x4;    // at 0x4
    u8 _08[0x3C8];
    u8 field_0x3D0;     // at 0x3D0
    u8 field_0x3D1;     // at 0x3D1
    u8 _3D2[0x2];
    void* field_0x3D4;  // at 0x3D4
    void* field_0x3D8;  // at 0x3D8
};

struct RPBowGetterC {
    u8 _00[0x4];
    void* field_0x4;  // at 0x4
    u8 _08[0xD0];
    void* field_0xD8; // at 0xD8
};

// A scene part with a virtual destructor (class not identified)
class RPBowSceneHelper {
public:
    virtual ~RPBowSceneHelper();
};

// A sound effect setter shared by the sports scenes (its vtable,
// lbl_803C3860, is in the Tennis split)
class RPSportsFxSetter : public EGG::Disposer {
public:
    virtual ~RPSportsFxSetter() {}
    virtual void Apply(int arg) = 0; // at 0xC

    int field_0x10;   // at 0x10
    void* pAudioMgr;  // at 0x14
};

// The bowling scene's sound effect setter
class RPBowFxSetter : public RPSportsFxSetter {
public:
    virtual ~RPBowFxSetter();
    virtual void Apply(int arg);
};

// The scene's sound state (scene offset 0xA0, 0x538 bytes; set up by
// fn_80323228). The name is a guess.
class RPBowSoundManager : public IRPSysHostIOSocket {
public:
    virtual ~RPBowSoundManager();

    u8 _04[0x534];
};

// The layout set singleton (in RPBowLayoutManager) and its destroy
// function, DestroyInstance in our old layout
extern "C" void* lbl_804BFA00;
extern "C" void fn_80350098();

// The scene parts reset when a game restarts
// One of the five Bowling game modes
class IRPBowGameMode {
public:
    virtual void Start(s32 playerNum, u8 arg2, bool* pFlags, u8 arg4, s32 arg5,
                       s32 arg6, bool arg7) = 0; // at 0x8
    virtual void VF_0xC() = 0;                   // at 0xC
    virtual void VF_0x10() = 0;                  // at 0x10
    virtual void End() = 0;                      // at 0x14
};

struct RPBowSceneRoot {
    u8 _00[0xA4];
    RPBowLaneManager* pLanes;       // at 0xA4
    RPBowLane* pLaneA;                  // at 0xA8
    RPBowLane* pLaneB;                  // at 0xAC
    u8 _B0[0x4];
    IRPBowGameMode* pModes[5];            // at 0xB4
    u8 _C8[0x14];
    RPBowSceneHelper* pHelper;            // at 0xDC
    u8 _E0[0x4];
    void* pSwing;                         // at 0xE4
    f32 field_0xE8;                       // at 0xE8
    RPBowCamera* pCamTransform;  // at 0xEC
    RPBowCameraData* pCamController; // at 0xF0
    RPBowObjManager* pObjMgr;     // at 0xF4
    void* pGameMode;                      // at 0xF8
    u8 _FC[0x10];
    bool field_0x10C[4];                  // at 0x10C
    u8 field_0x110;                       // at 0x110
    u8 _111[0x1];
    u8 field_0x112;                       // at 0x112
    u8 _113[0x5];
    s32 field_0x118;                      // at 0x118
    s32 field_0x11C;                      // at 0x11C
    IRPBowGameMode* pMode;                // at 0x120
    s32 field_0x124;                      // at 0x124
    u8 field_0x128;                       // at 0x128
    s32 field_0x12C;                      // at 0x12C
    s32 field_0x130;                      // at 0x130
    u8 _134[0x4];
    bool field_0x138;                     // at 0x138
};


extern "C" void* lbl_804BF740;
extern "C" s32 fn_801F9410(void* pMgr);
extern "C" void* fn_801F9390(void* pMgr, s32 playerNo);
extern "C" BOOL fn_801F8494(void* pPlayer);
extern u8 lbl_804BF998;

extern "C" void fn_8031EB70(void* pSwing);
extern "C" void fn_803305D8(void* pGameMode);
extern "C" void fn_8034FA68(void* pLayout);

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

/**
 * @brief Sets the two epsilon limits and clears the two values after them
 */
LaneContextSubClassB::LaneContextSubClassB() {
    ThrowContext.field_0x90 = 1.1920929e-7f;
    ThrowContext.field_0x94 = 1.1920929e-7f;
    ThrowContext.field_0x98 = 0.0f;
    ThrowContext.field_0x9C = 0.0f;
}

RPBowLane::~RPBowLane() {}

// TODO: The destructors of RPBowCameraData (fn_8031557C), RPBowNPCManager
// (fn_803155D4) and RPBowLaneManager (fn_8031562C) go here. They need those
// classes to derive from IRPSysHostIOSocket with a virtual destructor in
// place of their raw vtable pointer or padding at 0x0.

RPBowObjManager::~RPBowObjManager() {}

RPBowAccAnalyzer::~RPBowAccAnalyzer() {}

RPBowSoundManager::~RPBowSoundManager() {}

RPBowGetterA::~RPBowGetterA() {}

RPBowFxSetter::~RPBowFxSetter() {}

RPBowScene::~RPBowScene() {}

extern "C" {

void fn_80313E68(RPBowSceneRoot* pRoot);

/**
 * @brief Ends the current game mode and starts another
 */
void fn_80313CCC(RPBowSceneRoot* pRoot, s32 mode) {
    pRoot->field_0x118 = mode;

    if (pRoot->pMode != NULL) {
        pRoot->pMode->End();
        fn_80313E68(pRoot);
        pRoot->pMode = NULL;
    }

    if (mode == 0) {
        pRoot->pMode = pRoot->pModes[0];
        pRoot->pMode->Start(pRoot->field_0x124, pRoot->field_0x128,
                            pRoot->field_0x10C, pRoot->field_0x110,
                            pRoot->field_0x12C, pRoot->field_0x130,
                            pRoot->field_0x138);
    }

    if (mode == 1) {
        pRoot->pMode = pRoot->pModes[1];
        pRoot->pMode->Start(pRoot->field_0x124, pRoot->field_0x128,
                            pRoot->field_0x10C, pRoot->field_0x110,
                            pRoot->field_0x12C, pRoot->field_0x130,
                            pRoot->field_0x138);
    }

    if (mode == 2) {
        pRoot->pMode = pRoot->pModes[2];
        pRoot->pMode->Start(pRoot->field_0x124, pRoot->field_0x128,
                            pRoot->field_0x10C, pRoot->field_0x110,
                            pRoot->field_0x12C, pRoot->field_0x130,
                            pRoot->field_0x138);
    }

    if (mode == 3) {
        pRoot->pMode = pRoot->pModes[3];
        pRoot->pMode->Start(pRoot->field_0x124, pRoot->field_0x128,
                            pRoot->field_0x10C, pRoot->field_0x110,
                            pRoot->field_0x12C, pRoot->field_0x130,
                            pRoot->field_0x138);
    }

    if (mode == 4) {
        pRoot->pMode = pRoot->pModes[4];
        pRoot->pMode->Start(pRoot->field_0x124, pRoot->field_0x128,
                            pRoot->field_0x10C, pRoot->field_0x110,
                            pRoot->field_0x12C, pRoot->field_0x130,
                            pRoot->field_0x138);
    }

    lbl_804BF998 = pRoot->field_0x112;
}

/**
 * @brief Resets the scene for a new game
 */
void fn_80313E68(RPBowSceneRoot* pRoot) {
    fn_8031EB70(pRoot->pSwing);
    pRoot->pCamTransform->resetCameraTransform();
    pRoot->pObjMgr->resetAllEntities();
    fn_803305D8(pRoot->pGameMode);

    if (pRoot->pLaneA != NULL) {
        RPBowLane* pLane = pRoot->pLaneA;
        PinStatus status;
        status.pinBits[3] = -1;
        status.pinBits[2] = -1;
        status.pinBits[1] = -1;
        status.pinBits[0] = -1;
        status.pinCount = 10;

        pLane->fn_80327330(&status);
        pRoot->pLaneA->resetPinSetterState(0);
        pRoot->pLaneA->fn_803277B4();
    }

    if (pRoot->pLaneB != NULL) {
        RPBowLane* pLane = pRoot->pLaneB;
        PinStatus status;
        status.pinBits[3] = -1;
        status.pinBits[2] = -1;
        status.pinBits[1] = -1;
        status.pinBits[0] = -1;
        status.pinCount = 10;

        pLane->fn_80327330(&status);
        pRoot->pLaneB->resetPinSetterState(0);
        pRoot->pLaneB->fn_803277B4();
    }

    if (pRoot->pLanes != NULL) {
        pRoot->pLanes->resetLanePinsAndAnimations();
        pRoot->pLanes->initializeBallManagerLanes();
    }

    pRoot->pCamController->resetCameraController();
    fn_8034FA68(lbl_804BFA00);
}

/**
 * @brief Resets the scene and applies the game setup
 */
void fn_80313F60(RPBowSceneRoot* pRoot) {
    fn_80313E68(pRoot);
    pRoot->pMode = NULL;
    pRoot->field_0xE8 = 3.4f;
    pRoot->field_0x11C = 0;

    if (lbl_804BF740 != NULL) {
        pRoot->field_0x124 = fn_801F9410(lbl_804BF740);
        if (pRoot->field_0x124 < 1) {
            pRoot->field_0x124 = 1;
        }
    }

    for (int i = 0; i < 4; i++) {
        void* pPlayer = fn_801F9390(lbl_804BF740, i);
        if (pPlayer != NULL) {
            pRoot->field_0x10C[i] = !fn_801F8494(pPlayer);
        }
    }

    if (RPSportsStaticMem::instance() != NULL) {
        if (RPSportsStaticMem::instance()->GetMode() == 0 || RPSportsStaticMem::instance()->GetMode() == 1) {
            pRoot->field_0x124 = 1;
            if (RPSportsStaticMem::instance()->GetMode() == 0) {
                pRoot->field_0x138 = 1;
            } else {
                pRoot->field_0x138 = 0;
            }

            switch (RPSportsStaticMem::instance()->mUnkC) {
            case 0:
                fn_80313CCC(pRoot, 3);
                break;
            case 1:
                fn_80313CCC(pRoot, 1);
                break;
            case 2:
                fn_80313CCC(pRoot, 2);
                break;
            }
        } else {
            fn_80313CCC(pRoot, 0);
        }
    }
}

/**
 * @brief Destroys the scene's singletons when the scene exits
 */
void fn_803140B4(RPBowSceneRoot* pRoot) {
    delete pRoot->pHelper;
    RPBowResourceManager::DestroyInstance();
    RP_DEBUG_STUB_4::DestroyInstance();
    fn_80350098();
    RPSndAudioMgr::instance()->changeScene();
}

/**
 * @brief Destroys a helper that has no destructor of its own
 */
void* fn_80315790(void* p, short del) {
    if (p != NULL && del > 0) {
        operator delete(p);
    }

    return p;
}

int fn_80315914() {
    return 0;
}

int fn_8031590C() {
    return 0;
}

int fn_80315904() {
    return 0;
}

void* fn_803158FC(void* /* pThis */, void* pArg) {
    return pArg;
}

void* fn_803158F4(RPBowGetterC* p) {
    return p->field_0xD8;
}

void* fn_803158EC(RPBowGetterC* p) {
    return p->field_0x4;
}

void* fn_803158E4(RPBowGetterB* p) {
    return p->field_0x3D4;
}

u8 fn_803158DC(RPBowGetterB* p) {
    return p->field_0x3D1;
}

u8 fn_803158D4(RPBowGetterB* p) {
    return p->field_0x3D0;
}

void* fn_803158CC(RPBowGetterB* p) {
    return p->field_0x3D8;
}

void* fn_803158C4(RPBowGetterB* p) {
    return p->field_0x4;
}

void* fn_803158BC(RPBowGetterA* p) {
    return p->field_0x20;
}

u8 fn_803158B4(RPBowGetterA* p) {
    return p->field_0x1D;
}

u8 fn_803158AC(RPBowGetterA* p) {
    return p->field_0x1C;
}

void* fn_803158A4(RPBowGetterA* p) {
    return p->field_0x10;
}

void* fn_8031589C(RPBowGetterA* p) {
    return p->field_0x34;
}

} // extern "C"

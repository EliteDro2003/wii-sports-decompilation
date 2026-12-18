#include <Pack/RPSports/RPBowScene/bowling.h>
#include <Pack/RPSports/RPBowScene/RPBowScene.h>

#include <Pack/RPAudio.h>
#include <Pack/RPUtility.h>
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

// The scene parts reset when a game restarts
struct RPBowSceneRoot {
    u8 _00[0xA4];
    RPBowGlobalLaneManager* pLanes;       // at 0xA4
    LaneContext* pLaneA;                  // at 0xA8
    LaneContext* pLaneB;                  // at 0xAC
    u8 _B0[0x2C];
    RPBowSceneHelper* pHelper;            // at 0xDC
    u8 _E0[0x4];
    void* pSwing;                         // at 0xE4
    u8 _E8[0x4];
    RPBowCameraTransform* pCamTransform;  // at 0xEC
    RPBowCameraController* pCamController; // at 0xF0
    RPBowSceneObjectManager* pObjMgr;     // at 0xF4
    void* pGameMode;                      // at 0xF8
};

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

LaneContext::~LaneContext() {}

RPBowCameraController::~RPBowCameraController() {}

RPBowManagerContext::~RPBowManagerContext() {}

RPBowGlobalLaneManager::~RPBowGlobalLaneManager() {}

RPBowSceneObjectManager::~RPBowSceneObjectManager() {}

RPBowSwingTrack::~RPBowSwingTrack() {}

RPBowSoundManager::~RPBowSoundManager() {}

RPBowGetterA::~RPBowGetterA() {}

RPBowFxSetter::~RPBowFxSetter() {}

RPBowScene::~RPBowScene() {}

extern "C" {

/**
 * @brief Resets the scene for a new game
 */
void fn_80313E68(RPBowSceneRoot* pRoot) {
    fn_8031EB70(pRoot->pSwing);
    pRoot->pCamTransform->ResetCameraTransform();
    pRoot->pObjMgr->ResetAllEntities();
    fn_803305D8(pRoot->pGameMode);

    if (pRoot->pLaneA != NULL) {
        LaneContext* pLane = pRoot->pLaneA;
        PinStatus status;
        status.pinBits[3] = -1;
        status.pinBits[2] = -1;
        status.pinBits[1] = -1;
        status.pinBits[0] = -1;
        status.pinCount = 10;

        pLane->fn_80327330(&status);
        pRoot->pLaneA->ResetPinSetterState(0);
        pRoot->pLaneA->fn_803277B4();
    }

    if (pRoot->pLaneB != NULL) {
        LaneContext* pLane = pRoot->pLaneB;
        PinStatus status;
        status.pinBits[3] = -1;
        status.pinBits[2] = -1;
        status.pinBits[1] = -1;
        status.pinBits[0] = -1;
        status.pinCount = 10;

        pLane->fn_80327330(&status);
        pRoot->pLaneB->ResetPinSetterState(0);
        pRoot->pLaneB->fn_803277B4();
    }

    if (pRoot->pLanes != NULL) {
        pRoot->pLanes->ResetLanePinsAndAnimations();
        pRoot->pLanes->InitializeBallManagerLanes();
    }

    pRoot->pCamController->ResetCameraController();
    fn_8034FA68(lbl_804BFA00);
}

/**
 * @brief Destroys the scene's singletons when the scene exits
 */
void fn_803140B4(RPBowSceneRoot* pRoot) {
    delete pRoot->pHelper;
    RPBowExcelData::DestroyInstance();
    RP_DEBUG_STUB_4::DestroyInstance();
    RPBowLayoutSet::DestroyInstance();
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

void fn_80315990(u8 paused) {
    lbl_804BF9A4 = paused;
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

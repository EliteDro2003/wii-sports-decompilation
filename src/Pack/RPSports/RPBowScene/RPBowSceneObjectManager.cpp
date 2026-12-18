#include <Pack/RPSports/RPBowScene/bowling.h>
#include <Pack/RPGraphics.h>

// TODO: Only the small methods are decompiled.

// Updates the render matrix (in RPUtlLytBase)
extern "C" void fn_801C3574(nw4r::math::MTX34* pMtx);
// Enable and disable a render view in a model scene (in RPGrpModelScene)
extern "C" void fn_801B1A94(RPGrpModelScene* pScene, void* pView);
extern "C" void fn_801B1AAC(RPGrpModelScene* pScene, void* pView);

namespace {

// Every scene entity derives from IRPSysHostIOSocket and updates through
// its first own virtual
class RPBowSceneEntity : public IRPSysHostIOSocket {
public:
    virtual void Update();             // at 0x14
    virtual void fn_18();              // at 0x18
    virtual void SetActive(bool on);   // at 0x1C
    virtual void SetXluDraw(bool on);  // at 0x20
};

// The private XluSnap pointers of the draw path manager and its path
struct RPBowDrawPathManagerView {
    u8 pad_0x0[0x20];
    RPGrpDrawPath* pXluSnap; // at 0x20
};

// The fade fields of EGG::DrawPathXluSnap, which are private there
struct RPBowXluSnapView {
    u8 pad_0x0[0x7C];
    u8 flags; // at 0x7C
    u8 alpha; // at 0x7D
};

struct RPBowXluSnapPathView {
    u8 pad_0x0[0xC];
    RPBowXluSnapView* pXluSnap; // at 0xC
};

// The same entities seen through their reset virtual
class RPBowResettableEntity {
public:
    virtual ~RPBowResettableEntity(); // at 0x8
    virtual void Reset();             // at 0xC
};

struct RPBowResettableList {
    void* vtable;                         // at 0x0
    RPBowResettableEntity* entities[120]; // at 0x4
};

// The entity pointers in SceneEntities, as one array
struct RPBowSceneEntityList {
    void* vtable;                    // at 0x0
    RPBowSceneEntity* entities[120]; // at 0x4
};

} // namespace

/**
 * @brief Swaps which render view the main model scene uses
 */
void RPBowSceneObjectManager::SetAlternateMode(u8 flag) {
    isAlternateMode = flag;

    if (isAlternateMode) {
        fn_801B1A94(RPGrpModelManager::GetCurrent()->GetModelScene(0),
                    pRenderViewA);
        fn_801B1AAC(RPGrpModelManager::GetCurrent()->GetModelScene(0),
                    pRenderViewB);
    } else {
        fn_801B1A94(RPGrpModelManager::GetCurrent()->GetModelScene(0),
                    pRenderViewB);
        fn_801B1AAC(RPGrpModelManager::GetCurrent()->GetModelScene(0),
                    pRenderViewA);
    }
}

void RPBowSceneObjectManager::fn_80316B04() {}

/**
 * @brief Updates the render matrix
 */
nw4r::math::MTX34*
RPBowSceneObjectManager::ProcessCamera(CameraProjection* /* proj */,
                                       RPBowCameraTransform* /* transform */) {
    fn_801C3574(renderMatrix);
    return renderMatrix;
}

/**
 * @brief Resets every scene entity and the draw flags
 */
void RPBowSceneObjectManager::ResetAllEntities() {
    RPBowResettableList* pList = reinterpret_cast<RPBowResettableList*>(this);

    for (int i = 0; i < 120; i++) {
        if (pList->entities[i] != NULL) {
            pList->entities[i]->Reset();
        }
    }

    isAlternateMode = false;
    bDrawPropsActive = false;
    bDrawGroupA = false;
    bDrawGroupB = true;
    bDrawGroupC = true;
}

void RPBowSceneObjectManager::fn_80316A44() {}

void RPBowSceneObjectManager::fn_80316638() {}

/**
 * @brief Updates every scene entity
 */
void RPBowSceneObjectManager::UpdateAllEntities() {
    RPBowSceneEntityList* pList =
        reinterpret_cast<RPBowSceneEntityList*>(this);

    for (int i = 0; i < 120; i++) {
        if (pList->entities[i] != NULL) {
            pList->entities[i]->Update();
        }
    }
}

/**
 * @brief Switches the scene between normal and fading draw. While fading,
 * the lane and the first ball draw translucent, and the XluSnap pass gets
 * the fade alpha.
 */
extern "C" void fn_8031641C(RPBowSceneObjectManager* pMgr, u32 state,
                            f32 rate) {
    RPGrpDrawPath* pPath;
    if (state != 1) {
        for (int i = 0; i < 120; i++) {
            if (reinterpret_cast<RPBowSceneEntityList*>(pMgr)->entities[i] != NULL) {
                reinterpret_cast<RPBowSceneEntityList*>(pMgr)->entities[i]->SetActive(false);
            }
        }
        return;
    }

    for (int i = 0; i < 120; i++) {
        if (reinterpret_cast<RPBowSceneEntityList*>(pMgr)->entities[i] != NULL) {
            reinterpret_cast<RPBowSceneEntityList*>(pMgr)->entities[i]->SetActive(true);
            reinterpret_cast<RPBowSceneEntityList*>(pMgr)->entities[i]->SetXluDraw(false);
        }
    }

    if (state == 1 && rate < 0.95f) {
        reinterpret_cast<RPBowSceneEntityList*>(pMgr)->entities[1]->SetXluDraw(true);
        reinterpret_cast<RPBowSceneEntityList*>(pMgr)->entities[11]->SetXluDraw(true);
    }

    pPath = reinterpret_cast<RPBowDrawPathManagerView*>(
        RPGrpModelManager::GetCurrent()->GetDrawPathManager(0))->pXluSnap;

    if (state == 1 && rate < 0.95f) {
        pPath->On();
        reinterpret_cast<RPBowXluSnapPathView*>(pPath)->pXluSnap->alpha =
            255.0f * rate;
        reinterpret_cast<RPBowXluSnapPathView*>(pPath)->pXluSnap->flags |= 4;
    } else {
        pPath->Off();
        reinterpret_cast<RPBowXluSnapPathView*>(pPath)->pXluSnap->alpha = 0;
    }
}

void RPBowSceneObjectManager::fn_803165D4() {}

void RPBowSceneObjectManager::fn_803165D0() {}

/**
 * @brief Sets reverse culling on a lane NPC's Mii models and stores the flag
 */
extern "C" void fn_80316B08(RPBowSceneObjectManager* pMgr, int idx, u8 value) {
    RPSysKokeshi* pReal;
    RPSysKokeshi* pReflection;
    RPBowLaneDataHolder* pHolder = pMgr->entities.laneData;
    pReal = pHolder->mGroups[idx].realKokeshi;
    pReflection = pHolder->mGroups[idx].reflectionKokeshi;

    if (!value) {
        pReal->GetBodyModel()->SetReverseCulling(true);
        pReflection->GetBodyModel()->SetReverseCulling(true);
        pReflection->GetNigaoeModel()->SetReverseCulling(true);
    } else {
        pReal->GetBodyModel()->SetReverseCulling(false);
        pReflection->GetBodyModel()->SetReverseCulling(false);
        pReflection->GetNigaoeModel()->SetReverseCulling(true);
    }

    pHolder->mFlags[idx] = value;
}

/**
 * @brief Base of the Bowling scene entities. Its other virtuals are the empty
 * stubs listed under RPBowSceneObjectManager in the symbol map.
 * @note The name is a guess; no official symbol exists.
 */
class RPBowSceneEntityBase : public RP_DEBUG_STUB_1 {
public:
    virtual ~RPBowSceneEntityBase();
};

RPBowSceneEntityBase::~RPBowSceneEntityBase() {}

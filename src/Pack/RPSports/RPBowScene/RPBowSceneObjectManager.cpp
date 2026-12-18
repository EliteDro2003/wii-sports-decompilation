#include <Pack/RPSports/RPBowScene/bowling.h>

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
    virtual void Update(); // at 0x14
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

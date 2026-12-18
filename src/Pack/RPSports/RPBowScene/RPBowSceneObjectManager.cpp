#include <Pack/RPSports/RPBowScene/bowling.h>
#include <Pack/RPGraphics.h>

// TODO: Only the small methods are decompiled.

// Updates the render matrix (in RPUtlLytBase)
extern "C" void fn_801C3574(nw4r::math::MTX34* pMtx, CameraProjection* pProj,
                            RPBowCameraTransform* pCam);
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

// Every scene entity seen through its draw virtual
class RPBowDrawable {
public:
    virtual ~RPBowDrawable();                      // at 0x8
    virtual void VF_0x0C();                        // at 0xC
    virtual void Draw(nw4r::math::MTX34* pViewMtx); // at 0x10
};

// SceneEntities with every entity as a drawable
struct RPBowDrawableEntities {
    void* vtable;                        // at 0x0
    RPBowDrawable* alleyModels;          // at 0x4
    RPBowDrawable* laneData;             // at 0x8
    RPBowDrawable* trajectoryGuide;      // at 0xC
    RPBowDrawable* primaryProp;          // at 0x10
    RPBowDrawable* pinManagers[7];       // at 0x14
    RPBowDrawable* balls[7];             // at 0x30
    RPBowDrawable* npcs[18];             // at 0x4C
    RPBowDrawable* playerLaneNpcs[4];    // at 0x94
    RPBowDrawable* setters[7];           // at 0xA4
    RPBowDrawable* environmentProps[64]; // at 0xC0
    RPBowDrawable* ballReturns[4];       // at 0x1C0
    RPBowDrawable* backgroundNpcs[4];    // at 0x1D0
};

// The scene's pan camera; its vtable sits after 0x14 bytes of members
class RPBowPanCamera {
public:
    u8 pad_0x0[0x14];
    virtual ~RPBowPanCamera(); // at 0x8
    virtual void VF_0x0C();
    virtual void VF_0x10();
    virtual void VF_0x14();
    virtual void VF_0x18();
    virtual void Update();     // at 0x1C
    u8 pad_0x18[0x60];
    nw4r::math::VEC3 offset;   // at 0x78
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
RPBowSceneObjectManager::ProcessCamera(CameraProjection* proj,
                                       RPBowCameraTransform* transform) {
    fn_801C3574(renderMatrix, proj, transform);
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

/**
 * @brief Pans the camera with the first ball, then draws each entity group
 * whose draw flags are set
 *
 * TODO: Near-miss. Only the stack slots of the three VEC3 temporaries differ:
 * the original puts the ball position lowest (0x8), then the else-branch
 * offset (0x14), then the if-branch offset (0x20).
 */
extern "C" void fn_8031663C(RPBowSceneObjectManager* pMgr,
                            CameraProjection* pProj,
                            RPBowCameraTransform* pCam) {
    RPBowDrawableEntities* pList =
        reinterpret_cast<RPBowDrawableEntities*>(pMgr);

    if (pMgr->isAlternateMode) {
        nw4r::math::MTX34& rMtx = pMgr->entities.balls[0]->mtx;
        nw4r::math::VEC3 ballPos(rMtx._03, rMtx._13, rMtx._23);
        f32 ratio = ballPos.x / pMgr->panBoundary;

        if (ratio < -1.0f) {
            ratio = -1.0f;
        }
        if (ratio > 1.0f) {
            ratio = 1.0f;
        }

        reinterpret_cast<RPBowPanCamera*>(pMgr->cameraData)->offset =
            nw4r::math::VEC3(ratio * pMgr->panScale, -0.5f, 0.2f);
    } else {
        reinterpret_cast<RPBowPanCamera*>(pMgr->cameraData)->offset =
            nw4r::math::VEC3(0.0f, -0.5f, 0.2f);
    }

    reinterpret_cast<RPBowPanCamera*>(pMgr->cameraData)->Update();
    static_cast<RPBowPanCamera*>(pMgr->pPanController)->Update();

    fn_801C3574(pMgr->renderMatrix, pProj, pCam);

    if (pList->alleyModels != NULL && pMgr->bDrawLane) {
        pList->alleyModels->Draw(pMgr->renderMatrix);
    }

    for (int i = 0; i < 7 && pMgr->bDrawBalls; i++) {
        if (pList->balls[i] != NULL) {
            pList->balls[i]->Draw(pMgr->renderMatrix);
        }
    }

    if (pMgr->bDrawGroupA) {
        for (int i = 0; i < 18 && pMgr->bDrawNpcs; i++) {
            if (pList->npcs[i] != NULL) {
                pList->npcs[i]->Draw(pMgr->renderMatrix);
            }
        }

        for (int i = 0; i < 4 && pMgr->bDrawNpcs; i++) {
            if (pList->playerLaneNpcs[i] != NULL) {
                pList->playerLaneNpcs[i]->Draw(pMgr->renderMatrix);
            }
        }

        for (int i = 0; i < 4 && pMgr->bDrawBallReturns; i++) {
            if (pList->ballReturns[i] != NULL) {
                pList->ballReturns[i]->Draw(pMgr->renderMatrix);
            }
        }

        for (int i = 0; i < 4 && pMgr->bDrawNpcs; i++) {
            if (pList->backgroundNpcs[i] != NULL) {
                pList->backgroundNpcs[i]->Draw(pMgr->renderMatrix);
            }
        }
    }

    if (pMgr->bDrawGroupC && pMgr->bDrawProps) {
        if (pMgr->isAlternateMode) {
            if (pList->primaryProp != NULL) {
                pList->primaryProp->Draw(pMgr->renderMatrix);
            }
        } else if (pMgr->bDrawPropsActive && pList->pinManagers[0] != NULL) {
            for (int i = 0; i < 7; i++) {
                pList->pinManagers[i]->Draw(pMgr->renderMatrix);
            }
        }
    }

    if (pMgr->bDrawGroupB) {
        for (int i = 0; i < 7 && pMgr->bDrawPinSetters; i++) {
            if (pList->setters[i] != NULL) {
                pList->setters[i]->Draw(pMgr->renderMatrix);
            }
        }
    }

    if (pMgr->bDrawEnv) {
        for (int i = 0; i < 64; i++) {
            if (pList->environmentProps[i] != NULL) {
                pList->environmentProps[i]->Draw(pMgr->renderMatrix);
            }
        }
    }

    if (pList->trajectoryGuide != NULL) {
        pList->trajectoryGuide->Draw(pMgr->renderMatrix);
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

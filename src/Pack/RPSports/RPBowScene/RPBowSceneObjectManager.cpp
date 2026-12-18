#include <Pack/RPSports/RPBowScene/bowling.h>

// TODO: Only the small methods are decompiled.

// Updates the render matrix (in RPUtlLytBase)
extern "C" void fn_801C3574(nw4r::math::MTX34* pMtx);

namespace {

// Every scene entity derives from IRPSysHostIOSocket and updates through
// its first own virtual
class RPBowSceneEntity : public IRPSysHostIOSocket {
public:
    virtual void Update(); // at 0x14
};

// The entity pointers in SceneEntities, as one array
struct RPBowSceneEntityList {
    void* vtable;                    // at 0x0
    RPBowSceneEntity* entities[120]; // at 0x4
};

} // namespace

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

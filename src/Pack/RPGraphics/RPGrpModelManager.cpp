// NOTE: The include order decides the order of the virtual function tables.
#include <Pack/RPGraphics/RPGrpModelMisc.h>
#include <Pack/RPGraphics/RPGrpModelManager.h>

#include <Pack/RPGraphics.h>

#include <egg/core.h>
#include <egg/gfxe.h>

RPGrpModelManager* RPGrpModelManager::spCurrent = NULL;

/**
 * @brief Constructor
 *
 * @param pAllocator Allocator for models
 * @param pSceneAllocator Allocator for model scenes
 */
RPGrpModelManager::RPGrpModelManager(EGG::Allocator* pAllocator,
                                     EGG::Allocator* pSceneAllocator)
    : mpAllocator(pAllocator),
      mpSceneAllocator(pSceneAllocator),
      mIsPause(false) {

    RPGrpModel::ClearGenList();

    mpModelResManager = new RPGrpModelResManager();
    mpModelResManager->Configure();

    for (int i = 0; i < MAX_SCENE; i++) {
        mpModelScenes[i] = NULL;
    }

    mpModelMisc = new RPGrpModelMisc();
}

/**
 * @brief Makes this manager the active instance
 */
void RPGrpModelManager::BecomeCurrent() {
    spCurrent = this;
    mpModelResManager->BecomeCurrent();
    RPGrpModel::SetAllocator(mpAllocator);
    RPGrpModel::ClearEntryList();
    RPGrpModelScene::SetAllocator(mpSceneAllocator);
    EGG::G3DUtility::setAllocator(mpAllocator);
}

/**
 * @brief Creates a model scene
 *
 * @param scene Model scene ID
 * @param pathFlags Draw paths to create (see RPGrpDrawPathManager)
 * @param viewNum Number of renderer views
 * @param pLightManager Light manager (or NULL to create a new one)
 * @param pFogManager Fog manager (or NULL to create a new one)
 */
void RPGrpModelManager::CreateModelScene(u8 scene, u32 pathFlags, u8 viewNum,
                                         RPGrpLightManager* pLightManager,
                                         RPGrpFogManager* pFogManager) {

    mpModelScenes[scene] =
        new RPGrpModelScene(pathFlags, viewNum, pLightManager, pFogManager);
}

/**
 * @brief Empties the draw lists of all scenes
 */
void RPGrpModelManager::PreCalculate() {
    for (int i = 0; i < MAX_SCENE; i++) {
        if (mpModelScenes[i] != NULL) {
            mpModelScenes[i]->ClearDrawList();
        }
    }
}

/**
 * @brief Calculates the animation and world matrices of all scenes
 */
inline void RPGrpModelManager::CalcSceneViews() {
    for (int i = 0; i < MAX_SCENE; i++) {
        if (mpModelScenes[i] != NULL) {
            mpModelScenes[i]->CalcView();
        }
    }
}

/**
 * @brief Calculates all scenes and builds their draw lists
 */
void RPGrpModelManager::PostCalculate() {
    if (mIsPause) {
        return;
    }

    CalcSceneViews();

    if (RPGrpModel::GetEntryTail() != NULL) {
        RPGrpModel::GetEntryTail()->SetEntryNext(NULL);

        for (RPGrpModel* pIt = RPGrpModel::GetEntryHead(); pIt != NULL;
             pIt = pIt->GetEntryNext()) {

            mpModelScenes[pIt->GetDrawScene()]->AppendModel(pIt);
        }

        RPGrpModel::ClearEntryList();
    }

    for (int i = 0; i < MAX_SCENE; i++) {
        if (mpModelScenes[i] != NULL) {
            mpModelScenes[i]->CalcDrawList();
        }
    }
}

/**
 * @brief Re-calculates the world matrices of all scenes during a pause
 */
void RPGrpModelManager::CalculateInPause() {
    for (int i = 0; i < MAX_SCENE; i++) {
        if (mpModelScenes[i] != NULL) {
            mpModelScenes[i]->GetScnRenderer()->getScnRoot()->SetScnObjOption(
                nw4r::g3d::ScnObj::OPTID_DISABLE_CALC_WORLD, TRUE);
            mpModelScenes[i]->GetScnRenderer()->CalcWorld();
            mpModelScenes[i]->GetScnRenderer()->getScnRoot()->SetScnObjOption(
                nw4r::g3d::ScnObj::OPTID_DISABLE_CALC_WORLD, FALSE);
        }
    }
}

/**
 * @brief Calculates the vertices and materials of all scenes
 */
void RPGrpModelManager::CalculateBackground() {
    RPGrpModelScene::CalculateBackgroundAll();

    for (int i = 0; i < MAX_SCENE; i++) {
        if (mpModelScenes[i] != NULL) {
            mpModelScenes[i]->g_calc_background();
        }
    }
}

/**
 * @brief Finishes rendering all scenes
 */
void RPGrpModelManager::DrawFinish() {
    for (int i = 0; i < MAX_SCENE; i++) {
        if (mpModelScenes[i] != NULL) {
            mpModelScenes[i]->DrawFinish();
        }
    }
}

/**
 * @brief Destroys this manager's resources
 */
void RPGrpModelManager::Destruct() {
    mpModelResManager->TerminateAll();

    if (spCurrent == this) {
        Initialize();
    }
}

/**
 * @brief Clears the current manager and all model-related allocators
 */
void RPGrpModelManager::Initialize() {
    RPGrpModel::SetAllocator(NULL);
    RPGrpModelScene::SetAllocator(NULL);
    RPGrpModelResManager::SetCurrentNull();
    spCurrent = NULL;
}

/**
 * @brief Gets the draw path manager of the specified scene
 *
 * @param scene Model scene ID
 */
RPGrpDrawPathManager* RPGrpModelManager::GetDrawPathManager(u8 scene) const {
    return mpModelScenes[scene]->GetDrawPathManager();
}

/**
 * @brief Gets the light manager of the specified scene
 *
 * @param scene Model scene ID
 */
RPGrpLightManager* RPGrpModelManager::GetLightManager(u8 scene) const {
    return mpModelScenes[scene]->GetLightManager();
}

/**
 * @brief Gets the fog manager of the specified scene
 *
 * @param scene Model scene ID
 */
RPGrpFogManager* RPGrpModelManager::GetFogManager(u8 scene) const {
    return mpModelScenes[scene]->GetFogManager();
}

// NOTE: RPGrpModelMisc's out-of-line members close this translation unit

/**
 * @brief File extension for RPGrpModelMisc binaries
 */
template <> const char* EGG::IBinary<RPGrpModelMisc>::spExtension = "pmmisc";

/**
 * @brief Gets the binary signature of this object
 */
const char* RPGrpModelMisc::GetBinaryType() const {
    return "MMSC";
}

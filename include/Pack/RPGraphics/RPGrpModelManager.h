#ifndef RP_GRAPHICS_MODEL_MANAGER_H
#define RP_GRAPHICS_MODEL_MANAGER_H
#include <Pack/types_pack.h>

#include <egg/core.h>

//! @addtogroup rp_graphics
//! @{

// Forward declarations
class RPGrpDrawPathManager;
class RPGrpFogManager;
class RPGrpLightManager;
class RPGrpModelMisc;
class RPGrpModelResManager;
class RPGrpModelScene;

/**
 * @brief Model manager
 *
 * @note Most member function names are guesses.
 */
class RPGrpModelManager {
public:
    //! Maximum number of model scenes
    static const int MAX_SCENE = 8;

private:
    //! Model scenes
    RPGrpModelScene* mpModelScenes[MAX_SCENE]; // at 0x0
    //! Model resource manager
    RPGrpModelResManager* mpModelResManager; // at 0x20
    //! Allocator for models
    EGG::Allocator* mpAllocator; // at 0x24
    //! Allocator for model scenes
    EGG::Allocator* mpSceneAllocator; // at 0x28
    //! Whether to skip scene calculation
    bool mIsPause; // at 0x2C

    //! Currently active manager
    static RPGrpModelManager* spCurrent;

public:
    /**
     * @brief Clears the current manager and all model-related allocators
     */
    static void Initialize();

    /**
     * @brief Gets the currently active manager instance
     */
    static RPGrpModelManager* GetCurrent() {
        return spCurrent;
    }

    /**
     * @brief Constructor
     *
     * @param pAllocator Allocator for models
     * @param pSceneAllocator Allocator for model scenes
     */
    RPGrpModelManager(EGG::Allocator* pAllocator,
                      EGG::Allocator* pSceneAllocator);

    /**
     * @brief Destructor
     */
    virtual ~RPGrpModelManager() {} // at 0x8

    /**
     * @brief Makes this manager the active instance
     */
    void BecomeCurrent();

    /**
     * @brief Creates a model scene
     *
     * @param scene Model scene ID
     * @param pathFlags Draw paths to create (see RPGrpDrawPathManager)
     * @param viewNum Number of renderer views
     * @param pLightManager Light manager (or NULL to create a new one)
     * @param pFogManager Fog manager (or NULL to create a new one)
     */
    void CreateModelScene(u8 scene, u32 pathFlags, u8 viewNum,
                          RPGrpLightManager* pLightManager = NULL,
                          RPGrpFogManager* pFogManager = NULL);

    /**
     * @brief Empties the draw lists of all scenes
     */
    void PreCalculate();
    /**
     * @brief Calculates all scenes and builds their draw lists
     */
    void PostCalculate();
    /**
     * @brief Re-calculates the world matrices of all scenes during a pause
     */
    void CalculateInPause();
    /**
     * @brief Calculates the vertices and materials of all scenes
     */
    void CalculateBackground();

    /**
     * @brief Finishes rendering all scenes
     */
    void DrawFinish();

    /**
     * @brief Destroys this manager's resources
     */
    void Destruct();

    RPGrpDrawPathManager* GetDrawPathManager(u8 scene) const;
    // NOTE: Name is a guess.
    RPGrpLightManager* GetLightManager(u8 scene) const;
    // NOTE: Name is a guess.
    RPGrpFogManager* GetFogManager(u8 scene) const;

    RPGrpModelScene* GetModelScene(int i) {
        return mpModelScenes[i];
    }

    // NOTE: Name is a guess (RPGolDrawManager).
    RPGrpModelMisc* GetModelMisc() const {
        return mpModelMisc;
    }

    void SetPause(bool pause) {
        mIsPause = pause;
    }

private:
    /**
     * @brief Calculates the animation and world matrices of all scenes
     */
    void CalcSceneViews();

private:
    //! Miscellaneous material settings
    RPGrpModelMisc* mpModelMisc; // at 0x34
};

//! @}

#endif

#ifndef RP_SPORTS_GOL_FIELD_MANAGER_H
#define RP_SPORTS_GOL_FIELD_MANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolDebugObject.h>

//! @addtogroup rp_gol
//! @{

// Forward declarations
class RPGolCameraBase;
class RPGrpModel;
struct RPGolVec3;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Owner of the course models
 */
class RPGolFieldManager : public RPGolDebugObject {
public:
    static void CreateInstance();
    static void DestroyInstance();
    static RPGolFieldManager* GetInstance() {
        return spInstance;
    }

    void LoadResource();
    void Reset();
    void PreCalc();
    void Calc();
    void PostCalc();
    /**
     * @brief Updates the models (also while the game is stopped)
     */
    void CalcModel();
    /**
     * @brief Sets up the course, once every manager is reset
     */
    void SetupFirst();
    /**
     * @brief Moves the training objects to the start of a shot
     */
    void SetupTraining();
    /**
     * @brief Moves the course objects to the start of a shot
     *
     * @param player Player that takes the shot
     */
    void SetupShot(int player);

    /**
     * @brief Draws the flare of the sun
     */
    void DrawSun();
    /**
     * @brief Draws in the opaque pass of the main view
     */
    void DrawOpa();
    /**
     * @brief Draws over the map view
     */
    void DrawMap();
    /**
     * @brief Draws over the small view (empty)
     */
    void DrawSmall();

    /**
     * @brief Adds a model to a shadow texture
     *
     * @param idx Shadow texture (0-2)
     * @param pModel Model that casts the shadow
     * @param useMaterial Whether to draw it with its own material
     */
    static void AddShadowModel(int idx, RPGrpModel* pModel, BOOL useMaterial);
    /**
     * @brief Sets the opacity of a shadow texture
     *
     * @param idx Shadow texture (0-2)
     */
    static void SetShadowAlpha(int idx, f32 alpha);

    /**
     * @brief Sets the wind that moves the flags
     *
     * @param speed Wind speed (0-15)
     * @param angle Wind direction, in radians
     */
    void SetPinWind(int speed, f32 angle);

    void fn_80292678(RPGolCameraBase* pCamera);

    /**
     * @brief Gets the position of the pin (or of the target)
     */
    const RPGolVec3& GetPinPos() const;

    //! Archive path of the material settings
    static const char* MODEL_MISC_FILE;

private:
    virtual ~RPGolFieldManager(); // at 0x8

    RPGolFieldManager();

    // TODO: not mapped yet
    char unk4[0xA8 - 0x4]; // at 0x4

    static RPGolFieldManager* spInstance;
};

//! @}

#endif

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

    /**
     * @brief Shakes the flag of the current pin
     */
    void AddPinShake(f32 shake);

    /**
     * @brief Gets the world position of a point on a target
     */
    void GetTargetWorldPos(int target, const RPGolVec3& rLocalPos,
                           RPGolVec3* pPos);
    /**
     * @brief Gets the position of the target that is closest to a point
     */
    const RPGolVec3& GetNearestTargetPos(const RPGolVec3& rPos);

    /**
     * @name Collision of a sphere with the course objects
     */
    /**@{*/
    BOOL TestHitTarget(const RPGolVec3& rPos, RPGolVec3* pNormal, f32* pDepth,
                       int* pScore, int* pTarget, RPGolVec3* pLocalPos,
                       f32 radius);
    // NOTE: The radius is not used
    BOOL TestHitFlag(const RPGolVec3& rPos, RPGolVec3* pNormal, f32* pDepth,
                     f32 radius);
    BOOL TestHitPole(const RPGolVec3& rPos, RPGolVec3* pNormal, f32* pDepth,
                     f32 radius);
    //! @return RPGolTree::EHit
    int TestHitTree(const RPGolVec3& rPos, RPGolVec3* pNormal, f32* pDepth,
                    f32 radius);
    /**@}*/

    /**
     * @brief Gets the velocity of the wind at a height
     */
    void GetWindVelocity(RPGolVec3* pOut, f32 height);

    /**
     * @brief Selects the models of the trees for a camera
     */
    void fn_80292678(RPGolCameraBase* pCamera);

    void fn_80290B4C(const RPGolVec3& rOffset);
    /**
     * @brief Turns on the shadow volumes
     */
    void EnableShadow();
    /**
     * @brief Turns off the shadow volumes
     */
    void DisableShadow();

    /**
     * @brief Gets the position of the tee that all pins share
     */
    static const RPGolVec3& GetCommonTeePos();

    /**
     * @brief Gets the position of the current tee
     */
    const RPGolVec3& fn_802922EC() const;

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

#ifndef RP_SPORTS_GOL_FIELD_MANAGER_H
#define RP_SPORTS_GOL_FIELD_MANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolDebugObject.h>
#include <Pack/RPSports/RPGolScene/RPGolTypes.h>

//! @addtogroup rp_gol
//! @{

// Forward declarations
class RPGolCameraBase;
class RPGolCup;
class RPGolModel;
class RPGolPin;
class RPGolSky;
class RPGolTarget;
class RPGolTargetPin;
class RPGolTee;
class RPGolTeeObj;
class RPGolTree;
class RPGolTreeWater;
class RPGolWind;
class RPGrpModel;
class RPGrpShadowTexture;
class RPSysEffect;
class RPUtlDohGraphSun;
class RPUtlMapData;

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
     * @param retry Whether the last shot does not count
     */
    void SetupShot(BOOL retry);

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
     * @brief Sets the wind of the course
     *
     * @param dir Wind direction, in eighths of a turn
     * @param speed Wind speed (0-15)
     */
    void SetWind(int dir, int speed);
    int GetWindSpeed();
    /**
     * @brief Plays the sound of the wind
     */
    void PlayWindSound();

    /**
     * @brief Gets the frame of the animation of a target pin
     */
    int GetTargetPinFrame(int idx);
    /**
     * @brief Marks the point where a ball hit a target
     *
     * @param idx Target pin (0-9)
     * @param target Target that moves the pin
     */
    void StartTargetPin(int idx, const RPGolVec3& rPos, int target);

    /**
     * @brief Removes the marker of the target from the map
     */
    void KillTargetEffect();

    /**
     * @brief Counts the trees around a point
     */
    int CountNearTrees(const RPGolVec3& rPos, f32 radius);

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

    /**
     * @brief Moves the sun
     *
     * @param rOffset Position of the camera
     */
    void fn_80290B4C(const RPGolVec3& rOffset);

    /**
     * @brief Hides the grid that shows the slope of the green
     */
    void HideGrid();
    /**
     * @brief Shows or hides the grid that shows the slope of the green
     */
    void ToggleGrid();
    /**
     * @brief Moves the grid to the pin and turns it to the player
     */
    void CalcGrid();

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

    /**
     * @brief Tests whether the current tee is the first level of a training
     */
    BOOL IsFirstLevel() const;
    /**
     * @brief Gets the direction of the current tee, or NULL if the tee is not
     * the first level
     */
    const RPGolVec3* GetTeeDir() const;

    /**
     * @brief Tests whether the map is hidden
     */
    BOOL IsMapHidden();

    // NOTE: The setters have no symbols. Names are guesses.
    void SetWindVisible(bool visible) {
        mIsWindVisible = visible;
    }
    void SetMapVisible(bool visible) {
        mIsMapVisible = visible;
    }

private:
    virtual ~RPGolFieldManager(); // at 0x8

    RPGolFieldManager();

    enum { SHADOW_NUM = 3, TARGET_PIN_NUM = 10 };

    /**
     * @brief Kinds of objects in the map data
     */
    enum EObject {
        EObject_Tee = 0x10000,
        EObject_Pin,
        EObject_Tree1,
        EObject_Tree2,
        EObject_TreeWater1,
        EObject_TreeWater2,
        EObject_Tree3,
        EObject_TreeWater3,
        EObject_Sky,
        EObject_9,
        EObject_TeeObj,
        EObject_Tree4,
        EObject_TreeWater4,
        EObject_Tree5,
        EObject_TreeWater5,
        EObject_15,
        EObject_16,
        EObject_TargetA,
        EObject_TargetB,
        EObject_TargetC,
        EObject_TargetD,
    };

    void LoadModels();
    void CountObjects();
    void CreateObjects();
    void CreateShadowTextures();

    void CalcMapEffects();
    void UpdateGrid();
    void UpdateLight();

    void SelectPin();
    void SetupCupGrid();
    void UpdateGridColor();

    // NOTE: Only inlined. The loops must be methods of their own to match.
    void LoadTargetPins();
    void CalcTrees();
    void CalcTargets();
    void CalcTargetPins();
    BOOL IsWindHidden() const;

    RPGrpShadowTexture* mpShadows[SHADOW_NUM]; // at 0x4
    int mShadowTimer;            // at 0x10, frames until shadow 1 turns off
    char unk14[0x18 - 0x14];
    RPUtlMapData* mpMapData;     // at 0x18
    int mTreeNum;                // at 0x1C
    RPGolTree* mpTrees;          // at 0x20
    int mTreeWaterNum;           // at 0x24
    RPGolTreeWater* mpTreeWaters; // at 0x28
    RPGolTeeObj* mpTeeObj;       // at 0x2C
    int mTargetNum;              // at 0x30
    RPGolTarget* mpTargets;      // at 0x34
    RPGolSky* mpSky;             // at 0x38
    int mPinNum;                 // at 0x3C
    RPGolPin* mpPins;            // at 0x40
    RPGolPin* mpCurrentPin;      // at 0x44
    int mTeeNum;                 // at 0x48
    RPGolTee* mpTees;            // at 0x4C
    RPGolTee* mpCurrentTee;      // at 0x50
    RPGolCup* mpCup;             // at 0x54
    RPUtlDohGraphSun* mpSun;     // at 0x58
    RPGolVec3 mSunPos;           // at 0x5C
    RPGolWind* mpWind;           // at 0x68
    bool mIsWindVisible;         // at 0x6C
    RPGolModel* mpCourse;        // at 0x70
    RPGolModel* mpMap;           // at 0x74
    RPGolModel* mpMapTree;       // at 0x78, or NULL
    bool mIsGrid;                // at 0x7C
    f32 mGridRate;               // at 0x80, from 0 to 1
    RPGolTargetPin* mpTargetPins; // at 0x84
    bool mIsMapVisible;          // at 0x88
    bool mIsMapWait;             // at 0x89, wait until A is released
    RPSysEffect* mpHoleEffect;      // at 0x8C
    RPSysEffect* mpHoleGreenEffect; // at 0x90
    RPSysEffect* mpPlayerEffect;    // at 0x94
    RPSysEffect* mpBarEffect;       // at 0x98
    RPSysEffect* mpBarPointEffect;  // at 0x9C
    RPSysEffect* mpTargetEffect;    // at 0xA0
    bool mIsKillTarget;             // at 0xA4

    static RPGolFieldManager* spInstance;
};

//! @}

#endif

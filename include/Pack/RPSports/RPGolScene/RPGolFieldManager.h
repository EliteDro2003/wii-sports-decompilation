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
 * @brief The course: its models, objects, lights, shadows, map and wind
 *
 * RPGolMain creates and owns it. The files of the current course give the
 * models, the collision and the map data (RPUtlMapData). The map data places
 * the trees, the tees, the pins, the targets and the sky. RPGolConfig chooses
 * the current tee and pin.
 *
 * Calc() and PostCalc() run once per frame, but not while the game is stopped.
 * PreCalc() and CalcModel() also run then, because the models must be added to
 * the draw lists in each frame.
 */
class RPGolFieldManager : public RPGolDebugObject {
public:
    /**
     * @brief Shadow textures of the course model
     */
    enum EShadow {
        EShadow_Player, //!< Player and club
        EShadow_Tree,
        EShadow_Pin,
    };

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
    void CalcModel();
    void SetupFirst();
    void SetupPin();
    void SetupShot(BOOL retry);

    void DrawSun();
    void DrawOpa();
    void DrawMap();
    void DrawSmall();

    static void AddShadowModel(int idx, RPGrpModel* pModel, BOOL useMaterial);
    static void SetShadowAlpha(int idx, f32 alpha);

    void SetPinWind(int speed, f32 angle);
    void AddPinShake(f32 shake);

    void SetWind(int dir, int speed);
    int GetWindSpeed();
    void PlayWindSound();

    int GetTargetPinFrame(int idx);
    void StartTargetPin(int idx, const RPGolVec3& rPos, int target);
    void RestartTargetEffect();

    int CountNearTrees(const RPGolVec3& rPos, f32 radius);

    void GetTargetWorldPos(int target, const RPGolVec3& rLocalPos,
                           RPGolVec3* pPos);
    const RPGolVec3& GetNearestTargetPos(const RPGolVec3& rPos);

    /**
     * @name Collision of a sphere with the course objects
     */
    /**@{*/
    BOOL TestHitTarget(const RPGolVec3& rPos, RPGolVec3* pNormal, f32* pDepth,
                       int* pScore, int* pTarget, RPGolVec3* pLocalPos,
                       f32 radius);
    BOOL TestHitFlag(const RPGolVec3& rPos, RPGolVec3* pNormal, f32* pDepth,
                     f32 radius);
    BOOL TestHitPole(const RPGolVec3& rPos, RPGolVec3* pNormal, f32* pDepth,
                     f32 radius);
    int TestHitTree(const RPGolVec3& rPos, RPGolVec3* pNormal, f32* pDepth,
                    f32 radius);
    /**@}*/

    void GetWindVelocity(RPGolVec3* pOut, f32 height);

    void SelectTreeModels(RPGolCameraBase* pCamera);
    void OffsetSun(const RPGolVec3& rOffset);

    void HideGrid();
    void ToggleGrid();
    void CalcGrid();

    void EnableShadow();
    void DisableShadow();

    static const RPGolVec3& GetCommonTeePos();
    const RPGolVec3& GetTeePos() const;
    const RPGolVec3& GetPinPos() const;
    BOOL IsCommonTee() const;
    const RPGolVec3* GetTeeDir() const;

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
     * @details The game ignores the kinds without a name.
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

    // MATCH: These are only inlined. The loops must be methods of their own.
    void LoadTargetPins();
    void CalcTrees();
    void CalcTargets();
    void CalcTargetPins();
    BOOL IsWindHidden() const;

    RPGrpShadowTexture* mpShadows[SHADOW_NUM]; // at 0x4, by EShadow
    //! Frames for which the shadow of the trees is still drawn
    int mShadowTimer;                          // at 0x10
    char unk14[0x18 - 0x14];                   // at 0x14, never used
    RPUtlMapData* mpMapData;                   // at 0x18
    int mTreeNum;                              // at 0x1C
    RPGolTree* mpTrees;                        // at 0x20
    int mTreeWaterNum;                         // at 0x24
    RPGolTreeWater* mpTreeWaters;              // at 0x28
    RPGolTeeObj* mpTeeObj;                     // at 0x2C, or NULL
    int mTargetNum;                            // at 0x30
    RPGolTarget* mpTargets;                    // at 0x34
    RPGolSky* mpSky;                           // at 0x38
    int mPinNum;                               // at 0x3C
    RPGolPin* mpPins;                          // at 0x40
    RPGolPin* mpCurrentPin;                    // at 0x44
    int mTeeNum;                               // at 0x48
    RPGolTee* mpTees;                          // at 0x4C
    RPGolTee* mpCurrentTee;                    // at 0x50
    RPGolCup* mpCup;                           // at 0x54
    RPUtlDohGraphSun* mpSun;                   // at 0x58
    RPGolVec3 mSunPos;                         // at 0x5C
    RPGolWind* mpWind;                         // at 0x68
    bool mIsWindVisible;                       // at 0x6C, set by the sequence
    RPGolModel* mpCourse;                      // at 0x70
    RPGolModel* mpMap;                         // at 0x74
    RPGolModel* mpMapTree;                     // at 0x78, or NULL
    bool mIsGrid;                              // at 0x7C
    //! Color of the grid, from 0 to 1
    f32 mGridRate;                             // at 0x80
    RPGolTargetPin* mpTargetPins;              // at 0x84
    bool mIsMapVisible;                        // at 0x88, set by the sequence
    //! Hide the map until A is released
    bool mIsMapWait;                           // at 0x89
    RPSysEffect* mpHoleEffect;                 // at 0x8C
    RPSysEffect* mpHoleGreenEffect;            // at 0x90
    RPSysEffect* mpPlayerEffect;               // at 0x94
    RPSysEffect* mpBarEffect;                  // at 0x98
    RPSysEffect* mpBarPointEffect;             // at 0x9C
    RPSysEffect* mpTargetEffect;               // at 0xA0
    bool mIsRestartTarget;                     // at 0xA4

    static RPGolFieldManager* spInstance;
};

//! @}

#endif

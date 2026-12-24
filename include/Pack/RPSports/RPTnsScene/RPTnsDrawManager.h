#ifndef RP_SPORTS_TNS_DRAW_MANAGER_H
#define RP_SPORTS_TNS_DRAW_MANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RP_DEBUG_STUB_2.h>
#include <nw4r/math.h>

//! @addtogroup rp_tns
//! @{

// Forward declarations
class RPGrpScreen;
class RPTnsCameraManager;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Owner of the screens, the views, the cameras and the light
 *
 * @details RPTnsMain has one. The court has two views: view 0 fills the screen,
 * or its left half when the screen is split, and view 1 is the right half.
 *
 * The constructor creates these views of RPGrpRenderer. They are drawn in the
 * order of their numbers:
 * - 0, 1: the court, one for each camera manager
 * - 2, 3: draw scenes 1 and 2 with the same cameras, for effects that only one
 *   view shows (RPTnsPlayer::mpEffects)
 * - 4, 5: 2D, one for each half. UserDraw has nothing for them
 * - 6: 2D, the line between the halves
 * - 7: 2D, the layouts and their effects
 * - 8: 2D. UserDraw has nothing for it
 */
class RPTnsDrawManager : public RP_DEBUG_STUB_2 {
public:
    enum { cViewNum = 2, cLightNum = 3 };

    /**
     * @brief Light settings, for SetLight
     */
    enum ELight {
        ELight_Court,    //!< Court of the game. SetLight checks its type
        ELight_Select,   //!< Position select
        ELight_Training, //!< Training court
    };

    /**
     * @brief Files of one light setting
     */
    struct Light {
        void* pLight;    // at 0x0, .blight
        void* pLightMap; // at 0x4, .blmap
    };

public:
    RPTnsDrawManager();
    virtual ~RPTnsDrawManager(); // at 0x8

    void LoadResource();
    void LoadBloom();
    void Reset();
    void Calc();
    void CalcView();
    void UserDraw();

    void SetLight(int light);
    void SetSplit(BOOL split);

    void DisableDof();
    void EnableDof();

    BOOL WorldToScreen(int view, const nw4r::math::VEC3* pPos,
                       nw4r::math::VEC3* pOut) const;
    void WorldToRatio(int view, const nw4r::math::VEC3* pPos,
                      nw4r::math::VEC3* pOut) const;

    void AdjustAspect(const nw4r::math::VEC3* pPos,
                      nw4r::math::VEC3* pOut) const;

    RPTnsCameraManager* GetCameraManager(int view) const {
        return mpCameraManagers[view];
    }

public:
    RPGrpScreen* mpRootScreen;                      // at 0x4, parent of all
    RPGrpScreen* mpViewScreens[cViewNum];           // at 0x8, views 0 to 5
    RPGrpScreen* mpWholeScreen;                     // at 0x10, views 6 and 8
    RPGrpScreen* mpLayoutScreen;                    // at 0x14, view 7
    RPTnsCameraManager* mpCameraManagers[cViewNum]; // at 0x18
    BOOL mIsSplit;                                  // at 0x20, see SetSplit
    Light mLights[cLightNum];                       // at 0x24, see ELight
};

//! @}

#endif

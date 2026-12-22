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
 * @brief Owner of the screens and the cameras
 */
class RPTnsDrawManager : public RP_DEBUG_STUB_2 {
public:
    enum { cViewNum = 2, cLightNum = 3 };

    /**
     * @brief Light files of a court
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
    /**
     * @brief Updates the cameras after the objects
     */
    void CalcView();
    void UserDraw();

    /**
     * @brief Sets the light of the court
     *
     * @param light Light, where 0 also picks the light of the training court
     */
    void SetLight(int light);
    /**
     * @brief Splits the screen for two views
     */
    void SetSplit(BOOL split);

    /**
     * @brief Turns the depth of field off
     */
    void DisableDof();
    /**
     * @brief Turns the depth of field on
     */
    void EnableDof();

    /**
     * @brief Converts a position in the world to the layout screen
     *
     * @return Whether the position is in the view
     */
    BOOL WorldToScreen(int view, const nw4r::math::VEC3* pPos,
                       nw4r::math::VEC3* pOut) const;
    /**
     * @brief Converts a position in the world to screen ratios
     */
    void WorldToRatio(int view, const nw4r::math::VEC3* pPos,
                      nw4r::math::VEC3* pOut) const;

    /**
     * @brief Scales the X of a layout position to the TV mode
     *
     * @param pPos Position for a widescreen layout
     * @param pOut Output position, which may be the same as pPos
     */
    void AdjustAspect(const nw4r::math::VEC3* pPos,
                      nw4r::math::VEC3* pOut) const;

    RPTnsCameraManager* GetCameraManager(int view) const {
        return mpCameraManagers[view];
    }

public:
    RPGrpScreen* mpRootScreen;                      // at 0x4
    RPGrpScreen* mpViewScreens[cViewNum];           // at 0x8
    RPGrpScreen* mpWholeScreen;                     // at 0x10
    RPGrpScreen* mpLayoutScreen;                    // at 0x14
    RPTnsCameraManager* mpCameraManagers[cViewNum]; // at 0x18
    BOOL mIsSplit;                                  // at 0x20
    Light mLights[cLightNum];                       // at 0x24
};

//! @}

#endif

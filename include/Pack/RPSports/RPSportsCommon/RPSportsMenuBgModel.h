#ifndef RP_SPORTS_COMMON_MENU_BG_MODEL_H
#define RP_SPORTS_COMMON_MENU_BG_MODEL_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel/RP_DEBUG_STUB_1.h>

#include <nw4r/math.h>

#include <egg/core.h>

//! @addtogroup rp_sports
//! @{

// Forward declarations
class RPGrpCamera;
class RPGrpModel;

// NOTE: calcView, initCamera, createData and the constructor's signature are
// from upstream's symbols. The rest are guesses.

/**
 * @brief Background model of the Wii Sports menus
 * @details Draws "menu_BG_model" through its own view, camera and screen.
 */
class RPSportsMenuBgModel : public RP_DEBUG_STUB_1 {
public:
    /**
     * @brief Constructor
     *
     * @param viewNo Renderer view to create
     * @param drawScene Model scene to draw into
     * @param colorFrame Frame of the color animation
     */
    RPSportsMenuBgModel(u8 viewNo, u8 drawScene, u16 colorFrame);
    virtual ~RPSportsMenuBgModel(); // at 0x8

    /**
     * @brief Loads the model and its animations
     *
     * @param pArchive Archive to load from (defaults to the game's common
     * archive)
     */
    void createData(EGG::Archive* pArchive);

    /**
     * @brief Resets the camera, the transform and the animations
     */
    void initCamera();

    /**
     * @brief Updates the camera and the model
     */
    void calcView();

private:
    u8 mViewNo;                // at 0x4
    u8 mDrawScene;             // at 0x5
    u8 mColorFrame;            // at 0x6
    RPGrpModel* mpModel;       // at 0x8
    RPGrpCamera* mpCamera;     // at 0xC
    nw4r::math::VEC3 mPos;     // at 0x10
    nw4r::math::VEC3 mScale;   // at 0x1C
};

//! @}

#endif

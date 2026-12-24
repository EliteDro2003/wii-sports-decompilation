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
 * @brief Background model of the Wii Sports menus (menu_BG_model.brres)
 * @details The main menu, the training menu, the player select scene and the
 * scenes of the fitness test own one. It has its own 3D view, camera and
 * screen. The color of the background depends on the menu.
 */
class RPSportsMenuBgModel : public RP_DEBUG_STUB_1 {
public:
    RPSportsMenuBgModel(u8 viewNo, u8 drawScene, u16 colorFrame);
    virtual ~RPSportsMenuBgModel(); // at 0x8

    void createData(EGG::Archive* pArchive);
    void initCamera();
    void calcView();

private:
    u8 mViewNo;              // at 0x4, renderer view
    u8 mDrawScene;           // at 0x5, model scene
    u8 mColorFrame;          // at 0x6, frame of the color animation
    RPGrpModel* mpModel;     // at 0x8
    RPGrpCamera* mpCamera;   // at 0xC
    nw4r::math::VEC3 mPos;   // at 0x10
    nw4r::math::VEC3 mScale; // at 0x1C
};

//! @}

#endif

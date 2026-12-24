#ifndef RP_SPORTS_COMMON_LOGO_MODEL_H
#define RP_SPORTS_COMMON_LOGO_MODEL_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel/RP_DEBUG_STUB_1.h>

#include <nw4r/math.h>

#include <egg/core.h>

//! @addtogroup rp_sports
//! @{

// Forward declarations
class RPGrpCamera;
class RPGrpModel;

// NOTE: All names are guesses, modeled on RPSportsMenuBgModel.

/**
 * @brief Logo model of the menus (logo_model.brres)
 * @details The main menu, the training menu and the Wii Sports player select
 * scene own one. It has its own 3D view, camera and screen. Each frame the
 * scene puts it at the logo pane of RPSportsLytMenuFrame with setScreenPos, and
 * then calls calcView.
 */
class RPSportsLogoModel : public RP_DEBUG_STUB_1 {
public:
    RPSportsLogoModel(u8 viewNo, u8 drawScene);
    virtual ~RPSportsLogoModel(); // at 0x8

    void createData(EGG::Archive* pArchive);
    void initCamera();
    void calcView();
    void setScreenPos(const nw4r::math::VEC2& rScreenPos);

private:
    u8 mViewNo;              // at 0x4, renderer view
    u8 mDrawScene;           // at 0x5, model scene
    RPGrpModel* mpModel;     // at 0x8
    RPGrpCamera* mpCamera;   // at 0xC
    nw4r::math::VEC3 mPos;   // at 0x10
    nw4r::math::VEC3 mScale; // at 0x1C
};

//! @}

#endif

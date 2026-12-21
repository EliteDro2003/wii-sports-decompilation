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
 * @brief Wii Sports logo model
 * @details Draws "logo_model" through its own view, camera and screen.
 */
class RPSportsLogoModel : public RP_DEBUG_STUB_1 {
public:
    /**
     * @brief Constructor
     *
     * @param viewNo Renderer view to create
     * @param drawScene Model scene to draw into
     */
    RPSportsLogoModel(u8 viewNo, u8 drawScene);
    virtual ~RPSportsLogoModel(); // at 0x8

    /**
     * @brief Loads the model and its animation
     *
     * @param pArchive Archive to load from (defaults to the game's common
     * archive)
     */
    void createData(EGG::Archive* pArchive);

    /**
     * @brief Resets the camera, the transform and the animation
     */
    void initCamera();

    /**
     * @brief Updates the camera and the model
     */
    void calcView();

    /**
     * @brief Moves the model to the world position under a screen position
     *
     * @param rScreenPos Screen position
     */
    void setScreenPos(const nw4r::math::VEC2& rScreenPos);

private:
    u8 mViewNo;              // at 0x4
    u8 mDrawScene;           // at 0x5
    RPGrpModel* mpModel;     // at 0x8
    RPGrpCamera* mpCamera;   // at 0xC
    nw4r::math::VEC3 mPos;   // at 0x10
    nw4r::math::VEC3 mScale; // at 0x1C
};

//! @}

#endif

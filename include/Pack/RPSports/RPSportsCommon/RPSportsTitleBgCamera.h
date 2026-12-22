#ifndef RP_SPORTS_COMMON_TITLE_BG_CAMERA_H
#define RP_SPORTS_COMMON_TITLE_BG_CAMERA_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RP_DEBUG_STUB_2.h>

//! @addtogroup rp_sports
//! @{

// Forward declarations
class RPGrpCamera;
class RPGrpScreen;

// NOTE: No official symbols exist for this class. Names are guesses.

/**
 * @brief Views and camera of the Wii Sports title screen
 * @details View 0 shows the background model through an orthographic camera.
 * View 1 shows the title layout.
 */
class RPSportsTitleBgCamera : public RP_DEBUG_STUB_2 {
public:
    /**
     * @brief Creates the screens, the views and the camera
     */
    RPSportsTitleBgCamera();
    virtual ~RPSportsTitleBgCamera(); // at 0x8

    /**
     * @brief Resets the camera (does nothing)
     */
    void Reset();

    /**
     * @brief Updates the camera matrix and the screen scale
     */
    void Calc();

    /**
     * @brief Draws the title layout during the 2D pass of view 1
     */
    void Draw();

private:
    RPGrpCamera* mpCamera; // at 0x4
    RPGrpScreen* mpScreen; // at 0x8
};

//! @}

#endif

#ifndef RP_SPORTS_GOL_CAMERA_TILT_H
#define RP_SPORTS_GOL_CAMERA_TILT_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolCameraBase.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Fixed camera of the small view, which shows the wind
 * @details RPGolCameraManager owns it, and only calls Reset. The view
 * shows the arrow of the wind (RPGolWind) from above at an angle.
 */
class RPGolCameraTilt : public RPGolCameraBase {
public:
    RPGolCameraTilt();
    virtual ~RPGolCameraTilt(); // at 0x8

    virtual void Reset(); // at 0x10
    virtual void Calc();  // at 0x1C
};

//! @}

#endif

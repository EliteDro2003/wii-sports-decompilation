#ifndef RP_SPORTS_GOL_CAMERA_CHANGER_H
#define RP_SPORTS_GOL_CAMERA_CHANGER_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolDebugObject.h>

//! @addtogroup rp_gol
//! @{

// Forward declarations
class RPGolCameraBase;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Decides when the shot camera changes
 */
class RPGolCameraChanger : public RPGolDebugObject {
public:
    RPGolCameraChanger() {}
    virtual ~RPGolCameraChanger() {} // at 0x8

    /**
     * @brief Tests whether the ball is more than 50 away from the camera
     */
    bool IsBallFar(const RPGolCameraBase* pCamera);
    /**
     * @brief Tests whether the landing camera can take over
     */
    bool IsPlaceStart(const RPGolCameraBase* pCamera);
};

//! @}

#endif

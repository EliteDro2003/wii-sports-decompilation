#ifndef RP_SPORTS_GOL_CAMERA_STATIC_H
#define RP_SPORTS_GOL_CAMERA_STATIC_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolCameraBase.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Camera that never moves
 */
class RPGolCameraStatic : public RPGolCameraBase {
public:
    RPGolCameraStatic();
    virtual ~RPGolCameraStatic(); // at 0x8

    virtual void Calc(); // at 0x1C
};

//! @}

#endif

#ifndef RP_SPORTS_GOL_CAMERA_PLACE_H
#define RP_SPORTS_GOL_CAMERA_PLACE_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolCameraBase.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Camera at one of the fixed places of the course
 */
class RPGolCameraPlace : public RPGolCameraBase {
public:
    RPGolCameraPlace();
    virtual ~RPGolCameraPlace(); // at 0x8

    // TODO: which other virtual functions it overrides

    /**
     * @brief Tests whether the ball is in the part of its flight that the
     * camera can show
     */
    bool fn_802C4818();

private:
    // TODO: not mapped yet
    char unk48[0x80 - 0x48]; // at 0x48
};

//! @}

#endif

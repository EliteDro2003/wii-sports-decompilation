#ifndef RP_SPORTS_GOL_SYSTEM_SOUND_H
#define RP_SPORTS_GOL_SYSTEM_SOUND_H
#include <Pack/types_pack.h>

#include <Pack/RPAudio/RPSndActor2D.h>

//! @addtogroup rp_gol
//! @{

/**
 * @brief Golf sounds without a 3D position
 * @note The class name is a guess, after RPTnsSystemSound. The destructor shows
 * that a class is derived from TRPSndActor2D.
 */
class RPGolSystemSound : public TRPSndActor2D<5, 5> {
public:
    RPGolSystemSound() : TRPSndActor2D<5, 5>(1) {}

    /**
     * @brief Plays the wind sound for one frame
     *
     * @param speed Wind speed (0-15), sequence variable 0
     * @param dir Direction from the camera (0-7), sequence variable 1
     */
    void fn_802B7DF8(s8 speed, s8 dir);
};

//! @}

#endif

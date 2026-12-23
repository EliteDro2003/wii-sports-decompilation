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
    virtual ~RPGolSystemSound() {} // at 0x8

    /**
     * @brief Holds the sound with ID 0x67
     *
     * @param var0 Value of the first sequence variable
     * @param var1 Value of the second sequence variable
     */
    void HoldSeq(int var0, int var1);
    /**
     * @brief Starts a sound in a free handle
     */
    void Start(u32 id);
};

//! @}

#endif

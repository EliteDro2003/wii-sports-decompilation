#ifndef RP_SPORTS_GOL_SOUND_H
#define RP_SPORTS_GOL_SOUND_H
#include <Pack/types_pack.h>

#include <Pack/RPAudio/RPSndStopObject.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Sounds of the golf ball and the clubs
 */
class RPGolSound : public RPSndStopObject {
public:
    RPGolSound() {}
    virtual ~RPGolSound() {} // at 0x40

    void fn_802B7770(int id, f32 volume);
    void fn_802B7888(int id, f32 volume);
    void fn_802B7AD0(u16 attr, f32 volume);
    void fn_802B7C0C(int attr, f32 volume);
};

//! @}

#endif

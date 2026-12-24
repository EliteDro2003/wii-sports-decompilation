#ifndef RP_SPORTS_GOL_SOUND_H
#define RP_SPORTS_GOL_SOUND_H
#include <Pack/types_pack.h>

#include <Pack/RPAudio/RPSndStopObject.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Sounds of the golf ball and the clubs, at a place on the course
 * @details RPGolClubManager has one for the clubs, and each RPGolBall that is
 * not only a simulation has one for the ball. The owner sets the position and
 * the Wii Remotes that can play the sounds.
 *
 * The ground attribute (RPGolKColManager::EAttribute) selects the sound.
 * Sounds with a power or volume under 0.002 are left out.
 */
class RPGolSound : public RPSndStopObject {
public:
    RPGolSound() {}
    virtual ~RPGolSound() {} // at 0x40

    void StartSwing(u32 id, f32 power);
    void StartShot(int attr, f32 power);
    void HoldRoll(u16 attr, f32 volume);
    void StartBound(int attr, f32 power);
};

//! @}

#endif

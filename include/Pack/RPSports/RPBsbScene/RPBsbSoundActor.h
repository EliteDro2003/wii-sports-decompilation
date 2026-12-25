#ifndef RP_SPORTS_BSB_SOUND_ACTOR_H
#define RP_SPORTS_BSB_SOUND_ACTOR_H
#include <Pack/types_pack.h>

#include <Pack/RPAudio/RPSndActor2D.h>

//! @addtogroup rp_bsb
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Plays the sounds that have no position, like the audience and voices
 * @details The sequence, the stadium, the balls and the avatars have one each.
 * The IDs are in rp_Bsb_sound.h.
 */
class RPBsbSoundActor : public TRPSndActor2D<4, 4> {
public:
    RPBsbSoundActor()
        : TRPSndActor2D<4, 4>(1) {
        mCheerStart = 0.0f;
        mCheerVolume = 0.0f;
        mCheerTimer = 0;
    }
    virtual ~RPBsbSoundActor() {} // at 0x8

    nw4r::snd::SoundHandle* Start(u32 id);
    void HoldCheer(f32 volume);
    void StartCount(s8 num);

private:
    f32 mCheerVolume; // at 0x6C, the last target of HoldCheer
    f32 mCheerStart;  // at 0x70, the target before
    int mCheerTimer;  // at 0x74, counts up during a change, else 0
};

//! @}

#endif

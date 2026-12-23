#ifndef RP_SPORTS_BSB_SOUND_ACTOR_H
#define RP_SPORTS_BSB_SOUND_ACTOR_H
#include <Pack/types_pack.h>

#include <Pack/RPAudio/RPSndActor2D.h>

//! @addtogroup rp_bsb
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.


/**
 * @brief Plays the sounds that have no position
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

    /**
     * @brief Starts a sound in a free handle
     */
    nw4r::snd::SoundHandle* Start(u32 id);

    /**
     * @brief Holds the cheers of the audience
     *
     * @param volume Target volume, reached over one second
     */
    void HoldCheer(f32 volume);

    /**
     * @brief Plays a sound sequence that depends on a number
     *
     * @param num Number (sets a sequence variable)
     */
    void StartCount(s8 num);

private:
    f32 mCheerVolume; // at 0x6C
    f32 mCheerStart;  // at 0x70
    int mCheerTimer;  // at 0x74
};

//! @}

#endif

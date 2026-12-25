#include <Pack/RPSports/RPBsbScene/RPBsbSoundActor.h>

#include <Pack/RPAudio/archive/rp_Bsb_sound.h>

//! Length of a change of the cheers (frames)
static const int CHEER_FRAMES = 60;

/**
 * @brief Limits a volume to the range from 0 to 1
 */
static inline f32 ClampVolume(f32 volume) {
    if (volume < 0.0f) {
        volume = 0.0f;
    }

    if (volume > 1.0f) {
        volume = 1.0f;
    }

    return volume;
}

/**
 * @brief Plays the reaction of the audience in Batting Practice
 *
 * @param num Hits in a row, or 0 for a miss. The sound sequence gets it as its
 * variable 0.
 */
void RPBsbSoundActor::StartCount(s8 num) {
    nw4r::snd::SoundHandle* pHandle;

    if (num == 0) {
        pHandle = startSound(static_cast<u32>(SE_TR_Kansei_RenzokuFailure));
    } else {
        pHandle = startSound(static_cast<u32>(SE_TR_Kansei_RenzokuSuccess));
    }

    if (pHandle != NULL) {
        nw4r::snd::SeqSoundHandle handle(pHandle);
        handle.WriteVariable(0, num);
    }
}

/**
 * @brief Plays the noise of the audience for one more frame
 * @details The volume goes to a new target within a second. If the target
 * changes before that, the volume jumps to the old target first.
 *
 * @param volume Target volume, from 0 to 1
 */
void RPBsbSoundActor::HoldCheer(f32 volume) {
    if (volume != mCheerVolume) {
        mCheerTimer = 1;
        mCheerStart = mCheerVolume;
    }

    f32 current = 0.0f;
    if (mCheerTimer != 0) {
        mCheerTimer++;
        current =
            mCheerStart + mCheerTimer * ((volume - mCheerStart) / CHEER_FRAMES);
    } else {
        current = volume;
    }

    if (mCheerTimer > CHEER_FRAMES) {
        mCheerTimer = 0;
    }

    mCheerVolume = volume;

    nw4r::snd::SoundHandle* pHandle = holdSound(static_cast<u32>(SE_LV_Kansei));
    if (pHandle != NULL) {
        pHandle->SetVolume(ClampVolume(current), 0);
    }
}

nw4r::snd::SoundHandle* RPBsbSoundActor::Start(u32 id) {
    return startSound(id);
}

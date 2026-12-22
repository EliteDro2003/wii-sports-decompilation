#include <Pack/RPSports/RPBsbScene/RPBsbSoundActor.h>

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

void RPBsbSoundActor::StartCount(s8 num) {
    nw4r::snd::SoundHandle* pHandle;

    if (num == 0) {
        pHandle = startSound(0x40UL);
    } else {
        pHandle = startSound(0x3FUL);
    }

    if (pHandle != NULL) {
        nw4r::snd::SeqSoundHandle handle(pHandle);
        handle.WriteVariable(0, num);
    }
}

void RPBsbSoundActor::HoldCheer(f32 volume) {
    if (volume != mCheerVolume) {
        mCheerTimer = 1;
        mCheerStart = mCheerVolume;
    }

    f32 current = 0.0f;
    if (mCheerTimer != 0) {
        mCheerTimer++;
        current =
            mCheerStart + mCheerTimer * ((volume - mCheerStart) / 60.0f);
    } else {
        current = volume;
    }

    if (mCheerTimer > 60) {
        mCheerTimer = 0;
    }

    mCheerVolume = volume;

    nw4r::snd::SoundHandle* pHandle = holdSound(0x32UL);
    if (pHandle != NULL) {
        pHandle->SetVolume(ClampVolume(current), 0);
    }
}

nw4r::snd::SoundHandle* RPBsbSoundActor::Start(u32 id) {
    return startSound(id);
}

#include <Pack/RPSports/RPBsbScene/RPBsbSound3DActor.h>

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

void RPBsbSound3DActor::StartBound(int attribute, f32 volume) {
    nw4r::snd::SoundHandle* pHandle = NULL;

    switch (attribute) {
    case 0:
        pHandle = startSound(20U, 0);
        break;
    case 1:
    case 2:
    case 3:
    case 4:
        pHandle = startSound(20U, 0);
        break;
    case 5:
    case 8:
    case 9:
        pHandle = startSound(18U, 0);
        break;
    case 6:
    case 7:
        pHandle = startSound(19U, 0);
        break;
    case 10:
    case 11:
    case 12:
        pHandle = startSound(21U, 0);
        break;
    }

    if (pHandle != NULL) {
        pHandle->SetVolume(ClampVolume(0.7f + 0.3f * volume), 0);
    }
}

void RPBsbSound3DActor::HoldRoll(u32 id, f32 volume) {
    if (volume < 0.25f) {
        return;
    }

    nw4r::snd::SoundHandle* pHandle = holdSound(id, 0);
    if (pHandle != NULL) {
        pHandle->SetVolume(ClampVolume(0.4f + 0.6f * volume), 0);
    }
}

void RPBsbSound3DActor::StartBall(u32 id, f32 volume, u32 remoteFlag) {
    setRemoteFlag(remoteFlag);

    nw4r::snd::SoundHandle* pHandle = startSound(id, 0);
    if (pHandle != NULL) {
        f32 v = 0.0f;
        if (id == 17) {
            v = volume;
        }
        if (id == 16) {
            v = volume;
        } else {
            v = 0.4f + 0.6f * volume;
        }
        volume = v;

        pHandle->SetVolume(ClampVolume(volume), 0);
    }
}

void RPBsbSound3DActor::StartPlayer(u32 id, f32 volume, u32 remoteFlag) {
    setRemoteFlag(remoteFlag);

    nw4r::snd::SoundHandle* pHandle = startSound(id, 0);
    if (pHandle != NULL) {
        f32 scaled = 0.0f;
        scaled = 0.3f + 0.7f * volume;
        pHandle->SetVolume(ClampVolume(scaled), 0);
    }
}

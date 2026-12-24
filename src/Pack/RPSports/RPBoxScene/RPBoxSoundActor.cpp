#include <Pack/RPAudio/archive/rp_Box_sound.h>
#include <Pack/RPSports/RPBoxScene/RPBoxSoundActor.h>

#include <nw4r/snd.h>
#include <nw4r/ut.h>

BOOL RPBoxSoundActor::sIsSlow;

static inline u16 CalcRandom() {
    static u32 u = 0x12345678;
    u = u * 0x19660D + 0x3C6EF35F;
    return u >> 16;
}

/**
 * @brief Moves a sound to one side of the speakers
 */
static inline void SetSide(nw4r::snd::SoundHandle* pHandle, int side) {
    switch (side) {
    case RPBoxSoundActor::ESide_Center:
        pHandle->SetPan(0.0f);
        break;
    case RPBoxSoundActor::ESide_Left:
        pHandle->SetPan(-1.0f);
        break;
    case RPBoxSoundActor::ESide_Right:
        pHandle->SetPan(1.0f);
        break;
    }
}

/**
 * @brief Plays new sounds at their normal pitch
 */
void RPBoxSoundActor::SetSlowOff() {
    sIsSlow = FALSE;
}

/**
 * @brief Plays new sounds at a low pitch, for the slow motion
 */
void RPBoxSoundActor::SetSlowOn() {
    sIsSlow = TRUE;
}

/**
 * @brief Holds a sound on one side
 *
 * @param id Sound ID
 * @param rate Strength (0 to 1), only tested against silence
 * @param side Side of the speakers
 */
void RPBoxSoundActor::Hold(u32 id, f32 rate, int side) {
    if (rate < 0.002f) {
        return;
    }

    nw4r::snd::SoundHandle* pHandle =
        holdSound(static_cast<unsigned int>(id));
    if (pHandle == NULL) {
        return;
    }

    SetSide(pHandle, side);
}

/**
 * @brief Starts a sound on one side
 * @note MATCH: Nothing calls it and the linker strips it, but its place in the
 * file sets the order of the template functions. The name and the body are
 * guesses.
 */
void RPBoxSoundActor::StartSide(u32 id, f32 rate, int side) {
    if (rate < 0.002f) {
        return;
    }

    nw4r::snd::SoundHandle* pHandle = startSound(id);
    if (pHandle == NULL) {
        return;
    }

    SetSide(pHandle, side);
}

/**
 * @brief Plays one of the footstep sounds
 *
 * @param side Side of the speakers
 * @param type 0 for the ring, 1 for the gym
 * @param rate Strength (0 to 1)
 */
void RPBoxSoundActor::PlayStep(int side, int type, f32 rate) {
    nw4r::snd::SoundHandle* pHandle = NULL;
    if (rate < 0.002f) {
        return;
    }

    u32 id;
    u16 rnd = CalcRandom() >> 14;
    int odd = mStepNum & 1;

    // Odd and even steps have a pair of sounds each. One step in four uses the
    // first one of the pair, but not one of the two steps after such a step
    if (odd == 1) {
        if (rnd == 3 && !mIsAltStepOdd && !mIsAltStepEven) {
            mIsAltStepOdd = TRUE;
            id = 0;
        } else {
            mIsAltStepOdd = FALSE;
            id = 1;
        }
    } else {
        if (rnd == 3 && !mIsAltStepOdd && !mIsAltStepEven) {
            mIsAltStepEven = TRUE;
            id = 2;
        } else {
            mIsAltStepEven = FALSE;
            id = 3;
        }
    }
    mStepNum++;

    switch (type) {
    case 0:
        pHandle = startSound(id + SE_TR_WalkMat1);
        break;
    case 1:
        pHandle = startSound(id + SE_TR_WalkRoom1);
        break;
    }
    if (pHandle == NULL) {
        return;
    }

    SetSide(pHandle, side);

    if (!sIsSlow) {
        pHandle->SetPitch(1.0f);
        pHandle->SetVolume(0.75f * (0.25f + 0.75f * rate), 0);
    } else {
        pHandle->SetPitch(0.2f);
        pHandle->SetVolume(0.25f + 0.75f * rate, 0);
    }
}

/**
 * @brief Starts a sound whose pitch and volume depend on a rate
 *
 * @param id Sound ID
 * @param rate Strength (0 to 1)
 * @param side Side of the speakers
 */
void RPBoxSoundActor::StartPitch(u32 id, f32 rate, int side) {
    if (rate < 0.002f) {
        return;
    }

    nw4r::snd::SoundHandle* pHandle = startSound(id);
    if (pHandle == NULL) {
        return;
    }

    SetSide(pHandle, side);

    if (!sIsSlow) {
        pHandle->SetPitch(0.75f + 0.25f * rate);
        pHandle->SetVolume(0.75f * (0.25f + 0.75f * rate), 0);
    } else {
        pHandle->SetPitch(0.2f * (0.75f + 0.25f * rate));
        pHandle->SetVolume(0.25f + 0.75f * rate, 0);
    }
}

/**
 * @brief Holds a sound whose pitch and volume depend on a rate
 *
 * @param id Sound ID
 * @param rate Strength (0 to 1)
 * @param side Side of the speakers
 */
void RPBoxSoundActor::HoldPitch(u32 id, f32 rate, int side) {
    if (rate < 0.002f) {
        return;
    }

    nw4r::snd::SoundHandle* pHandle =
        holdSound(static_cast<unsigned int>(id));
    if (pHandle == NULL) {
        return;
    }

    SetSide(pHandle, side);

    if (!sIsSlow) {
        pHandle->SetPitch(0.75f + 0.25f * rate);
        pHandle->SetVolume(0.75f * (0.25f + 0.75f * rate), 0);
    } else {
        pHandle->SetPitch(0.2f * (0.75f + 0.25f * rate));
        pHandle->SetVolume(0.25f + 0.75f * rate, 0);
    }
}

/**
 * @brief Starts a sound on one side
 */
void RPBoxSoundActor::Start(u32 id, int side) {
    nw4r::snd::SoundHandle* pHandle = startSound(id);
    if (pHandle == NULL) {
        return;
    }

    SetSide(pHandle, side);

    if (!sIsSlow) {
        pHandle->SetPitch(1.0f);
        pHandle->SetVolume(0.75f, 0);
    } else {
        pHandle->SetPitch(0.2f);
        pHandle->SetVolume(1.0f, 0);
    }
}

/**
 * @brief Holds a sound in the center
 */
void RPBoxSoundActor::Hold(u32 id) {
    nw4r::snd::SoundHandle* pHandle =
        holdSound(static_cast<unsigned int>(id));
    if (pHandle == NULL) {
        return;
    }

    if (!sIsSlow) {
        pHandle->SetPitch(1.0f);
        pHandle->SetVolume(0.75f, 0);
    } else {
        pHandle->SetPitch(0.2f);
        pHandle->SetVolume(1.0f, 0);
    }
}

/**
 * @brief Holds a sound of the audience
 * @details Quieter in slow motion, unlike the other sounds.
 *
 * @param id Sound ID
 * @param rate Excitement (0 to 1), 0 is half of the volume
 */
void RPBoxSoundActor::HoldCheer(u32 id, f32 rate) {
    nw4r::snd::SoundHandle* pHandle =
        holdSound(static_cast<unsigned int>(id));
    if (pHandle == NULL) {
        return;
    }

    f32 volume = 0.5f + 0.5f * rate;
    if (volume < 0.0f) {
        volume = 0.0f;
    }
    if (volume > 1.0f) {
        volume = 1.0f;
    }

    if (!sIsSlow) {
        pHandle->SetPitch(1.0f);
        pHandle->SetVolume(volume, 0);
    } else {
        pHandle->SetPitch(0.2f);
        f32 slow = 0.5f * volume;
        pHandle->SetVolume(slow, 0);
    }
}

/**
 * @brief Fades out a sound in every actor of the game, in 60 frames
 */
void RPBoxSoundActor::StopAll(u32 id) {
    RP_NW4R_LIST_FOREACH (RPSndAudioActorBase, it,
                          RPSndAudioActorBase::getActorList()) {
        it->stopSound(static_cast<unsigned int>(id), 60);
    }
}

/**
 * @brief Starts a sound in the center
 */
void RPBoxSoundActor::Start(u32 id) {
    nw4r::snd::SoundHandle* pHandle = startSound(id);
    if (pHandle == NULL) {
        return;
    }

    if (!sIsSlow) {
        pHandle->SetPitch(1.0f);
        pHandle->SetVolume(0.75f, 0);
    } else {
        pHandle->SetPitch(0.2f);
        pHandle->SetVolume(1.0f, 0);
    }
}

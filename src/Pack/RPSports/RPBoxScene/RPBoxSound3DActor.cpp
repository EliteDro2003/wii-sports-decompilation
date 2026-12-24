#include <Pack/RPAudio/archive/rp_Box_sound.h>
#include <Pack/RPSports/RPBoxScene/RPBoxSound3DActor.h>

#include <nw4r/snd.h>

BOOL RPBoxSound3DActor::sIsSlow;

static inline u16 CalcRandom() {
    static u32 u = 0x12345678;
    u = u * 0x19660D + 0x3C6EF35F;
    return u >> 16;
}

/**
 * @brief Plays new sounds at their normal pitch
 */
void RPBoxSound3DActor::SetSlowOff() {
    sIsSlow = FALSE;
}

/**
 * @brief Plays new sounds at a low pitch, for the slow motion
 */
void RPBoxSound3DActor::SetSlowOn() {
    sIsSlow = TRUE;
}

/**
 * @brief Holds a sound whose volume depends on a rate
 *
 * @param id Sound ID
 * @param rate Strength (0 to 1)
 */
void RPBoxSound3DActor::Hold(u32 id, f32 rate) {
    if (rate < 0.002f) {
        return;
    }

    nw4r::snd::SoundHandle* pHandle = holdSound(id, 0);
    if (pHandle == NULL) {
        return;
    }

    if (!sIsSlow) {
        pHandle->SetPitch(1.0f);
        pHandle->SetVolume(0.85f * (0.25f + 0.75f * rate), 0);
    } else {
        pHandle->SetPitch(0.2f);
        pHandle->SetVolume(0.25f + 0.75f * rate, 0);
    }

    nw4r::snd::SeqSoundHandle::WriteGlobalVariable(
        1, static_cast<s16>(10.0f * rate));
}

/**
 * @brief Starts a sound whose volume depends on a rate
 *
 * @param id Sound ID
 * @param rate Strength (0 to 1)
 */
void RPBoxSound3DActor::StartVolume(u32 id, f32 rate) {
    if (rate < 0.002f) {
        return;
    }

    nw4r::snd::SoundHandle* pHandle = startSound(id, 0);
    if (pHandle == NULL) {
        return;
    }

    if (!sIsSlow) {
        pHandle->SetPitch(1.0f);
        // The second call overwrites this volume
        if (id == SE_TR_Training_Tamayoke_trainer_throw) {
            pHandle->SetVolume(0.85f * (0.5f + 0.5f * rate), 0);
        }
        pHandle->SetVolume(0.85f * (0.25f + 0.75f * rate), 0);
    } else {
        pHandle->SetPitch(0.2f);
        pHandle->SetVolume(0.25f + 0.75f * rate, 0);
    }

    nw4r::snd::SeqSoundHandle::WriteGlobalVariable(
        1, static_cast<s16>(10.0f * rate));
}

/**
 * @brief Plays one of the footstep sounds
 *
 * @param type 0 for the ring, 1 for the gym
 * @param rate Strength (0 to 1)
 */
void RPBoxSound3DActor::PlayStep(int type, f32 rate) {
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
        pHandle = startSound(id + SE_TR_WalkMat1, 0);
        break;
    case 1:
        pHandle = startSound(id + SE_TR_WalkRoom1, 0);
        break;
    }
    if (pHandle == NULL) {
        return;
    }

    if (!sIsSlow) {
        pHandle->SetPitch(1.0f);
        pHandle->SetVolume(0.85f * (0.25f + 0.75f * rate), 0);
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
 */
void RPBoxSound3DActor::StartPitch(u32 id, f32 rate) {
    if (rate < 0.002f) {
        return;
    }

    nw4r::snd::SoundHandle* pHandle = startSound(id, 0);
    if (pHandle == NULL) {
        return;
    }

    if (!sIsSlow) {
        pHandle->SetPitch(0.75f + 0.25f * rate);
        pHandle->SetVolume(0.85f * (0.75f + 0.25f * rate), 0);
    } else {
        pHandle->SetPitch(0.2f * (0.75f + 0.25f * rate));
        pHandle->SetVolume(0.75f + 0.25f * rate, 0);
    }
}

/**
 * @brief Holds a sound whose pitch and volume depend on a rate
 *
 * @param id Sound ID
 * @param rate Strength (0 to 1)
 */
void RPBoxSound3DActor::HoldPitch(u32 id, f32 rate) {
    if (rate < 0.002f) {
        return;
    }

    nw4r::snd::SoundHandle* pHandle = holdSound(id, 0);
    if (pHandle == NULL) {
        return;
    }

    if (!sIsSlow) {
        pHandle->SetPitch(0.75f + 0.25f * rate);
        pHandle->SetVolume(0.85f * (0.25f + 0.75f * rate), 0);
    } else {
        pHandle->SetPitch(0.2f * (0.75f + 0.25f * rate));
        pHandle->SetVolume(0.25f + 0.75f * rate, 0);
    }

    nw4r::snd::SeqSoundHandle::WriteGlobalVariable(
        1, static_cast<s16>(10.0f * rate));
}

/**
 * @brief Starts a sound at full strength
 */
void RPBoxSound3DActor::Start(u32 id) {
    nw4r::snd::SoundHandle* pHandle = startSound(id, 0);
    if (pHandle == NULL) {
        return;
    }

    if (!sIsSlow) {
        pHandle->SetPitch(1.0f);
        pHandle->SetVolume(0.85f, 0);
    } else {
        pHandle->SetPitch(0.2f);
        pHandle->SetVolume(1.0f, 0);
    }
}

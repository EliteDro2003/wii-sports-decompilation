#include <Pack/RPSports/RPGolScene/RPGolSound.h>

#include <Pack/RPAudio/archive/rp_Gol_sound.h>
#include <Pack/RPSports/RPGolScene/RPGolKColManager.h>
#include <Pack/RPSports/RPGolScene/RPGolSystemSound.h>

#include <nw4r/snd.h>

// NOTE: The functions are written in reverse address order (-inline deferred).

void RPGolSystemSound::Start(u32 id) {
    startSound(id);
}

/**
 * @brief Holds the sound of the wind
 * @details The sound is a sequence, which gets both values as variables.
 *
 * @param speed Wind speed
 * @param dir Direction of the wind from the view of the camera (0-7)
 */
void RPGolSystemSound::HoldWind(int speed, int dir) {
    nw4r::snd::SoundHandle* pHandle = holdSound(static_cast<u32>(SE_LV_Wind));
    if (pHandle != NULL) {
        nw4r::snd::SeqSoundHandle handle(pHandle);
        handle.WriteVariable(0, static_cast<s8>(speed));
        handle.WriteVariable(1, static_cast<s8>(dir));
    }
}

/**
 * @brief Starts the sound of the ball that lands
 * @details The attributes None, Valley, Target, Tee and OB2 have no sound.
 *
 * @param attr Ground attribute
 * @param power Strength of the impact (0-1)
 */
void RPGolSound::StartBound(int attr, f32 power) {
    if (power < 0.002f) {
        return;
    }

    nw4r::snd::SoundHandle* pHandle;
    f32 volume;

    switch (attr) {
    case RPGolKColManager::EAttribute_Fairway:
        pHandle = startSound(
            static_cast<unsigned int>(SE_TR_BALL_BOUND_FAIRWAY), 0);
        volume = 0.2f + 0.8f * power;
        break;
    case RPGolKColManager::EAttribute_Rough:
    case RPGolKColManager::EAttribute_OB:
    case RPGolKColManager::EAttribute_Forest:
        pHandle = startSound(static_cast<unsigned int>(SE_TR_BALL_BOUND_ROUGH),
                             0);
        volume = 0.2f + 0.8f * power;
        break;
    case RPGolKColManager::EAttribute_Bunker:
    case RPGolKColManager::EAttribute_SandOB:
        pHandle = startSound(static_cast<unsigned int>(SE_TR_BALL_BOUND_SAND),
                             0);
        volume = 0.2f + 0.8f * power;
        break;
    case RPGolKColManager::EAttribute_Green:
    case RPGolKColManager::EAttribute_GreenEdge:
        pHandle = startSound(static_cast<unsigned int>(SE_TR_BALL_BOUND_GREEN),
                             0);
        volume = 0.2f + 0.8f * power;
        break;
    case RPGolKColManager::EAttribute_Water:
        pHandle = startSound(static_cast<unsigned int>(SE_TR_BALL_IN_WATER), 0);
        volume = 0.2f + 0.8f * power;
        break;
    case RPGolKColManager::EAttribute_CupSide:
        pHandle = startSound(static_cast<unsigned int>(SE_TR_CupKerareta), 0);
        volume = 0.2f + 0.8f * power;
        break;
    case RPGolKColManager::EAttribute_Cup:
        pHandle = startSound(static_cast<unsigned int>(SE_TR_CUP_IN), 0);
        // Loud for any impact
        volume = 0.9f + 0.1f * power;
        break;
    case RPGolKColManager::EAttribute_Cliff:
        pHandle = startSound(static_cast<unsigned int>(SE_TR_BALL_BOUND_ROCK),
                             0);
        volume = 0.2f + 0.8f * power;
        break;
    case RPGolKColManager::EAttribute_None:
    case RPGolKColManager::EAttribute_Valley:
    case RPGolKColManager::EAttribute_Target:
    case RPGolKColManager::EAttribute_Tee:
        return;
    case RPGolKColManager::EAttribute_OB2:
    default:
        return;
    }

    if (pHandle != NULL) {
        if (volume > 1.0f) {
            volume = 1.0f;
        }
        if (volume < 0.0f) {
            volume = 0.0f;
        }
        pHandle->SetVolume(volume, 0);
    }
}

/**
 * @brief Holds the sound of the ball that rolls
 *
 * @param attr Ground attribute
 * @param volume Volume (0-1)
 */
void RPGolSound::HoldRoll(u16 attr, f32 volume) {
    if (volume < 0.002f) {
        return;
    }

    nw4r::snd::SoundHandle* pHandle;

    switch (attr) {
    case RPGolKColManager::EAttribute_Fairway:
        pHandle = holdSound(static_cast<unsigned int>(SE_LV_BALL_ROLL_FAIRWAY),
                            0);
        break;
    case RPGolKColManager::EAttribute_Rough:
    case RPGolKColManager::EAttribute_OB:
    case RPGolKColManager::EAttribute_Forest:
        pHandle = holdSound(static_cast<unsigned int>(SE_LV_BALL_ROLL_ROUGH),
                            0);
        break;
    case RPGolKColManager::EAttribute_Bunker:
    case RPGolKColManager::EAttribute_SandOB:
        pHandle = holdSound(static_cast<unsigned int>(SE_LV_BALL_ROLL_SAND), 0);
        break;
    case RPGolKColManager::EAttribute_Green:
    case RPGolKColManager::EAttribute_GreenEdge:
    case RPGolKColManager::EAttribute_CupSide:
    case RPGolKColManager::EAttribute_Cup:
        pHandle = holdSound(static_cast<unsigned int>(SE_LV_BALL_ROLL_GREEN),
                            0);
        break;
    case RPGolKColManager::EAttribute_Cliff:
        pHandle = holdSound(static_cast<unsigned int>(SE_LV_BALL_ROLL_ROCK), 0);
        break;
    case RPGolKColManager::EAttribute_None:
    case RPGolKColManager::EAttribute_Water:
    case RPGolKColManager::EAttribute_Valley:
    case RPGolKColManager::EAttribute_Target:
    case RPGolKColManager::EAttribute_Tee:
        return;
    case RPGolKColManager::EAttribute_OB2:
    default:
        return;
    }

    if (pHandle != NULL) {
        if (volume < 0.0f) {
            volume = 0.0f;
        }
        if (volume > 1.0f) {
            volume = 1.0f;
        }
        pHandle->SetVolume(volume, 0);
    }
}

/**
 * @brief Starts the sounds of the ground when the club gets to the ball
 * @details Each ground has two sounds. The power only sets the volume of the
 * second one (_TVSP).
 *
 * @param attr Ground attribute
 * @param power Strength of the hit. Values above 1 count as 1
 */
void RPGolSound::StartShot(int attr, f32 power) {
    if (power < 0.002f) {
        return;
    }

    nw4r::snd::SoundHandle* pHandle;

    // Both sounds of the ground
    switch (attr) {
    case RPGolKColManager::EAttribute_Fairway:
        startSound(static_cast<unsigned int>(SE_TR_HIT_GROUND_FAIRWAY), 0);
        pHandle = startSound(
            static_cast<unsigned int>(SE_TR_HIT_GROUND_FAIRWAY_TVSP), 0);
        break;
    case RPGolKColManager::EAttribute_Rough:
    case RPGolKColManager::EAttribute_OB:
    case RPGolKColManager::EAttribute_Forest:
        startSound(static_cast<unsigned int>(SE_TR_HIT_GROUND_ROUGH), 0);
        pHandle = startSound(
            static_cast<unsigned int>(SE_TR_HIT_GROUND_ROUGH_TVSP), 0);
        break;
    case RPGolKColManager::EAttribute_Bunker:
    case RPGolKColManager::EAttribute_SandOB:
        startSound(static_cast<unsigned int>(SE_TR_HIT_GROUND_SAND), 0);
        pHandle = startSound(
            static_cast<unsigned int>(SE_TR_HIT_GROUND_SAND_TVSP), 0);
        break;
    case RPGolKColManager::EAttribute_Green:
    case RPGolKColManager::EAttribute_GreenEdge:
    case RPGolKColManager::EAttribute_CupSide:
    case RPGolKColManager::EAttribute_Cup:
        startSound(static_cast<unsigned int>(SE_TR_HIT_GROUND_GREEN), 0);
        pHandle = startSound(
            static_cast<unsigned int>(SE_TR_HIT_GROUND_GREEN_TVSP), 0);
        break;
    case RPGolKColManager::EAttribute_Water:
        startSound(static_cast<unsigned int>(SE_TR_HIT_GROUND_WATER), 0);
        pHandle = startSound(
            static_cast<unsigned int>(SE_TR_HIT_GROUND_WATER_TVSP), 0);
        break;
    case RPGolKColManager::EAttribute_Tee:
        startSound(static_cast<unsigned int>(SE_TR_HIT_GROUND_PIN), 0);
        pHandle = startSound(
            static_cast<unsigned int>(SE_TR_HIT_GROUND_PIN_TVSP), 0);
        break;
    case RPGolKColManager::EAttribute_Cliff:
        startSound(static_cast<unsigned int>(SE_TR_HIT_GROUND_ROCK), 0);
        pHandle = startSound(
            static_cast<unsigned int>(SE_TR_HIT_GROUND_ROCK_TVSP), 0);
        break;
    case RPGolKColManager::EAttribute_None:
    case RPGolKColManager::EAttribute_Valley:
        return;
    case RPGolKColManager::EAttribute_OB2:
    case RPGolKColManager::EAttribute_Target:
    default:
        return;
    }

    // Volume of the second one, at least one half
    if (pHandle != NULL) {
        f32 volume = 0.5f + 0.5f * power;
        if (volume > 1.0f) {
            volume = 1.0f;
        }
        if (volume < 0.0f) {
            volume = 0.0f;
        }
        pHandle->SetVolume(volume, 0);
    }
}

/**
 * @brief Starts a sound of the club: its swing, or its hit on the ball
 *
 * @param id Sound ID
 * @param power Strength of the sound, for the volume and the pitch. Values
 * above 1 only raise the pitch.
 */
void RPGolSound::StartSwing(u32 id, f32 power) {
    f32 volume = 0.0f;
    if (power < 0.002f) {
        return;
    }

    nw4r::snd::SoundHandle* pHandle = startSound(id, 0);
    if (pHandle != NULL) {
        // MATCH: The original tests the ID twice against 5, and has the
        // constants of an unused volume. The rest of the two blocks is a guess.
        if (id == SE_TR_PUTTER_HIT) {
            volume = 0.2f + 0.8f * power;
        }
        if (id == SE_TR_PUTTER_HIT) {
            volume = 0.2f + 0.8f * power;
        }

        volume = 0.25f + 0.75f * power;
        if (volume > 1.0f) {
            volume = 1.0f;
        }
        if (volume < 0.0f) {
            volume = 0.0f;
        }
        pHandle->SetVolume(volume, 0);

        // This limits the volume again, not the pitch
        f32 pitch = 0.9f + 0.1f * power;
        if (volume > 2.0f) {
            volume = 2.0f;
        }
        if (volume < 0.0f) {
            volume = 0.0f;
        }
        pHandle->SetPitch(pitch);
    }
}

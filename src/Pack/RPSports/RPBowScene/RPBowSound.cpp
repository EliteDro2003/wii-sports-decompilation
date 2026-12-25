#include <Pack/types_pack.h>
#include <Pack/RPAudio/archive/rp_Bow_sound.h>
#include <Pack/RPSports/RPBowScene/RPBowSoundObject.h>
#include <Pack/RPUtility/RPUtlRandom.h>
#include <nw4r/snd.h>

// NOTE: No official symbols exist for this unit. Names are guesses.
// Each function starts a sound and sets its volume from a strength, which is 1
// for a full hit. A strength under 0.002 makes no sound, and neither does
// anything while gBowSoundIsMuted is set. Most sounds of the side lanes have
// their own numbers, with NPC in the name.

// The two functions have an overload for each integer type
#define START_SOUND(id) pObj->startSound(static_cast<unsigned int>(id), 0)
#define HOLD_SOUND(id) pObj->holdSound(static_cast<unsigned int>(id), 0)

extern "C" {

f32 gBowSoundLastPinStrength; // Of the last hit between two pins
u8 gBowSoundIsMuted;
u32 gBowSoundRandomSeed = 0x12345678; // For the footsteps

// With -inline deferred, MWCC emits functions in reverse source order, so
// they are written here from the highest address down.

/**
 * @brief Plays the sound of the ball that hits a pin
 *
 * @param isSideLane Whether to play the sound of the side lanes
 */
void RPBowSoundStartBallPin(RPBowSoundObject* pObj, int isSideLane,
                            f32 strength, f32 /* pitch */) {
    if (gBowSoundIsMuted == 1) {
        return;
    }

    if (strength < 0.002f) {
        return;
    }

    nw4r::snd::SoundHandle* pHandle;
    if (isSideLane == 0) {
        pHandle = START_SOUND(SE_TR_BowlHitPin1);
    } else {
        pHandle = START_SOUND(SE_TR_BowlHitPin1_NPC);
    }

    if (pHandle == NULL) {
        return;
    }

    f32 volume = 0.5f * strength + 0.5f;
    if (volume > 1.0f) {
        volume = 1.0f;
    }
    if (volume < 0.0f) {
        volume = 0.0f;
    }
    pHandle->SetVolume(volume, 0);
    pHandle->SetPitch(0.2f * strength + 0.9f);
}

/**
 * @brief Plays the sound of a pin that hits another pin
 * @details When two hits in a row have a strength of 1, the second one is
 * weakened by up to 0.15, so that they sound different.
 */
void RPBowSoundStartPinPin(RPBowSoundObject* pObj, int isSideLane, f32 strength,
                           f32 /* pitch */) {
    if (gBowSoundIsMuted == 1) {
        return;
    }

    if (strength < 0.002f) {
        return;
    }

    f32 value;
    if (1.0f == strength && 1.0f == gBowSoundLastPinStrength) {
        f32 r = 0.15f * RPUtlRandom::getF32();
        value = strength - r;
    } else {
        value = strength;
    }
    gBowSoundLastPinStrength = strength;

    nw4r::snd::SoundHandle* pHandle;
    if (isSideLane == 0) {
        pHandle = START_SOUND(SE_TR_PinHitPin1);
    } else {
        pHandle = START_SOUND(SE_TR_PinHitPin1_NPC);
    }

    if (pHandle == NULL) {
        return;
    }

    f32 volume = 0.5f * value + 0.5f;
    if (volume > 1.0f) {
        volume = 1.0f;
    }
    if (volume < 0.0f) {
        volume = 0.0f;
    }
    pHandle->SetVolume(volume, 0);
    pHandle->SetPitch(0.2f * value + 0.9f);
}

/**
 * @brief Plays the sound of a pin that hits the lane
 */
void RPBowSoundStartPinFloor(RPBowSoundObject* pObj, int isSideLane,
                             f32 strength) {
    if (gBowSoundIsMuted == 1) {
        return;
    }

    if (strength < 0.002f) {
        return;
    }

    nw4r::snd::SoundHandle* pHandle;
    if (isSideLane == 0) {
        pHandle = START_SOUND(SE_TR_PinHitFloor1);
    } else {
        pHandle = START_SOUND(SE_TR_PinHitFloor1_NPC);
    }

    if (pHandle == NULL) {
        return;
    }

    f32 volume = 0.5f * strength + 0.5f;
    if (volume > 1.0f) {
        volume = 1.0f;
    }
    if (volume < 0.0f) {
        volume = 0.0f;
    }
    pHandle->SetVolume(volume, 0);
    pHandle->SetPitch(0.2f * strength + 0.9f);
}

/**
 * @brief Plays the sound of the ball that hits the wall behind the pins, with
 * different sounds for a fast and a slow ball
 */
void RPBowSoundStartBallWall(RPBowSoundObject* pObj, int isSideLane,
                             f32 strength) {
    if (gBowSoundIsMuted == 1) {
        return;
    }

    if (strength < 0.002f) {
        return;
    }

    nw4r::snd::SoundHandle* pHandle;
    if (strength > 0.7f) {
        if (isSideLane == 0) {
            pHandle = START_SOUND(SE_TR_BowlHitWallFast);
        } else {
            pHandle = START_SOUND(SE_TR_BowlHitWallFast_NPC);
        }
    } else {
        if (isSideLane == 0) {
            pHandle = START_SOUND(SE_TR_BowlHitWallSlow);
        } else {
            pHandle = START_SOUND(SE_TR_BowlHitWallSlow_NPC);
        }
    }

    if (pHandle == NULL) {
        return;
    }

    f32 volume = 0.5f * strength + 0.5f;
    if (volume > 1.0f) {
        volume = 1.0f;
    }
    if (volume < 0.0f) {
        volume = 0.0f;
    }
    pHandle->SetVolume(volume, 0);
    pHandle->SetPitch(0.2f * strength + 0.9f);
}

/**
 * @brief Plays the sound of a footstep of the player
 * @details Odd and even steps have a normal sound and an alternative one each.
 * The alternative one plays with a chance of 1 in 4, but never on the two steps
 * after another alternative one.
 */
void RPBowSoundStartStep(RPBowSoundObject* pObj, f32 strength) {
    if (gBowSoundIsMuted == 1) {
        return;
    }

    // MATCH: the new seed must be stored after the step count is read
    u32 seed = gBowSoundRandomSeed * 0x19660D + 0x3C6EF35F;
    int odd = pObj->stepCount & 1;
    gBowSoundRandomSeed = seed;
    u16 rnd = (u16)(seed >> 16) >> 14;
    int id;
    if (odd == 1) {
        if (rnd == 3 && !pObj->isOddStepAlt && !pObj->isEvenStepAlt) {
            pObj->isOddStepAlt = TRUE;
            id = 0;
        } else {
            pObj->isOddStepAlt = FALSE;
            id = 1;
        }
    } else {
        if (rnd == 3 && !pObj->isOddStepAlt && !pObj->isEvenStepAlt) {
            pObj->isEvenStepAlt = TRUE;
            id = 2;
        } else {
            pObj->isEvenStepAlt = FALSE;
            id = 3;
        }
    }

    pObj->stepCount++;
    nw4r::snd::SoundHandle* pHandle =
        pObj->startSound(static_cast<u32>(SE_TR_bow_walk1 + id), 0);
    if (pHandle == NULL) {
        return;
    }

    if (strength > 1.0f) {
        strength = 1.0f;
    }
    if (strength < 0.0f) {
        strength = 0.0f;
    }
    pHandle->SetVolume(strength, 0);
}

/**
 * @brief Keeps the sound of the rolling ball playing for this frame
 *
 * @param id SE_LV_BowlRoll or SE_LV_BowlRollGutter. Other sounds do not play
 */
void RPBowSoundHoldRoll(RPBowSoundObject* pObj, u32 id, int isSideLane,
                        f32 strength) {
    if (gBowSoundIsMuted == 1) {
        return;
    }

    nw4r::snd::SoundHandle* pHandle = NULL;
    if (strength < 0.002f) {
        return;
    }

    if (id == SE_LV_BowlRoll) {
        if (isSideLane == 0) {
            pHandle = HOLD_SOUND(SE_LV_BowlRoll);
        } else {
            pHandle = HOLD_SOUND(SE_LV_BowlRoll_NPC);
        }
    }

    if (id == SE_LV_BowlRollGutter) {
        if (isSideLane == 0) {
            pHandle = HOLD_SOUND(SE_LV_BowlRollGutter);
        } else {
            pHandle = HOLD_SOUND(SE_LV_BowlRollGutter_NPC);
        }
    }

    if (pHandle == NULL) {
        return;
    }

    f32 volume = 2.0f * strength;
    if (volume > 1.0f) {
        volume = 1.0f;
    }
    if (volume < 0.0f) {
        volume = 0.0f;
    }
    pHandle->SetVolume(volume, 0);
}

/**
 * @brief Plays any sound of the ball
 * @details The volume is the same in all cases, except that it is at most 0.8
 * on a side lane. SE_TR_HitFloor_TVSP does not have this limit.
 */
void RPBowSoundStart(RPBowSoundObject* pObj, u32 id, int isSideLane,
                     f32 strength) {
    if (gBowSoundIsMuted == 1) {
        return;
    }

    if (strength < 0.002f) {
        return;
    }

    nw4r::snd::SoundHandle* pHandle = pObj->startSound(id, 0);
    if (pHandle == NULL) {
        return;
    }

    if (isSideLane == 0) {
        if (id == SE_TR_HitFloor_TVSP) {
            f32 volume = 0.7f * strength + 0.3f;
            if (volume > 1.0f) {
                volume = 1.0f;
            }
            if (volume < 0.0f) {
                volume = 0.0f;
            }
            pHandle->SetVolume(volume, 0);
        } else {
            f32 volume = 0.7f * strength + 0.3f;
            if (volume > 1.0f) {
                volume = 1.0f;
            }
            if (volume < 0.0f) {
                volume = 0.0f;
            }
            pHandle->SetVolume(volume, 0);
        }
    } else {
        if (id == SE_TR_HitFloor_TVSP) {
            f32 volume = 0.7f * strength + 0.3f;
            if (volume > 1.0f) {
                volume = 1.0f;
            }
            if (volume < 0.0f) {
                volume = 0.0f;
            }
            pHandle->SetVolume(volume, 0);
        } else {
            f32 volume = 0.7f * strength + 0.3f;
            if (volume > 0.8f) {
                volume = 0.8f;
            }
            if (volume < 0.0f) {
                volume = 0.0f;
            }
            pHandle->SetVolume(volume, 0);
        }
    }
}

/**
 * @brief Plays any sound more quietly the higher a count is
 *
 * @param num Takes 5% from the volume for each count, up to 20. A rest of 0.1
 * stays
 */
void RPBowSoundStartFalloff(RPBowSoundObject* pObj, u32 id, int num,
                            f32 strength) {
    if (gBowSoundIsMuted == 1) {
        return;
    }

    if (strength < 0.002f) {
        return;
    }

    nw4r::snd::SoundHandle* pHandle = pObj->startSound(id, 0);
    if (pHandle == NULL) {
        return;
    }

    if (num > 20) {
        num = 20;
    }

    f32 volume = (0.5f * strength + 0.5f) * (-0.05f * num + 1.0f) + 0.1f;
    if (volume > 1.0f) {
        volume = 1.0f;
    }
    if (volume < 0.0f) {
        volume = 0.0f;
    }
    pHandle->SetVolume(volume, 0);
}

/**
 * @brief Turns the sounds of this file off or on
 */
void RPBowSoundSetMute(u8 isMuted) {
    gBowSoundIsMuted = isMuted;
}

// Not in the final game (stripped by the linker), but needed to order the
// float constants. The name and body are guesses.
f32 RPBowSndStripped(f32 strength, int num, u32 count) {
    if (strength < 0.0f) {
        return 0.0f;
    }
    if (strength < 0.002f) {
        return 0.0f;
    }
    f32 volume = (0.5f * strength + 0.5f) * (-0.05f * num + 1.0f) + 0.1f;
    return volume + count;
}

} // extern "C"

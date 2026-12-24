#include <Pack/RPSports/RPBsbScene/RPBsbSound3DActor.h>

#include <Pack/RPAudio/archive/rp_Bsb_sound.h>
#include <Pack/RPSports/RPBsbScene/RPBsbField.h>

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
 * @brief Plays the sound of the ball hitting the stadium
 *
 * @param attribute RPBsbField::EAttribute of what the ball hits
 * @param volume Volume from 0 to 1
 */
void RPBsbSound3DActor::StartBound(int attribute, f32 volume) {
    nw4r::snd::SoundHandle* pHandle = NULL;

    switch (attribute) {
    case 0:
        pHandle =
            startSound(static_cast<unsigned int>(SE_TR_BallBoundDirt), 0);
        break;
    case RPBsbField::EAttribute_HomeBase:
    case RPBsbField::EAttribute_Base:
    case RPBsbField::EAttribute_Dirt:
    case RPBsbField::EAttribute_FoulDirt:
        pHandle =
            startSound(static_cast<unsigned int>(SE_TR_BallBoundDirt), 0);
        break;
    case RPBsbField::EAttribute_Wall:
    case RPBsbField::EAttribute_FoulPole:
    case RPBsbField::EAttribute_Stand:
        pHandle = startSound(static_cast<unsigned int>(SE_TR_BallHitFence), 0);
        break;
    case RPBsbField::EAttribute_Grass:
    case RPBsbField::EAttribute_FoulGrass:
        pHandle =
            startSound(static_cast<unsigned int>(SE_TR_BallBoundGrass), 0);
        break;
    case RPBsbField::EAttribute_OuterWall:
    case RPBsbField::EAttribute_FairEdge:
    case RPBsbField::EAttribute_FoulEdge:
        pHandle =
            startSound(static_cast<unsigned int>(SE_TR_BallBound_Dummy), 0);
        break;
    }

    if (pHandle != NULL) {
        pHandle->SetVolume(ClampVolume(0.7f + 0.3f * volume), 0);
    }
}

/**
 * @brief Plays the sound of a rolling ball for one more frame
 *
 * @param id SE_LV_BallRollGrass or SE_LV_BallRollDirt
 * @param volume Volume from 0 to 1, silent below 0.25
 */
void RPBsbSound3DActor::HoldRoll(u32 id, f32 volume) {
    if (volume < 0.25f) {
        return;
    }

    nw4r::snd::SoundHandle* pHandle = holdSound(id, 0);
    if (pHandle != NULL) {
        pHandle->SetVolume(ClampVolume(0.4f + 0.6f * volume), 0);
    }
}

/**
 * @brief Plays a sound of the ball
 *
 * @bug A catch by a fielder (SE_TR_FieldPlayerCatch) should have the plain
 * volume, like a catch by the catcher. The second test overwrites it with the
 * raised volume of the other sounds. So a slow ball is too loud in the glove,
 * by up to 0.4.
 *
 * @param id Sound
 * @param volume Volume from 0 to 1
 * @param remoteFlag Remote speakers to use
 */
void RPBsbSound3DActor::StartBall(u32 id, f32 volume, u32 remoteFlag) {
    setRemoteFlag(remoteFlag);

    nw4r::snd::SoundHandle* pHandle = startSound(id, 0);
    if (pHandle != NULL) {
        f32 v = 0.0f;
        // No effect, see the bug above
        if (id == SE_TR_FieldPlayerCatch) {
            v = volume;
        }
        if (id == SE_TR_CatcherCatch) {
            v = volume;
        } else {
            v = 0.4f + 0.6f * volume;
        }
        volume = v;

        pHandle->SetVolume(ClampVolume(volume), 0);
    }
}

/**
 * @brief Plays a sound of a player
 *
 * @param id Sound
 * @param volume Volume from 0 to 1
 * @param remoteFlag Remote speakers to use
 */
void RPBsbSound3DActor::StartPlayer(u32 id, f32 volume, u32 remoteFlag) {
    setRemoteFlag(remoteFlag);

    nw4r::snd::SoundHandle* pHandle = startSound(id, 0);
    if (pHandle != NULL) {
        f32 scaled = 0.0f;
        scaled = 0.3f + 0.7f * volume;
        pHandle->SetVolume(ClampVolume(scaled), 0);
    }
}

#include <Pack/RPSports/RPGolScene/RPGolSound.h>

#include <Pack/RPSports/RPGolScene/RPGolKColManager.h>
#include <Pack/RPSports/RPGolScene/RPGolSystemSound.h>

#include <nw4r/snd.h>

void RPGolSystemSound::Start(u32 id) {
    startSound(id);
}

void RPGolSystemSound::HoldSeq(int var0, int var1) {
    nw4r::snd::SoundHandle* pHandle = holdSound(0x67UL);
    if (pHandle != NULL) {
        nw4r::snd::SeqSoundHandle handle(pHandle);
        handle.WriteVariable(0, static_cast<s8>(var0));
        handle.WriteVariable(1, static_cast<s8>(var1));
    }
}

void RPGolSound::StartBound(int attr, f32 power) {
    if (power < 0.002f) {
        return;
    }

    nw4r::snd::SoundHandle* pHandle;
    f32 volume;

    switch (attr) {
    case RPGolKColManager::EAttribute_Fairway:
        pHandle = startSound(0x2Bu, 0);
        volume = 0.2f + 0.8f * power;
        break;
    case RPGolKColManager::EAttribute_Rough:
    case RPGolKColManager::EAttribute_OB:
    case RPGolKColManager::EAttribute_Forest:
        pHandle = startSound(0x2Du, 0);
        volume = 0.2f + 0.8f * power;
        break;
    case RPGolKColManager::EAttribute_Bunker:
    case RPGolKColManager::EAttribute_SandOB:
        pHandle = startSound(0x2Eu, 0);
        volume = 0.2f + 0.8f * power;
        break;
    case RPGolKColManager::EAttribute_Green:
    case RPGolKColManager::EAttribute_GreenEdge:
        pHandle = startSound(0x2Cu, 0);
        volume = 0.2f + 0.8f * power;
        break;
    case RPGolKColManager::EAttribute_Water:
        pHandle = startSound(0x30u, 0);
        volume = 0.2f + 0.8f * power;
        break;
    case RPGolKColManager::EAttribute_CupSide:
        pHandle = startSound(0x3Bu, 0);
        volume = 0.2f + 0.8f * power;
        break;
    case RPGolKColManager::EAttribute_Cup:
        pHandle = startSound(0x36u, 0);
        volume = 0.9f + 0.1f * power;
        break;
    case RPGolKColManager::EAttribute_Cliff:
        pHandle = startSound(0x2Fu, 0);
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

void RPGolSound::HoldRoll(u16 attr, f32 volume) {
    if (volume < 0.002f) {
        return;
    }

    nw4r::snd::SoundHandle* pHandle;

    switch (attr) {
    case RPGolKColManager::EAttribute_Fairway:
        pHandle = holdSound(0x31u, 0);
        break;
    case RPGolKColManager::EAttribute_Rough:
    case RPGolKColManager::EAttribute_OB:
    case RPGolKColManager::EAttribute_Forest:
        pHandle = holdSound(0x33u, 0);
        break;
    case RPGolKColManager::EAttribute_Bunker:
    case RPGolKColManager::EAttribute_SandOB:
        pHandle = holdSound(0x34u, 0);
        break;
    case RPGolKColManager::EAttribute_Green:
    case RPGolKColManager::EAttribute_GreenEdge:
    case RPGolKColManager::EAttribute_CupSide:
    case RPGolKColManager::EAttribute_Cup:
        pHandle = holdSound(0x32u, 0);
        break;
    case RPGolKColManager::EAttribute_Cliff:
        pHandle = holdSound(0x35u, 0);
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

void RPGolSound::StartShot(int attr, f32 power) {
    if (power < 0.002f) {
        return;
    }

    nw4r::snd::SoundHandle* pHandle;

    switch (attr) {
    case RPGolKColManager::EAttribute_Fairway:
        startSound(0xFu, 0);
        pHandle = startSound(0x10u, 0);
        break;
    case RPGolKColManager::EAttribute_Rough:
    case RPGolKColManager::EAttribute_OB:
    case RPGolKColManager::EAttribute_Forest:
        startSound(0x13u, 0);
        pHandle = startSound(0x14u, 0);
        break;
    case RPGolKColManager::EAttribute_Bunker:
    case RPGolKColManager::EAttribute_SandOB:
        startSound(0x15u, 0);
        pHandle = startSound(0x16u, 0);
        break;
    case RPGolKColManager::EAttribute_Green:
    case RPGolKColManager::EAttribute_GreenEdge:
    case RPGolKColManager::EAttribute_CupSide:
    case RPGolKColManager::EAttribute_Cup:
        startSound(0x11u, 0);
        pHandle = startSound(0x12u, 0);
        break;
    case RPGolKColManager::EAttribute_Water:
        startSound(0x17u, 0);
        pHandle = startSound(0x18u, 0);
        break;
    case RPGolKColManager::EAttribute_Tee:
        startSound(0xDu, 0);
        pHandle = startSound(0xEu, 0);
        break;
    case RPGolKColManager::EAttribute_Cliff:
        startSound(0x19u, 0);
        pHandle = startSound(0x1Au, 0);
        break;
    case RPGolKColManager::EAttribute_None:
    case RPGolKColManager::EAttribute_Valley:
        return;
    case RPGolKColManager::EAttribute_OB2:
    case RPGolKColManager::EAttribute_Target:
    default:
        return;
    }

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

void RPGolSound::StartSwing(u32 id, f32 power) {
    f32 volume = 0.0f;
    if (power < 0.002f) {
        return;
    }

    nw4r::snd::SoundHandle* pHandle = startSound(id, 0);
    if (pHandle != NULL) {
        // NOTE: The original has two unused tests of the ID against 5, and the
        // constants of a volume that is not used. The conditions are guesses.
        if (id == 5) {
            volume = 0.2f + 0.8f * power;
        }
        if (id == 5) {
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

        // NOTE: The original limits the volume again instead of the pitch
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

#include <Pack/RPSports/RPBoxScene/RPBoxSoundActor.h>

#include <nw4r/snd.h>
#include <nw4r/ut.h>

BOOL RPBoxSoundActor::sIsSlow;

static inline u16 CalcRandom() {
    static u32 u = 0x12345678;
    u = u * 0x19660D + 0x3C6EF35F;
    return u >> 16;
}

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

void RPBoxSoundActor::SetSlowOff() {
    sIsSlow = FALSE;
}

void RPBoxSoundActor::SetSlowOn() {
    sIsSlow = TRUE;
}

void RPBoxSoundActor::Hold(u32 id, int side, f32 rate) {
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

// The linker strips this function. Its place in the file sets the order of the
// template functions. Its name and its body are guesses.
void RPBoxSoundActor::StartSide(u32 id, int side, f32 rate) {
    if (rate < 0.002f) {
        return;
    }

    nw4r::snd::SoundHandle* pHandle = startSound(id);
    if (pHandle == NULL) {
        return;
    }

    SetSide(pHandle, side);
}

void RPBoxSoundActor::PlayStep(int side, int type, f32 rate) {
    nw4r::snd::SoundHandle* pHandle = NULL;
    if (rate < 0.002f) {
        return;
    }

    u32 id;
    u16 rnd = CalcRandom() >> 14;
    int odd = mStepNum & 1;

    // Rarely use the other sound of the pair, but never twice in a row
    if (odd == 1) {
        if (rnd == 3 && !mIsAltStepLeft && !mIsAltStepRight) {
            mIsAltStepLeft = TRUE;
            id = 0;
        } else {
            mIsAltStepLeft = FALSE;
            id = 1;
        }
    } else {
        if (rnd == 3 && !mIsAltStepLeft && !mIsAltStepRight) {
            mIsAltStepRight = TRUE;
            id = 2;
        } else {
            mIsAltStepRight = FALSE;
            id = 3;
        }
    }
    mStepNum++;

    switch (type) {
    case 0:
        pHandle = startSound(id + 0x44);
        break;
    case 1:
        pHandle = startSound(id + 0x48);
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

void RPBoxSoundActor::StartPitch(u32 id, int side, f32 rate) {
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

void RPBoxSoundActor::HoldPitch(u32 id, int side, f32 rate) {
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

void RPBoxSoundActor::StopAll(u32 id) {
    RP_NW4R_LIST_FOREACH (RPSndAudioActorBase, it,
                          RPSndAudioActorBase::getActorList()) {
        it->stopSound(static_cast<unsigned int>(id), 60);
    }
}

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

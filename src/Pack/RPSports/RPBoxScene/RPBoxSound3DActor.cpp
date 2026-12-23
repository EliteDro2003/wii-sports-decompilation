#include <Pack/RPSports/RPBoxScene/RPBoxSound3DActor.h>

#include <nw4r/snd.h>

BOOL RPBoxSound3DActor::sIsSlow;

static inline u16 CalcRandom() {
    static u32 u = 0x12345678;
    u = u * 0x19660D + 0x3C6EF35F;
    return u >> 16;
}

void RPBoxSound3DActor::SetSlowOff() {
    sIsSlow = FALSE;
}

void RPBoxSound3DActor::SetSlowOn() {
    sIsSlow = TRUE;
}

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
        if (id == 0x4C) {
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

void RPBoxSound3DActor::PlayStep(int type, f32 rate) {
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
        pHandle = startSound(id + 0x44, 0);
        break;
    case 1:
        pHandle = startSound(id + 0x48, 0);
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

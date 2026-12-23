#include <Pack/types_pack.h>
#include <Pack/RPUtility/RPUtlRandom.h>
#include <nw4r/snd.h>

// NOTE: No official symbols exist for this unit. Names are guesses.
// It holds the sound volume helpers. Each takes a sound object and a
// strength in [0, 1], starts a sound and sets its volume from the strength.

// The sound object the helpers start sounds on. The real class is not
// identified yet; only the parts used here are modeled.
struct RPBowSndObjectBase {
    u8 _00[0x78];
};

class RPBowSndObject : public RPBowSndObjectBase {
public:
    virtual void VF_0x8();
    virtual void VF_0xC();
    virtual void VF_0x10();
    virtual void VF_0x14();
    virtual void VF_0x18();
    virtual void VF_0x1C();
    virtual void VF_0x20();
    virtual void VF_0x24();
    virtual void VF_0x28();
    virtual void VF_0x2C();
    virtual void VF_0x30();
    virtual void VF_0x34();
    virtual void VF_0x38();
    virtual void VF_0x3C();
    virtual void VF_0x40();
    virtual void VF_0x44();
    virtual void VF_0x48();
    virtual void VF_0x4C();
    virtual void VF_0x50();
    virtual void VF_0x54();
    virtual void VF_0x58();
    virtual nw4r::snd::SoundHandle* StartSound(u32 id, int arg);  // at 0x5C
    virtual nw4r::snd::SoundHandle* StartSoundB(u32 id, int arg); // at 0x60
    virtual void VF_0x64();
    virtual void VF_0x68();
    virtual void VF_0x6C();
    virtual void VF_0x70();
    virtual void VF_0x74();
    virtual void VF_0x78();
    virtual void VF_0x7C();
    virtual nw4r::snd::SoundHandle* StartSoundC(u32 id, int arg); // at 0x80

    u8 _7C[0x84 - 0x7C];
    int count;    // at 0x84
    BOOL altLeft;  // at 0x88
    BOOL altRight; // at 0x8C
};

extern "C" {

f32 lbl_804BF9A0;
u8 lbl_804BF9A4;
u32 lbl_804BE960 = 0x12345678; // Random seed

// With -inline deferred, MWCC emits functions in reverse source order, so
// they are written here from the highest address down.

void fn_8031630C(RPBowSndObject* pObj, int type, f32 strength) {
    if (lbl_804BF9A4 == 1) {
        return;
    }

    if (strength < 0.002f) {
        return;
    }

    nw4r::snd::SoundHandle* pHandle;
    if (type == 0) {
        pHandle = pObj->StartSoundB(0x15, 0);
    } else {
        pHandle = pObj->StartSoundB(0x16, 0);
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

void fn_8031617C(RPBowSndObject* pObj, int type, f32 strength) {
    if (lbl_804BF9A4 == 1) {
        return;
    }

    if (strength < 0.002f) {
        return;
    }

    f32 value;
    if (1.0f == strength && 1.0f == lbl_804BF9A0) {
        f32 r = 0.15f * RPUtlRandom::getF32();
        value = strength - r;
    } else {
        value = strength;
    }
    lbl_804BF9A0 = strength;

    nw4r::snd::SoundHandle* pHandle;
    if (type == 0) {
        pHandle = pObj->StartSoundB(0x19, 0);
    } else {
        pHandle = pObj->StartSoundB(0x1A, 0);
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

void fn_80316070(RPBowSndObject* pObj, int type, f32 strength) {
    if (lbl_804BF9A4 == 1) {
        return;
    }

    if (strength < 0.002f) {
        return;
    }

    nw4r::snd::SoundHandle* pHandle;
    if (type == 0) {
        pHandle = pObj->StartSoundB(0x1B, 0);
    } else {
        pHandle = pObj->StartSoundB(0x1C, 0);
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

void fn_80315F14(RPBowSndObject* pObj, int type, f32 strength) {
    if (lbl_804BF9A4 == 1) {
        return;
    }

    if (strength < 0.002f) {
        return;
    }

    nw4r::snd::SoundHandle* pHandle;
    if (strength > 0.7f) {
        if (type == 0) {
            pHandle = pObj->StartSoundB(0x1E, 0);
        } else {
            pHandle = pObj->StartSoundB(0x1F, 0);
        }
    } else {
        if (type == 0) {
            pHandle = pObj->StartSoundB(0x20, 0);
        } else {
            pHandle = pObj->StartSoundB(0x21, 0);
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

void fn_80315DB0(RPBowSndObject* pObj, f32 strength) {
    if (lbl_804BF9A4 == 1) {
        return;
    }

    // The new seed is computed before the parity read and stored after it.
    // Storing it first moves the count load after the store.
    u32 seed = lbl_804BE960 * 0x19660D + 0x3C6EF35F;
    int odd = pObj->count & 1;
    lbl_804BE960 = seed;
    u16 rnd = (u16)(seed >> 16) >> 14;
    int id;
    if (odd == 1) {
        if (rnd == 3 && !pObj->altLeft && !pObj->altRight) {
            pObj->altLeft = TRUE;
            id = 0;
        } else {
            pObj->altLeft = FALSE;
            id = 1;
        }
    } else {
        if (rnd == 3 && !pObj->altLeft && !pObj->altRight) {
            pObj->altRight = TRUE;
            id = 2;
        } else {
            pObj->altRight = FALSE;
            id = 3;
        }
    }

    pObj->count++;
    nw4r::snd::SoundHandle* pHandle = pObj->StartSound(id + 0x23, 0);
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

void fn_80315C58(RPBowSndObject* pObj, u32 id, int type, f32 strength) {
    if (lbl_804BF9A4 == 1) {
        return;
    }

    nw4r::snd::SoundHandle* pHandle = NULL;
    if (strength < 0.002f) {
        return;
    }

    if (id == 0x11) {
        if (type == 0) {
            pHandle = pObj->StartSoundC(0x11, 0);
        } else {
            pHandle = pObj->StartSoundC(0x12, 0);
        }
    }

    if (id == 0x13) {
        if (type == 0) {
            pHandle = pObj->StartSoundC(0x13, 0);
        } else {
            pHandle = pObj->StartSoundC(0x14, 0);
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

void fn_80315A88(RPBowSndObject* pObj, u32 id, int type, f32 strength) {
    if (lbl_804BF9A4 == 1) {
        return;
    }

    if (strength < 0.002f) {
        return;
    }

    nw4r::snd::SoundHandle* pHandle = pObj->StartSound(id, 0);
    if (pHandle == NULL) {
        return;
    }

    if (type == 0) {
        if (id == 2) {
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
        if (id == 2) {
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

void fn_80315998(RPBowSndObject* pObj, u32 id, int num, f32 strength) {
    if (lbl_804BF9A4 == 1) {
        return;
    }

    if (strength < 0.002f) {
        return;
    }

    nw4r::snd::SoundHandle* pHandle = pObj->StartSound(id, 0);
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
 * @brief Sets the paused flag the sound helpers check
 */
void fn_80315990(u8 paused) {
    lbl_804BF9A4 = paused;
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

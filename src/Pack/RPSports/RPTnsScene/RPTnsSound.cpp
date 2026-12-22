#include <Pack/RPSports/RPTnsScene/RPTnsSound.h>

#include <nw4r/snd.h>

// TODO: use RPTnsDrawManager.h
class RPTnsDrawManager {
public:
    int GetViewType() const {
        return mViewType;
    }

private:
    u8 _00[0x20];
    int mViewType; // at 0x20 (1 = one half of the screen for each player)
};

// TODO: use RPTnsMain.h
class RPTnsMain {
public:
    u8 _00[0x14];
    RPTnsDrawManager* mpDrawManager; // at 0x14
};
extern "C" RPTnsMain* lbl_804BF768;

static inline bool IsSplitView() {
    return lbl_804BF768->mpDrawManager->GetViewType() == 1;
}

// The sound actor for the half of the screen that a player uses
static inline int GetPlayerActor(int player) {
    if (IsSplitView()) {
        if (player == 0 || player == 2) {
            return 0;
        }
        return 1;
    }
    return 0;
}

static inline void SetPlayerPan(nw4r::snd::SoundHandle* pHandle, int player) {
    if (IsSplitView()) {
        f32 pan = 0.0f;
        switch (player) {
        case 0:
            pan = -1.0f;
            break;
        case 1:
            pan = 1.0f;
            break;
        case 2:
            pan = -1.0f;
            break;
        case 3:
            pan = 1.0f;
            break;
        }
        pHandle->SetPan(pan);
    }
}

static inline u16 CalcRandom() {
    static u32 u = 0x12345678;
    u = u * 0x19660D + 0x3C6EF35F;
    return u >> 16;
}

void RPTnsSystemSound::Play(u32 id) {
    StartSound(id);
}

void RPTnsSound::PlayBall(u32 id, int view, f32 volume, f32 x) {
    nw4r::snd::SoundHandle* pHandle = StartSound(id, IsSplitView() ? view : 0);
    if (pHandle == NULL) {
        return;
    }

    if (IsSplitView()) {
        pHandle->SetPan(CalcBallPan(view, x));
    }
    pHandle->SetVolume(volume, 0);
}

void RPTnsSound::PlayRacket(u32 id, int player, f32 volume) {
    nw4r::snd::SoundHandle* pHandle = StartSound(id, GetPlayerActor(player));
    if (pHandle == NULL) {
        return;
    }

    SetPlayerPan(pHandle, player);
    pHandle->SetVolume(volume, 0);
}

void RPTnsSound::PlayPlayer(u32 id, int player, f32 volume) {
    nw4r::snd::SoundHandle* pHandle = StartSound(id, GetPlayerActor(player));
    if (pHandle == NULL) {
        return;
    }

    SetPlayerPan(pHandle, player);
    pHandle->SetVolume(volume, 0);
}

void RPTnsSound::PlayStep(int player, int type, f32 volume) {
    int id = 0;
    u16 rnd = CalcRandom() >> 14;
    int odd = mStepNum & 1;

    // Rarely use the other sound of the pair, but never twice in a row
    if (odd == 1) {
        if (rnd == 3 && !mIsAltStepLeft && !mIsAltStepRight) {
            mIsAltStepLeft = TRUE;
            id = 3;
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
        }
    }
    mStepNum++;

    int actor = GetPlayerActor(player);
    nw4r::snd::SoundHandle* pHandle;
    if (type != 1) {
        pHandle = StartSound(id + 0x1C, actor);
        if (pHandle == NULL) {
            return;
        }
    } else {
        pHandle = StartSound(id + 0x2C, actor);
        if (pHandle == NULL) {
            return;
        }
    }

    SetPlayerPan(pHandle, player);
    pHandle->SetVolume(volume, 0);
}

/**
 * @brief Gets the pan of a ball sound
 * @note The linker strips this function, because its only call is inlined. Its
 * place in the file sets the order of the constants.
 */
f32 RPTnsSound::CalcBallPan(int view, f32 x) {
    f32 pan = 0.0f;
    switch (view) {
    case 0:
        pan = 0.15f * (1.0f + x) - 1.0f;
        break;
    case 1:
        pan = 0.15f * (1.0f + x) + 0.7f;
        break;
    }
    return pan;
}

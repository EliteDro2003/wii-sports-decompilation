#include <Pack/RPSports/RPTnsScene/RPTnsConfig.h>
#include <Pack/RPSports/RPTnsScene/RPTnsDrawManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSound.h>

#include <nw4r/snd.h>

//! First of the four footstep sounds on grass (SE_TR_run_grass1)
static const u32 SOUND_STEP_GRASS = 0x1C;
//! First of the four footstep sounds on a hard court (SE_TR_run_HardCourt1)
static const u32 SOUND_STEP_HARD = 0x2C;

static inline bool IsSplitView() {
    return RPTnsMain::GetInstance()->GetDrawManager()->mIsSplit == TRUE;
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

/**
 * @brief With a split screen, puts a sound on the side of the player's view
 *
 * @details Players 0 and 2 have the left half, players 1 and 3 the right half.
 */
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

/**
 * @brief Plays a sound for as long as this is called in every frame
 */
void RPTnsSystemSound::Play(u32 id) {
    holdSound(static_cast<unsigned int>(id));
}

/**
 * @brief Plays a sound of the ball
 *
 * @param id Sound ID
 * @param view View that hears the sound
 * @param volume Volume
 * @param x Horizontal position on the screen (-1 to 1)
 */
void RPTnsSound::PlayBall(u32 id, int view, f32 volume, f32 x) {
    nw4r::snd::SoundHandle* pHandle = startSound(id, IsSplitView() ? view : 0);
    if (pHandle == NULL) {
        return;
    }

    if (IsSplitView()) {
        pHandle->SetPan(CalcBallPan(view, x));
    }
    pHandle->SetVolume(volume, 0);
}

/**
 * @brief Plays a racket sound of a player
 */
void RPTnsSound::PlayRacket(u32 id, int player, f32 volume) {
    nw4r::snd::SoundHandle* pHandle = startSound(id, GetPlayerActor(player));
    if (pHandle == NULL) {
        return;
    }

    SetPlayerPan(pHandle, player);
    pHandle->SetVolume(volume, 0);
}

/**
 * @brief Plays a sound of a player. The same as PlayRacket
 */
void RPTnsSound::PlayPlayer(u32 id, int player, f32 volume) {
    nw4r::snd::SoundHandle* pHandle = startSound(id, GetPlayerActor(player));
    if (pHandle == NULL) {
        return;
    }

    SetPlayerPan(pHandle, player);
    pHandle->SetVolume(volume, 0);
}

/**
 * @brief Plays one of the footstep sounds
 *
 * @details Odd and even steps take turns. Each kind has a normal sound and a
 * rare one.
 *
 * @param player Player number
 * @param type Field, RPTnsConfig::EFieldType: grass in the stadium, a hard
 * court in the training
 * @param volume Volume
 */
void RPTnsSound::PlayStep(int player, int type, f32 volume) {
    u32 id = 0;
    u16 rnd = CalcRandom() >> 14;
    int odd = mStepNum & 1;

    // Use the rare sound in 1 of 4 cases, but not when one of the last two
    // steps had a rare sound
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
    if (type != RPTnsConfig::EFieldType_Training) {
        pHandle = startSound(id + SOUND_STEP_GRASS, actor);
        if (pHandle == NULL) {
            return;
        }
    } else {
        pHandle = startSound(id + SOUND_STEP_HARD, actor);
        if (pHandle == NULL) {
            return;
        }
    }

    SetPlayerPan(pHandle, player);
    pHandle->SetVolume(volume, 0);
}

/**
 * @brief Gets the pan of a ball sound: near the left end for view 0, near the
 * right end for view 1
 *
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

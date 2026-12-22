#ifndef RP_SPORTS_TNS_SOUND_H
#define RP_SPORTS_TNS_SOUND_H
#include <Pack/types_pack.h>

#include <nw4r/snd.h>

//! @addtogroup rp_tns
//! @{

// NOTE: No official symbols exist for this class. It is named after its unit.
// All member names are guesses.

/**
 * @brief The part of the 3D sound actor before its virtual table
 * @note TODO: use TRPSndObject, once all of its virtual functions are known.
 */
struct RPTnsSoundBase {
    u8 _00[0x78];
};

/**
 * @brief Sounds of one Tennis player or ball
 */
class RPTnsSound : public RPTnsSoundBase {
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
    virtual void Set3DPosition(const nw4r::math::VEC3& rPos); // at 0x48
    virtual void VF_0x4C();
    virtual void VF_0x50();
    virtual void VF_0x54();
    virtual void VF_0x58();
    virtual nw4r::snd::SoundHandle* StartSound(u32 id,
                                               int actor); // at 0x5C
    virtual nw4r::snd::SoundHandle* StartSound(unsigned int id,
                                               int actor); // at 0x60

    /**
     * @brief Plays one of the footstep sounds
     *
     * @param player Player number
     * @param type Which of the two sets of footsteps to use
     * @param volume Volume
     */
    void PlayStep(int player, int type, f32 volume);

    /**
     * @brief Plays a sound of a player
     */
    void PlayPlayer(u32 id, int player, f32 volume);

    /**
     * @brief Plays a racket sound of a player
     */
    void PlayRacket(u32 id, int player, f32 volume);

    /**
     * @brief Plays a sound of the ball
     *
     * @param id Sound ID
     * @param view View that hears the sound
     * @param volume Volume
     * @param x Horizontal position on the screen (-1 to 1)
     */
    void PlayBall(u32 id, int view, f32 volume, f32 x);

private:
    static f32 CalcBallPan(int view, f32 x);

private:
    u8 _7C[0x80 - 0x7C];

public:
    u32 mRemoteFlags; // at 0x80, controllers whose speakers play the sounds

private:
    int mStepNum;         // at 0x84
    BOOL mIsAltStepLeft;  // at 0x88
    BOOL mIsAltStepRight; // at 0x8C
};

/**
 * @brief Sound actor for sounds without a position
 * @note TODO: use TRPSndAudioActorBaseWithHandles.
 */
class RPTnsSystemSound {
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
    virtual void StartSound(u32 id); // at 0x48

    /**
     * @brief Plays a sound
     */
    void Play(u32 id);
};

//! @}

#endif

#ifndef RP_SPORTS_BOX_SOUND_H
#define RP_SPORTS_BOX_SOUND_H
#include <Pack/types_pack.h>

#include <nw4r/math.h>

//! @addtogroup rp_box
//! @{

// Forward declarations
class RPBoxSound3DActor;
class RPBoxSoundActor;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Plays the sounds of the scene
 */
class RPBoxSound {
public:
    /**
     * @brief Sources of one boxer
     */
    struct Boxer {
        RPBoxSound3DActor* pActor;         // at 0x0
        RPBoxSound3DActor* pArmActors[2];  // at 0x4
        RPBoxSoundActor* pActor2D;         // at 0xC
        nw4r::math::VEC3 pos;              // at 0x10
        nw4r::math::VEC3 armPos[2];        // at 0x1C
    };

private:
    int unk0;                // at 0x0
    Boxer mBoxers[2];        // at 0x4
    RPBoxSoundActor* unk6C;  // at 0x6C
    int mMode;               // at 0x70

public:
    RPBoxSound();
    virtual ~RPBoxSound() {} // at 0x8

    void LoadResource();
    void Reset();
    void Calc();
    void Exit();

    /**
     * @brief Plays one of the sounds that belong to no boxer
     */
    void PlaySe(int se);
    /**
     * @brief Plays one of the sounds of the life ring
     */
    void PlayRingSe(int se);

    /**
     * @brief Plays one of a group of sounds
     *
     * @param group Sound group
     * @param index Sound in the group, or -1 for a random one (guess)
     */
    void PlayGroupSe(int group, int index);
    // NOTE: The name is a guess
    void PlayGroupSe(int group, int index, f32 volume);

    void SetMode(int mode) {
        mMode = mode;
    }
};

//! @}

#endif

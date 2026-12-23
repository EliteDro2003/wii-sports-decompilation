#ifndef RP_SPORTS_BOX_SOUND_H
#define RP_SPORTS_BOX_SOUND_H
#include <Pack/types_pack.h>

#include <nw4r/math.h>

//! @addtogroup rp_box
//! @{

// Forward declarations
class RPBoxFxSetter;
class RPBoxSound3DActor;
class RPBoxSoundActor;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Plays the sounds of the scene
 */
class RPBoxSound {
public:
    //! Boxers in the ring
    static const int BOXER_MAX = 2;

    /**
     * @brief What the sounds do, see SetMode
     */
    enum EMode {
        EMode_Normal,
        EMode_1, //!< Only some of the sounds of the boxers
        EMode_2, //!< Only the sounds of the sandbags
    };

    /**
     * @brief Music of PlayBgm
     */
    enum EBgm {
        EBgm_0,
        EBgm_1,
        EBgm_2,
        EBgm_3,
        EBgm_4,
        EBgm_5,
        EBgm_Tutorial, //!< Played as a wave sound, like the ones below
        EBgm_7,
        EBgm_8,
        EBgm_9,

        EBgm_Max
    };

    /**
     * @brief Sources of one boxer
     */
    struct Boxer {
        RPBoxSound3DActor* pActor;        // at 0x0
        RPBoxSound3DActor* pArmActors[2]; // at 0x4
        RPBoxSoundActor* pActor2D;        // at 0xC, for the split screen
        nw4r::math::VEC3 pos;             // at 0x10
        nw4r::math::VEC3 armPos[2];       // at 0x1C
    };

private:
    RPBoxFxSetter* mpFxSetter; // at 0x0
    Boxer mBoxers[BOXER_MAX];  // at 0x4
    RPBoxSoundActor* mpActor;  // at 0x6C
    int mMode;                 // at 0x70, see EMode

public:
    RPBoxSound();
    virtual ~RPBoxSound() {} // at 0x8

    void Exit();

    /**
     * @brief Fades out one of the sounds of the audience
     */
    void StopCheer();
    /**
     * @brief Stops the music that PlayBgm plays as a wave sound
     *
     * @param frames Fade out length
     */
    void StopWaveBgm(int frames);
    /**
     * @brief Stops the music that PlayBgm plays as a stream
     *
     * @param frames Fade out length
     */
    void StopStreamBgm(int frames);
    /**
     * @brief Plays music
     *
     * @param bgm See EBgm
     */
    void PlayBgm(int bgm);

    /**
     * @brief Holds the noise of the gym, unless a training has ended
     */
    void HoldGym();
    /**
     * @brief Plays one of the sounds of the life ring
     */
    void PlayRingSe(int se);
    /**
     * @brief Plays one of the reactions of the audience
     */
    void PlayCheer(int se);
    /**
     * @brief Holds the noise of the audience
     *
     * @param se Which of the three sounds
     * @param rate Excitement (0 to 1)
     */
    void HoldCheer(u8 se, f32 rate);

    /**
     * @brief Plays a footstep of a boxer
     *
     * @param boxer Boxer
     * @param type Which of the two sets of footsteps to use
     * @param rate Strength (0 to 1)
     */
    void PlayStep(int boxer, int type, f32 rate);
    /**
     * @brief Plays a sound of a punch that hits
     *
     * @param boxer Boxer who punches (guess)
     * @param arm Arm
     * @param se Which sound
     * @param rate Strength (0 to 1)
     */
    void PlayHit(int boxer, u8 arm, int se, f32 rate);
    /**
     * @brief Holds a sound of a moving arm
     *
     * @param boxer Boxer
     * @param arm Arm
     * @param se Which sound
     * @param type Which of the two sets to use
     * @param rate Strength (0 to 1)
     */
    void HoldSwing(int boxer, u8 arm, int se, bool type, f32 rate);

    /**
     * @brief Plays one of two sounds of the main class
     */
    void PlayMainSe(int se);
    /**
     * @brief Plays one of the sounds of the bell (guess)
     *
     * @param se Which sound
     * @param players Players whose controllers play the sound, one bit each
     */
    void PlayBell(int se, int players);
    /**
     * @brief Plays the voice that counts (guess)
     *
     * @param count Number
     * @param players Players whose controllers play the sound, one bit each
     */
    void PlayCount(u8 count, int players);

    /**
     * @brief Plays a sound whose volume depends on a rate
     *
     * @param se Which sound, 0 is held
     * @param boxer Boxer, only used by the first sound
     * @param rate Strength (0 to 1)
     */
    void PlayGroupSe(int se, int boxer, f32 rate);
    /**
     * @brief Plays one of the sounds that belong to no boxer
     */
    void PlaySe(int se);
    /**
     * @brief Plays one of a group of sounds
     *
     * @param group Which sound, the ones after 5 belong to no boxer
     * @param boxer Boxer
     */
    void PlayGroupSe(int group, int boxer);

    void Calc();
    void Reset();
    void LoadResource();

    /**
     * @brief Sets where the sounds of a boxer come from
     */
    void SetPos(int boxer, const nw4r::math::VEC3* pPos) {
        mBoxers[boxer].pos.x = pPos->x;
        mBoxers[boxer].pos.y = pPos->y;
        mBoxers[boxer].pos.z = pPos->z;
    }
    /**
     * @brief Sets where the sounds of an arm come from
     */
    void SetArmPos(int boxer, u8 arm, const nw4r::math::VEC3* pPos) {
        mBoxers[boxer].armPos[arm].x = pPos->x;
        mBoxers[boxer].armPos[arm].y = pPos->y;
        mBoxers[boxer].armPos[arm].z = pPos->z;
    }

    void SetMode(int mode) {
        mMode = mode;
    }

private:
    /**
     * @brief Sets the controllers that play the next sounds of a boxer
     */
    inline void SetRemote(u8 boxer);
    /**
     * @brief Sets the controllers that play the next sounds of an arm
     */
    inline void SetArmRemote(int boxer, u8 arm);
};

//! @}

#endif

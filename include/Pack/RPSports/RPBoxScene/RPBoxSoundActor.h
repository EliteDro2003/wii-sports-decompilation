#ifndef RP_SPORTS_BOX_SOUND_ACTOR_H
#define RP_SPORTS_BOX_SOUND_ACTOR_H
#include <Pack/types_pack.h>

#include <Pack/RPAudio/RPSndActor2D.h>

//! @addtogroup rp_box
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Plays the sounds that have no position
 */
class RPBoxSoundActor : public TRPSndActor2D<8, 8> {
public:
    /**
     * @brief Side of the screen that a sound comes from
     */
    enum ESide { ESide_Center, ESide_Left, ESide_Right };

public:
    RPBoxSoundActor() : TRPSndActor2D<8, 8>(1) {
        sIsSlow = FALSE;
        mStepNum = 0;
        mIsAltStepLeft = FALSE;
        mIsAltStepRight = FALSE;
    }
    virtual ~RPBoxSoundActor() {} // at 0x8

    /**
     * @brief Plays new sounds at their normal pitch
     */
    static void SetSlowOff();
    /**
     * @brief Plays new sounds at a low pitch, for the slow motion
     */
    static void SetSlowOn();

    /**
     * @brief Holds a sound on one side
     *
     * @param id Sound ID
     * @param side Side of the screen
     * @param rate Strength (0 to 1), only tested against silence
     */
    void Hold(u32 id, f32 rate, int side);
    /**
     * @brief Starts a sound on one side (not used)
     *
     * @param id Sound ID
     * @param side Side of the screen
     * @param rate Strength (0 to 1), only tested against silence
     */
    void StartSide(u32 id, f32 rate, int side);
    /**
     * @brief Plays one of the footstep sounds
     *
     * @param side Side of the screen
     * @param type Which of the two sets of footsteps to use
     * @param rate Strength (0 to 1)
     */
    void PlayStep(int side, int type, f32 rate);
    /**
     * @brief Starts a sound whose pitch and volume depend on a rate
     *
     * @param id Sound ID
     * @param side Side of the screen
     * @param rate Strength (0 to 1)
     */
    void StartPitch(u32 id, f32 rate, int side);
    /**
     * @brief Holds a sound whose pitch and volume depend on a rate
     *
     * @param id Sound ID
     * @param side Side of the screen
     * @param rate Strength (0 to 1)
     */
    void HoldPitch(u32 id, f32 rate, int side);
    /**
     * @brief Starts a sound on one side
     */
    void Start(u32 id, int side);
    /**
     * @brief Holds a sound
     */
    void Hold(u32 id);
    /**
     * @brief Holds a sound of the audience
     *
     * @param id Sound ID
     * @param rate Excitement (0 to 1)
     */
    void HoldCheer(u32 id, f32 rate);
    /**
     * @brief Fades out a sound in every actor of the game
     */
    void StopAll(u32 id);
    /**
     * @brief Starts a sound
     */
    void Start(u32 id);

private:
    static BOOL sIsSlow;

    int mStepNum;         // at 0x8C
    BOOL mIsAltStepLeft;  // at 0x90
    BOOL mIsAltStepRight; // at 0x94
};

//! @}

#endif

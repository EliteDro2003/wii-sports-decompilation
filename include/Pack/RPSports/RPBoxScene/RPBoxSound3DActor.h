#ifndef RP_SPORTS_BOX_SOUND_3D_ACTOR_H
#define RP_SPORTS_BOX_SOUND_3D_ACTOR_H
#include <Pack/types_pack.h>

#include <Pack/RPAudio/RPSndStopObject.h>

//! @addtogroup rp_box
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Plays the sounds of a boxer that have a position
 */
class RPBoxSound3DActor : public TRPSndStopObject<4, 8> {
public:
    RPBoxSound3DActor() {
        sIsSlow = FALSE;
        mStepNum = 0;
        mIsAltStepLeft = FALSE;
        mIsAltStepRight = FALSE;
    }
    virtual ~RPBoxSound3DActor() {} // at 0x40

    /**
     * @brief Plays new sounds at their normal pitch
     */
    static void SetSlowOff();
    /**
     * @brief Plays new sounds at a low pitch, for the slow motion
     */
    static void SetSlowOn();

    /**
     * @brief Holds a sound whose volume depends on a rate
     *
     * @param id Sound ID
     * @param rate Strength (0 to 1)
     */
    void Hold(u32 id, f32 rate);
    /**
     * @brief Starts a sound whose volume depends on a rate
     *
     * @param id Sound ID
     * @param rate Strength (0 to 1)
     */
    void StartVolume(u32 id, f32 rate);
    /**
     * @brief Plays one of the footstep sounds
     *
     * @param type Which of the two sets of footsteps to use
     * @param rate Strength (0 to 1)
     */
    void PlayStep(int type, f32 rate);
    /**
     * @brief Starts a sound whose pitch and volume depend on a rate
     *
     * @param id Sound ID
     * @param rate Strength (0 to 1)
     */
    void StartPitch(u32 id, f32 rate);
    /**
     * @brief Holds a sound whose pitch and volume depend on a rate
     *
     * @param id Sound ID
     * @param rate Strength (0 to 1)
     */
    void HoldPitch(u32 id, f32 rate);
    /**
     * @brief Starts a sound
     */
    void Start(u32 id);

private:
    static BOOL sIsSlow;

    int mStepNum;         // at 0x94
    BOOL mIsAltStepLeft;  // at 0x98
    BOOL mIsAltStepRight; // at 0x9C
};

//! @}

#endif

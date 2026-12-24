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
 * @details RPBoxSound owns one for the scene and one for each boxer. The ones
 * of the boxers replace RPBoxSound3DActor on a split screen, where each player
 * has one side. In slow motion most sounds are low and louder.
 *
 * Sounds with a rate below 0.002 do not play, except for HoldCheer.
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
        mIsAltStepOdd = FALSE;
        mIsAltStepEven = FALSE;
    }
    virtual ~RPBoxSoundActor() {} // at 0x8

    static void SetSlowOff();
    static void SetSlowOn();

    void Hold(u32 id, f32 rate, int side);
    void StartSide(u32 id, f32 rate, int side);
    void PlayStep(int side, int type, f32 rate);
    void StartPitch(u32 id, f32 rate, int side);
    void HoldPitch(u32 id, f32 rate, int side);
    void Start(u32 id, int side);
    void Hold(u32 id);
    void HoldCheer(u32 id, f32 rate);
    void StopAll(u32 id);
    void Start(u32 id);

private:
    //! Whether the slow motion runs, shared by all actors
    static BOOL sIsSlow;

    int mStepNum;        // at 0x8C, footsteps so far
    BOOL mIsAltStepOdd;  // at 0x90, last odd step used the rare sound
    BOOL mIsAltStepEven; // at 0x94, last even step used the rare sound
};

//! @}

#endif

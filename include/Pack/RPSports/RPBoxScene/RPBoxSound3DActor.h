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
 * @details RPBoxSound owns three for each boxer: one for the boxer and one for
 * each arm. In the slow motion of a dodge the sounds are low and louder, see
 * RPBoxDirector::EStatus_SlowSound. Sounds with a rate below 0.002 do not play.
 */
class RPBoxSound3DActor : public TRPSndStopObject<4, 8> {
public:
    RPBoxSound3DActor() {
        sIsSlow = FALSE;
        mStepNum = 0;
        mIsAltStepOdd = FALSE;
        mIsAltStepEven = FALSE;
    }
    virtual ~RPBoxSound3DActor() {} // at 0x40

    static void SetSlowOff();
    static void SetSlowOn();

    void Hold(u32 id, f32 rate);
    void StartVolume(u32 id, f32 rate);
    void PlayStep(int type, f32 rate);
    void StartPitch(u32 id, f32 rate);
    void HoldPitch(u32 id, f32 rate);
    void Start(u32 id);

private:
    //! Whether the slow motion runs, shared by all actors
    static BOOL sIsSlow;

    int mStepNum;        // at 0x94, footsteps so far
    BOOL mIsAltStepOdd;  // at 0x98, last odd step used the rare sound
    BOOL mIsAltStepEven; // at 0x9C, last even step used the rare sound
};

//! @}

#endif

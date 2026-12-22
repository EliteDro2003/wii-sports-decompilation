#ifndef RP_SPORTS_TNS_REPLAY_H
#define RP_SPORTS_TNS_REPLAY_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlReplay.h>

//! @addtogroup rp_tns
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Recorder of the effects and sounds for the replay of a point
 */
class RPTnsReplay : public RPUtlMotionRecorder {
public:
    /**
     * @brief Things that happen during a point
     */
    enum EKey {
        EKey_Hit,         //!< Only marks the frame of a hit
        EKey_EffectFade,  //!< Data is the effect
        EKey_EffectStart, //!< Data is the effect
        EKey_JumpSmoke,
        EKey_Audience,
        EKey_Net, //!< Data is the net
        EKey_RocketServe,
    };

public:
    RPTnsReplay();

    virtual void ApplyKey(u16 id, const Mtx mtx, u32 data); // at 0x8

    /**
     * @brief Records or plays a frame
     */
    void Calc();
    /**
     * @brief Plays the end of the point in slow motion
     *
     * @param hitNum Number of hits to go back
     */
    void Start(int hitNum);

private:
    f32 mEndFrame;    // at 0x2C, last recorded frame
    f32 mRemainFrame; // at 0x30, frames left to play
};

//! @}

#endif

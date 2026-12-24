#ifndef RP_SPORTS_TNS_REPLAY_H
#define RP_SPORTS_TNS_REPLAY_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlReplay.h>

//! @addtogroup rp_tns
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Recorder for the replay of a point in a match
 *
 * @details RPTnsMain owns it. It keeps the last 300 frames, with up to 12
 * things that happened in each. The models keep their own poses for the same
 * frames (RPGrpModel::GetRecord). RPTnsRuleMatch starts the recording at the
 * toss, and RPTnsSequenceVs plays it.
 */
class RPTnsReplay : public RPUtlMotionRecorder {
public:
    /**
     * @brief Things that happen during a point
     */
    enum EKey {
        EKey_Hit,         //!< A serve or a hit. Only marks the frame, for Start
        EKey_EffectFade,  //!< Data is the effect
        EKey_EffectStart, //!< Data is the effect
        EKey_JumpSmoke,
        EKey_Audience,
        EKey_Net, //!< Data is the net
        EKey_RocketServe,
    };

public:
    RPTnsReplay();

    virtual void ApplyKey(u16 id, Mtx mtx, u32 data); // at 0x8

    void Calc();
    void Start(int hitNum);

private:
    f32 mEndFrame;    // at 0x2C, last recorded frame
    f32 mRemainFrame; // at 0x30, frames left to play, never read
};

//! @}

#endif

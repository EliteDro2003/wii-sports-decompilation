#ifndef RP_SPORTS_COMMON_ALPHA_CTRL_H
#define RP_SPORTS_COMMON_ALPHA_CTRL_H
#include <Pack/types_pack.h>

//! @addtogroup rp_sports
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses based on behavior.

/**
 * @brief Alpha fade with in, out and blink phases
 * (RPSportsAlphaCtrl.cpp)
 */
class RPSportsAlphaCtrl {
public:
    enum EState {
        EState_None,
        EState_In,
        EState_Out,
        EState_Blink,
    };

public:
    void Reset();
    int Calc();
    void SetOutFrame(s32 frame);
    void SetState(int state);

private:
    s32 mInFrame;    // at 0x0
    s32 mOutFrame;   // at 0x4
    s32 mBlinkFrame; // at 0x8
    bool mEnableIn;    // at 0xC
    bool mEnableOut;   // at 0xD
    bool mEnableBlink; // at 0xE
    s32 mState;      // at 0x10
    s32 mCounter;    // at 0x14
};

//! @}

#endif

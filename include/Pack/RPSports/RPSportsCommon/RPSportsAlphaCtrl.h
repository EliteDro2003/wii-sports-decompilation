#ifndef RP_SPORTS_COMMON_ALPHA_CTRL_H
#define RP_SPORTS_COMMON_ALPHA_CTRL_H
#include <Pack/types_pack.h>

//! @addtogroup rp_sports
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses based on behavior.

/**
 * @brief Calculates the alpha of something that fades or blinks
 * @details The menu layouts (top menu, fitness test menu and result) own one
 * and apply the result of Calc to their panes. A state does something only
 * after its length was set. Only the length of EState_FadeIn has a setter, so
 * the other two always give 255.
 */
class RPSportsAlphaCtrl {
public:
    /**
     * @brief How the alpha changes
     */
    enum EState {
        EState_None,    //!< Stays at 255
        EState_FadeOut, //!< Falls towards 0, then jumps back to 255
        EState_FadeIn,  //!< Rises to 255
        EState_Blink,   //!< Falls to 0 and rises back to 255, once
    };

public:
    RPSportsAlphaCtrl();

    int Calc();
    void SetFadeInFrame(s32 frame);
    void SetState(int state);

private:
    // Length of each state, in calls of Calc
    s32 mFadeOutFrame; // at 0x0
    s32 mFadeInFrame;  // at 0x4
    s32 mBlinkFrame;   // at 0x8

    // Whether the length of each state is set
    bool mEnableFadeOut; // at 0xC
    bool mEnableFadeIn;  // at 0xD
    bool mEnableBlink;   // at 0xE

    s32 mState;   // at 0x10, see EState
    s32 mCounter; // at 0x14, calls of Calc left in the state
};

//! @}

#endif

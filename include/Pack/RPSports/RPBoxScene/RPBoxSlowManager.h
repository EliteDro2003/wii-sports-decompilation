#ifndef RP_SPORTS_BOX_SLOW_MANAGER_H
#define RP_SPORTS_BOX_SLOW_MANAGER_H
#include <Pack/types_pack.h>

//! @addtogroup rp_box
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Slows the game down and brings it back to normal speed
 * @details RPBoxScene owns it. RPBoxDirector starts the slow motions. RPBoxMain
 * ends one that still runs when a boxer lies on the floor. The speed is the
 * frame step of RPUtlDohObjMgrBase: the frames that the game advances per real
 * frame.
 *
 * A slow motion fades to its speed, holds it and fades back to the speed that
 * the game had before. All times are real frames.
 */
class RPBoxSlowManager {
public:
    /**
     * @brief What the manager does
     */
    enum EState {
        EState_Idle,    //!< Normal speed
        EState_Hold,    //!< Keeps the target speed
        EState_FadeIn,  //!< Goes to the target speed
        EState_FadeOut, //!< Goes back to mStartRate
    };

public:
    RPBoxSlowManager();

    void Reset();
    void Calc();

    void StartPreset(int preset);
    void Start(f32 rate, u16 fadeIn, u16 hold, u16 fadeOut);

    static void SetStepNum(int num);
    static void SetFrameStep(f32 step);

    f32 GetRate() const {
        return mRate;
    }
    /**
     * @brief Tests whether the game runs at normal speed
     */
    bool IsNormal() const {
        return mRate == 1.0f;
    }

private:
    f32 mRate;       // at 0x0, current speed, 1 is normal
    f32 mStartRate;  // at 0x4, speed when Start was called
    f32 mTargetRate; // at 0x8
    EState mState;   // at 0xC
    u16 mFrame;      // at 0x10, frames in the current state
    u16 mFadeIn;     // at 0x12
    s16 mHold;       // at 0x14, negative keeps the speed forever
    u16 mFadeOut;    // at 0x16
    u32 unk18;       // at 0x18, never used
};

//! @}

#endif

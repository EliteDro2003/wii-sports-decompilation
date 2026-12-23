#ifndef RP_SPORTS_BOX_SLOW_MANAGER_H
#define RP_SPORTS_BOX_SLOW_MANAGER_H
#include <Pack/types_pack.h>

//! @addtogroup rp_box
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Slows the game down and brings it back to normal speed
 * @details Sets the frame step of RP_DEBUG_STUB_7.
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
        EState_FadeOut, //!< Goes back to the speed before
    };

public:
    RPBoxSlowManager();

    void Reset();
    void Calc();

    /**
     * @brief Starts one of the slow motion patterns
     */
    void StartPreset(int preset);
    /**
     * @brief Changes the game speed
     *
     * @param rate Game speed to go to
     * @param fadeIn Frames until the speed is reached
     * @param hold Frames to keep the speed, or negative to keep it forever
     * @param fadeOut Frames until the old speed is back
     */
    void Start(f32 rate, u16 fadeIn, u16 hold, u16 fadeOut);

    static void SetStepNum(int num);
    static void SetFrameStep(f32 step);

    /**
     * @brief Gets the current game speed
     */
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
    f32 mRate;       // at 0x0
    f32 mStartRate;  // at 0x4
    f32 mTargetRate; // at 0x8
    EState mState;   // at 0xC
    u16 mFrame;      // at 0x10
    u16 mFadeIn;     // at 0x12
    s16 mHold;       // at 0x14
    u16 mFadeOut;    // at 0x16
    u32 unk18;
};

//! @}

#endif

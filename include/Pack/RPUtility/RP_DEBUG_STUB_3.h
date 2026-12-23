#ifndef RP_UTILITY_DEBUG_STUB_3_H
#define RP_UTILITY_DEBUG_STUB_3_H
#include <Pack/types_pack.h>

//! @addtogroup rp_utility
//! @{

// NOTE: No official symbols exist for this class. The class name is a
// placeholder, and the member names are guesses.

/**
 * @brief State counter with a frame timer
 * @details The owner requests a state with ChangeState and calls Calc once
 * per frame. The Boxing scene embeds it in its main class, camera changer and
 * CPU controller. Everything is inline there.
 */
class RP_DEBUG_STUB_3 {
private:
    u8 mState;      // at 0x0
    u8 mNextState;  // at 0x1
    u8 mLastState;  // at 0x2
    u8 mPrevState;  // at 0x3
    f32 mFrame;     // at 0x4
    f32 mLastFrame; // at 0x8
    int mStep;      // at 0xC

public:
    //! No state
    static const u8 STATE_NONE = 0xFF;

public:
    RP_DEBUG_STUB_3() : mNextState(STATE_NONE) {
        mState = mLastState = mPrevState = STATE_NONE;
        mFrame = mLastFrame = 0.0f;
        mStep = 0;
    }

    virtual ~RP_DEBUG_STUB_3() {} // at 0x8

    /**
     * @brief Forgets the past states and rewinds the timer
     */
    void Clear() {
        mLastState = mPrevState = STATE_NONE;
        mFrame = mLastFrame = 0.0f;
        mStep = 0;
    }

    /**
     * @brief Starts over in a state
     */
    void Reset(u8 state) {
        Clear();
        mState = mNextState = state;
    }

    /**
     * @brief Requests a change to another state on the next Calc
     */
    void ChangeState(u8 state) {
        mNextState = state;
    }

    /**
     * @brief Applies a requested change and advances the timer
     */
    void Calc() {
        mLastFrame = mFrame;

        if (mNextState != STATE_NONE) {
            if (mNextState != mState) {
                mLastState = mState;
                mState = mNextState;
            }
            mNextState = STATE_NONE;
        }

        if (mState != mLastState) {
            mPrevState = mLastState;
            mFrame = mLastFrame = 0.0f;
            mStep = 0;
        } else {
            mFrame += 1.0f;
        }

        mLastState = mState;
    }

    u8 GetState() const {
        return mState;
    }
    u8 GetPrevState() const {
        return mPrevState;
    }
    f32 GetFrame() const {
        return mFrame;
    }

    int GetStep() const {
        return mStep;
    }
    void SetStep(int step) {
        mStep = step;
    }
};

//! @}

#endif

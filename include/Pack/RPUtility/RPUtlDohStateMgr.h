#ifndef RP_UTILITY_DOH_STATE_MGR_H
#define RP_UTILITY_DOH_STATE_MGR_H
#include <Pack/types_pack.h>

//! @addtogroup rp_utility
//! @{

// NOTE: No official symbols exist for this class. The class name comes from the
// name of the unit, the other names are guesses.

/**
 * @brief State number with a frame timer
 * @details Boxing uses it for the states and phases of RPBoxMain and for the
 * steps of the CPU players. Its other classes use RPBoxStateMgr. The owner asks
 * for a state with ChangeState and calls Calc once per frame. The new state
 * starts there, with the timer at 0.
 */
class RPUtlDohStateMgr {
private:
    u8 mState;      // at 0x0
    u8 mNextState;  // at 0x1, STATE_NONE if there is no request
    u8 mLastState;  // at 0x2, state in the last Calc
    u8 mPrevState;  // at 0x3, state before the present one
    f32 mFrame;     // at 0x4, frames since the state started
    f32 mLastFrame; // at 0x8, mFrame in the last Calc
    int mStep;      // at 0xC, set by the owner, 0 when a state starts

public:
    //! No state
    static const u8 STATE_NONE = 0xFF;

public:
    /**
     * @brief Starts without a state
     */
    RPUtlDohStateMgr() : mNextState(STATE_NONE) {
        mState = mLastState = mPrevState = STATE_NONE;
        mFrame = mLastFrame = 0.0f;
        mStep = 0;
    }

    virtual ~RPUtlDohStateMgr() {} // at 0x8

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

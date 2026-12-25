#ifndef RP_SPORTS_BOX_STATE_MGR_H
#define RP_SPORTS_BOX_STATE_MGR_H
#include <Pack/types_pack.h>

//! @addtogroup rp_box
//! @{

// NOTE: No official symbols exist for this class. Names are guesses.

/**
 * @brief State counter with a frame timer, for enumerated states
 * @details Works like RPUtlDohStateMgr, which stores its states as u8. Each
 * unit that uses this one has its own virtual table for it, so it is a
 * template here.
 *
 * @tparam T State enumeration
 */
template <typename T> class RPBoxStateMgr {
public:
    // NOTE: Public, since RPBoxBoxer::IsAction only matches when it reads mState
    // without the getter.
    T mState;       // at 0x0
    T mNextState;   // at 0x4
    T mLastState;   // at 0x8
    T mPrevState;   // at 0xC
    f32 mFrame;     // at 0x10
    f32 mLastFrame; // at 0x14
    int mStep;      // at 0x18

public:
    //! No state
    static const int STATE_NONE = -1;

public:
    RPBoxStateMgr() : mNextState(static_cast<T>(STATE_NONE)) {
        mState = mLastState = mPrevState = static_cast<T>(STATE_NONE);
        mFrame = mLastFrame = 0.0f;
        mStep = 0;
    }

    virtual ~RPBoxStateMgr() {} // at 0x8

    /**
     * @brief Forgets the past states and rewinds the timer
     */
    void Clear() {
        mLastState = mPrevState = static_cast<T>(STATE_NONE);
        mFrame = mLastFrame = 0.0f;
        mStep = 0;
    }

    /**
     * @brief Leaves the state without a change on the next Calc
     */
    void Stop() {
        mState = mNextState = static_cast<T>(STATE_NONE);
    }

    /**
     * @brief Starts over in a state
     * @details The stores of Stop are overwritten, but they change the order of the
     * other ones.
     */
    void Reset(T state) {
        Stop();
        Clear();
        mState = mNextState = state;
    }

    /**
     * @brief Requests a change to another state on the next Calc
     */
    void ChangeState(T state) {
        mNextState = state;
    }

    /**
     * @brief Applies a requested change and advances the timer
     *
     * @param step Frames that passed
     */
    void Calc(f32 step = 1.0f) {
        mLastFrame = mFrame;

        if (mNextState != static_cast<T>(STATE_NONE)) {
            if (mNextState != mState) {
                mLastState = mState;
                mState = mNextState;
            }
            mNextState = static_cast<T>(STATE_NONE);
        }

        if (mState != mLastState) {
            mPrevState = mLastState;
            mFrame = mLastFrame = 0.0f;
            mStep = 0;
        } else {
            mFrame += step;
        }

        mLastState = mState;
    }

    T GetState() const {
        return mState;
    }
    /**
     * @brief Tests for a state that no requested change will end
     */
    BOOL IsStay(T state) const {
        return mState == state && mNextState == static_cast<T>(STATE_NONE);
    }
    T GetNextState() const {
        return mNextState;
    }
    T GetPrevState() const {
        return mPrevState;
    }
    f32 GetFrame() const {
        return mFrame;
    }

    /**
     * @brief Tests whether the timer has just passed a frame
     */
    BOOL IsPassFrame(f32 frame) const {
        return mLastFrame < frame && frame <= mFrame;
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

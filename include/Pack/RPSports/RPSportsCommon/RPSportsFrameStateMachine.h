#ifndef RP_SPORTS_COMMON_FRAME_STATE_MACHINE_H
#define RP_SPORTS_COMMON_FRAME_STATE_MACHINE_H
#include <Pack/types_pack.h>

//! @addtogroup rp_sports
//! @{

// NOTE: No official symbols exist for this class. Names are guesses.

/**
 * @brief State machine that calls member functions of its owner
 * @details Same layout and behavior as RPSportsStateMachine. It has to be a
 * separate class: MWCC emits template members in declaration order, and the
 * menu frame's copies come out in a different order than the ones of the
 * player tag, play advice and player number select.
 *
 * @tparam T Owner type
 */
template <typename T> class RPSportsFrameStateMachine {
public:
    typedef void (T::*StateFunc)();

public:
    RPSportsFrameStateMachine(T* pOwner, int num);

    /**
     * @brief Sets the enter and calc functions of a state
     */
    void Regist(const StateFunc& rEnter, const StateFunc& rCalc, int state);

    /**
     * @brief Starts over in a state; its enter function runs on the next Calc
     */
    void Init(int state);

    /**
     * @brief Requests a change to another state on the next Calc
     */
    void Change(int state);

    /**
     * @brief Applies a requested change, then updates the current state
     */
    void Calc();

    /**
     * @brief Tests whether the machine is in a state or about to enter it
     */
    bool IsInOrEntering(int state);

    /**
     * @brief Tests whether the machine is in a state with no change pending
     */
    bool IsState(int state);

    int GetState() const {
        return mState;
    }

    /**
     * @brief Tests whether a change is pending
     */
    bool IsChanging() const {
        return mIsChanging;
    }

private:
    void Enter();
    void CalcState();
    void Exit();

private:
    int mState;              // at 0x0
    int mPrevState;          // at 0x4
    int mNextState;          // at 0x8
    int mTimer;              // at 0xC
    bool mIsChanging;        // at 0x10
    bool mHasState;          // at 0x11
    T* mpOwner;              // at 0x14
    StateFunc* mpEnterFuncs; // at 0x18
    StateFunc* mpCalcFuncs;  // at 0x1C
    StateFunc* mpExitFuncs;  // at 0x20
    int mNumStates;          // at 0x24
};

template <typename T>
RPSportsFrameStateMachine<T>::RPSportsFrameStateMachine(T* pOwner, int num) {
    mNumStates = num;
    mpOwner = pOwner;

    mpEnterFuncs = new StateFunc[mNumStates];
    mpCalcFuncs = new StateFunc[mNumStates];
    mpExitFuncs = new StateFunc[mNumStates];

    for (int i = 0; i < mNumStates; i++) {
        mpEnterFuncs[i] = NULL;
        mpCalcFuncs[i] = NULL;
        mpExitFuncs[i] = NULL;
    }
}

template <typename T>
void RPSportsFrameStateMachine<T>::Regist(const StateFunc& rEnter,
                                     const StateFunc& rCalc, int state) {
    mpEnterFuncs[state] = rEnter;
    mpCalcFuncs[state] = rCalc;
}

template <typename T> void RPSportsFrameStateMachine<T>::Init(int state) {
    mPrevState = state;
    mState = state;
    mNextState = state;
    mIsChanging = true;
    mHasState = false;
    mTimer = 0;
}

template <typename T> void RPSportsFrameStateMachine<T>::Change(int state) {
    mNextState = state;
    mIsChanging = true;
    mHasState = true;
}

template <typename T> void RPSportsFrameStateMachine<T>::Calc() {
    if (mIsChanging) {
        if (mHasState) {
            Exit();
        }

        mPrevState = mState;
        mState = mNextState;
        mIsChanging = false;
        mTimer = 0;
        Enter();
    }

    CalcState();

    if (mTimer < 0x7FFFFFFF) {
        mTimer++;
    }
}

template <typename T>
bool RPSportsFrameStateMachine<T>::IsInOrEntering(int state) {
    return state == mState || (state == mNextState && mIsChanging);
}

template <typename T> bool RPSportsFrameStateMachine<T>::IsState(int state) {
    return state == mState && (state == mNextState || !mIsChanging);
}

template <typename T> void RPSportsFrameStateMachine<T>::Enter() {
    if (mpEnterFuncs[mState] != NULL) {
        (mpOwner->*mpEnterFuncs[mState])();
    }
}

template <typename T> void RPSportsFrameStateMachine<T>::CalcState() {
    if (mpCalcFuncs[mState] != NULL) {
        (mpOwner->*mpCalcFuncs[mState])();
    }
}

template <typename T> void RPSportsFrameStateMachine<T>::Exit() {
    if (mpExitFuncs[mState] != NULL) {
        (mpOwner->*mpExitFuncs[mState])();
    }
}

//! @}

#endif

#ifndef RP_SPORTS_COMMON_FRAME_STATE_MACHINE_H
#define RP_SPORTS_COMMON_FRAME_STATE_MACHINE_H
#include <Pack/types_pack.h>

//! @addtogroup rp_sports
//! @{

// NOTE: No official symbols exist for this class. Names are guesses.

// MATCH: This class works like RPSportsStateMachine, but it has to be a separate
// one. The compiler writes template members in the order of their declarations,
// and the functions of the menu frame are in another order.

/**
 * @brief State machine that calls member functions of its owner
 * @details Only RPSportsLytMenuFrame uses it, with one machine for each part of
 * the frame. A change of the state takes effect in the next call of Calc.
 *
 * @tparam T Owner type
 */
template <typename T> class RPSportsFrameStateMachine {
public:
    typedef void (T::*StateFunc)();

public:
    RPSportsFrameStateMachine(T* pOwner, int num);

    void Regist(const StateFunc& rEnter, const StateFunc& rCalc, int state);
    void Init(int state);
    void Change(int state);
    void Calc();

    bool IsInOrEntering(int state);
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
    int mTimer;              // at 0xC, calls of Calc in the state (not read)
    bool mIsChanging;        // at 0x10
    bool mHasState;          // at 0x11, whether there is a state to exit
    T* mpOwner;              // at 0x14
    StateFunc* mpEnterFuncs; // at 0x18
    StateFunc* mpCalcFuncs;  // at 0x1C
    StateFunc* mpExitFuncs;  // at 0x20, all NULL (nothing sets them)
    int mNumStates;          // at 0x24
};

/**
 * @brief Constructor
 *
 * @param pOwner Object to call the functions on
 * @param num Number of states
 */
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

/**
 * @brief Sets the functions of a state
 *
 * @param rEnter Runs once when the state starts
 * @param rCalc Runs in each call of Calc
 * @param state State
 */
template <typename T>
void RPSportsFrameStateMachine<T>::Regist(const StateFunc& rEnter,
                                          const StateFunc& rCalc, int state) {
    mpEnterFuncs[state] = rEnter;
    mpCalcFuncs[state] = rCalc;
}

/**
 * @brief Starts over in a state, without an exit from the current one
 */
template <typename T> void RPSportsFrameStateMachine<T>::Init(int state) {
    mPrevState = state;
    mState = state;
    mNextState = state;
    mIsChanging = true;
    mHasState = false;
    mTimer = 0;
}

/**
 * @brief Requests a change to another state
 */
template <typename T> void RPSportsFrameStateMachine<T>::Change(int state) {
    mNextState = state;
    mIsChanging = true;
    mHasState = true;
}

/**
 * @brief Applies a requested change, then updates the current state
 */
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

/**
 * @brief Tests whether the machine is in a state or about to enter it
 */
template <typename T>
bool RPSportsFrameStateMachine<T>::IsInOrEntering(int state) {
    return state == mState || (state == mNextState && mIsChanging);
}

/**
 * @brief Tests whether the machine is in a state and stays in it
 */
template <typename T> bool RPSportsFrameStateMachine<T>::IsState(int state) {
    return state == mState && (state == mNextState || !mIsChanging);
}

/**
 * @brief Runs the enter function of the current state, if it has one
 */
template <typename T> void RPSportsFrameStateMachine<T>::Enter() {
    if (mpEnterFuncs[mState] != NULL) {
        (mpOwner->*mpEnterFuncs[mState])();
    }
}

/**
 * @brief Runs the calc function of the current state, if it has one
 */
template <typename T> void RPSportsFrameStateMachine<T>::CalcState() {
    if (mpCalcFuncs[mState] != NULL) {
        (mpOwner->*mpCalcFuncs[mState])();
    }
}

/**
 * @brief Runs the exit function of the current state, if it has one
 */
template <typename T> void RPSportsFrameStateMachine<T>::Exit() {
    if (mpExitFuncs[mState] != NULL) {
        (mpOwner->*mpExitFuncs[mState])();
    }
}

//! @}

#endif

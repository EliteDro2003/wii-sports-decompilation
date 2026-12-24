#ifndef RP_SPORTS_COMMON_STATE_MACHINE_H
#define RP_SPORTS_COMMON_STATE_MACHINE_H
#include <Pack/types_pack.h>

//! @addtogroup rp_sports
//! @{

// NOTE: No official symbols exist for this class. Names are guesses.

/**
 * @brief State machine that calls member functions of its owner
 * @details Each state has an enter and a calc function, and either may be NULL.
 * There is room for exit functions too, but nothing sets them.
 *
 * Several RPSportsCommon layouts (player tag, play advice, player number
 * select, menu frame) instantiate it, so each unit emits its own copy of the
 * member functions after its own code.
 *
 * @tparam T Owner type
 */
template <typename T> class RPSportsStateMachine {
public:
    typedef void (T::*StateFunc)();

public:
    RPSportsStateMachine(T* pOwner, int num);

    void Regist(const StateFunc& rEnter, const StateFunc& rCalc, int state);
    void Init(int state);
    void Change(int state);
    void Calc();

private:
    // NOTE: MWCC emits the members in declaration order, so these come here
    void Exit();
    void CalcState();
    void Enter();

public:
    bool IsState(int state);
    bool IsInOrEntering(int state);

    /**
     * @brief Gets the current state
     */
    int GetState() const {
        return mState;
    }

private:
    int mState;              // at 0x0
    int mPrevState;          // at 0x4
    int mNextState;          // at 0x8
    int mTimer;              // at 0xC, frames in the state (not used)
    bool mIsChanging;        // at 0x10, whether the next Calc changes the state
    bool mHasState;          // at 0x11, whether that calls the exit function
    T* mpOwner;              // at 0x14
    StateFunc* mpEnterFuncs; // at 0x18
    StateFunc* mpCalcFuncs;  // at 0x1C
    StateFunc* mpExitFuncs;  // at 0x20, all NULL
    int mNumStates;          // at 0x24
};

/**
 * @brief Creates the machine without functions. Call Init before Calc
 *
 * @param pOwner Object that the functions are called on
 * @param num Number of states
 */
template <typename T>
RPSportsStateMachine<T>::RPSportsStateMachine(T* pOwner, int num) {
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
 * @brief Sets the enter and calc functions of a state
 */
template <typename T>
void RPSportsStateMachine<T>::Regist(const StateFunc& rEnter,
                                     const StateFunc& rCalc, int state) {
    mpEnterFuncs[state] = rEnter;
    mpCalcFuncs[state] = rCalc;
}

/**
 * @brief Starts over in a state. Its enter function runs on the next Calc
 */
template <typename T> void RPSportsStateMachine<T>::Init(int state) {
    mPrevState = state;
    mState = state;
    mNextState = state;
    mIsChanging = true;
    mHasState = false;
    mTimer = 0;
}

/**
 * @brief Requests a change to a state on the next Calc
 * @details It may be the current state, which then starts again. A later
 * request before that Calc replaces this one.
 */
template <typename T> void RPSportsStateMachine<T>::Change(int state) {
    mNextState = state;
    mIsChanging = true;
    mHasState = true;
}

/**
 * @brief Applies a requested change, then updates the current state
 */
template <typename T> void RPSportsStateMachine<T>::Calc() {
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
 * @brief Calls the exit function of the current state
 */
template <typename T> void RPSportsStateMachine<T>::Exit() {
    if (mpExitFuncs[mState] != NULL) {
        (mpOwner->*mpExitFuncs[mState])();
    }
}

/**
 * @brief Calls the calc function of the current state
 */
template <typename T> void RPSportsStateMachine<T>::CalcState() {
    if (mpCalcFuncs[mState] != NULL) {
        (mpOwner->*mpCalcFuncs[mState])();
    }
}

/**
 * @brief Calls the enter function of the current state
 */
template <typename T> void RPSportsStateMachine<T>::Enter() {
    if (mpEnterFuncs[mState] != NULL) {
        (mpOwner->*mpEnterFuncs[mState])();
    }
}

/**
 * @brief Tests whether the machine is in a state or about to enter it
 */
template <typename T>
bool RPSportsStateMachine<T>::IsInOrEntering(int state) {
    return state == mState || (state == mNextState && mIsChanging);
}

/**
 * @brief Tests whether the machine is in a state and no change to another one
 * is pending
 */
template <typename T> bool RPSportsStateMachine<T>::IsState(int state) {
    return state == mState && (state == mNextState || !mIsChanging);
}

//! @}

#endif

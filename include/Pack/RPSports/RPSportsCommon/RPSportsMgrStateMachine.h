#ifndef RP_SPORTS_COMMON_MGR_STATE_MACHINE_H
#define RP_SPORTS_COMMON_MGR_STATE_MACHINE_H
#include <Pack/types_pack.h>

//! @addtogroup rp_sports
//! @{

// NOTE: No official symbols exist for this class. Names are guesses.

/**
 * @brief State machine that calls member functions of its owner
 * @details Each state has an enter and a calc function, and either can be NULL.
 * The machine calls enter once and then calc in every frame, also in the frame
 * of enter. Only RPSportsPlayerNumSelectMgr uses this class.
 *
 * MATCH: Same members and behavior as RPSportsStateMachine. It is a separate
 * class because MWCC emits the members in declaration order, and the ones of
 * RPSportsPlayerNumSelectMgr are in the opposite order.
 *
 * @tparam T Owner type
 */
template <typename T> class RPSportsMgrStateMachine {
public:
    typedef void (T::*StateFunc)();

private:
    void Enter();
    void CalcState();
    void Exit();

public:
    void Calc();
    void Change(int state);
    void Init(int state);
    void Regist(const StateFunc& rEnter, const StateFunc& rCalc, int state);

    RPSportsMgrStateMachine(T* pOwner, int num);

    int GetState() const {
        return mState;
    }

    bool IsState(int state);

private:
    int mState;              // at 0x0
    int mPrevState;          // at 0x4, never read
    int mNextState;          // at 0x8
    int mTimer;              // at 0xC, frames in the state, never read
    bool mIsChanging;        // at 0x10, mNextState starts in the next Calc
    bool mHasState;          // at 0x11, whether to exit mState first
    T* mpOwner;              // at 0x14
    StateFunc* mpEnterFuncs; // at 0x18
    StateFunc* mpCalcFuncs;  // at 0x1C
    StateFunc* mpExitFuncs;  // at 0x20, stay NULL: Regist does not set them
    int mNumStates;          // at 0x24
};

/**
 * @brief Constructor
 *
 * @param pOwner Object whose functions are called
 * @param num Number of states
 */
template <typename T>
RPSportsMgrStateMachine<T>::RPSportsMgrStateMachine(T* pOwner, int num) {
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
void RPSportsMgrStateMachine<T>::Regist(const StateFunc& rEnter,
                                     const StateFunc& rCalc, int state) {
    mpEnterFuncs[state] = rEnter;
    mpCalcFuncs[state] = rCalc;
}

/**
 * @brief Starts over in a state, without the exit function of the old one
 * @details The enter function runs in the next Calc.
 */
template <typename T> void RPSportsMgrStateMachine<T>::Init(int state) {
    mPrevState = state;
    mState = state;
    mNextState = state;
    mIsChanging = true;
    mHasState = false;
    mTimer = 0;
}

/**
 * @brief Requests a change to another state in the next Calc
 */
template <typename T> void RPSportsMgrStateMachine<T>::Change(int state) {
    mNextState = state;
    mIsChanging = true;
    mHasState = true;
}

/**
 * @brief Applies a requested change, then updates the current state
 */
template <typename T> void RPSportsMgrStateMachine<T>::Calc() {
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
template <typename T> void RPSportsMgrStateMachine<T>::Exit() {
    if (mpExitFuncs[mState] != NULL) {
        (mpOwner->*mpExitFuncs[mState])();
    }
}

/**
 * @brief Calls the calc function of the current state
 */
template <typename T> void RPSportsMgrStateMachine<T>::CalcState() {
    if (mpCalcFuncs[mState] != NULL) {
        (mpOwner->*mpCalcFuncs[mState])();
    }
}

/**
 * @brief Calls the enter function of the current state
 */
template <typename T> void RPSportsMgrStateMachine<T>::Enter() {
    if (mpEnterFuncs[mState] != NULL) {
        (mpOwner->*mpEnterFuncs[mState])();
    }
}

/**
 * @brief Tests whether the machine is in a state, with no change to another one
 * pending
 */
template <typename T> bool RPSportsMgrStateMachine<T>::IsState(int state) {
    return state == mState && (state == mNextState || !mIsChanging);
}

//! @}

#endif

#ifndef RP_UTILITY_BASE_SEQUENCE_H
#define RP_UTILITY_BASE_SEQUENCE_H
#include <Pack/types_pack.h>

//! @addtogroup rp_utility
//! @{

// NOTE: No official symbols exist for these classes. Names are guesses.

/**
 * @brief Sequence state interface
 */
class RPUtlSequenceStateBase {
public:
    virtual ~RPUtlSequenceStateBase() {} // at 0x8

    /**
     * @brief Called once when the state becomes current
     */
    virtual void Enter() = 0; // at 0xC

    /**
     * @brief Called every frame while the state is current
     */
    virtual void Calc() = 0; // at 0x10
};

/**
 * @brief Sequence state that calls member functions of its owner
 *
 * @tparam T Owner type
 */
template <typename T>
class RPUtlSequenceState : public RPUtlSequenceStateBase {
public:
    typedef void (T::*StateFunc)();

    RPUtlSequenceState() : mpOwner(NULL), mEnterFunc(NULL), mCalcFunc(NULL) {}
    virtual ~RPUtlSequenceState() {} // at 0x8

    virtual void Enter(); // at 0xC
    virtual void Calc();  // at 0x10

    void Set(T* pOwner, StateFunc enterFunc, StateFunc calcFunc) {
        mpOwner = pOwner;
        mEnterFunc = enterFunc;
        mCalcFunc = calcFunc;
    }

private:
    T* mpOwner;           // at 0x4
    StateFunc mEnterFunc; // at 0x8
    StateFunc mCalcFunc;  // at 0x14
};

template <typename T> void RPUtlSequenceState<T>::Enter() {
    (mpOwner->*mEnterFunc)();
}

template <typename T> void RPUtlSequenceState<T>::Calc() {
    (mpOwner->*mCalcFunc)();
}

/**
 * @brief Base class for objects driven by a sequence of states
 */
class RPUtlBaseSequence {
private:
    RPUtlSequenceStateBase* mpCurrentState;          // at 0x0
    RPUtlSequenceStateBase* mpNextState;             // at 0x4
    RPUtlSequenceState<RPUtlBaseSequence> mInitState; // at 0x8

public:
    RPUtlBaseSequence();
    virtual ~RPUtlBaseSequence() {} // at 0x8

    /**
     * @brief Switches to the next state if one is queued, then updates the
     * current state
     */
    virtual void Calc(); // at 0xC

    virtual void EnterInit() {} // at 0x10
    virtual void CalcInit() {}  // at 0x14

    /**
     * @brief Returns to the initial state
     */
    bool Reset();

    /**
     * @brief Queues the state to switch to on the next Calc
     */
    bool SetNextState(RPUtlSequenceStateBase* pState);

    /**
     * @brief Tests whether a state is the current one
     */
    bool IsCurrentState(const RPUtlSequenceStateBase* pState) const;

    /**
     * @brief Tests whether the initial state is the current one
     */
    bool IsInitState() const {
        return IsCurrentState(&mInitState);
    }
};

template <> void RPUtlSequenceState<RPUtlBaseSequence>::Enter();
template <> void RPUtlSequenceState<RPUtlBaseSequence>::Calc();

//! @}

#endif

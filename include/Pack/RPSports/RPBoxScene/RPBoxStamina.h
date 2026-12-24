#ifndef RP_SPORTS_BOX_STAMINA_H
#define RP_SPORTS_BOX_STAMINA_H
#include <Pack/types_pack.h>

//! @addtogroup rp_box
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Stamina of a boxer
 * @details Actions take from it and it refills over time. An empty one leaves
 * the boxer tired until it is full again.
 */
class RPBoxStamina {
public:
    /**
     * @brief State
     */
    enum EState {
        EState_Normal,
        EState_Tired,
    };

    /**
     * @brief Actions that change the stamina
     */
    enum EAction {
        EAction_PunchStart,
        EAction_PunchBusy,
        EAction_PunchMiss,
        EAction_PunchDodged,
        EAction_PunchHit,
        EAction_PunchBlocked, //!< Tires the boxer out when nothing is left (guess)
        EAction_6,
        EAction_Guard,
        EAction_Tired, //!< Refills it slowly (guess)
    };

private:
    enum {
        EFlag_Empty = 1 << 0,
    };

    EState mState;       // at 0x0
    f32 mDelta;          // at 0x4
    f32 mValue;          // at 0x8
    f32 mSmooth;         // at 0xC
    f32 mSmoothSq;       // at 0x10
    u16 mFlags;          // at 0x14

public:
    RPBoxStamina();
    virtual ~RPBoxStamina() {} // at 0x8

    void Reset();
    void Calc(bool enable, bool refill);

    /**
     * @brief Applies the cost of an action
     *
     * @param action Action
     * @param rate Strength of the action
     */
    void Consume(EAction action, f32 rate);

    /**
     * @brief Tests whether nothing is left
     */
    bool IsEmpty() const;

    EState GetState() const {
        return mState;
    }
    f32 GetSmoothSq() const {
        return mSmoothSq;
    }

    bool IsTired() const {
        return mState == EState_Tired;
    }
};

//! @}

#endif

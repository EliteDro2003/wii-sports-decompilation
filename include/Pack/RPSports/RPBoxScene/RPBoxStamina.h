#ifndef RP_SPORTS_BOX_STAMINA_H
#define RP_SPORTS_BOX_STAMINA_H
#include <Pack/types_pack.h>

//! @addtogroup rp_box
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Stamina of a boxer
 * @details Owned by RPBoxBoxer, which reports what the boxer does. Punches that
 * miss or hit a glove take from it, the guard and rest give some back. A boxer
 * with nothing left gets tired until it is full again.
 *
 * The final game never sets RPBoxDirector::EFlag_Stamina. So the stamina stays
 * full and nobody gets tired.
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
        EAction_PunchStart,   //!< No cost
        EAction_PunchBusy,    //!< Asked while the arm still punches, no cost
        EAction_PunchMiss,    //!< Touched nothing
        EAction_PunchDodged,  //!< No cost
        EAction_PunchHit,     //!< Hit the head or the body, no cost
        EAction_PunchBlocked, //!< Hit a glove, can tire the boxer out
        EAction_6,            //!< Never used, no cost
        EAction_Guard,        //!< Both arms guard, refills it
        EAction_Tired,        //!< Both arms are tired, refills it slowly
    };

private:
    enum {
        EFlag_Empty = 1 << 0, //!< A blocked punch took the rest
    };

    EState mState; // at 0x0
    f32 mDelta;    // at 0x4, change in this frame
    f32 mValue;    // at 0x8, 0 to 1
    //! Follows mValue, or 0 while the boxer is tired
    f32 mSmooth;   // at 0xC
    f32 mSmoothSq; // at 0x10, square of mSmooth
    u16 mFlags;    // at 0x14, cleared in every frame

public:
    RPBoxStamina();
    virtual ~RPBoxStamina() {} // at 0x8

    void Reset();
    void Calc(bool enable, bool refill);
    void Consume(EAction action, f32 rate);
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

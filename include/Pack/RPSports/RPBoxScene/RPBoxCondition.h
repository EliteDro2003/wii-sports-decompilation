#ifndef RP_SPORTS_BOX_CONDITION_H
#define RP_SPORTS_BOX_CONDITION_H
#include <Pack/types_pack.h>

//! @addtogroup rp_box
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Health and damage of a boxer
 */
class RPBoxCondition {
public:
    /**
     * @brief State
     */
    enum EState {
        EState_Normal,
        EState_Down,
        EState_GetUp,
    };

public:
    EState mState;     // at 0x0
    u8 mDownNum;       // at 0x4
    u16 unk6;          // at 0x6
    f32 mHealth;       // at 0x8
    f32 mPrevHealth;   // at 0xC
    f32 mTotalDamage;  // at 0x10
    f32 mDizzy;        // at 0x14
    f32 mDizzyRecover; // at 0x18
    f32 mDownRatio;    // at 0x1C, one minus a fifth per knockdown
    f32 mLastDamage;   // at 0x20
    f32 mGetUpCount;   // at 0x24, count at which the boxer gets up
    f32 mScoreDamage;  // at 0x28
    f32 unk2C;         // at 0x2C

public:
    RPBoxCondition();
    virtual ~RPBoxCondition() {} // at 0x8

    void Reset();
    /**
     * @brief Gives some health back between rounds (guess)
     */
    void Recover();
    /**
     * @brief Ends the state after getting up
     */
    void Restart();
    void Calc(f32 count);

    /**
     * @brief Takes damage
     *
     * @param damage Health to take
     * @param shock Strength of the hit
     * @return Whether the boxer goes down
     */
    BOOL Damage(f32 damage, f32 shock);

    /**
     * @brief Gets the number of rounds
     */
    static int GetRoundMax();

    EState GetState() const {
        return mState;
    }
    f32 GetDownRatio() const {
        return mDownRatio;
    }
    u8 GetDownNum() const {
        return mDownNum;
    }

private:
    void SetGetUpHealth(int num);
};

//! @}

#endif

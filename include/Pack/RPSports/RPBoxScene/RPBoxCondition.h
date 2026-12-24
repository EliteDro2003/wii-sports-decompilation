#ifndef RP_SPORTS_BOX_CONDITION_H
#define RP_SPORTS_BOX_CONDITION_H
#include <Pack/types_pack.h>

//! @addtogroup rp_box
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Health, dizziness and knockdowns of a boxer
 * @details Each RPBoxBoxer owns one. The health goes from 1 to 0. At 0 the
 * boxer goes down. The dizziness and the number of knockdowns then decide at
 * which count it gets up. RPBoxEffect shows the health as the life ring, and
 * RPBoxMain compares the damage to judge the rounds.
 */
class RPBoxCondition {
public:
    enum EState {
        EState_Normal,
        EState_Down,
        EState_GetUp, //!< Is on its way up, until Restart
    };

public:
    EState mState;     // at 0x0
    u8 mDownNum;       // at 0x4, knockdowns in this match
    u16 unk6;          // at 0x6, never read
    f32 mHealth;       // at 0x8, from 0 to 1
    f32 mPrevHealth;   // at 0xC, where the life ring starts to move to mHealth
    f32 mRoundDamage;  // at 0x10, damage in this round
    f32 mDizzy;        // at 0x14, from 0 to 1
    f32 mDizzyRecover; // at 0x18, 0 after a hit, then rises towards 1
    f32 mDownRatio;    // at 0x1C, one minus a fifth per knockdown
    f32 mLastDamage;   // at 0x20, never read
    f32 mGetUpCount;   // at 0x24, see Damage
    f32 mMatchDamage;  // at 0x28, damage in this match
    f32 mRingScale;    // at 0x2C, part of the life ring for a health of 1

public:
    RPBoxCondition();
    virtual ~RPBoxCondition() {} // at 0x8

    void Reset();
    void Recover();
    void Restart();
    void Calc(f32 count);

    BOOL Damage(f32 damage, f32 shock);

    /**
     * @brief Gets the number of rounds of a match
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

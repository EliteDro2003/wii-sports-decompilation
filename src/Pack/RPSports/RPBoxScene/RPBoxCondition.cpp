#include <Pack/RPSports/RPBoxScene/RPBoxCondition.h>
#include <Pack/RPSports/RPBoxScene/RPBoxUtl.h>
#include <Pack/RPUtility/RPUtlDohObjMgrBase.h>

namespace {

//! Health that stays lost after getting up, for each knockdown
const f32 sDownDamages[] = {0.0f, 0.1f, 0.2f, 0.3f, 0.4f, 0.5f};
//! Part of the life ring that stays empty after getting up
const f32 sDownRingLosses[] = {0.0f, 0.2f, 0.4f, 0.6f, 0.8f, 0.8f};

} // namespace

int RPBoxCondition::GetRoundMax() {
    return 3;
}

/**
 * @brief Takes the damage of a punch
 * @details Also adds to the dizziness. At a health of 0 the boxer goes down.
 * It gets up when the count passes mGetUpCount minus one, but not from 9 on. So
 * a very dizzy boxer, or one with many knockdowns, stays on the floor.
 *
 * @param damage Health to take
 * @param shock Strength of the punch, for the dizziness
 * @return Whether the boxer goes down
 */
BOOL RPBoxCondition::Damage(f32 damage, f32 shock) {
    if (mState != EState_Normal) {
        return FALSE;
    }

    // A weak punch takes only a trace of the last health. It knocks the boxer
    // down only when no more than that is left
    if (mHealth - damage <= 0.0f) {
        if (damage >= 0.06f) {
            damage = mHealth;
        } else {
            damage = 0.001f;
        }
    }

    mPrevHealth = mHealth;
    mLastDamage = damage;
    mHealth -= damage;
    if (mHealth < 0.0f) {
        mHealth = 0.0f;
    }

    mMatchDamage += damage;
    mRoundDamage += damage;

    // Dizziness, one punch adds at most 0.3
    f32 dizzy = 3.0f * shock;
    if (dizzy > 0.0f) {
        mDizzyRecover = 0.0f;
    }
    if (dizzy > 0.3f) {
        dizzy = 0.3f;
    }

    mDizzy += dizzy;
    if (mDizzy > 1.0f) {
        mDizzy = 1.0f;
    }

    if (mHealth <= 0.0f) {
        mHealth = 0.0f;
        mDownNum++;
        mGetUpCount = 2.0f * (4.0f * mDizzy + mDownNum);
        mState = EState_Down;
        return TRUE;
    }

    return FALSE;
}

/**
 * @brief Gives the health back after a knockdown
 * @details The part that stays lost counts as damage too.
 *
 * @param num Number of knockdowns
 */
inline void RPBoxCondition::SetGetUpHealth(int num) {
    if (num >= 5) {
        num = 4;
    }

    f32 damage = sDownDamages[num];
    mPrevHealth = 0.0f;
    mHealth = 1.0f - damage;
    mRoundDamage += damage;
    mMatchDamage += damage;
    mDizzy = 0.0f;
    mDizzyRecover = 0.0f;
    // The ring now fills up to one minus its loss
    mRingScale = (1.0f - sDownRingLosses[num]) / mHealth;
    mState = EState_GetUp;
}

/**
 * @brief Lowers the dizziness, or gets a boxer up at the right count
 *
 * @param count Count of the referee with its fraction, see
 * RPBoxMain::mDownFrame
 */
void RPBoxCondition::Calc(f32 count) {
    switch (mState) {
    case EState_Normal: {
        mDizzyRecover = RPBoxLerp(0.008f, mDizzyRecover, 1.0f);
        mDizzy -= RPBoxLerp(mDizzyRecover, 0.0f, 0.012f) *
                  RPUtlDohObjMgrBase::GetFrameStep();
        if (mDizzy <= 0.0f) {
            mDizzy = 0.0f;
        }
        break;
    }

    case EState_Down: {
        if (count < 9.0f && mGetUpCount - 1.0f < count) {
            SetGetUpHealth(mDownNum);
        }
        break;
    }

    case EState_GetUp: {
        break;
    }
    }

    mDownRatio = 1.0f - mDownNum / 5.0f;
    if (mDownRatio < 0.0f) {
        mDownRatio = 0.0f;
    }
}

/**
 * @brief Goes back to the fight after getting up
 */
void RPBoxCondition::Restart() {
    mState = EState_Normal;
    mPrevHealth = mHealth;
}

/**
 * @brief Prepares for a round and gives a tenth of the health back
 */
void RPBoxCondition::Recover() {
    mHealth += 0.1f;
    if (mHealth > 1.0f) {
        mHealth = 1.0f;
    }

    mDizzy = 0.0f;
    mGetUpCount = 0.0f;
    mState = EState_Normal;
    mRoundDamage = 0.0f;
    mPrevHealth = mHealth;
}

/**
 * @brief Prepares for a match with full health
 */
void RPBoxCondition::Reset() {
    mDownNum = 0;
    unk6 = 0;
    mHealth = 1.0f;
    mLastDamage = 0.0f;
    mDownRatio = 1.0f;
    mMatchDamage = 0.0f;
    mRingScale = 1.0f;
    SetGetUpHealth(mDownNum);
    Recover();
}

RPBoxCondition::RPBoxCondition() {}

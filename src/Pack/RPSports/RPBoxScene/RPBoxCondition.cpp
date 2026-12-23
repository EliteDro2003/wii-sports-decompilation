#include <Pack/RPSports/RPBoxScene/RPBoxCondition.h>
#include <Pack/RPSports/RPBoxScene/RPBoxUtl.h>
#include <Pack/RPUtility/RP_DEBUG_STUB_7.h>

namespace {

//! Health that stays lost after getting up, for each knockdown
const f32 sDownDamages[] = {0.0f, 0.1f, 0.2f, 0.3f, 0.4f, 0.5f};
//! Meaning unknown, for each knockdown
const f32 sDownRates[] = {0.0f, 0.2f, 0.4f, 0.6f, 0.8f, 0.8f};

} // namespace

int RPBoxCondition::GetRoundMax() {
    return 3;
}

BOOL RPBoxCondition::Damage(f32 damage, f32 shock) {
    if (mState != EState_Normal) {
        return FALSE;
    }

    // A weak punch never knocks a boxer down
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

    mScoreDamage += damage;
    mTotalDamage += damage;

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

inline void RPBoxCondition::SetGetUpHealth(int num) {
    if (num >= 5) {
        num = 4;
    }

    f32 damage = sDownDamages[num];
    mPrevHealth = 0.0f;
    mHealth = 1.0f - damage;
    mTotalDamage += damage;
    mScoreDamage += damage;
    mDizzy = 0.0f;
    mDizzyRecover = 0.0f;
    unk2C = (1.0f - sDownRates[num]) / mHealth;
    mState = EState_GetUp;
}

void RPBoxCondition::Calc(f32 count) {
    switch (mState) {
    case EState_Normal: {
        mDizzyRecover = RPBoxLerp(0.008f, mDizzyRecover, 1.0f);
        mDizzy -= RPBoxLerp(mDizzyRecover, 0.0f, 0.012f) *
                  RP_DEBUG_STUB_7::GetFrameStep();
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

void RPBoxCondition::Restart() {
    mState = EState_Normal;
    mPrevHealth = mHealth;
}

void RPBoxCondition::Recover() {
    mHealth += 0.1f;
    if (mHealth > 1.0f) {
        mHealth = 1.0f;
    }

    mDizzy = 0.0f;
    mGetUpCount = 0.0f;
    mState = EState_Normal;
    mTotalDamage = 0.0f;
    mPrevHealth = mHealth;
}

void RPBoxCondition::Reset() {
    mDownNum = 0;
    unk6 = 0;
    mHealth = 1.0f;
    mLastDamage = 0.0f;
    mDownRatio = 1.0f;
    mScoreDamage = 0.0f;
    unk2C = 1.0f;
    SetGetUpHealth(mDownNum);
    Recover();
}

RPBoxCondition::RPBoxCondition() {}

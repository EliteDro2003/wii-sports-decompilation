#include <Pack/RPSports/RPBoxScene/RPBoxDirector.h>
#include <Pack/RPSports/RPBoxScene/RPBoxScene.h>
#include <Pack/RPSports/RPBoxScene/RPBoxStamina.h>
#include <Pack/RPSports/RPBoxScene/RPBoxUtl.h>
#include <Pack/RPUtility/RPUtlDohObjMgrBase.h>

bool RPBoxStamina::IsEmpty() const {
    return mValue <= 0.01f;
}

/**
 * @brief Adds the cost of an action to the change of this frame
 *
 * @param action Action
 * @param rate Strength of the punch, 10 or more is the full cost. 0 or less is
 * the full cost too
 */
void RPBoxStamina::Consume(EAction action, f32 rate) {
    f32 cost;
    f32 strength;
    if (rate > 0.0f) {
        strength = rate;
        strength *= 0.1f;
        if (strength > 1.0f) {
            strength = 1.0f;
        }
    } else {
        strength = 1.0f;
    }

    cost = 0.0f;

    switch (action) {
    case EAction_PunchStart: {
        cost = -0.0f;
        break;
    }

    case EAction_PunchBusy: {
        cost = -0.0f;
        break;
    }

    case EAction_PunchMiss: {
        cost = -0.3f;
        break;
    }

    case EAction_PunchDodged: {
        cost = -0.0f;
        break;
    }

    case EAction_PunchHit: {
        cost = -0.0f;
        break;
    }

    case EAction_PunchBlocked: {
        // Only this action can tire the boxer out
        if (IsEmpty()) {
            mFlags |= EFlag_Empty;
            mDelta = -mValue;
        } else {
            cost = -0.4f;
        }
        break;
    }

    case EAction_6: {
        cost = -0.0f;
        break;
    }

    case EAction_Guard: {
        cost = 0.01f;
        break;
    }

    case EAction_Tired: {
        cost = 0.005f;
        break;
    }
    }

    mDelta += cost * strength;
}

/**
 * @brief Applies the change of this frame and updates the state
 *
 * @param enable Whether the value can change, also needs EFlag_Stamina
 * @param refill Whether to make it full and end the tiredness
 */
void RPBoxStamina::Calc(bool enable, bool refill) {
    enable &= RPBoxScene::GetInstance()->GetDirector()->IsFlag(
        RPBoxDirector::EFlag_Stamina);
    if (enable) {
        mValue += mDelta * RPUtlDohObjMgrBase::GetFrameStep();
        if (mValue < 0.0f) {
            mValue = 0.0f;
        } else if (mValue > 1.0f) {
            mValue = 1.0f;
        }
    }

    if (refill) {
        mState = EState_Normal;
        mValue = 1.0f;
    }

    f32 target = 1.0f;

    switch (mState) {
    case EState_Normal: {
        if (mValue <= 0.0f && mFlags & EFlag_Empty) {
            mState = EState_Tired;
        }
        target = mValue;
        break;
    }

    case EState_Tired: {
        if (mValue >= 1.0f) {
            mState = EState_Normal;
        }
        target = 0.0f;
        break;
    }
    }

    mSmooth =
        RPBoxLerp(0.1f * RPUtlDohObjMgrBase::GetFrameStep(), mSmooth, target);
    mSmoothSq = mSmooth * mSmooth;
    mDelta = 0.0f;
    mFlags = 0;
}

/**
 * @brief Makes the stamina full
 */
void RPBoxStamina::Reset() {
    mState = EState_Normal;
    mValue = 1.0f;
    mSmooth = 1.0f;
    mSmoothSq = 1.0f;
    mDelta = 0.0f;
    mFlags = 0;
}

RPBoxStamina::RPBoxStamina() {}

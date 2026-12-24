#include <Pack/RPKernel/RPSysKokeshiManager.h>
#include <Pack/RPUtility/RPUtlRandom.h>
#include <RPSports/RPSportsCommon/RPSportsFaceChanger.h>

//! Timer at the start of a blink. The eyes are closed for 7 frames
static const f32 BLINK_FRAME = 6.0f;

// MATCH: The functions are written in reverse address order (-inline deferred).

RPSportsFaceChanger::RPSportsFaceChanger()
    : mpModel(NULL),
      mExpression(RFLExp_Normal),
      mTimer(0.0f),
      mSpeed(1.0f) {
    mState = EState_Open;
}

void RPSportsFaceChanger::SetModel(RPGrpModel* pModel) {
    mpModel = pModel;
}

void RPSportsFaceChanger::SetExpression(RFLExpression expression) {
    mExpression = expression;
}

/**
 * @brief Updates the blink timer and applies the expression to the model
 */
void RPSportsFaceChanger::Calc() {
    // Timer values between two blinks. The short ones give a double blink
    const int intervals[] = {10, 10, 120, 180, 250, 260, 270, 280, 290, 300};

    RFLExpression expression = mExpression;

    if (expression == RFLExp_Normal) {
        switch (mState) {
        case EState_Open:
            mTimer -= mSpeed;

            if (mTimer < 0.0f) {
                mState = EState_Blink;
                mTimer = BLINK_FRAME;
                expression = RFLExp_Blink;
            } else {
                expression = RFLExp_Normal;
            }
            break;
        case EState_Blink:
            mTimer -= 1.0f;

            if (mTimer < 0.0f) {
                mTimer = intervals[RPUtlRandom::getU32() % 10];
                mState = EState_Open;
                expression = RFLExp_Normal;
            } else {
                expression = RFLExp_Blink;
            }
            break;
        }
    } else {
        // Blink as soon as the normal expression comes back
        mState = EState_Open;
        mTimer = 0.0f;
    }

    RPSysKokeshiManager::ChangeExpression(mpModel, expression);
}

/**
 * @brief Sets how much the timer drops per frame while the eyes are open
 *
 * @param speed Speed. A higher value makes the Mii blink more often
 */
void RPSportsFaceChanger::SetSpeed(f32 speed) {
    mSpeed = speed;
}

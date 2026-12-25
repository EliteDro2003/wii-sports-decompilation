#include <Pack/RPSports/RPBsbScene/RPBsbAreaHit2D.h>
#include <Pack/RPSports/RPBsbScene/RPBsbLytAreaHit.h>

//! Number of pitches in the training
static int BALL_NUM = 10;
//! Change of mAlpha per frame
static f32 ALPHA_STEP = 0.1f;

RPBsbAreaHit2D::RPBsbAreaHit2D()
    : mpLyt(NULL), mStep(0), mAlpha(0.0f), mBallNum(0) {}

RPBsbAreaHit2D::~RPBsbAreaHit2D() {}

/**
 * @brief Does nothing. RPBsbSequenceUchiwake calls it after the constructor.
 */
void RPBsbAreaHit2D::OnConfigure() {}

/**
 * @brief Does nothing. RPBsbSequenceUchiwake calls it in its setup.
 */
void RPBsbAreaHit2D::OnLoadResource() {}

/**
 * @brief Resets the state
 */
void RPBsbAreaHit2D::OnReset() {
    mStep = EStep_In;
    mBallNum = 0;
    mAlpha = 0.0f;
}

/**
 * @brief Shows the layout from the next update on
 */
void RPBsbAreaHit2D::Show() {
    OnReset();

    if (!IsRegistered()) {
        mBallNum = BALL_NUM;
        Insert(0x4000, NULL);
    }
}

/**
 * @brief Marks a pitch as used
 *
 * @param idx Index of the mark. The last pitch has index 0.
 */
void RPBsbAreaHit2D::PlayOff(int idx) {
    mpLyt->PlayOff(idx);
}

/**
 * @brief Shows the points of a pitch
 *
 * @param idx Index of the mark. The last pitch has index 0.
 * @param type Points, from 0 (a miss, which shows nothing) to 3
 */
void RPBsbAreaHit2D::PlayHit(int idx, int type) {
    mpLyt->PlayHit(idx, type);
}

void RPBsbAreaHit2D::Hide() {
    mStep = EStep_Out;
}

/**
 * @brief Updates the state. RPUtlObject::UpdateAll calls it for each frame.
 *
 * @return Always FALSE
 */
BOOL RPBsbAreaHit2D::OnCalculate() {
    switch (mStep) {
    case EStep_In: {
        mpLyt->StartIn();

        mStep++;
        break;
    }

    case EStep_Out: {
        mpLyt->StartOut();

        mAlpha = 1.0f;
        mStep++;
        break;
    }

    case EStep_Fade: {
        mAlpha -= ALPHA_STEP;

        if (mAlpha < 0.0f) {
            mStep++;
            mAlpha = 0.0f;
            Remove();
        }
        break;
    }
    }

    return FALSE;
}

/**
 * @brief Does nothing
 */
BOOL RPBsbAreaHit2D::OnUserDraw() {
    return FALSE;
}

/**
 * @brief Ends the display at once
 */
void RPBsbAreaHit2D::OnExit() {
    Remove();
}

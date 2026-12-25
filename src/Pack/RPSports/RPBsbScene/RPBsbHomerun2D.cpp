#include <Pack/RPSports/RPBsbScene/RPBsbHomerun2D.h>
#include <Pack/RPSports/RPBsbScene/RPBsbLytHomerun.h>

//! Number of balls that the layout is made for
static int BALL_NUM = 10;
//! Change of mAlpha per frame
static f32 ALPHA_STEP = 0.1f;

RPBsbHomerun2D::RPBsbHomerun2D()
    : mpLyt(NULL), mStep(0), mAlpha(0.0f), mBallNum(0) {}

RPBsbHomerun2D::~RPBsbHomerun2D() {}

/**
 * @brief Has nothing to create
 */
void RPBsbHomerun2D::OnConfigure() {}

/**
 * @brief Has nothing to load
 */
void RPBsbHomerun2D::OnLoadResource() {}

/**
 * @brief Goes back to the start
 */
void RPBsbHomerun2D::OnReset() {
    mStep = 0;
    mBallNum = 0;
    mAlpha = 0.0f;
}

/**
 * @brief Shows the marks
 *
 * @param ballNum Number of balls of the game
 */
void RPBsbHomerun2D::Show(int ballNum) {
    OnReset();

    if (!IsRegistered()) {
        mBallNum = ballNum;
        Insert(0x4000, NULL);
    }
}

/**
 * @brief Plays the animation that turns a ball off when it is pitched
 *
 * @param idx Balls that are left after this one
 */
void RPBsbHomerun2D::PlayOff(int idx) {
    if (mBallNum != BALL_NUM) {
        return;
    }

    mpLyt->PlayOff(idx);
}

/**
 * @brief Marks a ball as a home run
 *
 * @param big Whether the ball reached the high wall around the seats
 * @param idx Balls that are left after this one
 */
void RPBsbHomerun2D::PlayHit(bool big, int idx) {
    if (mBallNum != BALL_NUM) {
        return;
    }

    if (!big) {
        mpLyt->PlayHit(idx);
    } else {
        mpLyt->PlayBigHit(idx);
    }
}

/**
 * @brief Starts to hide the marks
 */
void RPBsbHomerun2D::Hide() {
    mStep = EStep_OutStart;
}

/**
 * @brief Shows and hides the layout
 */
BOOL RPBsbHomerun2D::OnCalculate() {
    switch (mStep) {
    case EStep_In: {
        if (mBallNum == BALL_NUM) {
            mpLyt->StartIn();
        }

        mStep++;
        break;
    }

    case EStep_OutStart: {
        if (mBallNum == BALL_NUM) {
            mpLyt->StartOut();
        }

        mAlpha = 1.0f;
        mStep++;
        break;
    }

    case EStep_Out: {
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
 * @brief Has nothing to draw, the layout does it
 */
BOOL RPBsbHomerun2D::OnUserDraw() {
    return FALSE;
}

/**
 * @brief Takes the object out of the list
 */
void RPBsbHomerun2D::OnExit() {
    Remove();
}

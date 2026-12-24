#include <Pack/RPKernel.h>

#include <egg/math.h>

#include <nw4r/lyt.h>
#include <nw4r/math.h>
#include <nw4r/ut.h>

namespace {

/**
 * @brief Gets the way that a pane moves when it leaves the screen
 *
 * @param direction Direction of the movement
 * @param[out] delta Way from the inner position, one screen width or height
 */
void getDelta(RPSysLytDynamicAnm::EDirection direction, EGG::Vector3f& delta) {
    delta.set(0.0f, 0.0f, 0.0f);

    f32 width = static_cast<f32>(RPGrpScreen::GetSizeXMax());
    f32 height = static_cast<f32>(RPGrpScreen::GetSizeYMax());

    switch (direction) {
    case RPSysLytDynamicAnm::cDirection_Up: {
        delta.set(0.0f, height, 0.0f);
        break;
    }

    case RPSysLytDynamicAnm::cDirection_Down: {
        delta.set(0.0f, -height, 0.0f);
        break;
    }

    case RPSysLytDynamicAnm::cDirection_Left: {
        delta.set(-width, 0.0f, 0.0f);
        break;
    }

    case RPSysLytDynamicAnm::cDirection_Right: {
        delta.set(width, 0.0f, 0.0f);
        break;
    }

    default: {
        break;
    }
    }
}

} // namespace

// The text "FEEL MIE". The constructor sets the pointer, but nothing reads it.
// Its purpose is unknown.
const u32* RPSysLytDynamicAnm::spFeelMie = NULL;
const u32 RPSysLytDynamicAnm::cFeelMie[] = {FOURCC('F', 'E', 'E', 'L'),
                                            FOURCC(' ', 'M', 'I', 'E')};

/**
 * @brief Constructor
 *
 * @param pPane Pane to animate, at its inner position
 * @param direction Direction in which the pane leaves the screen
 * @param frameNum Number of frames of a movement
 */
RPSysLytDynamicAnm::RPSysLytDynamicAnm(nw4r::lyt::Pane* pPane,
                                       EDirection direction, s16 frameNum) {
    mpPane = pPane;
    mBaseAlpha = mpPane->GetAlpha();

    const nw4r::math::VEC3& trans = mpPane->GetTranslate();
    mInPosition.x = trans.x;
    mInPosition.y = trans.y;
    mInPosition.z = trans.z;

    mOutPosition.x = mInPosition.x;
    mOutPosition.y = mInPosition.y;
    mOutPosition.z = mInPosition.z;

    mFrameNum = frameNum;
    mNextFrame = 0;
    mDirection = direction;

    EGG::Vector3f delta;
    getDelta(direction, delta);
    mOutPosition = mInPosition + delta;

    reset();

    spFeelMie = cFeelMie;
}

/**
 * @brief Puts the pane outside at once, and makes it invisible
 */
void RPSysLytDynamicAnm::reset() {
    mState = cState_FinishOut;
    mNextState = cState_None;
    mFrame = 0;
    mNextFrame = 0;

    mpPane->SetAlpha(0);
    mpPane->SetTranslate(mOutPosition);
}

/**
 * @brief Makes a pane that leaves to the left leave to the right, and the
 * other way round
 *
 * The pane itself moves at the next movement or reset.
 *
 * @param reverse Whether to swap the sides (false for the original side)
 */
void RPSysLytDynamicAnm::reverseDynAnmHDirection(bool reverse) {
    EDirection reverseDir = mDirection;

    if (reverse) {
        switch (reverseDir) {
        case cDirection_Left: {
            reverseDir = cDirection_Right;
            break;
        }

        case cDirection_Right: {
            reverseDir = cDirection_Left;
            break;
        }

        // This function only flips horizontally
        default: {
            break;
        }
        }
    }

    EGG::Vector3f delta;
    getDelta(reverseDir, delta);
    mOutPosition = mInPosition + delta;
}

/**
 * @brief Moves the pane in, from the next calc on
 *
 * @param frame Frame to start from (negative to skip the movement: the pane is
 * inside after the next calc)
 */
void RPSysLytDynamicAnm::startAnmIn(s16 frame) {
    mNextState = cState_StartIn;

    if (frame >= 0) {
        mNextFrame = frame;
    } else {
        mNextFrame = mFrameNum;
    }
}

/**
 * @brief Moves the pane out, from the next calc on
 *
 * @param frame Frame to start from (negative to skip the movement: the pane is
 * outside after the next calc)
 */
void RPSysLytDynamicAnm::startAnmOut(s16 frame) {
    mNextState = cState_StartOut;

    if (frame >= 0) {
        mNextFrame = frame;
    } else {
        mNextFrame = mFrameNum;
    }
}

/**
 * @brief Takes up a request and moves the pane
 */
void RPSysLytDynamicAnm::calc() {
    s16 next = mNextState;

    // Take up a requested state
    if (next != cState_None) {
        mState = next;
        mNextState = cState_None;

        switch (next) {
        case cState_StartIn:
        case cState_StartOut: {
            mFrame = mNextFrame;
            break;
        }

        default: {
            mFrame = 0;
            break;
        }
        }

        mNextFrame = 0;
    }

    // Move the pane. Its position follows a sine curve, so it starts and stops
    // softly. Its alpha changes evenly.
    switch (mState) {
    case cState_StartIn: {
        mFrame++;

        if (mFrame < mFrameNum) {
            f32 easeRate, rate;

            rate = static_cast<f32>(mFrame) / static_cast<f32>(mFrameNum);

            if (rate <= 0.0f) {
                easeRate = 0.0f;
            } else if (rate >= 1.0f) {
                easeRate = 1.0f;
            } else {
                f32 rad = NW4R_MATH_PI * (rate - 0.5f);
                easeRate = nw4r::math::SinRad(rad) * 0.5f + 0.5f;
            }

            EGG::Vector3f translate =
                mOutPosition * (1.0f - easeRate) + mInPosition * easeRate;

            mpPane->SetTranslate(translate);
            mpPane->SetAlpha(mBaseAlpha * rate);

        } else {
            mNextState = cState_FinishIn;
            mpPane->SetTranslate(mInPosition);
            mpPane->SetAlpha(mBaseAlpha);
        }
        break;
    }

    case cState_StartOut: {
        mFrame++;

        if (mFrame < mFrameNum) {
            f32 rate, easeRate;

            rate = static_cast<f32>(mFrame) / static_cast<f32>(mFrameNum);

            if (rate <= 0.0f) {
                easeRate = 0.0f;
            } else if (rate >= 1.0f) {
                easeRate = 1.0f;
            } else {
                f32 rad = NW4R_MATH_PI * (rate - 0.5f);
                easeRate = nw4r::math::SinRad(rad) * 0.5f + 0.5f;
            }

            EGG::Vector3f translate =
                mOutPosition * easeRate + mInPosition * (1.0f - easeRate);

            mpPane->SetTranslate(translate);
            mpPane->SetAlpha(mBaseAlpha * (1.0f - rate));

        } else {
            mNextState = cState_FinishOut;
            mpPane->SetTranslate(mOutPosition);
            mpPane->SetAlpha(0);
        }
        break;
    }

    case cState_FinishOut:
    case cState_FinishIn:
    default: {
        break;
    }
    }
}

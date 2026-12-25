#include <Pack/RPSports/RPBsbScene/RPBsbSpeed2D.h>
#include <Pack/RPSports/RPBsbScene/RPBsbLytCommon.h>

#include <Pack/RPSystem.h>

//! Message groups
enum {
    MSG_BALL_NAME = 0x567C,  //!< Names of the pitches
    MSG_SPEED_UNIT = 0x5686, //!< Unit of the speed
    MSG_FEET_UNIT = 0x5687,  //!< Unit of the distance
};

RPBsbSpeed2D::RPBsbSpeed2D()
    : mpLyt(NULL),
      mStep(0),
      mTimer(0),
      mAlpha(0.0f),
      mSpeed(0),
      mType(0),
      mIsFast(false) {}

RPBsbSpeed2D::~RPBsbSpeed2D() {}

/**
 * @brief Has nothing to create
 */
void RPBsbSpeed2D::OnConfigure() {}

/**
 * @brief Has nothing to load
 */
void RPBsbSpeed2D::OnLoadResource() {}

/**
 * @brief Goes back to the start and sets the units
 * @details It also sets the unit of the distance, which RPBsbFeet2D shows in
 * the same layout.
 */
void RPBsbSpeed2D::OnReset() {
    mStep = 0;
    mTimer = 0;
    mAlpha = 0.0f;
    mSpeed = 0;
    mType = 0;
    mIsFast = false;

    mpLyt->SetFeetUnit(MSG_FEET_UNIT, 0);
    mpLyt->SetSpeedUnit(MSG_SPEED_UNIT, 0);
}

/**
 * @brief Shows the speed and the name of a pitch
 * @details The shown speed is about 1.3 times the speed that the ball has at
 * the scale of the field (GetMeterScale, 0.125 m).
 *
 * @param speed Ball speed, in field units per frame
 * @param type RPBsbPitchParam::EType
 */
void RPBsbSpeed2D::Show(f32 speed, int type) {
    //! Makes the speed look higher
    static f32 SPEED_SCALE = 1.6f;
    static int SHOW_FRAMES = 120;

    // Kilometers per hour, as if a field unit was 0.1 m
    f32 kmh = 3.6f * (6.0f * speed);
    f32 value = 0.5f + kmh;
    value *= SPEED_SCALE;

    if (RPSysProjectLocal::GetInstance()->getRegion() ==
        RPSysProjectLocal::ERegion_NTSC_U) {
        // Kilometers per hour to miles per hour
        value = 0.62137f * value;
    }

    mType = type;
    mSpeed = static_cast<int>(value);
    mStep = 0;
    mTimer = SHOW_FRAMES;
    mAlpha = 0.0f;

    // Message for each RPBsbPitchParam::EType
    struct {
        u32 group;
        u32 idx;
    } names[] = {{MSG_BALL_NAME, 0},
                 {MSG_BALL_NAME, 3},
                 {MSG_BALL_NAME, 1},
                 {MSG_BALL_NAME, 2}};

    mpLyt->SetBallName(names[type].group, names[type].idx);
    Insert(0x4000, NULL);
}

/**
 * @brief Shows the layout, hides it after the time is over, then leaves the
 * list
 */
BOOL RPBsbSpeed2D::OnCalculate() {
    //! Change of mAlpha per frame
    static f32 ALPHA_STEP = 0.1f;

    switch (mStep) {
    case EStep_In: {
        mAlpha += ALPHA_STEP;

        if (mAlpha > 1.0f) {
            mpLyt->ShowSpeed(mSpeed, mIsFast);
            mStep++;
            mAlpha = 1.0f;
        }
        break;
    }

    case EStep_Show: {
        if (mTimer >= 0) {
            mTimer--;

            if (mTimer < 0) {
                mpLyt->HideSpeed();
                mStep++;
            }
        }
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
BOOL RPBsbSpeed2D::OnUserDraw() {
    return FALSE;
}

/**
 * @brief Takes the object out of the list
 */
void RPBsbSpeed2D::OnExit() {
    Remove();
}

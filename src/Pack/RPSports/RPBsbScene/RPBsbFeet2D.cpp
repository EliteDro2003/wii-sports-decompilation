#include <Pack/RPSports/RPBsbScene/RPBsbBall.h>
#include <Pack/RPSports/RPBsbScene/RPBsbFeet2D.h>
#include <Pack/RPSports/RPBsbScene/RPBsbLytCommon.h>

#include <Pack/RPSports/RPSportsCommon/RPSportsScore.h>

//! Change of mAlpha per frame
static f32 ALPHA_STEP = 0.1f;

RPBsbFeet2D::RPBsbFeet2D(f32 scale, RPBsbBall* pBall,
                         const nw4r::math::VEC3& rBasePos)
    : mpLyt(NULL),
      mStep(EStep_Measure),
      mAlpha(0.0f),
      mScale(scale),
      mFeet(0),
      mpBall(pBall) {
    mBasePos.x = rBasePos.x;
    mBasePos.y = rBasePos.y;
    mBasePos.z = rBasePos.z;
}

RPBsbFeet2D::~RPBsbFeet2D() {}

/**
 * @brief Has nothing to create
 */
void RPBsbFeet2D::OnConfigure() {}

/**
 * @brief Has nothing to load
 */
void RPBsbFeet2D::OnLoadResource() {}

/**
 * @brief Goes back to 0 and measures again
 */
void RPBsbFeet2D::OnReset() {
    mStep = EStep_Measure;
    mAlpha = 0.0f;
    mFeet = 0;
}

/**
 * @brief Starts to measure from 0 and shows the number
 */
void RPBsbFeet2D::Show() {
    OnReset();

    if (!IsRegistered()) {
        mpLyt->ShowFeet();
        Insert(0x4000, NULL);
    }
}

/**
 * @brief Stops measuring and shows a fixed distance
 *
 * @param feet Distance in the unit that is shown
 */
void RPBsbFeet2D::SetFeet(int feet) {
    mFeet = feet;
    mStep = EStep_Fixed;
}

/**
 * @brief Starts to hide the number
 * @details The object leaves the list when mAlpha has run down.
 */
void RPBsbFeet2D::Hide() {
    if (IsRegistered()) {
        if (mStep != EStep_Out) {
            mpLyt->HideFeet();
        }

        mStep = EStep_Out;
    }
}

/**
 * @brief Measures the distance and gives it to the layout
 */
BOOL RPBsbFeet2D::OnCalculate() {
    RPUtlVec3 pos = mpBall->mpPhysics->GetPos();

    switch (mStep) {
    case EStep_Measure: {
        // Only the distance along the ground counts
        pos.y = 0.0f;

        RPUtlVec3 diff;
        diff = pos - mBasePos;
        mFeet = mScale * nw4r::math::VEC3Len(&diff);
        int feet = RPSportsScore::ConvertDistance(mFeet);
        mAlpha += ALPHA_STEP;
        mFeet = feet;

        if (mAlpha > 1.0f) {
            mAlpha = 1.0f;
        }
        break;
    }

    case EStep_Fixed: {
        break;
    }

    case EStep_Out: {
        mAlpha -= ALPHA_STEP;

        if (mAlpha < 0.0f) {
            mAlpha = 0.0f;
            Remove();
        }
        break;
    }
    }

    mpLyt->SetFeet(mFeet);
    return FALSE;
}

/**
 * @brief Has nothing to draw, the layout does it
 */
BOOL RPBsbFeet2D::OnUserDraw() {
    return FALSE;
}

/**
 * @brief Takes the object out of the list
 */
void RPBsbFeet2D::OnExit() {
    Remove();
}

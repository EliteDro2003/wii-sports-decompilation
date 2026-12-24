#include <Pack/RPSports/RPBsbScene/RPBsbSpeed2D.h>
#include <Pack/RPSports/RPBsbScene/RPBsbLytCommon.h>

#include <Pack/RPSystem.h>

RPBsbSpeed2D::RPBsbSpeed2D()
    : mpLyt(NULL),
      mStep(0),
      mTimer(0),
      mAlpha(0.0f),
      mSpeed(0),
      mType(0),
      mIsFast(false) {}

RPBsbSpeed2D::~RPBsbSpeed2D() {}

void RPBsbSpeed2D::OnConfigure() {}

void RPBsbSpeed2D::OnLoadResource() {}

void RPBsbSpeed2D::OnReset() {
    mStep = 0;
    mTimer = 0;
    mAlpha = 0.0f;
    mSpeed = 0;
    mType = 0;
    mIsFast = false;

    mpLyt->SetFeetUnit(0x5687, 0);
    mpLyt->SetSpeedUnit(0x5686, 0);
}

void RPBsbSpeed2D::Show(f32 speed, int type) {
    static f32 SPEED_SCALE = 1.6f;
    static int SHOW_FRAMES = 120;

    // Meters per frame to kilometers per hour
    f32 kmh = 3.6f * (6.0f * speed);
    f32 value = 0.5f + kmh;
    value *= SPEED_SCALE;

    if (RPSysProjectLocal::GetInstance()->getRegion() ==
        RPSysProjectLocal::ERegion_NTSC_U) {
        // Kilometers to miles
        value = 0.62137f * value;
    }

    mType = type;
    mSpeed = static_cast<int>(value);
    mStep = 0;
    mTimer = SHOW_FRAMES;
    mAlpha = 0.0f;
    struct {
        u32 group;
        u32 idx;
    } names[] = {{0x567C, 0}, {0x567C, 3}, {0x567C, 1}, {0x567C, 2}};

    mpLyt->SetBallName(names[type].group, names[type].idx);
    Insert(0x4000, NULL);
}

BOOL RPBsbSpeed2D::OnCalculate() {
    static f32 ALPHA_STEP = 0.1f;

    switch (mStep) {
    case 0: {
        mAlpha += ALPHA_STEP;

        if (mAlpha > 1.0f) {
            mpLyt->ShowSpeed(mSpeed, mIsFast);
            mStep++;
            mAlpha = 1.0f;
        }
        break;
    }

    case 1: {
        if (mTimer >= 0) {
            mTimer--;

            if (mTimer < 0) {
                mpLyt->HideSpeed();
                mStep++;
            }
        }
        break;
    }

    case 2: {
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

BOOL RPBsbSpeed2D::OnUserDraw() {
    return FALSE;
}

void RPBsbSpeed2D::OnExit() {
    Remove();
}

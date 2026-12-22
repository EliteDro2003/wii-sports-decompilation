#include <Pack/RPSports/RPBsbScene/RPBsbSpeed2D.h>
#include <Pack/RPSports/RPBsbScene/RPBsbLytCommon.h>

#include <Pack/RPSystem.h>

static f32 SPEED_SCALE = 1.6f;
static int SHOW_FRAMES = 120;
static f32 ALPHA_STEP = 0.1f;

RPBsbSpeed2D::RPBsbSpeed2D()
    : mpLyt(NULL),
      mStep(0),
      mTimer(0),
      mAlpha(0.0f),
      mSpeed(0),
      mType(0),
      mIsFast(false) {}

RPBsbSpeed2D::~RPBsbSpeed2D() {}

void RPBsbSpeed2D::VF_0xC() {}

void RPBsbSpeed2D::VF_0x10() {}

void RPBsbSpeed2D::VF_0x14() {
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
    // NOTE: Does not match. The original loads SPEED_SCALE and SHOW_FRAMES
    // earlier. Locals for them, other statement orders and a combined
    // expression were tried (about 30 variants).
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
    mStep = 0;
    mSpeed = static_cast<int>(value);
    mTimer = SHOW_FRAMES;
    mAlpha = 0.0f;
    struct {
        u32 group;
        u32 idx;
    } names[] = {{0x567C, 0}, {0x567C, 3}, {0x567C, 1}, {0x567C, 2}};

    mpLyt->SetBallName(names[type].group, names[type].idx);
    Insert(0x4000, NULL);
}

BOOL RPBsbSpeed2D::VF_0x18() {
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

BOOL RPBsbSpeed2D::VF_0x1C() {
    return FALSE;
}

void RPBsbSpeed2D::VF_0x24() {
    Remove();
}

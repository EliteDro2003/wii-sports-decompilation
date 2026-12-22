#include <Pack/RPSports/RPBsbScene/RPBsbBall.h>
#include <Pack/RPSports/RPBsbScene/RPBsbFeet2D.h>
#include <Pack/RPSports/RPBsbScene/RPBsbLytCommon.h>

#include <Pack/RPSports/RPSportsCommon/RPSportsScore.h>

static f32 ALPHA_STEP = 0.1f;

RPBsbFeet2D::RPBsbFeet2D(f32 scale, RPBsbBall* pBall,
                         const nw4r::math::VEC3& rBasePos)
    : mpLyt(NULL),
      mStep(0),
      mAlpha(0.0f),
      mScale(scale),
      mFeet(0),
      mpBall(pBall) {
    mBasePos.x = rBasePos.x;
    mBasePos.y = rBasePos.y;
    mBasePos.z = rBasePos.z;
}

RPBsbFeet2D::~RPBsbFeet2D() {}

void RPBsbFeet2D::VF_0xC() {}

void RPBsbFeet2D::VF_0x10() {}

void RPBsbFeet2D::VF_0x14() {
    mStep = 0;
    mAlpha = 0.0f;
    mFeet = 0;
}

void RPBsbFeet2D::Show() {
    VF_0x14();

    if (!IsRegistered()) {
        mpLyt->ShowFeet();
        Insert(0x4000, NULL);
    }
}

void RPBsbFeet2D::SetFeet(int feet) {
    mFeet = feet;
    mStep = 1;
}

void RPBsbFeet2D::Hide() {
    if (IsRegistered()) {
        if (mStep != 2) {
            mpLyt->HideFeet();
        }

        mStep = 2;
    }
}

BOOL RPBsbFeet2D::VF_0x18() {
    RPUtlVec3 pos = mpBall->mpPhysics->GetPos();

    switch (mStep) {
    case 0: {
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

    case 1: {
        break;
    }

    case 2: {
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

BOOL RPBsbFeet2D::VF_0x1C() {
    return FALSE;
}

void RPBsbFeet2D::VF_0x24() {
    Remove();
}

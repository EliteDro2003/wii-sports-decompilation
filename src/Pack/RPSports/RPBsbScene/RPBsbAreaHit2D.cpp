#include <Pack/RPSports/RPBsbScene/RPBsbAreaHit2D.h>
#include <Pack/RPSports/RPBsbScene/RPBsbLytAreaHit.h>

static int BALL_NUM = 10;
static f32 ALPHA_STEP = 0.1f;

RPBsbAreaHit2D::RPBsbAreaHit2D()
    : mpLyt(NULL), mStep(0), mAlpha(0.0f), mBallNum(0) {}

RPBsbAreaHit2D::~RPBsbAreaHit2D() {}

void RPBsbAreaHit2D::VF_0xC() {}

void RPBsbAreaHit2D::VF_0x10() {}

void RPBsbAreaHit2D::VF_0x14() {
    mStep = 0;
    mBallNum = 0;
    mAlpha = 0.0f;
}

void RPBsbAreaHit2D::Show() {
    VF_0x14();

    if (!IsRegistered()) {
        mBallNum = BALL_NUM;
        Insert(0x4000, NULL);
    }
}

void RPBsbAreaHit2D::PlayOff(int idx) {
    mpLyt->PlayOff(idx);
}

void RPBsbAreaHit2D::PlayHit(int idx, int type) {
    mpLyt->PlayHit(idx, type);
}

void RPBsbAreaHit2D::Hide() {
    mStep = 2;
}

BOOL RPBsbAreaHit2D::VF_0x18() {
    switch (mStep) {
    case 0: {
        mpLyt->StartIn();

        mStep++;
        break;
    }

    case 2: {
        mpLyt->StartOut();

        mAlpha = 1.0f;
        mStep++;
        break;
    }

    case 3: {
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

BOOL RPBsbAreaHit2D::VF_0x1C() {
    return FALSE;
}

void RPBsbAreaHit2D::VF_0x24() {
    Remove();
}

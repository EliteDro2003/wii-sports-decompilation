#include <Pack/RPSports/RPBsbScene/RPBsbHomerun2D.h>
#include <Pack/RPSports/RPBsbScene/RPBsbLytHomerun.h>

static int BALL_NUM = 10;
static f32 ALPHA_STEP = 0.1f;

RPBsbHomerun2D::RPBsbHomerun2D()
    : mpLyt(NULL), mStep(0), mAlpha(0.0f), mBallNum(0) {}

RPBsbHomerun2D::~RPBsbHomerun2D() {}

void RPBsbHomerun2D::VF_0xC() {}

void RPBsbHomerun2D::VF_0x10() {}

void RPBsbHomerun2D::VF_0x14() {
    mStep = 0;
    mBallNum = 0;
    mAlpha = 0.0f;
}

void RPBsbHomerun2D::Show(int ballNum) {
    VF_0x14();

    if (!IsRegistered()) {
        mBallNum = ballNum;
        Insert(0x4000, NULL);
    }
}

void RPBsbHomerun2D::PlayOff(int idx) {
    if (mBallNum != BALL_NUM) {
        return;
    }

    mpLyt->PlayOff(idx);
}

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

void RPBsbHomerun2D::Hide() {
    mStep = 2;
}

BOOL RPBsbHomerun2D::VF_0x18() {
    switch (mStep) {
    case 0: {
        if (mBallNum == BALL_NUM) {
            mpLyt->StartIn();
        }

        mStep++;
        break;
    }

    case 2: {
        if (mBallNum == BALL_NUM) {
            mpLyt->StartOut();
        }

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

BOOL RPBsbHomerun2D::VF_0x1C() {
    return FALSE;
}

void RPBsbHomerun2D::VF_0x24() {
    Remove();
}

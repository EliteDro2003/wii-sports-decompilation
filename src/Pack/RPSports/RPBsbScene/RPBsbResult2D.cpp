#include <Pack/RPSports/RPBsbScene/RPBsbResult2D.h>

#include <Pack/RPGraphics/RPGrpRenderer.h>
#include <Pack/RPSports/RPBsbScene/RPBsbLytResult.h>
#include <Pack/RPUtility/RPUtlLayoutSimpleInOut.h>

static f32 START_DELAY = 50.0f;
static f32 TIMER_STEP = 1.0f;

RPBsbResult2D::RPBsbResult2D()
    : mpLyt(NULL),
      mpLytSimple(NULL),
      mStep(0),
      mTimer(0.0f),
      unk24(0),
      unk28(0),
      unk2C(0) {}

RPBsbResult2D::~RPBsbResult2D() {}

void RPBsbResult2D::VF_0xC() {}

void RPBsbResult2D::VF_0x10() {}

void RPBsbResult2D::VF_0x14() {
    mStep = 0;
    mTimer = 0.0f;
    unk24 = 0;
    unk28 = 0;
    unk2C = 0;
}

BOOL RPBsbResult2D::VF_0x18() {
    if (mpLyt != NULL) {
        switch (mStep) {
        case 0: {
            mTimer += TIMER_STEP;

            if (mTimer > START_DELAY) {
                mpLyt->Play();
                mStep++;
            }
            break;
        }

        case 2: {
            mpLyt->Stop();
            mStep++;
            break;
        }

        case 3: {
            if (mpLyt->IsFinished()) {
                Remove();
            }
            break;
        }
        }

        mpLyt->Calc();
    } else if (mpLytSimple != NULL) {
        switch (mStep) {
        case 0: {
            mTimer += TIMER_STEP;

            if (mTimer > START_DELAY) {
                mpLytSimple->StartIn(0);
                mStep++;
            }
            break;
        }

        case 2: {
            mpLytSimple->StartOut();
            mStep++;
            break;
        }

        case 3: {
            if (mpLytSimple->mIsOutDone) {
                Remove();
            }
            break;
        }
        }

        mpLytSimple->Calc();
    }

    return FALSE;
}

BOOL RPBsbResult2D::VF_0x1C() {
    if (GetConfig().unk14 == RPGrpRenderer::GetCurrentViewID() &&
        RPGrpRenderer::GetDrawPass() == 5) {
        if (mpLyt != NULL) {
            mpLyt->Draw();
        } else if (mpLytSimple != NULL) {
            mpLytSimple->Draw();
        }
    }

    return FALSE;
}

void RPBsbResult2D::VF_0x24() {
    Remove();
}

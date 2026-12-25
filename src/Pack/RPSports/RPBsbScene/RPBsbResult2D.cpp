#include <Pack/RPSports/RPBsbScene/RPBsbResult2D.h>

#include <Pack/RPGraphics/RPGrpRenderer.h>
#include <Pack/RPSports/RPBsbScene/RPBsbLytResult.h>
#include <Pack/RPUtility/RPUtlLayoutSimpleInOut.h>

//! Frames before the result appears
static f32 START_DELAY = 50.0f;
//! Change of mTimer per frame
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

/**
 * @brief Has nothing to create
 */
void RPBsbResult2D::OnConfigure() {}

/**
 * @brief Has nothing to load
 */
void RPBsbResult2D::OnLoadResource() {}

/**
 * @brief Goes back to the start
 */
void RPBsbResult2D::OnReset() {
    mStep = EStep_Delay;
    mTimer = 0.0f;
    unk24 = 0;
    unk28 = 0;
    unk2C = 0;
}

/**
 * @brief Goes through the steps and updates the layout
 * @details Both kinds of layout go through the same steps. No code leaves
 * EStep_Show, so the result would stay.
 */
BOOL RPBsbResult2D::OnCalculate() {
    if (mpLyt != NULL) {
        switch (mStep) {
        case EStep_Delay: {
            mTimer += TIMER_STEP;

            if (mTimer > START_DELAY) {
                mpLyt->Play();
                mStep++;
            }
            break;
        }

        case EStep_Stop: {
            mpLyt->Stop();
            mStep++;
            break;
        }

        case EStep_End: {
            if (mpLyt->IsFinished()) {
                Remove();
            }
            break;
        }
        }

        mpLyt->Calc();
    } else if (mpLytSimple != NULL) {
        switch (mStep) {
        case EStep_Delay: {
            mTimer += TIMER_STEP;

            if (mTimer > START_DELAY) {
                mpLytSimple->StartIn(0);
                mStep++;
            }
            break;
        }

        case EStep_Stop: {
            mpLytSimple->StartOut();
            mStep++;
            break;
        }

        case EStep_End: {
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

/**
 * @brief Draws the layout
 */
BOOL RPBsbResult2D::OnUserDraw() {
    if (GetConfig().layoutView == RPGrpRenderer::GetCurrentViewID() &&
        RPGrpRenderer::GetDrawPass() == RPGrpRenderer::RENDERPASS_DRAW2D) {
        if (mpLyt != NULL) {
            mpLyt->Draw();
        } else if (mpLytSimple != NULL) {
            mpLytSimple->Draw();
        }
    }

    return FALSE;
}

/**
 * @brief Takes the object out of the list
 */
void RPBsbResult2D::OnExit() {
    Remove();
}

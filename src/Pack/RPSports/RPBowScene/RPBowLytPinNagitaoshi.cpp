#include <Pack/RPSports/RPBowScene/RPBowLytPinNagitaoshi.h>
#include <Pack/RPSports/RPBowScene/RPBowSceneContext.h>

//! Two positions by TV mode, then by hand: x, y pairs. They have no effect
f32 gBowPinNagitaoshiPos[2][4] = {
    {230.0f, 165.0f, -230.0f, 165.0f},
    {320.0f, 164.0f, -320.0f, 164.0f},
};

static inline const PinStatus* GetPins(const SceneContext* pContext) {
    return &pContext->pinStatus;
}

RPBowLytPinNagitaoshi::~RPBowLytPinNagitaoshi() {}

/**
 * @brief Builds the layout and finds the parts of the stages and the pins
 */
void RPBowLytPinNagitaoshi::Init(RPSysLytResAccessor* pAcc, RPSysMessage*) {
    mpLayout = RPSysLayout::create(NULL, pAcc, "pin_01.brlyt");
    mpRootPane = mpLayout->findPane("RootPane");

    char buf[256];

    for (int i = 0; i < STAGE_NUM; i++) {
        StagePane* pCurrentStage = &mStages[i];
        pCurrentStage->line = NULL;
        pCurrentStage->lineBG = NULL;

        if (i != 0) {
            sprintf(buf, "N_lineBG%02d_00", i + 4);
            pCurrentStage->lineBG = mpLayout->findPane(buf);

            sprintf(buf, "N_line%02d_00", i + 4);
            pCurrentStage->line = mpLayout->findPane(buf);
        }

        sprintf(buf, "pin_01_stage_%02d.brlan", i);
        pCurrentStage->stageAnm = mpLayout->createAnmObj(NULL, pAcc, buf);
    }

    for (int i = 0; i < PIN_NUM; i++) {
        sprintf(buf, "P_pin_%02d", i);
        mpPins[i] = mpLayout->findPane(buf);
    }

    mAnimationState = EState_Closed;
}

/**
 * @brief Closes the layout without an animation
 */
void RPBowLytPinNagitaoshi::Reset() {
    mpLayout->reset();
    mpLayout->unbindAllAnmObj();
    mAnimationState = EState_Closed;
}

/**
 * @brief Opens and closes the layout as requested, and shows the rows of the
 * stage and the standing pins
 *
 * @param pArg Really a SceneContext
 */
void RPBowLytPinNagitaoshi::Calc(const RPSportsLayoutArg* pArg) {
    const SceneContext* pContext = reinterpret_cast<const SceneContext*>(pArg);

    if (mAnimationState == EState_Closed || mAnimationState == EState_Out) {
        if (mIsOpen) {
            mpLayout->startDynAnmIn(0);
            mAnimationState = EState_In;
            mpLayout->unbindAllAnmObj();

            mpLayout->bindAnmObj(mStages[pContext->stage].stageAnm);

            RPSysLytAnmObj* pTempAnm = mStages[pContext->stage].stageAnm;
            s16 startFrame = pTempAnm->getStartFrame();
            pTempAnm->setFrame((float)startFrame);
            pTempAnm->setFlags(0);
            pTempAnm->setEnabled(1);
        }
    }

    if (mAnimationState == EState_In || mAnimationState == EState_Wait) {
        if (!mIsOpen) {
            mpLayout->startDynAnmOut(0);
            mAnimationState = EState_Out;
        }
    }

    if (mAnimationState == EState_In) {
        if (mpLayout->isFinishedDynAnmIn()) {
            mAnimationState = EState_Wait;
        }
    }

    if (mAnimationState == EState_Out) {
        if (mpLayout->isFinishedDynAnmOut()) {
            mAnimationState = EState_Closed;
        }
    }

    // Show the rows that have come up to this stage
    for (int i = 0; i < STAGE_NUM; i++) {
        if (mStages[i].lineBG != NULL) {
            mStages[i].lineBG->SetVisible(i <= pContext->stage);
        }
        if (mStages[i].line != NULL) {
            mStages[i].line->SetVisible(i <= pContext->stage);
        }
    }

    for (int i = 0; i < PIN_NUM; i++) {
        if (GetPins(pContext)->isStanding(i)) {
            mpPins[i]->SetVisible(true);
        } else {
            mpPins[i]->SetVisible(false);
        }
    }

    // Get a position from the table. Nothing uses it.
    int tvIdx = (EGG::Screen::GetTVMode() != EGG::Screen::TV_MODE_STD);
    int hand = pContext->isRightHand;

    f32* pFloats = (f32*)gBowPinNagitaoshiPos[tvIdx];
    nw4r::math::VEC2 pos;
    pos.x = pFloats[hand * 2];
    pos.y = pFloats[hand * 2 + 1];

    mpLayout->calc();
}

void RPBowLytPinNagitaoshi::Draw() {
    mpLayout->draw();
}

bool RPBowLytPinNagitaoshi::IsClosed() {
    return mAnimationState == EState_Closed;
}

#include <Pack/RPSports/RPBowScene/RPBowLytCount.h>
#include <Pack/RPSports/RPBowScene/RPBowSceneContext.h>

//! Two positions by TV mode, then by hand: x, y pairs. They have no effect
f32 gBowCountPos[2][4] = {
    {230.0f, 165.0f, -230.0f, 165.0f},
    {320.0f, 164.0f, -320.0f, 164.0f},
};

RPBowLytCount::~RPBowLytCount() {}

/**
 * @brief Builds the layout and the animations of the balls
 */
void RPBowLytCount::Init(RPSysLytResAccessor* pAcc, RPSysMessage*) {
    mpLayout = RPSysLayout::create(NULL, pAcc, "bwgCount_00.brlyt");
    mpRootPane = mpLayout->findPane("RootPane");

    char buf[64];
    for (int i = 0; i < BALL_NUM; i++) {
        TrainingLifePane* pPane = &mBalls[i];
        pPane->sizeAnms[TrainingLifePane::ESize_Big] = mpLayout->createAnmObj(
            NULL, pAcc, "bwgCount_00_bigBall_00.brlan");
        pPane->sizeAnms[TrainingLifePane::ESize_Small] = mpLayout->createAnmObj(
            NULL, pAcc, "bwgCount_00_smallBall_00.brlan");

        sprintf(buf, "N_ball_%02d", i);
        pPane->pane = mpLayout->findPane(buf);

        for (int j = 0; j < TrainingLifePane::COLOR_NUM; j++) {
            sprintf(buf, "bwgCount_00_ballColor_%02d.brlan", j);
            pPane->colorAnms[j] = mpLayout->createAnmObj(NULL, pAcc, buf);
        }
    }

    mAnimationState = EState_Closed;
}

/**
 * @brief Closes the layout without an animation
 */
void RPBowLytCount::Reset() {
    mpLayout->reset();
    mpLayout->unbindAllAnmObj();
    mAnimationState = EState_Closed;

    mBalls[0].activeColor = -1;
    mBalls[0].activeSize = -1;
    mBalls[1].activeColor = -1;
    mBalls[1].activeSize = -1;
    mBalls[2].activeColor = -1;
    mBalls[2].activeSize = -1;
    mBalls[3].activeColor = -1;
    mBalls[3].activeSize = -1;
    mBalls[4].activeColor = -1;
    mBalls[4].activeSize = -1;
}

/**
 * @brief Opens and closes the layout as requested
 */
inline void RPBowLytCount::CalcState(const SceneContext* pContext) {
    // -1 starts at the last frame, so there is no animation
    int startFrame = -pContext->skipAnm;

    if (mAnimationState == EState_Closed || mAnimationState == EState_Out) {
        if (mIsOpen) {
            mpLayout->startDynAnmIn((short)startFrame);
            mAnimationState = EState_In;
            mpLayout->unbindAllAnmObj();

            // Make Calc start the animations of the balls again
            mBalls[0].activeColor = -1;
            mBalls[0].activeSize = -1;
            mBalls[1].activeColor = -1;
            mBalls[1].activeSize = -1;
            mBalls[2].activeColor = -1;
            mBalls[2].activeSize = -1;
            mBalls[3].activeColor = -1;
            mBalls[3].activeSize = -1;
            mBalls[4].activeColor = -1;
            mBalls[4].activeSize = -1;
        }
    }

    if (mAnimationState == EState_In || mAnimationState == EState_Wait) {
        if (!mIsOpen) {
            mpLayout->startDynAnmOut((short)startFrame);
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
}

/**
 * @brief Updates the size and the color of the balls
 *
 * @param pArg Really a SceneContext
 */
void RPBowLytCount::Calc(const RPSportsLayoutArg* pArg) {
    const SceneContext* pContext = reinterpret_cast<const SceneContext*>(pArg);

    CalcState(pContext);

    for (int i = 0; i < BALL_NUM; i++) {
        TrainingLifePane* pPane = &mBalls[i];
        s32 size = TrainingLifePane::ESize_Small;
        if (i == pContext->usedBallNum) {
            size = TrainingLifePane::ESize_Big;
        }

        if (pPane->activeSize != size) {
            if (pPane->activeSize >= 0) {
                RPSysLayout::unbindAnmObjToPane(
                    pPane->sizeAnms[pPane->activeSize], pPane->pane, true);
            }
            RPSysLayout::bindAnmObjToPane(pPane->sizeAnms[size], pPane->pane,
                                          true);
            RPSysLytAnmObj* pAnm = pPane->sizeAnms[size];
            pAnm->play();
            pPane->activeSize = size;
        }
    }

    for (int j = 0; j < BALL_NUM; j++) {
        TrainingLifePane* pPane = &mBalls[j];
        s32 color =
            (j < pContext->usedBallNum) ? 0 : (pContext->ballType % 4) + 1;

        if (pPane->activeColor != color) {
            if (pPane->activeColor >= 0) {
                RPSysLayout::unbindAnmObjToPane(
                    pPane->colorAnms[pPane->activeColor], pPane->pane, true);
            }
            RPSysLayout::bindAnmObjToPane(pPane->colorAnms[color], pPane->pane,
                                          true);
            RPSysLytAnmObj* pAnm = pPane->colorAnms[color];
            pAnm->play();
            pPane->activeColor = color;
        }
    }

    // Get a position from the table. Nothing uses it.
    const f32* pFloats = (const f32*)gBowCountPos[EGG::Screen::GetTVMode() !=
                                                  EGG::Screen::TV_MODE_STD];
    int hand = pContext->isRightHand;
    nw4r::math::VEC2 pos;
    pos.x = pFloats[hand * 2];
    pos.y = pFloats[hand * 2 + 1];
    mpLayout->calc();
}

void RPBowLytCount::Draw() {
    mpLayout->draw();
}

bool RPBowLytCount::IsClosed() {
    return mAnimationState == EState_Closed;
}

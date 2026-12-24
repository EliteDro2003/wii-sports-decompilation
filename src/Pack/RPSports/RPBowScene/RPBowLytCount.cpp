#include <Pack/RPSports/RPBowScene/RPBowLytCount.h>
#include <Pack/RPSports/RPBowScene/RPBowSceneContext.h>

// Layout positions by TV mode, then by type
f32 lbl_803CADA8[2][4] = {
    {230.0f, 165.0f, -230.0f, 165.0f},
    {320.0f, 164.0f, -320.0f, 164.0f},
};

/**
 * @brief Destructor
 */
RPBowLytCount::~RPBowLytCount() {}

/**
 * @brief Initializes the training lives layout
 *
 * @param pAcc Layout resource accessor
 */
void RPBowLytCount::Init(RPSysLytResAccessor* pAcc, RPSysMessage*) {
    mpLayout = RPSysLayout::create(NULL, pAcc, "bwgCount_00.brlyt");
    mpRootPane = mpLayout->findPane("RootPane");

    char buf[64];
    for (int i = 0; i < 5; i++) {
        TrainingLifePane* pPane = &mAnmPanes[i];
        pPane->ballObjs[0] = mpLayout->createAnmObj(NULL, pAcc, "bwgCount_00_bigBall_00.brlan");
        pPane->ballObjs[1] = mpLayout->createAnmObj(NULL, pAcc, "bwgCount_00_smallBall_00.brlan");

        sprintf(buf, "N_ball_%02d", i);
        pPane->pane = mpLayout->findPane(buf);

        for (int j = 0; j < 5; j++) {
            sprintf(buf, "bwgCount_00_ballColor_%02d.brlan", j);
            pPane->colors[j] = mpLayout->createAnmObj(NULL, pAcc, buf);
        }
    }

    mAnimationState = 0;
}

/**
 * @brief Resets the layout and animation objects
 */
void RPBowLytCount::Reset() {
    mpLayout->reset();
    mpLayout->unbindAllAnmObj();
    mAnimationState = 0;

    mAnmPanes[0].activeIdx2 = -1;
    mAnmPanes[0].activeIdx1 = -1;
    mAnmPanes[1].activeIdx2 = -1;
    mAnmPanes[1].activeIdx1 = -1;
    mAnmPanes[2].activeIdx2 = -1;
    mAnmPanes[2].activeIdx1 = -1;
    mAnmPanes[3].activeIdx2 = -1;
    mAnmPanes[3].activeIdx1 = -1;
    mAnmPanes[4].activeIdx2 = -1;
    mAnmPanes[4].activeIdx1 = -1;
}

inline void RPBowLytCount::CalcState(const SceneContext* pContext) {
    int playerIdx = -pContext->skipAnm;

    if (mAnimationState == 0 || mAnimationState == 3) {
        if (mIsOpen) {
            mpLayout->startDynAnmIn((short)playerIdx);
            mAnimationState = 1;
            mpLayout->unbindAllAnmObj();

            mAnmPanes[0].activeIdx2 = -1;
            mAnmPanes[0].activeIdx1 = -1;
            mAnmPanes[1].activeIdx2 = -1;
            mAnmPanes[1].activeIdx1 = -1;
            mAnmPanes[2].activeIdx2 = -1;
            mAnmPanes[2].activeIdx1 = -1;
            mAnmPanes[3].activeIdx2 = -1;
            mAnmPanes[3].activeIdx1 = -1;
            mAnmPanes[4].activeIdx2 = -1;
            mAnmPanes[4].activeIdx1 = -1;
        }
    }

    if (mAnimationState == 1 || mAnimationState == 2) {
        if (!mIsOpen) {
            mpLayout->startDynAnmOut((short)playerIdx);
            mAnimationState = 3;
        }
    }

    if (mAnimationState == 1) {
        if (mpLayout->isFinishedDynAnmIn()) {
            mAnimationState = 2;
        }
    }
    if (mAnimationState == 3) {
        if (mpLayout->isFinishedDynAnmOut()) {
            mAnimationState = 0;
        }
    }
}

/**
 * @brief Updates the training lives logic and pane states
 *
 * @param pArg Bowling scene context
 */
void RPBowLytCount::Calc(const RPSportsLayoutArg* pArg) {
    const SceneContext* pContext = reinterpret_cast<const SceneContext*>(pArg);

    CalcState(pContext);

    for (int i = 0; i < 5; i++) {
        TrainingLifePane* pPane = &mAnmPanes[i];
        s32 anmVal = 1;
        if (i == pContext->usedBallNum) {
            anmVal = 0;
        }

        if (pPane->activeIdx1 != anmVal) {
            if (pPane->activeIdx1 >= 0) {
                RPSysLayout::unbindAnmObjToPane(pPane->ballObjs[pPane->activeIdx1], pPane->pane, true);
            }
            RPSysLayout::bindAnmObjToPane(pPane->ballObjs[anmVal], pPane->pane, true);
            RPSysLytAnmObj* pAnm = pPane->ballObjs[anmVal];
            pAnm->play();
            pPane->activeIdx1 = anmVal;
        }
    }

    for (int j = 0; j < 5; j++) {
        TrainingLifePane* pPane = &mAnmPanes[j];
        s32 anmVal2 =
            (j < pContext->usedBallNum) ? 0 : (pContext->ballType % 4) + 1;

        if (pPane->activeIdx2 != anmVal2) {
            if (pPane->activeIdx2 >= 0) {
                RPSysLayout::unbindAnmObjToPane(pPane->colors[pPane->activeIdx2], pPane->pane, true);
            }
            RPSysLayout::bindAnmObjToPane(pPane->colors[anmVal2], pPane->pane, true);
            RPSysLytAnmObj* pAnm = pPane->colors[anmVal2];
            pAnm->play();
            pPane->activeIdx2 = anmVal2;
        }
    }

    // The original reads a scale for the TV mode and never uses it.
    const f32* p = (const f32*)lbl_803CADA8[EGG::Screen::GetTVMode() != EGG::Screen::TV_MODE_STD];
    int type = pContext->isRightHand;
    nw4r::math::VEC2 v;
    v.x = p[type * 2];
    v.y = p[type * 2 + 1];
    mpLayout->calc();
}

/**
 * @brief Draws the layout
 */
void RPBowLytCount::Draw() {
    mpLayout->draw();
}

/**
 * @brief Tests whether the layout animation has finished
 *
 * @return True if animation state is 0, false otherwise
 */
bool RPBowLytCount::IsClosed() {
    return mAnimationState == 0;
}

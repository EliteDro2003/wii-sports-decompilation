#include <Pack/RPSports/RPBowScene/RPBowLytCountNagitaoshi.h>
#include <Pack/RPSports/RPBowScene/RPBowSceneContext.h>

//! Message "{0} pin", and its plural
static const int MSG_PIN_NUM = 0x6720;

/**
 * @brief Builds the layout and the animations of the balls
 */
void RPBowLytCountNagitaoshi::Init(RPSysLytResAccessor* pAcc,
                                   RPSysMessage* pMsg) {
    mpMessage = pMsg;
    mpLayout = RPSysLayout::create(NULL, pAcc, "bwgCount_01.brlyt");
    mpRootPane = mpLayout->findPane("RootPane");

    char buf[64];
    for (int i = 0; i < BALL_NUM; i++) {
        PowerThrowsRoundPane* pPane = &mBalls[i];

        sprintf(buf, "N_ball_%02d", i);
        pPane->ballPane = mpLayout->findPane(buf);

        sprintf(buf, "P_check_%02d", i);
        pPane->checkPane = mpLayout->findPane(buf);

        for (int j = 0; j < PowerThrowsRoundPane::COLOR_NUM; j++) {
            sprintf(buf, "bwgCount_01_ballColor_%02d.brlan", j);
            pPane->colorAnms[j] = mpLayout->createAnmObj(NULL, pAcc, buf);
        }
    }

    mAnimationState = EState_Closed;
    mpTextBoxes[0][0] = mpLayout->findTextBox("T_text_00");
    mpTextBoxes[0][1] = mpLayout->findTextBox("T_text_01");
    mpTextBoxes[1][0] = mpLayout->findTextBox("T_textS_00");
    mpTextBoxes[1][1] = mpLayout->findTextBox("T_textS_01");
}

/**
 * @brief Closes the layout without an animation
 */
void RPBowLytCountNagitaoshi::Reset() {
    mpLayout->reset();
    mpLayout->unbindAllAnmObj();
    mAnimationState = EState_Closed;

    PowerThrowsRoundPane* pPane = mBalls;
    for (int i = 0; i < BALL_NUM; i++, pPane++) {
        pPane->activeColor = -1;
    }
}

/**
 * @brief Opens and closes the layout as requested
 */
inline void RPBowLytCountNagitaoshi::CalcState(const SceneContext* pContext) {
    // -1 starts at the last frame, so there is no animation
    int startFrame = -pContext->skipAnm;

    if (mAnimationState == EState_Closed || mAnimationState == EState_Out) {
        if (mIsOpen) {
            mpLayout->startDynAnmIn(startFrame);
            mAnimationState = EState_In;
            mpLayout->unbindAllAnmObj();

            // Make Calc start the animations of the balls again
            mBalls[0].activeColor = -1;
            mBalls[1].activeColor = -1;
            mBalls[2].activeColor = -1;
            mBalls[3].activeColor = -1;
            mBalls[4].activeColor = -1;
            mBalls[5].activeColor = -1;
            mBalls[6].activeColor = -1;
            mBalls[7].activeColor = -1;
            mBalls[8].activeColor = -1;
            mBalls[9].activeColor = -1;
        }
    }

    if (mAnimationState == EState_In || mAnimationState == EState_Wait) {
        if (!mIsOpen) {
            mpLayout->startDynAnmOut(startFrame);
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
 * @brief Writes the score into the boxes for its singular or plural form
 */
inline void RPBowLytCountNagitaoshi::CalcText(const SceneContext* pContext) {
    s32 score = pContext->score;
    u32 isPlural = !RPSysStringUtility::IsSingular(score);

    wchar_t buffer[32];
    RPSysStringUtility::GetStringHalfSizeNumber(score, buffer, 32, false);

    mpTextBoxes[isPlural][0]->setMessage(mpMessage, MSG_PIN_NUM, isPlural, 1,
                                         buffer);
    mpTextBoxes[isPlural][1]->setMessage(mpMessage, MSG_PIN_NUM, isPlural, 1,
                                         buffer);

    u32 other = 1 - isPlural;
    mpTextBoxes[isPlural][0]->SetVisible(true);
    mpTextBoxes[isPlural][1]->SetVisible(true);
    mpTextBoxes[other][0]->SetVisible(false);
    mpTextBoxes[other][1]->SetVisible(false);
}

/**
 * @brief Updates the balls, the marks of the strikes and the score
 *
 * @param pArg Really a SceneContext
 */
void RPBowLytCountNagitaoshi::Calc(const RPSportsLayoutArg* pArg) {
    const SceneContext* pContext = reinterpret_cast<const SceneContext*>(pArg);
    // MATCH: declared here. In the loop, or with the loop in an inline
    // function, it takes a saved register too early
    s32 color;

    CalcState(pContext);

    // Set the color of the balls
    for (int i = 0; i < BALL_NUM; i++) {
        PowerThrowsRoundPane* pPane = &mBalls[i];
        color = pContext->ballType % 4;
        if (pPane->activeColor != color) {
            if (pPane->activeColor >= 0) {
                RPSysLayout::unbindAnmObjToPane(
                    pPane->colorAnms[pPane->activeColor], pPane->ballPane,
                    true);
            }

            RPSysLayout::bindAnmObjToPane(pPane->colorAnms[color],
                                          pPane->ballPane, true);

            RPSysLytAnmObj* pAnm = pPane->colorAnms[color];
            pAnm->setFrame(pAnm->getStartFrame());
            pAnm->setFlags(0);
            pAnm->setEnabled(1);

            pPane->activeColor = color;
        }
    }

    // Hide the used balls, from the last to the first
    for (int j = 0; j < BALL_NUM; j++) {
        PowerThrowsRoundPane* pPaneRev = &mBalls[BALL_NUM - 1 - j];
        if (j < pContext->usedBallNum) {
            pPaneRev->ballPane->SetVisible(false);
        } else {
            pPaneRev->ballPane->SetVisible(true);
        }
    }

    // Mark the throws that were strikes
    for (int j = 0; j < BALL_NUM; j++) {
        PowerThrowsRoundPane* pPaneRev = &mBalls[BALL_NUM - 1 - j];
        if (j < pContext->usedBallNum && pContext->strikes[j] != 0) {
            pPaneRev->checkPane->SetVisible(true);
        } else {
            pPaneRev->checkPane->SetVisible(false);
        }
    }

    CalcText(pContext);

    mpLayout->calc();
}

void RPBowLytCountNagitaoshi::Draw() {
    mpLayout->draw();
}

bool RPBowLytCountNagitaoshi::IsClosed() {
    return mAnimationState == EState_Closed;
}

#include <Pack/RPSports/RPGolScene/RPGolLytExplain.h>

#include <Pack/RPSports/RPGolScene/RPGolLayoutArg.h>

/**
 * @brief Creates the layout, and the animations for both hands
 */
void RPGolLytExplain::Init(RPSysLytResAccessor* pAccessor,
                           RPSysMessage* /* pMessage */) {
    mpLayout = RPSysLayout::create(NULL, pAccessor, "glfExplanation_00.brlyt");

    for (int i = 0; i < ITEM_MAX; i++) {
        mItems[i].pAnms[EAnm_In] = mpLayout->createAnmObj(
            NULL, pAccessor, "glfExplanation_00_in_00.brlan");
        mItems[i].pAnms[EAnm_Out] = mpLayout->createAnmObj(
            NULL, pAccessor, "glfExplanation_00_out_00.brlan");
        mItems[i].pAnms[EAnm_ExpSwing] = mpLayout->createAnmObj(
            NULL, pAccessor, "glfExplanation_00_expSwing_00.brlan");
        mItems[i].pAnms[EAnm_ExpShot] = mpLayout->createAnmObj(
            NULL, pAccessor, "glfExplanation_00_expShot_00.brlan");
    }

    mItems[0].pRoot = mpLayout->findPane("N_exp_01");
    mItems[1].pRoot = mpLayout->findPane("N_exp_00");
    mItems[0].pPicture = mpLayout->findPane("P_exp_01");
    mItems[1].pPicture = mpLayout->findPane("P_exp_00");

    mpInAnm = mpLayout->createAnmObj(NULL, pAccessor,
                                     "glfExplanation_00_in_00.brlan");
    mpOutAnm = mpLayout->createAnmObj(NULL, pAccessor,
                                      "glfExplanation_00_out_00.brlan");
    mpRootPane = mpLayout->findPane("N_glfExp_00");

    mState = EState_Closed;
}

/**
 * @brief Hides the layout at once
 */
void RPGolLytExplain::Reset() {
    mpLayout->reset();
    mpLayout->unbindAllAnmObj();
    mState = EState_Closed;

    for (int i = 0; i < ITEM_MAX; i++) {
        mItems[i].anm = -1;
    }
}

/**
 * @brief Opens, closes and updates the pictures
 *
 * @param pBaseArg The RPGolLayoutArg of the layout manager
 */
void RPGolLytExplain::Calc(const RPSportsLayoutArg* pBaseArg) {
    const RPGolLayoutArg* pArg = static_cast<const RPGolLayoutArg*>(pBaseArg);

    // Open
    if (mState == EState_Closed || mState == EState_Out) {
        if (mIsOpen) {
            mpLayout->unbindAllAnmObj();

            for (int i = 0; i < ITEM_MAX; i++) {
                RPSysLayout::bindAnmObjToPane(mItems[i].pAnms[EAnm_In],
                                              mItems[i].pRoot);
                mItems[i].pAnms[EAnm_In]->play();
            }

            mState = EState_In;

            for (int i = 0; i < ITEM_MAX; i++) {
                mItems[i].anm = -1;
            }
        }
    }

    // Close
    if (mState == EState_In || mState == EState_Wait) {
        if (!mIsOpen) {
            for (int i = 0; i < ITEM_MAX; i++) {
                Item* pItem = &mItems[i];

                // Binding also reaches the child panes. So the out animation is
                // taken off the picture, which keeps its own animation
                if (pItem->anm != -1) {
                    RPSysLayout::unbindAnmObjToPane(
                        pItem->pAnms[EAnm_ExpSwing + pItem->anm],
                        pItem->pPicture);
                    RPSysLayout::bindAnmObjToPane(mItems[i].pAnms[EAnm_Out],
                                                  mItems[i].pRoot);
                    RPSysLayout::unbindAnmObjToPane(mItems[i].pAnms[EAnm_Out],
                                                    pItem->pPicture);
                    RPSysLayout::bindAnmObjToPane(
                        pItem->pAnms[EAnm_ExpSwing + pItem->anm],
                        pItem->pPicture);
                } else {
                    RPSysLayout::bindAnmObjToPane(mItems[i].pAnms[EAnm_Out],
                                                  mItems[i].pRoot);
                }

                mItems[i].pAnms[EAnm_Out]->play();
            }

            mState = EState_Out;
        }
    }

    // Wait for the end of the in or out animation
    if (mState == EState_In) {
        if (mItems[0].pAnms[EAnm_In]->isFinished()) {
            mState = EState_Wait;
        }
    }

    if (mState == EState_Out) {
        if (mItems[0].pAnms[EAnm_Out]->isFinished()) {
            mState = EState_Closed;
        }
    }

    for (int i = 0; i < ITEM_MAX; i++) {
        Item* pItem = &mItems[i];

        // Change the animation of the picture
        if (pItem->anm != pArg->mExplainAnm) {
            for (int j = EAnm_ExpSwing; j < EAnm_Max; j++) {
                RPSysLayout::unbindAnmObjToPane(pItem->pAnms[j],
                                                pItem->pPicture);
            }

            int anm = EAnm_ExpSwing + pArg->mExplainAnm;
            RPSysLayout::bindAnmObjToPane(pItem->pAnms[anm], pItem->pPicture);
            pItem->pAnms[anm]->play();
            pItem->anm = pArg->mExplainAnm;
        }

        // Show the picture for the hand of the player
        if (i == pArg->mSide) {
            pItem->pRoot->SetVisible(true);
        } else {
            pItem->pRoot->SetVisible(false);
        }
    }

    mpLayout->calc();
}

void RPGolLytExplain::Draw() {
    mpLayout->draw();
}

bool RPGolLytExplain::IsClosed() {
    return mState == EState_Closed;
}

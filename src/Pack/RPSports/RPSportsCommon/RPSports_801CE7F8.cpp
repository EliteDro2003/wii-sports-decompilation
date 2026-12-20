#include <Pack/RPKernel.h>
#include <RPSports/RPSportsCommon/RPSportsChallengeLyt.h>

/**
 * @brief Builds the layout
 *
 * @param pAccessor Layout resource accessor
 * @param pMessage Message resource
 */
void RPSportsChallengeLyt::Init(RPSysLytResAccessor* pAccessor,
                                RPSysMessage* pMessage) {
    mpLayout = RPSysLayout::create(NULL, pAccessor, "challenge_00.brlyt");
    mpInAnm = mpLayout->createAnmObj(NULL, pAccessor,
                                     "challenge_00_in_00.brlan");
    mpOutAnm = mpLayout->createAnmObj(NULL, pAccessor,
                                      "challenge_00_out_00.brlan");

    mpTextBox0 = mpLayout->findTextBox("T_challenge_00");
    mpTextBox1 = mpLayout->findTextBox("T_challenge_01");

    mpTextBox0->setMessage(pMessage, 0x6608, 0, 0);
    mpTextBox1->setMessage(pMessage, 0x6608, 0, 0);
}

/**
 * @brief Hides the layout
 */
void RPSportsChallengeLyt::Reset() {
    mpLayout->reset();
    mpLayout->unbindAllAnmObj();
    mState = EState_Closed;
}

/**
 * @brief Plays the in and out animations as requested
 */
void RPSportsChallengeLyt::Calc(const RPSportsLayoutArg* /* pArg */) {
    if (mState == EState_Closed || mState == EState_Out) {
        if (mIsOpen) {
            mpLayout->unbindAllAnmObj();
            mpLayout->bindAnmObj(mpInAnm);

            RPSysLytAnmObj* pAnm = mpInAnm;
            pAnm->setFrame(pAnm->getStartFrame());
            pAnm->setFlags(0);
            pAnm->setEnabled(1);

            mState = EState_In;
        }
    }

    if (mState == EState_In || mState == EState_Wait) {
        if (!mIsOpen) {
            mpLayout->unbindAllAnmObj();
            mpLayout->bindAnmObj(mpOutAnm);

            RPSysLytAnmObj* pAnm = mpOutAnm;
            pAnm->setFrame(pAnm->getStartFrame());
            pAnm->setFlags(0);
            pAnm->setEnabled(1);

            mState = EState_Out;
        }
    }

    if (mState == EState_In) {
        if (mpInAnm->isFinished()) {
            mState = EState_Wait;
        }
    }

    if (mState == EState_Out) {
        if (mpOutAnm->isFinished()) {
            mState = EState_Closed;
        }
    }

    mpLayout->calc();
}

/**
 * @brief Draws the layout
 */
void RPSportsChallengeLyt::Draw() {
    mpLayout->draw();
}

/**
 * @brief Tests whether the layout is closed
 */
bool RPSportsChallengeLyt::IsClosed() {
    return mState == EState_Closed;
}

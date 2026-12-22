#include <Pack/RPAudio.h>
#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLayoutCursorBase.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytButton.h>

#include <egg/math.h>
#include <nw4r/lyt.h>

// MWCC emits this file's functions in reverse source order, so the
// definitions run from the highest address down.

/**
 * @brief Constructor
 *
 * @param rArg Construction arguments
 */
RPSportsLytButton::RPSportsLytButton(const Arg& rArg) {
    mID = rArg.id;
    mpLayout = rArg.pLayout;

    mpPane = mpLayout->findPane(rArg.pPaneName);
    mpBounding =
        RPSysLayout::castToBounding(mpLayout->findPane(rArg.pBoundingName));

    mpAnms[EState_On] =
        mpLayout->createAnmObj(NULL, rArg.pAccessor, rArg.pOnAnmName);

    if (rArg.pOffAnmName == NULL) {
        mIsOffReverse = true;
        mpAnms[EState_Off] =
            mpLayout->createAnmObj(NULL, rArg.pAccessor, rArg.pOnAnmName);
    } else {
        mIsOffReverse = false;
        mpAnms[EState_Off] =
            mpLayout->createAnmObj(NULL, rArg.pAccessor, rArg.pOffAnmName);
    }

    mpAnms[EState_Decide] =
        mpLayout->createAnmObj(NULL, rArg.pAccessor, rArg.pDecideAnmName);

    int i = EDirection_Max - 1;
    do {
        mpNeighbors[i] = NULL;
    } while (--i >= 0);

    mpNext = NULL;
    mpPrev = NULL;
    mpCursor = NULL;
}

/**
 * @brief Returns the button to its unselected state
 */
void RPSportsLytButton::Reset() {
    int i = EState_Max - 1;
    do {
        mpAnms[i]->setFrame(0.0f);
    } while (--i >= 0);

    mState = EState_Off;
    SetState(EState_Off);
    mIsPointed = false;
}

/**
 * @brief Updates the button's state and binds its animation
 *
 * @param selected Whether the button is selected with the D-pad
 * @param forceBind Whether to bind by name prefix
 * @return Whether the decide animation has finished
 */
bool RPSportsLytButton::Calc(int selected, int forceBind) {
    bool finished = false;
    bool trigger;

    for (int i = EState_Max - 1; i >= 0; i--) {
        RPSysLayout::unbindAnmObjToPane(mpAnms[i], mpPane);
    }

    if (mpCursor->IsEnable() && mpCursor->IsAcceptInput()) {
        trigger = RPSysCoreController::getActiveController()->downTrigger(
            EGG::cCORE_BUTTON_A);
        selected |= mIsPointed;
    } else {
        trigger = false;
        selected = false;
    }

    switch (mState) {
    case EState_Off: {
        if (selected) {
            SetState(EState_On);
        }
        break;
    }

    case EState_On: {
        if (selected) {
            if (trigger) {
                RP_GET_INSTANCE(RPSndAudioMgr)
                    ->startSystemSeWithRemote("SE_TR_Common_Sports_Decide_TVSP",
                                              0xF);
                RP_GET_INSTANCE(RPSndAudioMgr)
                    ->startSystemSeWithRemote("SE_TR_Common_Sports_Decide", 1);
                RP_GET_INSTANCE(RPSndAudioMgr)->setAutoFadeOnRetry();

                mpCursor->SetAcceptInput(false);
                SetState(EState_Decide);
            }
        } else if (mpCursor->IsEnable() && mpCursor->IsAcceptInput()) {
            SetState(EState_Off);
        }
        break;
    }

    case EState_Decide: {
        if (mpAnms[EState_Decide]->isFinished()) {
            finished = true;
        }
        break;
    }
    }

    if (forceBind) {
        RPSysLayout::forceBindAnmObjToPane(mpAnms[mState], mpPane);
    } else {
        RPSysLayout::bindAnmObjToPane(mpAnms[mState], mpPane);
    }

    return finished;
}

/**
 * @brief Changes the state and starts its animation
 *
 * @param state New state
 */
void RPSportsLytButton::SetState(int state) {
    switch (state) {
    case EState_Off: {
        if (mIsOffReverse) {
            mpAnms[EState_Off]->play(mpAnms[mState]->getFrame());
            mpAnms[EState_Off]->setPlayMode(RPSysFrameCtrl::cPlayMode_Rewind);
            mpAnms[EState_Off]->setRate(-1.0f);
        } else {
            mpAnms[EState_Off]->play();
        }
        break;
    }

    case EState_On: {
        if (mIsOffReverse) {
            mpAnms[EState_On]->play(mpAnms[mState]->getFrame());
            mpAnms[EState_On]->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);
            mpAnms[EState_On]->setRate(1.0f);
        } else {
            mpAnms[EState_On]->play();
        }
        break;
    }

    case EState_Decide: {
        mpAnms[EState_Decide]->play();
        break;
    }
    }

    mState = state;
}

/**
 * @brief Tests whether the pointer is over the button
 *
 * @param rPos Pointer position
 * @param valid Whether the pointer position is valid
 */
int RPSportsLytButton::CheckPointer(EGG::Vector2f& rPos, int valid) {
    if (valid) {
        EGG::Vector2f pos;
        pos.x = rPos.x;
        pos.y = rPos.y;
        int pointed = mpLayout->isInsideBounding(mpBounding, pos);

        if (pointed && !mIsPointed) {
            RP_GET_INSTANCE(RPSndAudioMgr)
                ->startSystemSe("SE_TR_Common_Sports_Cursol");
            RPSysCoreController::getActiveController()->rumble(
                RPSysCoreController::cRumblePattern_Cursor);
        }

        mIsPointed = pointed;
    } else {
        mIsPointed = false;
    }

    return mIsPointed;
}

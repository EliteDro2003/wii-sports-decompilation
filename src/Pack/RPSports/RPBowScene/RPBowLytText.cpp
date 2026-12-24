#include <Pack/RPSports/RPBowScene/RPBowLytText.h>
#include <Pack/RPSports/RPBowScene/RPBowSceneContext.h>
#include <Pack/RPSystem/RPSysResourceManager.h>
#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPAudio/archive/rp_Bow_sound.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytAButton.h>

/**
 * @brief Builds the layout and finds its parts
 *
 * @param pAcc Layout resource accessor
 * @param pMsg Messages of the Bowling scene
 */
void RPBowGuidanceLayout::Init(RPSysLytResAccessor* pAcc, RPSysMessage* pMsg) {
    mpMessage = pMsg;

    mpLayout = RPSysLayout::create(NULL, pAcc, "bwgText_00.brlyt");

    mpInAnm = mpLayout->createAnmObj(NULL, pAcc, "bwgText_00_in_00.brlan");
    mpOutAnm = mpLayout->createAnmObj(NULL, pAcc, "bwgText_00_out_00.brlan");

    mpReadyPane = mpLayout->findPane("P_tutorial_01");
    mpTextBox = mpLayout->findTextBox("T_exp_00");

    mAnimationState = EState_Closed;
}

/**
 * @brief Closes the layout without an animation
 */
void RPBowGuidanceLayout::Reset() {
    mpLayout->reset();
    mpLayout->unbindAllAnmObj();
    mAnimationState = EState_Closed;
    mWasSwingReady = true;
}

/**
 * @brief Opens and closes the layout as requested, and shows the picture while
 * the swing is ready. A sound plays when the picture appears.
 *
 * @param pArg Really a SceneContext
 */
void RPBowGuidanceLayout::Calc(const RPSportsLayoutArg* pArg) {
    const SceneContext* pContext = reinterpret_cast<const SceneContext*>(pArg);

    if (mAnimationState == EState_Closed || mAnimationState == EState_Out) {
        if (mIsOpen) {
            mpLayout->unbindAllAnmObj();
            mpLayout->bindAnmObj(mpInAnm);

            mpInAnm->play();

            mAnimationState = EState_In;
        }
    }

    if (mAnimationState == EState_In || mAnimationState == EState_Wait) {
        if (!mIsOpen) {
            mpLayout->unbindAllAnmObj();
            mpLayout->bindAnmObj(mpOutAnm);

            mpOutAnm->play();

            mAnimationState = EState_Out;
        }
    }

    if (mAnimationState == EState_In && mpInAnm->isFinished()) {
        mAnimationState = EState_Wait;
        // No sound if the swing is ready already
        mWasSwingReady = true;
    }

    if (mAnimationState == EState_Out && mpOutAnm->isFinished()) {
        mAnimationState = EState_Closed;
    }

    mpTextBox->setMessage(mpMessage, 0x6590, 0, 0);
    mpReadyPane->SetVisible(pContext->isSwingReady);
    mpLayout->calc();

    if (mAnimationState == EState_Wait) {
        if (!mWasSwingReady && pContext->isSwingReady) {
            RPSndAudioMgr::GetInstance()->startSystemSe(
                SE_TR_COMMON_Push_AB_TVSP);
        }
        mWasSwingReady = pContext->isSwingReady;
    }
}

void RPBowGuidanceLayout::Draw() {
    mpLayout->draw();
}

/**
 * @brief Tests whether the layout is closed
 */
bool RPBowGuidanceLayout::IsClosed() {
    return mAnimationState == EState_Closed;
}

/**
 * @brief Builds the layout and finds its parts
 *
 * @param pAcc Layout resource accessor
 * @param pMsg Messages of the Bowling scene
 */
void RPBowEventTextLayout::Init(RPSysLytResAccessor* pAcc, RPSysMessage* pMsg) {
    mpMessage = pMsg;

    mpLayout = RPSysLayout::create(NULL, pAcc, "bwgText_01.brlyt");

    mpTextBoxes[EText_Big][0] = mpLayout->findTextBox("T_text_00");
    mpTextBoxes[EText_Big][1] = mpLayout->findTextBox("T_text_01");
    mpTextBoxes[EText_Small][0] = mpLayout->findTextBox("T_textS_00");
    mpTextBoxes[EText_Small][1] = mpLayout->findTextBox("T_textS_01");

    mpBigInAnm = mpLayout->createAnmObj(NULL, pAcc, "bwgText_01_in_00.brlan");
    mpSmallInAnm = mpLayout->createAnmObj(NULL, pAcc, "bwgText_01_in_00.brlan");

    mpBigPane = mpLayout->findPane("N_text_00");
    mpSmallPane = mpLayout->findPane("N_textS_00");

    mpDoubleText = mpLayout->findTextBox("T_double_00");
    mpDoubleShadow = mpLayout->findTextBox("T_double_01");

    mpDoubleInAnm =
        mpLayout->createAnmObj(NULL, pAcc, "bwgText_01_in_00.brlan");

    mpDoublePane = mpLayout->findPane("N_double_00");
}

/**
 * @brief Closes the layout without an animation
 */
void RPBowEventTextLayout::Reset() {
    mpLayout->reset();
    mAnimationState = EState_Closed;
    mpLayout->unbindAllAnmObj();
    mFrameCount = 0;
}

/**
 * @brief Opens and closes the text as requested, and sets the number of pins
 *
 * @param pArg Really a SceneContext
 */
void RPBowEventTextLayout::Calc(const RPSportsLayoutArg* pArg) {
    const SceneContext* pContext = reinterpret_cast<const SceneContext*>(pArg);

    if (mAnimationState == EState_Closed || mAnimationState == EState_Out) {
        if (mIsOpen) {
            mpLayout->unbindAllAnmObj();
            mpLayout->bindAnmObjToPane(mpBigInAnm, mpBigPane, true);
            mpLayout->bindAnmObjToPane(mpSmallInAnm, mpSmallPane, true);

            mpBigInAnm->play();
            mpSmallInAnm->play();

            if (pContext->isDoubleScore) {
                mpLayout->bindAnmObjToPane(mpDoubleInAnm, mpDoublePane, true);
                mpDoubleInAnm->play();
                mpDoublePane->SetVisible(true);
            } else {
                mpDoublePane->SetVisible(false);
            }

            mAnimationState = EState_In;
            mFrameCount = 0;
        }
    }

    if (mAnimationState == EState_In || mAnimationState == EState_Wait) {
        if (!mIsOpen) {
            mAnimationState = EState_Closed;
        }
    }

    if (mAnimationState == EState_In) {
        if (mpBigInAnm->isFinished() && mpSmallInAnm->isFinished()) {
            mAnimationState = EState_Wait;
        }
    }

    s32 downNum = pContext->downNum;
    int active;

    if (downNum == -1) {
        active = EText_Small;
        // "Missed"
        mpTextBoxes[EText_Small][0]->setMessage(mpMessage, 0x659C, 0, 0);
        mpTextBoxes[EText_Small][1]->setMessage(mpMessage, 0x659C, 0, 0);
    } else {
        active = EText_Small;
        u32 isPlural = !RPSysStringUtility::IsSingular(downNum);

        wchar_t buffer[32];
        RPSysStringUtility::GetStringHalfSizeNumber(downNum, buffer, 32, false);

        // "1 pin" or "2 pins". The two messages before them are not used here.
        mpTextBoxes[EText_Small][0]->setMessage(mpMessage, 0x659A,
                                                isPlural + 2, 1, buffer);
        mpTextBoxes[EText_Small][1]->setMessage(mpMessage, 0x659A,
                                                isPlural + 2, 1, buffer);
    }

    mpTextBoxes[active][0]->SetVisible(true);
    mpTextBoxes[active][1]->SetVisible(true);
    mpTextBoxes[1 - active][0]->SetVisible(false);
    mpTextBoxes[1 - active][1]->SetVisible(false);

    mFrameCount++;
    mpLayout->calc();
}

void RPBowEventTextLayout::Draw() {
    mpLayout->draw();
}

/**
 * @brief Tests whether the layout is closed
 */
bool RPBowEventTextLayout::IsClosed() {
    return mAnimationState == EState_Closed;
}

/**
 * @brief Builds the layout and finds its parts
 *
 * @param pAcc Layout resource accessor
 * @param pMsg Messages of the Bowling scene
 */
void RPBowTrainingStageLayout::Init(RPSysLytResAccessor* pAcc,
                                    RPSysMessage* pMsg) {
    mpMessage = pMsg;

    mpLayout = RPSysLayout::create(NULL, pAcc, "bwgText_02.brlyt");
    mAnimationState = EState_Closed;

    mpStageText = mpLayout->findTextBox("T_stage_00");
    mpStageShadow = mpLayout->findTextBox("T_stage_01");
}

/**
 * @brief Closes the layout without an animation
 */
void RPBowTrainingStageLayout::Reset() {
    mpLayout->reset();
    mpLayout->unbindAllAnmObj();
    mAnimationState = EState_Closed;
}

/**
 * @brief Opens and closes the layout as requested, and sets the stage
 *
 * @param pArg Really a SceneContext
 */
void RPBowTrainingStageLayout::Calc(const RPSportsLayoutArg* pArg) {
    const SceneContext* pContext = reinterpret_cast<const SceneContext*>(pArg);

    if (mAnimationState == EState_Closed || mAnimationState == EState_Out) {
        if (mIsOpen) {
            mpLayout->startDynAnmIn(0);
            mAnimationState = EState_In;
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

    wchar_t buffer[32];
    RPSysStringUtility::GetStringHalfSizeNumber(pContext->stage + 1, buffer, 32,
                                                false);

    mpStageText->setMessage(mpMessage, 0x65F4, 0, 1, buffer);
    mpStageShadow->setMessage(mpMessage, 0x65F4, 0, 1, buffer);

    mpLayout->calc();
}

void RPBowTrainingStageLayout::Draw() {
    mpLayout->draw();
}

/**
 * @brief Tests whether the layout is closed
 */
bool RPBowTrainingStageLayout::IsClosed() {
    return mAnimationState == EState_Closed;
}

/**
 * @brief Builds the layout and finds its parts
 *
 * @param pAcc Layout resource accessor
 * @param pMsg Messages of the Bowling scene
 */
void RPBowPowerThrowsStageLayout::Init(RPSysLytResAccessor* pAcc,
                                       RPSysMessage* pMsg) {
    mpMessage = pMsg;

    mpLayout = RPSysLayout::create(NULL, pAcc, "bwgText_03.brlyt");
    mAnimationState = EState_Closed;

    mpStageText = mpLayout->findTextBox("T_stage_00");
    mpStageShadow = mpLayout->findTextBox("T_stage_01");
    mpPinText = mpLayout->findTextBox("T_pin_00");
    mpPinShadow = mpLayout->findTextBox("T_pin_01");
}

/**
 * @brief Closes the layout without an animation
 */
void RPBowPowerThrowsStageLayout::Reset() {
    mpLayout->reset();
    mpLayout->unbindAllAnmObj();
    mAnimationState = EState_Closed;
}

/**
 * @brief Opens and closes the layout as requested, and sets the stage and its
 * number of pins
 *
 * @param pArg Really a SceneContext
 */
void RPBowPowerThrowsStageLayout::Calc(const RPSportsLayoutArg* pArg) {
    const SceneContext* pContext = reinterpret_cast<const SceneContext*>(pArg);

    if (mAnimationState == EState_Closed || mAnimationState == EState_Out) {
        if (mIsOpen) {
            mpLayout->startDynAnmIn(0);
            mAnimationState = EState_In;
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

    wchar_t buffer1[32];
    RPSysStringUtility::GetStringHalfSizeNumber(pContext->stage + 1, buffer1,
                                                32, false);
    mpStageText->setMessage(mpMessage, 0x65F6, 0, 1, buffer1);
    mpStageShadow->setMessage(mpMessage, 0x65F6, 0, 1, buffer1);

    // The first stage has rows of 1 to 4 pins, and each stage has one row more
    s32 sum = 0;
    for (s32 i = 0; i <= pContext->stage + 4; i++) {
        sum += i;
    }

    wchar_t buffer2[32];
    RPSysStringUtility::GetStringHalfSizeNumber(sum, buffer2, 32, false);
    mpPinText->setMessage(mpMessage, 0x65F5, 0, 1, buffer2);
    mpPinShadow->setMessage(mpMessage, 0x65F5, 0, 1, buffer2);

    mpLayout->calc();
}

void RPBowPowerThrowsStageLayout::Draw() {
    mpLayout->draw();
}

/**
 * @brief Tests whether the layout is closed
 */
bool RPBowPowerThrowsStageLayout::IsClosed() {
    return mAnimationState == EState_Closed;
}

/**
 * @brief Builds the layout and finds its parts
 *
 * @param pAcc Layout resource accessor
 * @param pMsg Messages of the Bowling scene
 */
void RPBowGameOverLayout::Init(RPSysLytResAccessor* pAcc, RPSysMessage* pMsg) {
    mpLayout = RPSysLayout::create(NULL, pAcc, "bwgText_04.brlyt");
    mpInOutAnm =
        mpLayout->createAnmObj(NULL, pAcc, "bwgText_04_inOut_00.brlan");

    RPSysLytTextBox* pTb1 = mpLayout->findTextBox("T_game_00");
    RPSysLytTextBox* pTb2 = mpLayout->findTextBox("T_game_01");

    pTb1->setMessage(pMsg, 0x65C2, 0, 0);
    pTb2->setMessage(pMsg, 0x65C2, 0, 0);

    mAnimationState = EState_Closed;
}

/**
 * @brief Closes the layout without an animation
 */
void RPBowGameOverLayout::Reset() {
    mpLayout->reset();
    mpLayout->unbindAllAnmObj();
    mAnimationState = EState_Closed;
}

/**
 * @brief Starts the animation when requested, and closes the layout after it
 */
void RPBowGameOverLayout::Calc(const RPSportsLayoutArg*) {
    if (mAnimationState == EState_Closed) {
        if (mIsOpen) {
            mpLayout->unbindAllAnmObj();
            mpLayout->bindAnmObj(mpInOutAnm);

            mpInOutAnm->play();

            mAnimationState = EState_Open;
        }
    }

    if (mAnimationState == EState_Open) {
        if (mpInOutAnm->isFinished()) {
            mpLayout->unbindAllAnmObj();
            mAnimationState = EState_Closed;
        }
    }

    mpLayout->calc();
}

void RPBowGameOverLayout::Draw() {
    mpLayout->draw();
}

/**
 * @brief Tests whether the layout is closed
 */
bool RPBowGameOverLayout::IsClosed() {
    return mAnimationState == EState_Closed;
}

/**
 * @brief Builds the layout and finds its parts
 *
 * @param pAccessor Layout resource accessor
 * @param pMsg Messages of the Bowling scene
 */
void RPBowStrikeLayout::Init(RPSysLytResAccessor* pAccessor,
                             RPSysMessage* pMsg) {
    mpMessage = pMsg;

    mpLayout = RPSysLayout::create(NULL, pAccessor, "bwgStrike_00.brlyt");

    mpInOutAnm =
        mpLayout->createAnmObj(NULL, pAccessor, "bwgStrike_00_inOut_00.brlan");

    mpStrikeText = mpLayout->findTextBox("T_strike_00");
    mpStrikeShadow = mpLayout->findTextBox("T_strike_01");

    mAnimationState = EState_Closed;
}

/**
 * @brief Closes the layout without an animation
 */
void RPBowStrikeLayout::Reset() {
    mpLayout->reset();
    mpLayout->unbindAllAnmObj();
    mAnimationState = EState_Closed;
}

/**
 * @brief Starts the animation when requested, and closes the layout after it
 *
 * @param pArg Really a SceneContext
 */
void RPBowStrikeLayout::Calc(const RPSportsLayoutArg* pArg) {
    const SceneContext* pContext = reinterpret_cast<const SceneContext*>(pArg);

    if (pContext->consecutiveStrikes >= 2) {
        if (mAnimationState == EState_Closed) {
            if (mIsOpen) {
                mpLayout->unbindAllAnmObj();
                mpLayout->bindAnmObj(mpInOutAnm);

                mpInOutAnm->play();

                mAnimationState = EState_Open;
            }
        }

        if (mAnimationState == EState_Open) {
            if (mpInOutAnm->isFinished()) {
                mpLayout->unbindAllAnmObj();
                mAnimationState = EState_Closed;
            }
        }

        // The first message is for two strikes
        s32 msgIdx = pContext->consecutiveStrikes - 2;

        mpStrikeText->setMessage(mpMessage, 0x659B, msgIdx, 0);
        mpStrikeShadow->setMessage(mpMessage, 0x659B, msgIdx, 0);

        mpLayout->calc();
    }
}

void RPBowStrikeLayout::Draw() {
    mpLayout->draw();
}

/**
 * @brief Tests whether the layout is closed
 */
bool RPBowStrikeLayout::IsClosed() {
    return mAnimationState == EState_Closed;
}

/**
 * @brief Builds the layout and finds its parts
 *
 * @param pAcc Layout resource accessor
 * @param pMsg Messages of the Bowling scene
 */
void RPBowTutorialLayout::Init(RPSysLytResAccessor* pAcc, RPSysMessage* pMsg) {
    mpMessage = pMsg;

    mpLayout = RPSysLayout::create(NULL, pAcc, "bwgTutorial_00.brlyt");
    mpInAnm = mpLayout->createAnmObj(NULL, pAcc, "bwgTutorial_00_in_00.brlan");
    mpOutAnm =
        mpLayout->createAnmObj(NULL, pAcc, "bwgTutorial_00_out_00.brlan");
    mpLoopAnm =
        mpLayout->createAnmObj(NULL, pAcc, "bwgTutorial_00_loop_00.brlan");
    mpAButtonPane = mpLayout->findPane("N_AButton_00");
    mpSwingPane = mpLayout->findPane("N_tutorial_01");

    RPSysLytTextBox* pTb = mpLayout->findTextBox("T_tutorial_00");
    pTb->setMessage(pMsg, 0x6592, 0, 0);

    mAnimationState = EState_Closed;
    mpAButton = new RPSportsLytAButton();

    mpAButton->Init(
        RP_GET_INSTANCE(RPSysResourceManager)->GetStaticLocalArchive(), NULL);
}

/**
 * @brief Closes the layout without an animation
 */
void RPBowTutorialLayout::Reset() {
    mpLayout->reset();
    mpLayout->unbindAllAnmObj();
    mAnimationState = EState_Closed;
    mpAButton->Reset();
}

/**
 * @brief Opens and closes the layout as requested, and moves the A Button
 *
 * The A Button must be open before the layout can close.
 */
void RPBowTutorialLayout::Calc(const RPSportsLayoutArg*) {
    if (mAnimationState == EState_Closed || mAnimationState == EState_Out) {
        if (mIsOpen) {
            mpLayout->reset();
            mpLayout->unbindAllAnmObj();
            mpLayout->bindAnmObj(mpInAnm);

            mpInAnm->play();

            mAnimationState = EState_In;

            mpLayout->bindAnmObjToPane(mpLoopAnm, mpSwingPane, true);

            mpLoopAnm->play();

            mpAButton->Reset();
            mpAButton->Open(mpAButtonPane, 0.0f, 0.0f);
        }
    }

    if (mAnimationState == EState_In || mAnimationState == EState_Wait) {
        if (!mIsOpen) {
            if (mpAButton->IsWait()) {
                mpLayout->unbindAllAnmObj();
                mpLayout->bindAnmObj(mpOutAnm);

                mpOutAnm->play();

                mAnimationState = EState_Out;
                mpAButton->Close();
            }
        }
    }

    if (mAnimationState == EState_In) {
        if (mpInAnm->isFinished()) {
            mAnimationState = EState_Wait;
        }
    }

    if (mAnimationState == EState_Out) {
        if (mpOutAnm->isFinished()) {
            if (mpAButton->IsClosed()) {
                mAnimationState = EState_Closed;
            }
        }
    }

    // The swing only moves while the layout is open
    if (mAnimationState == EState_Wait) {
        mpLoopAnm->setRate(1.0f);
    } else {
        mpLoopAnm->setRate(0.0f);
    }

    mpLayout->calc();
    mpAButton->Calc();
}

void RPBowTutorialLayout::Draw() {
    mpLayout->draw();
    mpAButton->Draw();
}

/**
 * @brief Tests whether the layout is closed
 */
bool RPBowTutorialLayout::IsClosed() {
    return mAnimationState == EState_Closed;
}

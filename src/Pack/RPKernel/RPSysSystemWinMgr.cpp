#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPKernel/RPSysController.h>
#include <Pack/RPKernel/RPSysCursorDrawMgr.h>
#include <Pack/RPKernel/RPSysLayout.h>
#include <Pack/RPKernel/RPSysLytAnmObj.h>
#include <Pack/RPKernel/RPSysLytBounding.h>
#include <Pack/RPKernel/RPSysLytResAccessor.h>
#include <Pack/RPKernel/RPSysLytTextBox.h>
#include <Pack/RPKernel/RPSysMessage.h>
#include <Pack/RPKernel/RPSysSystemWinMgr.h>
#include <Pack/RPSystem/RPSysResourceManager.h>
#include <Pack/RPSystem/RPSysSystem.h>
#include <Pack/RPUtility/RPUtlLytFrameCursor.h>
#include <Pack/common_message.h>

#include <cstdarg>

RP_SINGLETON_IMPL_EX(RPSysSystemWinMgr);

/**
 * @brief Layout file names of the menu button selection animations
 */
const char* RPSysSystemWinMgr::BUTTON_SELECT_ANM_NAMES[EButtonAnm_Max] = {
    "systemWindow_00_Offon_00.brlan",
    "systemWindow_00_Offon_00.brlan",
    "systemWindow_00_push_00.brlan",
};

/**
 * @brief Layout file names of the menu button animations
 */
const char* RPSysSystemWinMgr::BUTTON_ANM_NAMES[EButtonAnm_Max] = {
    "systemWindow_00_activeButton_00.brlan",
    "systemWindow_00_activeButton_00.brlan",
    "systemWindow_00_pushButton_00.brlan",
};

/**
 * @brief Layout file names of the "any button" animations
 */
const char* RPSysSystemWinMgr::ANY_BUTTON_ANM_NAMES[EAnyButtonAnm_Max] = {
    "systemWindow_00_inAButton_00.brlan",
    "systemWindow_00_blinkAButton_00.brlan",
};

/**
 * @brief Names of the menu button panes
 */
const char* RPSysSystemWinMgr::BUTTON_PANE_NAMES[BUTTON_MAX] = {
    "N_choicesL_00", "N_choicesR_00"};

/**
 * @brief Names of the menu button bounding panes
 */
const char* RPSysSystemWinMgr::BUTTON_BOUNDING_NAMES[BUTTON_MAX] = {
    "B_choicesL_00", "B_choicesR_00"};

/**
 * @brief Names of the menu button textboxes
 */
const char* RPSysSystemWinMgr::BUTTON_TEXT_BOX_NAMES[BUTTON_MAX] = {
    "T_choicesL_00", "T_choicesR_00"};

/**
 * @brief Opens the window
 *
 * @param type Window type
 * @param group Message group ID
 * @param pMessage Message holder (optional)
 * @param argc Number of arguments
 * @param ... Message format arguments
 */
void RPSysSystemWinMgr::setSystemWindow(E_WINDOW_TYPE type, u32 group,
                                        RPSysMessage* pMessage, int argc, ...) {
    // Each textbox consumes its own argument list
    std::va_list centerList;
    std::va_list leftList;
    va_start(centerList, argc);
    va_start(leftList, argc);

    mResult = RESULT_WAIT;
    mStatus = EStatus_FadeIn;
    mWindowType = type;
    mMessageGroup = group;
    mAlign = ALIGN_LEFT;

    setButtonSE(BUTTON_LEFT, false);
    setButtonSE(BUTTON_RIGHT, false);
    setDefaultCursor(BUTTON_LEFT);

    switch (type) {
    case E_WINDOW_TYPE_TEXT: {
        RP_GET_INSTANCE(RPSndAudioMgr)->startSystemSe("RP_COMMON_SE_MESS_10");
        mpLayout->changeFontColor(mpBigTextBox[ALIGN_CENTER], 0);
        mpLayout->changeFontColor(mpBigTextBox[ALIGN_LEFT], 0);
        mpLayout->changeFontColor(mpMainTextBox[ALIGN_CENTER], 0);
        mpLayout->changeFontColor(mpMainTextBox[ALIGN_LEFT], 0);
        break;
    }

    case E_WINDOW_TYPE_ERROR: {
        RP_GET_INSTANCE(RPSndAudioMgr)->startSystemSe("RP_COMMON_SE_MESS_20");
        mpLayout->changeFontColor(mpBigTextBox[ALIGN_CENTER], 1);
        mpLayout->changeFontColor(mpBigTextBox[ALIGN_LEFT], 1);
        mpLayout->changeFontColor(mpMainTextBox[ALIGN_CENTER], 1);
        mpLayout->changeFontColor(mpMainTextBox[ALIGN_LEFT], 1);
        break;
    }
    }

    if (pMessage == NULL) {
        pMessage = mpMessage;
    }

    mpFrameCursor->SetEnable(false);

    switch (pMessage->GetAttribute(group, 0)) {
    case EChoiceType_YesNo: {
        mpMainTextBox[ALIGN_CENTER]->setMessage(pMessage, group, 0, argc,
                                                centerList);
        mpMainTextBox[ALIGN_LEFT]->setMessage(pMessage, group, 0, argc,
                                              leftList);
        mChoiceType = EChoiceType_YesNo;

        mMenuButton[BUTTON_LEFT].pTxtPane->setMessage(
            mpMessage, MSG_TUPLE(CMN_MSG_700_000));
        mMenuButton[BUTTON_RIGHT].pTxtPane->setMessage(
            mpMessage, MSG_TUPLE(CMN_MSG_701_000));
        break;
    }

    case EChoiceType_NoYes: {
        mpMainTextBox[ALIGN_CENTER]->setMessage(pMessage, group, 0, argc,
                                                centerList);
        mpMainTextBox[ALIGN_LEFT]->setMessage(pMessage, group, 0, argc,
                                              leftList);
        mChoiceType = EChoiceType_NoYes;

        mMenuButton[BUTTON_LEFT].pTxtPane->setMessage(
            mpMessage, MSG_TUPLE(CMN_MSG_701_000));
        mMenuButton[BUTTON_RIGHT].pTxtPane->setMessage(
            mpMessage, MSG_TUPLE(CMN_MSG_700_000));
        break;
    }

    case EChoiceType_AnyButton: {
        mpMainTextBox[ALIGN_CENTER]->setMessage(pMessage, group, 0, argc,
                                                centerList);
        mpMainTextBox[ALIGN_LEFT]->setMessage(pMessage, group, 0, argc,
                                              leftList);
        mChoiceType = EChoiceType_AnyButton;
        break;
    }

    case EChoiceType_Custom: {
        mpMainTextBox[ALIGN_CENTER]->setMessage(pMessage, group, 0, argc,
                                                centerList);
        mpMainTextBox[ALIGN_LEFT]->setMessage(pMessage, group, 0, argc,
                                              leftList);
        mChoiceType = EChoiceType_Custom;

        mMenuButton[BUTTON_LEFT].pTxtPane->setMessage(pMessage, group, 1);
        mMenuButton[BUTTON_RIGHT].pTxtPane->setMessage(pMessage, group, 2);
        break;
    }

    case EChoiceType_BigText: {
        mpBigTextBox[ALIGN_CENTER]->setMessage(pMessage, group, 0, argc,
                                               centerList);
        mpBigTextBox[ALIGN_LEFT]->setMessage(pMessage, group, 0, argc,
                                             leftList);
        mpMainTextBox[ALIGN_CENTER]->setText(L"");
        mpMainTextBox[ALIGN_LEFT]->setText(L"");
        mChoiceType = EChoiceType_BigText;
        break;
    }
    }

    switch (mChoiceType) {
    case EChoiceType_Custom:
    case EChoiceType_NoYes:
    case EChoiceType_YesNo: {
        for (int i = 0; i < ALIGN_MAX; i++) {
            mpBigTextBox[i]->SetVisible(false);
        }
        for (int i = 0; i < ALIGN_MAX; i++) {
            mpMainTextBox[i]->SetVisible(mAlign == i);
        }

        mMenuButton[BUTTON_LEFT].pNPane->SetVisible(true);
        mMenuButton[BUTTON_RIGHT].pNPane->SetVisible(true);
        mAnyPushButton.pNPane->SetVisible(false);
        break;
    }

    case EChoiceType_AnyButton: {
        for (int i = 0; i < ALIGN_MAX; i++) {
            mpBigTextBox[i]->SetVisible(false);
        }
        for (int i = 0; i < ALIGN_MAX; i++) {
            mpMainTextBox[i]->SetVisible(mAlign == i);
        }

        mMenuButton[BUTTON_LEFT].pNPane->SetVisible(false);
        mMenuButton[BUTTON_RIGHT].pNPane->SetVisible(false);
        mAnyPushButton.pNPane->SetVisible(true);
        break;
    }

    case EChoiceType_BigText: {
        for (int i = 0; i < ALIGN_MAX; i++) {
            mpBigTextBox[i]->SetVisible(mAlign == i);
        }
        for (int i = 0; i < ALIGN_MAX; i++) {
            mpMainTextBox[i]->SetVisible(false);
        }

        mMenuButton[BUTTON_LEFT].pNPane->SetVisible(false);
        mMenuButton[BUTTON_RIGHT].pNPane->SetVisible(false);
        mAnyPushButton.pNPane->SetVisible(false);
        break;
    }
    }

    ResetWindow();
    startFadeIn();
    AllButtonOff();

    va_end(leftList);
    va_end(centerList);
}

/**
 * @brief Sets the message text alignment
 *
 * @param align Text alignment
 */
void RPSysSystemWinMgr::setAlign(E_ALIGN align) {
    mAlign = align;

    for (int i = 0; i < ALIGN_MAX; i++) {
        switch (mChoiceType) {
        case EChoiceType_BigText: {
            mpBigTextBox[i]->SetVisible(mAlign == i);
            break;
        }

        default: {
            mpMainTextBox[i]->SetVisible(mAlign == i);
            break;
        }
        }
    }
}

/**
 * @brief Closes the window
 */
void RPSysSystemWinMgr::startFadeOut() {
    if (mStatus == EStatus_None) {
        return;
    }

    mStatus = EStatus_FadeOut;

    for (u8 i = 0; i < mCursorNum; i++) {
        if (mIsActiveCursor) {
            RP_GET_INSTANCE(RPSysCursorDrawMgr)->fadeActiveCursor();
        } else {
            RP_GET_INSTANCE(RPSysCursorDrawMgr)
                ->fadePlayerCursor(mCursorInfo[i].player);
        }
    }

    RP_GET_INSTANCE(RPSysCursorDrawMgr)->finishDpdCheck();

    mpLayout->unbindAnmObj(mpAnmObjOut);
    mpAnmObjOut->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);
    mpAnmObjOut->play();
    RPSysLayout::bindAnmObjToPane(mpAnmObjOut, mpTargetPane, true);

    mWaitTimer = mpAnmObjOut->getFrameCtrl()->getEndFrame() -
                 mpAnmObjOut->getFrameCtrl()->getStartFrame();

    AllButtonAdjust();
}

/**
 * @brief Creates the cursors which control the window
 */
void RPSysSystemWinMgr::setPlayerActive() {
    RP_GET_INSTANCE(RPSysCursorDrawMgr)->startDpdCheck();

    if (!mIsSetCursor) {
        setCursors();
    }

    for (u8 i = 0; i < mCursorNum; i++) {
        if (mIsActiveCursor) {
            RP_GET_INSTANCE(RPSysCursorDrawMgr)->createActiveCursor();

            if (mCursorInfo[i].channel < 0) {
                setCursors();
            }
        } else {
            RP_GET_INSTANCE(RPSysCursorDrawMgr)
                ->createPlayerCursor(mCursorInfo[i].player);

            if (mCursorInfo[i].channel < 0) {
                mCursorInfo[i].channel =
                    RP_GET_INSTANCE(RPSysCursorDrawMgr)
                        ->getPlayerCursorChannel(mCursorInfo[i].player);
            }
        }
    }
}

/**
 * @brief Resets the state which is specific to the current window
 */
void RPSysSystemWinMgr::ResetWindow() {
    for (u8 i = 0; i < BUTTON_MAX; i++) {
        mMenuButton[i].anm = EButtonAnm_Off;
        mMenuButton[i].isSelect = false;
    }

    mButtonTimer = 0;
    mWaitFrame = 0;

    mIsActiveCursor = true;
    mIsSetCursor = false;
    mCursorNum = 0;

    mpFrameCursor->Reset();

    if (mChoiceType != EChoiceType_AnyButton &&
        mChoiceType != EChoiceType_BigText) {
        mIsKeyMode = true;
    } else {
        mIsKeyMode = false;
    }

    mIsCursorSe = false;
    mCursorSePos.x = 0.0f;
    mCursorSePos.y = 0.0f;
}

/**
 * @brief Loads the system window's resources
 */
void RPSysSystemWinMgr::createSystemWindow() {
    if (mpResAccessor != NULL) {
        return;
    }

    EGG::Heap* pHeap = RP_GET_INSTANCE(RPSysSystem)->getResourceHeap();
    mpResAccessor = RPSysLytResAccessor::create(pHeap);

    EGG::Archive* pArchive =
        RP_GET_INSTANCE(RPSysResourceManager)->GetStaticLocalArchive();

    mpResAccessor->mountArchive(RPSysResourceManager::GetFileFromArchive(
        pArchive, "messageWindow.arc"));

    mpLayout =
        RPSysLayout::create(pHeap, mpResAccessor, "systemWindow_00.brlyt");
    mpTargetPane = mpLayout->findPane("N_center_00");

    mpBigTextBox[ALIGN_CENTER] = mpLayout->findTextBox("T_message_02");
    mpBigTextBox[ALIGN_LEFT] = mpLayout->findTextBox("T_message_00");
    mpMainTextBox[ALIGN_CENTER] = mpLayout->findTextBox("T_message_03");
    mpMainTextBox[ALIGN_LEFT] = mpLayout->findTextBox("T_message_01");

    for (u8 i = 0; i < BUTTON_MAX; i++) {
        mMenuButton[i].pNPane = mpLayout->findPane(BUTTON_PANE_NAMES[i]);
        mMenuButton[i].pBPane =
            mpLayout->findBounding(BUTTON_BOUNDING_NAMES[i]);
        mMenuButton[i].pTxtPane =
            mpLayout->findTextBox(BUTTON_TEXT_BOX_NAMES[i]);
    }

    mAnyPushButton.pNPane = mpLayout->findPane("N_AButton_00");
    mAnyPushButton.pBPane = NULL;
    mAnyPushButton.pTxtPane = NULL;

    mpAnmObjIn = mpLayout->createAnmObj(pHeap, mpResAccessor,
                                        "systemWindow_00_in_00.brlan");
    mpAnmObjOut = mpLayout->createAnmObj(pHeap, mpResAccessor,
                                         "systemWindow_00_out_00.brlan");
    mpAnmObjOut->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);

    for (u8 i = 0; i < BUTTON_MAX; i++) {
        for (u8 j = 0; j < EButtonAnm_Max; j++) {
            mMenuButton[i].pAnmObj[j] = mpLayout->createAnmObj(
                pHeap, mpResAccessor, BUTTON_ANM_NAMES[j]);
            mMenuButton[i].pAnmObj[j]->setPlayMode(
                RPSysFrameCtrl::cPlayMode_OneTime);
            RPSysLayout::bindAnmObjToPane(mMenuButton[i].pAnmObj[j],
                                          mMenuButton[i].pNPane, true);
        }
    }

    for (u8 i = 0; i < EAnyButtonAnm_Max; i++) {
        mAnyPushButton.pAnmObj[i] = mpLayout->createAnmObj(
            pHeap, mpResAccessor, ANY_BUTTON_ANM_NAMES[i]);
        mAnyPushButton.pAnmObj[i]->setPlayMode(
            RPSysFrameCtrl::cPlayMode_OneTime);
        RPSysLayout::bindAnmObjToPane(mAnyPushButton.pAnmObj[i],
                                      mAnyPushButton.pNPane, true);
    }

    const void* pBinary =
        RPSysResourceManager::GetMessageResource("common_message.bmg");
    mpMessage = new (pHeap) RPSysMessage(pBinary, pHeap);

    mpFrameCursor->Load(pArchive, pHeap);
}

/**
 * @brief Resets the window's state
 */
void RPSysSystemWinMgr::reset() {
    mStatus = EStatus_None;
    mWaitTimer = 0;
    mChoiceType = EChoiceType_AnyButton;
    mResult = RESULT_NONE;
    mMessageGroup = 0;
    mCursorNum = 0;
    mIsDpdOnButton = false;
    mIsKeyInput = false;
    mIsKeyMode = false;

    ResetWindow();
}

/**
 * @brief Updates the window's state
 */
void RPSysSystemWinMgr::update() {
    if (mStatus == EStatus_None || mpResAccessor == NULL) {
        return;
    }

    mResult = RESULT_WAIT;

    if (mButtonTimer > 0 && mChoiceType != EChoiceType_AnyButton) {
        mButtonTimer--;
    }

    if (mWaitTimer == 0) {
        switch (mStatus) {
        case EStatus_FadeIn: {
            if (mWaitFrame == 0) {
                startActive();
            } else {
                mWaitTimer = mWaitFrame;
                mStatus = EStatus_Wait;
            }

            if (mChoiceType == EChoiceType_YesNo ||
                mChoiceType == EChoiceType_NoYes ||
                mChoiceType == EChoiceType_Custom) {
                if (mCursorInfo[0].channel < 0) {
                    setCursors();
                }
            }
            break;
        }

        case EStatus_Wait: {
            startActive();
            break;
        }

        case EStatus_Active: {
            switch (mChoiceType) {
            case EChoiceType_YesNo: {
                CalcInChoice();
                break;
            }

            case EChoiceType_NoYes: {
                CalcInChoice();
                break;
            }

            case EChoiceType_Custom: {
                CalcInChoice();
                break;
            }

            case EChoiceType_AnyButton: {
                CalcInAnyButton();
                break;
            }

            case EChoiceType_BigText: {
                break;
            }
            }
            break;
        }

        case EStatus_ButtonPush: {
            startFadeOut();
            AllButtonAdjust();
            break;
        }

        case EStatus_FadeOut: {
            switch (mChoiceType) {
            case EChoiceType_Custom: {
                switch (mSelectButton) {
                case BUTTON_LEFT: {
                    mResult = RESULT_LEFT;
                    break;
                }

                case BUTTON_RIGHT: {
                    mResult = RESULT_RIGHT;
                    break;
                }

                default: {
                    mResult = RESULT_CONTINUE;
                    break;
                }
                }
                break;
            }

            case EChoiceType_YesNo: {
                switch (mSelectButton) {
                case BUTTON_LEFT: {
                    mResult = RESULT_YES;
                    break;
                }

                case BUTTON_RIGHT: {
                    mResult = RESULT_NO;
                    break;
                }

                default: {
                    mResult = RESULT_CONTINUE;
                    break;
                }
                }
                break;
            }

            case EChoiceType_NoYes: {
                switch (mSelectButton) {
                case BUTTON_LEFT: {
                    mResult = RESULT_NO;
                    break;
                }

                case BUTTON_RIGHT: {
                    mResult = RESULT_YES;
                    break;
                }

                default: {
                    mResult = RESULT_CONTINUE;
                    break;
                }
                }
                break;
            }

            case EChoiceType_AnyButton: {
                mResult = RESULT_CONTINUE;
                break;
            }

            case EChoiceType_BigText: {
                mResult = RESULT_CONTINUE;
                break;
            }
            }

            mpFrameCursor->SetEnable(false);
            mStatus = EStatus_None;
            break;
        }
        }
    } else {
        mWaitTimer--;

        // Show the button early so it is ready when the wait is over
        if (mChoiceType == EChoiceType_AnyButton && mStatus == EStatus_Wait &&
            !mAnyPushButton.pNPane->IsVisible() &&
            mWaitTimer <= mAnyPushButton.pAnmObj[EAnyButtonAnm_In]
                                  ->getFrameCtrl()
                                  ->getEndFrame() -
                              mAnyPushButton.pAnmObj[EAnyButtonAnm_In]
                                  ->getFrameCtrl()
                                  ->getStartFrame()) {
            startAnyButtonAnm(EAnyButtonAnm_In);
        }
    }

    mpLayout->calc();

    if (mStatus == EStatus_FadeIn && mWaitTimer == 3) {
        setPlayerActive();
    }

    if (mStatus == EStatus_FadeIn && mWaitTimer == 0) {
        if (mChoiceType == EChoiceType_YesNo ||
            mChoiceType == EChoiceType_NoYes ||
            mChoiceType == EChoiceType_Custom) {
            CheckInput();
            CheckButtonAnime();
        }
    }

    if (mStatus >= EStatus_Active) {
        mpFrameCursor->SetEnable(mIsKeyMode);
    }

    mpFrameCursor->SetTarget(mMenuButton[mSelectButton].pBPane);
    mpFrameCursor->Calc();

    if (mIsCursorSe) {
        if (mIsKeyMode) {
            mCursorSePos = mpFrameCursor->GetTargetScreenPos();
        }

        mIsCursorSe = false;
        RP_GET_INSTANCE(RPSndAudioMgr)
            ->startPointCursorSe("RP_COMMON_SE_KEY_CURSOR_01", mCursorSePos,
                                 0.5f, 0);
    }
}

/**
 * @brief Draws the window
 */
void RPSysSystemWinMgr::draw() {
    if (mStatus != EStatus_None && mpResAccessor != NULL) {
        mpLayout->draw();
        mpFrameCursor->Draw();
    }
}

/**
 * @brief Updates the window while it waits for any button
 */
void RPSysSystemWinMgr::CalcInAnyButton() {
    if (mButtonTimer == 0) {
        startAnyButtonAnm(EAnyButtonAnm_Blink);

        mButtonTimer = mAnyPushButton.pAnmObj[EAnyButtonAnm_Blink]
                           ->getFrameCtrl()
                           ->getEndFrame() -
                       mAnyPushButton.pAnmObj[EAnyButtonAnm_Blink]
                           ->getFrameCtrl()
                           ->getStartFrame();
    } else {
        mButtonTimer--;
    }

    for (u8 i = 0; i < mCursorNum; i++) {
        if (mCursorInfo[i].channel >= 0 &&
            RP_GET_CORE_CTRL(mCursorInfo[i].channel)
                ->downTrigger(EGG::cCORE_BUTTON_A)) {
            PushButtonStart(mCursorInfo[i].channel);
        }
    }
}

/**
 * @brief Updates the selected button using the controllers' input
 */
void RPSysSystemWinMgr::CheckInput() {
    if (mButtonTimer == 0) {
        mIsDpdOnButton = false;
    }

    mIsKeyInput = false;

    for (u8 i = 0; i < BUTTON_MAX; i++) {
        mMenuButton[i].isSelect = false;
    }

        for (u8 i = 0; i < mCursorNum; i++) {
            if (mButtonTimer == 0) {
                mIsDpdOnButton += IsDpdOnButton(i);
            }

            mIsKeyInput += IsKeyInput(i);
        }

    if (mIsDpdOnButton) {
        mIsKeyMode = false;
        bool first = true;

        for (u8 i = 0; i < mCursorNum; i++) {
            if (mPointButton[i] != BUTTON_MAX) {
                if (first) {
                    first = false;
                    mSelectButton = mPointButton[i];
                }

                mMenuButton[mPointButton[i]].isSelect = true;
            }
        }
    } else if (mIsKeyInput) {
        if (mIsKeyMode) {
            mMenuButton[mNextButton].isSelect = true;
            mSelectButton = mNextButton;
        } else {
            mMenuButton[mSelectButton].isSelect = true;
        }

        mIsKeyMode = true;
    } else if (mIsKeyMode) {
        mMenuButton[mSelectButton].isSelect = true;
    }
}

/**
 * @brief Checks whether a controller has pushed a menu button
 */
void RPSysSystemWinMgr::CheckButtonPush() {
    for (u8 i = 0; i < mCursorNum; i++) {
        if (mCursorInfo[i].channel < 0) {
            return;
        }

        if (RP_GET_CORE_CTRL(mCursorInfo[i].channel)
                ->downTrigger(EGG::cCORE_BUTTON_A)) {
            if (mPointButton[i] != BUTTON_MAX) {
                mSelectButton = mPointButton[i];
                PushButtonStart(mCursorInfo[i].channel);
                return;
            }

            if (mIsKeyMode) {
                PushButtonStart(mCursorInfo[i].channel);
                mpFrameCursor->SetEnable(false);
                mIsKeyMode = false;
                return;
            }
        }
    }
}

/**
 * @brief Checks whether the specified cursor is pointing at a button
 *
 * @param cursor Cursor index
 */
bool RPSysSystemWinMgr::IsDpdOnButton(u16 cursor) {
    EGG::Vector2f pos;
    s32 channel;

    if (mIsActiveCursor) {
        pos = RP_GET_INSTANCE(RPSysCursorDrawMgr)->getActiveCursorPos();
        channel = RP_GET_INSTANCE(RPSysCursorDrawMgr)->getActiveCursorPlayer();
    } else {
        pos = RP_GET_INSTANCE(RPSysCursorDrawMgr)
                  ->getPlayerCursorPos(mCursorInfo[cursor].player);
        channel = RP_GET_INSTANCE(RPSysCursorDrawMgr)
                      ->getPlayerCursorChannel(mCursorInfo[cursor].player);
    }

    if (channel < 0) {
        return false;
    }

    for (u8 i = 0; i < BUTTON_MAX; i++) {
        if (mpLayout->isInsideBounding(mMenuButton[i].pBPane, pos)) {
            if (i != mPointButton[cursor]) {
                RP_GET_CORE_CTRL(channel)->rumble(
                    RPSysCoreController::cRumblePattern_Cursor);
                mCursorSePos = pos;
            }

            mPointButton[cursor] = i;
            return true;
        }
    }

    mPointButton[cursor] = BUTTON_MAX;
    return false;
}

/**
 * @brief Checks the specified controller for directional input
 *
 * @param cursor Cursor index
 * @return Whether there was any input
 */
bool RPSysSystemWinMgr::IsKeyInput(u16 cursor) {
    s32 channel = mCursorInfo[cursor].channel;

    if (channel < 0) {
        return false;
    }

    if (RP_GET_CORE_CTRL(channel)->downTrigger(EGG::cCORE_BUTTON_LEFT |
                                               EGG::cCORE_FSSTICK_LEFT)) {
        if (mSelectButton != BUTTON_LEFT) {
            mNextButton = mSelectButton - 1;
        }
        return true;
    }

    if (RP_GET_CORE_CTRL(channel)->downTrigger(EGG::cCORE_BUTTON_RIGHT |
                                               EGG::cCORE_FSSTICK_RIGHT)) {
        if (mSelectButton < BUTTON_MAX - 1) {
            mNextButton = mSelectButton + 1;
        }
        return true;
    }

    if (RP_GET_CORE_CTRL(channel)->downTrigger(EGG::cCORE_BUTTON_UP |
                                               EGG::cCORE_FSSTICK_UP)) {
        return true;
    }

    return RP_GET_CORE_CTRL(channel)->downTrigger(EGG::cCORE_BUTTON_DOWN |
                                                  EGG::cCORE_FSSTICK_DOWN);
}

/**
 * @brief Forces the menu buttons to the end of their selection animations
 */
void RPSysSystemWinMgr::AllButtonAdjust() {
    for (u8 i = 0; i < BUTTON_MAX; i++) {
        u8 anm;

        if (i == mSelectButton) {
            mMenuButton[i].isSelect = true;
            anm = EButtonAnm_On;
        } else {
            mMenuButton[i].isSelect = false;
            anm = EButtonAnm_Off;
        }

        mpLayout->unbindAnmObj(mMenuButton[i].pAnmObj[anm]);
        mMenuButton[i].pAnmObj[anm]->reset();

        if (anm == EButtonAnm_On) {
            mMenuButton[i].pAnmObj[anm]->setPlayMode(
                RPSysFrameCtrl::cPlayMode_OneTime);
            mMenuButton[i].pAnmObj[anm]->playFromEnd();
            mMenuButton[i].pAnmObj[anm]->stop();
        } else {
            mMenuButton[i].pAnmObj[anm]->setPlayMode(
                RPSysFrameCtrl::cPlayMode_Rewind);
            mMenuButton[i].pAnmObj[anm]->setFrame(0.0f);
            mMenuButton[i].pAnmObj[anm]->stop();
        }

        RPSysLayout::bindAnmObjToPane(mMenuButton[i].pAnmObj[anm],
                                      mMenuButton[i].pNPane, true);

        mMenuButton[i].anm = anm ? EButtonAnm_On : EButtonAnm_Off;
    }
}

/**
 * @brief Pushes the selected button
 *
 * @param channel Channel of the controller which pushed the button
 */
void RPSysSystemWinMgr::PushButtonStart(s32 channel) {
    u32 remoteFlag;

    mStatus = EStatus_ButtonPush;

    switch (channel) {
    case WPAD_CHAN0: {
        remoteFlag = 1 << WPAD_CHAN0;
        break;
    }

    case WPAD_CHAN1: {
        remoteFlag = 1 << WPAD_CHAN1;
        break;
    }

    case WPAD_CHAN2: {
        remoteFlag = 1 << WPAD_CHAN2;
        break;
    }

    case WPAD_CHAN3: {
        remoteFlag = 1 << WPAD_CHAN3;
        break;
    }
    }

    if (mChoiceType == EChoiceType_AnyButton) {
        mAnyPushButton.pAnmObj[EAnyButtonAnm_Blink]->setPlayMode(
            RPSysFrameCtrl::cPlayMode_OneTime);
        startButtonSe(mButtonSE[BUTTON_LEFT], remoteFlag);
    } else {
        startButtonPush(mSelectButton);
        startButtonSe(mButtonSE[mSelectButton], remoteFlag);
    }

    mWaitTimer = mMenuButton[mSelectButton]
                     .pAnmObj[EButtonAnm_Push]
                     ->getFrameCtrl()
                     ->getEndFrame() -
                 mMenuButton[mSelectButton]
                     .pAnmObj[EButtonAnm_Push]
                     ->getFrameCtrl()
                     ->getStartFrame();
}

/**
 * @brief Lets the active (main player) cursor control the window
 *
 * @return Success
 */
bool RPSysSystemWinMgr::setCursors() {
    mIsSetCursor = true;
    mIsActiveCursor = true;

    mCursorInfo[0].player = RPSysCursorDrawMgr::cPlayer_Max;
    mCursorInfo[0].channel =
        RP_GET_INSTANCE(RPSysCursorDrawMgr)->getActiveCursorPlayer();

    mCursorNum = 1;
    return true;
}

/**
 * @brief Lets only the specified player control the window
 *
 * @param player Player slot index
 * @return Success
 */
bool RPSysSystemWinMgr::setPlayerSeparate(RPSysCursorDrawMgr::EPlayer player) {
    mIsSetCursor = true;
    mIsActiveCursor = false;

    mCursorInfo[0].player = player;
    mCursorInfo[0].channel =
        RP_GET_INSTANCE(RPSysCursorDrawMgr)->getPlayerCursorChannel(player);

    mCursorNum = 1;
    return true;
}

/**
 * @brief Constructor
 *
 * @param pHeap Parent heap
 */
RPSysSystemWinMgr::RPSysSystemWinMgr(EGG::Heap* pHeap)
    : mpParentHeap(pHeap) {
    mpResAccessor = NULL;
    mpMessage = NULL;
    mpLayout = NULL;
    mpAnmObjIn = NULL;
    mpAnmObjOut = NULL;
    mpTargetPane = NULL;

    for (u8 i = 0; i < BUTTON_MAX; i++) {
        mMenuButton[i].reset();
        mMenuButton[i].isSelect = false;
    }

    mAnyPushButton.reset();

    mpFrameCursor = new RPUtlLytFrameCursor();
}

/**
 * @brief Destructor
 */
RPSysSystemWinMgr::~RPSysSystemWinMgr() {}

/**
 * @brief Plays the specified button sound effect
 *
 * @param sound Sound effect
 * @param remoteFlag Remote speaker output flags
 */
void RPSysSystemWinMgr::startButtonSe(u8 sound, u32 remoteFlag) {
    switch (sound) {
    case ESound_Back: {
        RP_GET_INSTANCE(RPSndAudioMgr)
            ->startSystemSeWithRemote("RP_COMMON_SE_KEY_BACK_01_CTSP",
                                      remoteFlag);
        RP_GET_INSTANCE(RPSndAudioMgr)
            ->startSystemSeWithRemote("RP_COMMON_SE_KEY_BACK_01_TVSP",
                                      remoteFlag);
        break;
    }

    case ESound_Decide: {
        RP_GET_INSTANCE(RPSndAudioMgr)
            ->startSystemSeWithRemote("RP_COMMON_SE_KEY_A_04_CTSP",
                                      remoteFlag);
        RP_GET_INSTANCE(RPSndAudioMgr)
            ->startSystemSeWithRemote("RP_COMMON_SE_KEY_A_04_TVSP",
                                      remoteFlag);
        break;
    }
    }
}

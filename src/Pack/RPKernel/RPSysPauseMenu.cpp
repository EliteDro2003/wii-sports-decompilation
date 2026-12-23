#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPKernel/RPSysController.h>
#include <Pack/RPKernel/RPSysCursorDrawMgr.h>
#include <Pack/RPKernel/RPSysLayout.h>
#include <Pack/RPKernel/RPSysLytAnmObj.h>
#include <Pack/RPKernel/RPSysLytBounding.h>
#include <Pack/RPKernel/RPSysLytResAccessor.h>
#include <Pack/RPKernel/RPSysLytTextBox.h>
#include <Pack/RPKernel/RPSysMessage.h>
#include <Pack/RPKernel/RPSysPauseMenu.h>
#include <Pack/RPSystem/RPSysProjectLocal.h>
#include <Pack/RPSystem/RPSysResourceManager.h>
#include <Pack/RPSystem/RPSysSystem.h>
#include <Pack/RPUtility/RPUtlLytFrameCursor.h>
#include <Pack/common_message.h>

/**
 * @brief Layout file names of the button selection animations
 */
const char* RPSysPauseMenu::BUTTON_SELECT_ANM_NAMES[EButtonAnm_Max] = {
    "pause_00_Offon_00.brlan",
    "pause_00_Offon_00.brlan",
    "pause_00_push_00.brlan",
};

/**
 * @brief Layout file names of the button animations
 */
const char* RPSysPauseMenu::BUTTON_ANM_NAMES[EButtonAnm_Max] = {
    "pause_00_active_00.brlan",
    "pause_00_active_00.brlan",
    "pause_00_push_00.brlan",
};

/**
 * @brief Names of the button panes
 */
const char* RPSysPauseMenu::BUTTON_PANE_NAMES[EButton_Max] = {
    "N_choicesF_00", "N_choicesS_00", "N_choicesT_00"};

/**
 * @brief Names of the button bounding panes
 */
const char* RPSysPauseMenu::BUTTON_BOUNDING_NAMES[EButton_Max] = {
    "B_choicesF_00", "B_choicesS_00", "B_choicesT_00"};

/**
 * @brief Names of the button textboxes
 */
const char* RPSysPauseMenu::BUTTON_TEXT_BOX_NAMES[EButton_Max] = {
    "T_choicesF_00", "T_choicesS_00", "T_choicesT_00"};

/**
 * @brief Loads the menu's resources
 */
void RPSysPauseMenu::createLayout() {
    static const bmg_message cButtonMessages[EButton_Max] = {
        MSG_TUPLE(CMN_MSG_750_000),
        MSG_TUPLE(CMN_MSG_751_000),
        MSG_TUPLE(CMN_MSG_752_000),
    };

    if (mpResAccessor != NULL) {
        return;
    }

    EGG::Heap* pHeap = RP_GET_INSTANCE(RPSysSystem)->getResourceHeap();
    mpResAccessor = RPSysLytResAccessor::create(pHeap);

    EGG::Archive* pArchive =
        RP_GET_INSTANCE(RPSysResourceManager)->GetStaticLocalArchive();

    mpResAccessor->mountArchive(
        RPSysResourceManager::GetFileFromArchive(pArchive, "pause.arc"));

    mpLayout = RPSysLayout::create(pHeap, mpResAccessor, "pause_00.brlyt");
    mpCenterPane = mpLayout->findPane("N_center_00");
    mpBgPane = mpLayout->findPane("N_bg_00");

    // The second counter gives the original's order of pointer steps
    for (int i = 0, j = 0; i < EButton_Max; i++, j++) {
        mButton[i].pNPane = mpLayout->findPane(BUTTON_PANE_NAMES[j]);
        mButton[i].pBPane = RPSysLayout::castToBounding(
            mpLayout->findPane(BUTTON_BOUNDING_NAMES[i]));
        mButton[i].pTxtPane = mpLayout->findTextBox(BUTTON_TEXT_BOX_NAMES[i]);
    }

    mpAnmObjIn =
        mpLayout->createAnmObj(pHeap, mpResAccessor, "pause_00_in_00.brlan");
    mpAnmObjOut =
        mpLayout->createAnmObj(pHeap, mpResAccessor, "pause_00_out_00.brlan");
    mpAnmObjOut->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);

    for (int i = 0; i < EButton_Max; i++) {
        for (int j = 0; j < EButtonAnm_Max; j++) {
            mButton[i].pAnmObj[j] = mpLayout->createAnmObj(
                pHeap, mpResAccessor, BUTTON_ANM_NAMES[j]);
            mButton[i].pAnmObj[j]->setPlayMode(
                RPSysFrameCtrl::cPlayMode_OneTime);
        }
    }

    const void* pBinary =
        RPSysResourceManager::GetMessageResource("common_message.bmg");
    RPSysMessage* pMessage = new (pHeap) RPSysMessage(pBinary, pHeap);

    for (int i = 0, j = 0; i < EButton_Max; i++, j++) {
        mButton[i].pTxtPane->setMessage(pMessage, cButtonMessages[j].group,
                                        cButtonMessages[j].index);
    }

    mpFrameCursor->Load(pArchive, pHeap);
}

/**
 * @brief Opens the menu
 */
void RPSysPauseMenu::start() {
    mIsDpdOnButton = false;
    mIsKeyInput = false;
    mIsKeyMode = true;
    mButtonTimer = 0;

    for (u8 i = 0; i < EButton_Max; i++) {
        mButton[i].isSelect = false;
        mButton[i].anm = EButtonAnm_Off;
    }

    mPointButton = EButton_Continue;
    mNextButton = EButton_Continue;
    mSelectButton = EButton_Continue;

    mState = EState_In;
    mWaitTimer = getAnmLength(mpAnmObjIn);

    mpLayout->unbindAnmObj(mpAnmObjIn);
    mpAnmObjIn->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);
    mpAnmObjIn->play();
    RPSysLayout::bindAnmObjToPane(mpAnmObjIn, mpCenterPane);

    if (RP_GET_INSTANCE(RPSysProjectLocal)->getPack() ==
        RPSysSceneCreator::EPackID_SportsPack) {
        mpBgPane->SetVisible(true);
    } else if (RP_GET_INSTANCE(RPSysProjectLocal)->getPack() ==
               RPSysSceneCreator::EPackID_PartyPack) {
        mpBgPane->SetVisible(false);
    }

    mIsFirstFrame = true;
    mpFrameCursor->Reset();

    resetAllButton();

    mpFrameCursor->SetEnable(false);

    checkDpd();
    mIsKeyInput = isKeyInput();
}

/**
 * @brief Updates the menu's state
 *
 * @return Selected button, once the menu has closed
 */
u8 RPSysPauseMenu::update() {
    if (mIsFirstFrame) {
        mIsFirstFrame = false;

        RP_GET_INSTANCE(RPSysCursorDrawMgr)->startDpdCheck();
        RP_GET_INSTANCE(RPSysCursorDrawMgr)
            ->createPlayerCursor(
                static_cast<RPSysCursorDrawMgr::EPlayer>(mPlayer));
    }

    u8 result = EButton_None;

    if (mButtonTimer > 0) {
        mButtonTimer--;
    }

    switch (mState) {
    case EState_In: {
        if (mWaitTimer == 0) {
            mState = EState_Active;

            checkDpd();
            mIsKeyInput = isKeyInput();
            calcSelect();

            mpFrameCursor->SetEnable(mIsKeyMode);
        } else {
            mWaitTimer--;
        }
        break;
    }

    case EState_Active: {
        calcActive();
        break;
    }

    case EState_Push: {
        if (mWaitTimer == 0) {
            mState = EState_Out;

            RP_GET_INSTANCE(RPSysCursorDrawMgr)
                ->fadePlayerCursor(
                    static_cast<RPSysCursorDrawMgr::EPlayer>(mPlayer));
            RP_GET_INSTANCE(RPSysCursorDrawMgr)->finishDpdCheck();

            // Wii Sports keeps the menu on the screen until the scene changes
            if (mSelectButton != EButton_Continue &&
                RP_GET_INSTANCE(RPSysProjectLocal)->getPack() ==
                    RPSysSceneCreator::EPackID_SportsPack) {
                mWaitTimer = getAnmLength(mpAnmObjOut);
            } else {
                mpLayout->unbindAnmObj(mpAnmObjOut);
                mpAnmObjOut->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);
                mpAnmObjOut->play();
                RPSysLayout::bindAnmObjToPane(mpAnmObjOut, mpCenterPane);

                mWaitTimer = getAnmLength(mpAnmObjOut);
            }

            adjustButton();
        } else {
            mWaitTimer--;
        }
        break;
    }

    case EState_Out: {
        if (mWaitTimer == 0) {
            result = mSelectButton;
            mWaitTimer = -1;
        } else if (mWaitTimer < 0) {
            result = mSelectButton;
        } else {
            mWaitTimer--;
        }
        break;
    }
    }

    mpLayout->calc();
    mpFrameCursor->SetTarget(mButton[mSelectButton].pBPane);
    mpFrameCursor->Calc();

    return result;
}

/**
 * @brief Draws the menu
 */
void RPSysPauseMenu::draw() {
    if (!mIsFirstFrame) {
        mpLayout->draw();
        mpFrameCursor->Draw();
    }
}

/**
 * @brief Updates the menu while it is accepting input
 */
void RPSysPauseMenu::calcActive() {
    checkDpd();
    mIsKeyInput = isKeyInput();
    calcSelect();

    if (RP_GET_CORE_CTRL(mPlayer)->downTrigger(EGG::cCORE_BUTTON_A) &&
        !RP_GET_CORE_CTRL(mPlayer)->downTrigger(EGG::cCORE_BUTTON_PLUS) &&
        (mIsDpdOnButton || mIsKeyMode)) {
        pushButton();
    }

    if (RP_GET_CORE_CTRL(mPlayer)->downTrigger(EGG::cCORE_BUTTON_PLUS)) {
        if (mSelectButton != EButton_Continue) {
            startButtonAnm(mSelectButton, EButtonAnm_Off);
            mSelectButton = EButton_Continue;
        }

        pushButton();
    }

    mpFrameCursor->SetTarget(mButton[mSelectButton].pBPane);
    mpFrameCursor->SetEnable(mIsKeyMode);
}

/**
 * @brief Updates the selected button
 */
void RPSysPauseMenu::calcSelect() {
    for (int i = 0; i < EButton_Max; i++) {
        mButton[i].isSelect = false;
    }

    if (mIsDpdOnButton) {
        mSelectButton = mPointButton;
        mButton[mSelectButton].isSelect = true;

        if (mButton[mSelectButton].anm != EButtonAnm_On) {
            RP_GET_CORE_CTRL(mPlayer)->rumble(
                RPSysCoreController::cRumblePattern_Cursor);
            RP_GET_INSTANCE(RPSndAudioMgr)
                ->startSystemSe("RP_COM_GAME_SE_PAUSE_Cursor_01");
        }

        mIsKeyMode = false;
    } else if (mIsKeyInput) {
        if (mIsKeyMode) {
            if (mSelectButton != mNextButton) {
                mSelectButton = mNextButton;
                RP_GET_INSTANCE(RPSndAudioMgr)
                    ->startSystemSe("RP_COM_GAME_SE_PAUSE_Cursor_01");
            }
        } else {
            mIsKeyMode = true;
            RP_GET_INSTANCE(RPSndAudioMgr)
                ->startSystemSe("RP_COM_GAME_SE_PAUSE_Cursor_01");
        }
    }

    if (mIsKeyMode) {
        mButton[mSelectButton].isSelect = true;
    }

    for (u8 i = 0; i < EButton_Max; i++) {
        if (mButton[i].anm != mButton[i].isSelect) {
            startButtonAnm(i, mButton[i].isSelect);
        }

        mButton[i].anm = mButton[i].isSelect;
    }
}

/**
 * @brief Forces the buttons to the end of their selection animations
 */
void RPSysPauseMenu::adjustButton() {
    for (u8 i = 0; i < EButton_Max; i++) {
        u8 anm = i == mSelectButton;
        mButton[i].isSelect = anm;

        mpLayout->unbindAnmObj(mButton[i].pAnmObj[anm]);
        mButton[i].pAnmObj[anm]->reset();

        if (anm == EButtonAnm_On) {
            mButton[i].pAnmObj[anm]->setPlayMode(
                RPSysFrameCtrl::cPlayMode_OneTime);
            mButton[i].pAnmObj[anm]->playFromEnd();
            mButton[i].pAnmObj[anm]->stop();
        } else {
            mButton[i].pAnmObj[anm]->setPlayMode(
                RPSysFrameCtrl::cPlayMode_Rewind);
            mButton[i].pAnmObj[anm]->setFrame(0.0f);
            mButton[i].pAnmObj[anm]->stop();
        }

        RPSysLayout::bindAnmObjToPane(mButton[i].pAnmObj[anm],
                                      mButton[i].pNPane);
    }
}

/**
 * @brief Constructor
 */
RPSysPauseMenu::RPSysPauseMenu() {
    mState = 0;
    mpResAccessor = NULL;
    mpLayout = NULL;
    mpCenterPane = NULL;

    for (u8 i = 0; i < EButton_Max; i++) {
        mButton[i].pNPane = NULL;
        mButton[i].pBPane = NULL;
        mButton[i].pTxtPane = NULL;

        for (int j = 0; j < EButtonAnm_Max; j++) {
            mButton[i].pAnmObj[j] = NULL;
        }
    }

    mpFrameCursor = new RPUtlLytFrameCursor();
}

/**
 * @brief Destructor
 */
RPSysPauseMenu::~RPSysPauseMenu() {}

/**
 * @brief Pushes the selected button
 */
void RPSysPauseMenu::pushButton() {
    mState = EState_Push;
    startButtonAnm(mSelectButton, EButtonAnm_Push);

    u8 player = mPlayer;

    switch (mSelectButton) {
    case EButton_Continue: {
        RP_GET_INSTANCE(RPSndAudioMgr)
            ->startPauseSe("RP_COM_GAME_SE_PAUSE_KEY_A_01_CTSP",
                           "RP_COM_GAME_SE_PAUSE_KEY_A_01_TVSP", false,
                           player);
        break;
    }

    case EButton_Retry: {
        RP_GET_INSTANCE(RPSndAudioMgr)
            ->startPauseSe("RP_COM_GAME_SE_PAUSE_KEY_A_02_CTSP",
                           "RP_COM_GAME_SE_PAUSE_KEY_A_02_TVSP", false,
                           player);
        RP_GET_INSTANCE(RPSndAudioMgr)->stopAllSoundOnPauseOff();
        break;
    }

    case EButton_Quit: {
        RP_GET_INSTANCE(RPSndAudioMgr)
            ->startPauseSe("RP_COM_GAME_SE_PAUSE_KEY_A_03_CTSP",
                           "RP_COM_GAME_SE_PAUSE_KEY_A_03_TVSP", false,
                           player);
        RP_GET_INSTANCE(RPSndAudioMgr)->stopAllSoundOnPauseOff();
        break;
    }
    }

    mIsKeyMode = false;
    mWaitTimer = getAnmLength(mButton[mSelectButton].pAnmObj[EButtonAnm_Push]);
}

/**
 * @brief Starts the specified button animation
 *
 * @param button Button index
 * @param anm Animation index
 */
inline void RPSysPauseMenu::startButtonAnm(u8 button, u8 anm) {
    mpLayout->unbindAnmObj(mButton[button].pAnmObj[anm]);

    if (anm == EButtonAnm_Off) {
        mButton[button].pAnmObj[anm]->setPlayMode(
            RPSysFrameCtrl::cPlayMode_Rewind);
        mButton[button].pAnmObj[anm]->playFromEnd();
    } else {
        mButton[button].pAnmObj[anm]->setPlayMode(
            RPSysFrameCtrl::cPlayMode_OneTime);
        mButton[button].pAnmObj[anm]->play();
    }

    RPSysLayout::bindAnmObjToPane(mButton[button].pAnmObj[anm],
                                  mButton[button].pNPane);

    mButtonTimer = getAnmLength(mButton[button].pAnmObj[anm]);
}

/**
 * @brief Checks whether the player's cursor is pointing at a button
 */
inline bool RPSysPauseMenu::isDpdOnButton() {
    EGG::Vector2f pos =
        RP_GET_INSTANCE(RPSysCursorDrawMgr)
            ->getPlayerCursorPos(
                static_cast<RPSysCursorDrawMgr::EPlayer>(mPlayer));

    for (u8 i = 0; i < EButton_Max; i++) {
        if (mpLayout->isInsideBounding(mButton[i].pBPane, pos)) {
            mPointButton = i;
            return true;
        }
    }

    return false;
}

/**
 * @brief Checks the player's controller for directional input
 *
 * @return Whether there was any input
 */
inline bool RPSysPauseMenu::isKeyInput() {
    if (RP_GET_CORE_CTRL(mPlayer)->getCursorTrig() &
        (EGG::cCORE_BUTTON_UP | EGG::cCORE_FSSTICK_UP)) {
        mNextButton = (mSelectButton + EButton_Max - 1) % EButton_Max;
        return true;
    }

    if (RP_GET_CORE_CTRL(mPlayer)->getCursorTrig() &
        (EGG::cCORE_BUTTON_DOWN | EGG::cCORE_FSSTICK_DOWN)) {
        mNextButton = (mSelectButton + EButton_Max + 1) % EButton_Max;
        return true;
    }

    if (RP_GET_CORE_CTRL(mPlayer)->getCursorTrig() &
        (EGG::cCORE_BUTTON_LEFT | EGG::cCORE_FSSTICK_LEFT)) {
        return true;
    }

    return RP_GET_CORE_CTRL(mPlayer)->getCursorTrig() &
           (EGG::cCORE_BUTTON_RIGHT | EGG::cCORE_FSSTICK_RIGHT);
}

/**
 * @brief Deselects all buttons and restarts their animations
 */
inline void RPSysPauseMenu::resetAllButton() {
    for (u8 i = 0; i < EButton_Max; i++) {
        mButton[i].isSelect = false;
        mButton[i].anm = EButtonAnm_Off;

        mpLayout->unbindAnmObj(mButton[i].pAnmObj[EButtonAnm_Off]);
        mButton[i].pAnmObj[EButtonAnm_Off]->reset();
        mButton[i].pAnmObj[EButtonAnm_Off]->setPlayMode(
            RPSysFrameCtrl::cPlayMode_Rewind);
        mButton[i].pAnmObj[EButtonAnm_Off]->play();
        RPSysLayout::bindAnmObjToPane(mButton[i].pAnmObj[EButtonAnm_Off],
                                      mButton[i].pNPane);
    }
}

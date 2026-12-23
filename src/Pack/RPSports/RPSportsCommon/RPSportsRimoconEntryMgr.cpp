#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPKernel/RPSysController.h>
#include <Pack/RPKernel/RPSysCursorDrawMgr.h>
#include <Pack/RPKernel/RPSysMessage.h>
#include <Pack/RPKernel/RPSysStringUtility.h>
#include <Pack/RPKernel/RPSysSystemWinMgr.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytMenuFrame.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytRimoconEntry.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsRimoconEntryMgr.h>
#include <Pack/RPSystem/RPSysGameOption.h>
#include <Pack/RPSystem/RPSysPlayerMgr.h>
#include <Pack/RPSystem/RPSysProjectLocal.h>
#include <Pack/RPSystem/RPSysSceneCreator.h>
#include <Pack/RPUtility/RPUtlLytFrameCursor.h>

#include <egg/core.h>
#include <egg/gfxe/eggScreen.h>
#include <egg/math.h>

#include <nw4r/lyt.h>
#include <nw4r/math.h>

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

const int RPSportsRimoconEntryMgr::sNextButtons[2][6][4] = {
    {
        {0, 0, 1, 0},
        {0, 4, 1, 1},
        {0, 0, 0, 0},
        {0, 0, 0, 0},
        {4, 4, 4, 1},
        {5, 5, 5, 5},
    },
    {
        {0, 1, 2, 0},
        {1, 1, 3, 0},
        {0, 3, 2, 2},
        {1, 4, 3, 2},
        {4, 4, 4, 3},
        {5, 5, 5, 5},
    },
};

/**
 * @brief Tests whether the current game supports four players
 */
inline bool RPSportsRimoconEntryMgr::IsFourPlayer() {
    if (RP_GET_INSTANCE(RPSysProjectLocal)->getPack() ==
        RPSysSceneCreator::EPackID_SportsPack) {
        s32 id = RP_GET_INSTANCE(RPSysGameOption)->getNextSceneID();
        if (id != RPSysSceneCreator::ESceneID_RPBsbScene &&
            id != RPSysSceneCreator::ESceneID_RPBoxScene) {
            return true;
        }
    }

    return false;
}

/**
 * @brief Tests whether another Wii Remote can be registered
 */
inline bool RPSportsRimoconEntryMgr::IsEntryEnabled() const {
    if (RP_GET_INSTANCE(RPSysProjectLocal)->getPack() ==
        RPSysSceneCreator::EPackID_SportsPack) {
        s32 id = RP_GET_INSTANCE(RPSysGameOption)->getNextSceneID();
        if (id == RPSysSceneCreator::ESceneID_RPBsbScene ||
            id == RPSysSceneCreator::ESceneID_RPBoxScene) {
            return mRemoteNum < 2;
        }

        return mRemoteNum < 4;
    }

    return mRemoteNum < 2;
}

/**
 * @brief Tests whether a button can be selected
 *
 * @param button Button index
 */
inline bool RPSportsRimoconEntryMgr::IsButtonEnabled(int button) const {
    if (button == RPSportsLytRimoconEntry::EButton_Entry) {
        return IsEntryEnabled();
    }

    return true;
}

/**
 * @brief Tests whether the selected button can be pressed
 */
inline bool RPSportsRimoconEntryMgr::IsSelectEnabled() const {
    if (mButton == RPSportsLytRimoconEntry::EButton_Entry) {
        return IsEntryEnabled();
    }

    return true;
}

/**
 * @brief Tests whether there are too few Wii Remotes for the selected number
 * of players
 */
inline bool RPSportsRimoconEntryMgr::IsLackRemote(int button) const {
    if (RP_GET_INSTANCE(RPSysProjectLocal)->getPack() ==
        RPSysSceneCreator::EPackID_SportsPack) {
        s32 id = RP_GET_INSTANCE(RPSysGameOption)->getNextSceneID();
        // The players take turns in these games
        if (id == RPSysSceneCreator::ESceneID_RPGolCourseSelectScene ||
            id == RPSysSceneCreator::ESceneID_RPBowScene ||
            id == RPSysSceneCreator::ESceneID_RPSportsTrainingMenuScene) {
            return mRemoteNum == 0;
        }
    }

    return mRemoteNum < button + 1;
}

/**
 * @brief Tests whether the selected number of players must share the Wii
 * Remotes
 */
inline bool RPSportsRimoconEntryMgr::IsShareRemote(int button) const {
    if (RP_GET_INSTANCE(RPSysProjectLocal)->getPack() ==
        RPSysSceneCreator::EPackID_SportsPack) {
        return mRemoteNum < button + 1;
    }

    return false;
}

/**
 * @brief Constructor
 *
 * @param pMenuFrame Menu frame
 * @param pCursor Button cursor
 */
RPSportsRimoconEntryMgr::RPSportsRimoconEntryMgr(
    RPSportsLytMenuFrame* pMenuFrame, RPUtlLytFrameCursor* pCursor)
    : mState(EState_None),
      mpMessage(NULL),
      mpMenuFrame(pMenuFrame),
      mpCursor(pCursor) {
    mIsFourPlayer = IsFourPlayer();
    mpLyt = new RPSportsLytRimoconEntry(mIsFourPlayer);
}

/**
 * @brief Loads the layout
 *
 * @param pArchive Layout archive
 * @param pMessage Common messages
 */
void RPSportsRimoconEntryMgr::Load(EGG::Archive* pArchive,
                                   RPSysMessage* pMessage) {
    mpMessage = pMessage;
    mpLyt->Load(pArchive);
}

/**
 * @brief Goes back to the opening state
 */
void RPSportsRimoconEntryMgr::Reset() {
    mState = EState_In;
    mPrevRemoteNum = 1;
    mRemoteNum = 1;
    mButton = RPSportsLytRimoconEntry::EButton_Player1;
    mPointButton = 6;

    mpMenuFrame->FocusBack(false, -1);
    ChangeCaption(401);
    mpCursor->Reset();
    mpLyt->Reset();
    mpLyt->SetMessage(mpMessage);
}

// TODO: One register differs. The loop counter of ClearButtons (inlined through
// CalcOpenPanel) should be in r30, not r29. Tried: every loop form, the loop in
// CalcOpenPanel or in a static inline helper, "inline" on each callee, and other
// shapes for the loop of UpdateRemoteNum.

/**
 * @brief Updates the current state
 *
 * @param display Whether the scene is fully displayed
 */
void RPSportsRimoconEntryMgr::Calc(bool display) {
    if (mState != EState_ShareWindow && mState != EState_PushPlayer &&
        mState != EState_Out && mState != EState_End) {
        UpdateRemoteNum();
    }

    if (mState == EState_In) {
        CalcIn(display);
    } else if (display) {
        if (mState == EState_Select) {
            CalcSelect();
        } else if (mState == EState_PushEntry) {
            CalcPushEntry();
        } else if (mState == EState_OpenPanel) {
            CalcOpenPanel();
        } else if (mState == EState_Entry) {
            CalcEntry();
        } else if (mState == EState_PushEnd) {
            CalcPushEnd();
        } else if (mState == EState_ClosePanel) {
            CalcClosePanel();
        } else if (mState == EState_LackWindow) {
            CalcLackWindow();
        } else if (mState == EState_ShareWindow) {
            CalcShareWindow();
        } else if (mState == EState_PushPlayer) {
            CalcPushPlayer();
        } else if (mState == EState_Out) {
            CalcOut();
        } else if (mState == EState_End) {
        } else if (mState == EState_PushBack) {
            CalcPushBack();
        }
    }

    if (!IsEntryEnabled()) {
        mpLyt->DisableEntryButton();
    }

    mpLyt->Calc();
    mpCursor->SetTarget(mpLyt->GetButtonPane(mButton));
}

/**
 * @brief Draws the layout
 */
void RPSportsRimoconEntryMgr::Draw() {
    if (mState >= 0 && mState != EState_End) {
        mpLyt->Draw();
    }
}

/**
 * @brief Draws the button cursor
 */
void RPSportsRimoconEntryMgr::DrawCursor() {
    if (mState >= 0 && mState != EState_End) {
        mpCursor->Draw();
    }
}

/**
 * @brief Counts the connected Wii Remotes
 */
void RPSportsRimoconEntryMgr::UpdateRemoteNum() {
    int num = 0;
    mPrevRemoteNum = mRemoteNum;

    for (int i = 0; i < 4; i++) {
        if (static_cast<RPSysCoreController*>(
                EGG_GET_INSTANCE(EGG::CoreControllerMgr)
                    ->getNthController(i))
                ->isCoreBaseDevice()) {
            mpLyt->SetEntry(i, 1);
            num++;
        } else {
            mpLyt->SetEntry(i, 0);
        }
    }

    mRemoteNum = num;
}

/**
 * @brief Updates the opening state
 *
 * @param display Whether the scene is fully displayed
 */
void RPSportsRimoconEntryMgr::CalcIn(bool display) {
    if (!mpLyt->IsPlayingScene() && display) {
        bool useKey = true;
        bool back = false;
        UpdatePointer(&useKey, &back);

        if (useKey && !back) {
            mpCursor->SetEnable(true);
        }

        mState = EState_Select;
    }
}

/**
 * @brief Updates the player count selection
 */
void RPSportsRimoconEntryMgr::CalcSelect() {
    bool useKey = true;
    bool back = false;
    UpdatePointer(&useKey, &back);
    UpdateSelect(useKey, back);
}

/**
 * @brief Waits for the registration button's press animation
 */
void RPSportsRimoconEntryMgr::CalcPushEntry() {
    if (mpLyt->IsFinishedPush()) {
        mpMenuFrame->CloseBack();
        mpLyt->StartEntryPanel(true);
        RP_GET_INSTANCE(RPSndAudioMgr)
            ->startSystemSe("RP_COMMON_SE_WIN_OPEN_01");
        mState = EState_OpenPanel;
    }
}

/**
 * @brief Updates the panel's opening state
 */
void RPSportsRimoconEntryMgr::CalcOpenPanel() {
    if (!mpLyt->IsPlayingEntryPanel()) {
        EGG::Vector2f pos =
            RP_GET_INSTANCE(RPSysCursorDrawMgr)->getActiveCursorPos();

        ClearButtons();

        mButton = RPSportsLytRimoconEntry::EButton_EntryEnd;
        mpLyt->SetButtonState(RPSportsLytRimoconEntry::EButton_EntryEnd,
                              RPSportsLytRimoconEntry::EButtonState_On);
        mpCursor->SetEnable(!mpLyt->IsInsideButton(mButton, pos));

        RPSysCoreController::enableConnection();
        mState = EState_Entry;
    }
}

/**
 * @brief Updates the registration state
 */
void RPSportsRimoconEntryMgr::CalcEntry() {
    EGG::Vector2f pos =
        RP_GET_INSTANCE(RPSysCursorDrawMgr)->getActiveCursorPos();
    int button = -1;

    if (mpLyt->IsInsideButton(RPSportsLytRimoconEntry::EButton_EntryEnd, pos)) {
        button = RPSportsLytRimoconEntry::EButton_EntryEnd;
        mpLyt->SetButtonState(RPSportsLytRimoconEntry::EButton_EntryEnd,
                              RPSportsLytRimoconEntry::EButtonState_On);
        mpCursor->SetEnable(false);
    } else if (mpCursor->IsEnable()) {
        mpLyt->SetButtonState(RPSportsLytRimoconEntry::EButton_EntryEnd,
                              RPSportsLytRimoconEntry::EButtonState_On);
    } else {
        mpLyt->SetButtonState(RPSportsLytRimoconEntry::EButton_EntryEnd,
                              RPSportsLytRimoconEntry::EButtonState_Off);
    }

    if (button >= 0 && mPointButton != button) {
        RPSysCoreController::getActiveController()->rumble(
            RPSysCoreController::cRumblePattern_Cursor);
        PlayCursorSe(pos, false);
    }

    mPointButton = button;

    if (mRemoteNum > mPrevRemoteNum) {
        RP_GET_INSTANCE(RPSndAudioMgr)->startSystemSe("RP_COMMON_SE_SEARCH_01");
    }

    UpdateEntry(button >= 0);
}

/**
 * @brief Waits for the end button's press animation
 */
void RPSportsRimoconEntryMgr::CalcPushEnd() {
    if (mpLyt->IsFinishedPush()) {
        mpMenuFrame->OpenBack();
        mpLyt->StartEntryPanel(false);
        RP_GET_INSTANCE(RPSndAudioMgr)
            ->startSystemSe("RP_COMMON_SE_WIN_CLOSE_01");
        mState = EState_ClosePanel;
    }
}

/**
 * @brief Updates the panel's closing state
 */
void RPSportsRimoconEntryMgr::CalcClosePanel() {
    if (!mpLyt->IsPlayingEntryPanel()) {
        EGG::Vector2f pos =
            RP_GET_INSTANCE(RPSysCursorDrawMgr)->getActiveCursorPos();

        mpLyt->SetButtonState(RPSportsLytRimoconEntry::EButton_EntryEnd,
                              RPSportsLytRimoconEntry::EButtonState_Off);
        mButton = RPSportsLytRimoconEntry::EButton_Entry;
        mpCursor->SetEnable(true);

        for (int i = 0; i < 5; i++) {
            if (mpLyt->IsInsideButton(i, pos)) {
                mButton = i;
                mpCursor->SetEnable(false);
            }
        }

        if (IsSelectEnabled()) {
            mpLyt->SetButtonState(mButton,
                                  RPSportsLytRimoconEntry::EButtonState_On);
        }

        mState = EState_Select;
    }
}

/**
 * @brief Waits for the "not enough Wii Remotes" window
 */
void RPSportsRimoconEntryMgr::CalcLackWindow() {
    if (RP_GET_INSTANCE(RPSysSystemWinMgr)->getResult() ==
        RPSysSystemWinMgr::RESULT_CONTINUE) {
        mState = EState_Select;
    }
}

/**
 * @brief Waits for the "share the Wii Remotes" window
 */
void RPSportsRimoconEntryMgr::CalcShareWindow() {
    if (RP_GET_INSTANCE(RPSysSystemWinMgr)->getResult() ==
        RPSysSystemWinMgr::RESULT_CONTINUE) {
        mpCursor->SetEnable(false);
        mpLyt->SetButtonState(
            mButton, RPSportsLytRimoconEntry::EButtonState_Push);
        PlayDecideSe();
        mState = EState_PushPlayer;
    }
}

/**
 * @brief Waits for a player button's press animation
 */
void RPSportsRimoconEntryMgr::CalcPushPlayer() {
    if (mpLyt->IsFinishedPush()) {
        mpLyt->StartOut();
        ChangeCaption(400);
        mState = EState_Out;
    }
}

/**
 * @brief Updates the closing state
 */
void RPSportsRimoconEntryMgr::CalcOut() {
    if (!mpLyt->IsPlayingScene()) {
        mState = EState_End;
    }
}

/**
 * @brief Waits for the back button's press animation
 */
void RPSportsRimoconEntryMgr::CalcPushBack() {
    if (mpMenuFrame->IsBackNotPushed()) {
        mState = EState_BackEnd;
    }
}

/**
 * @brief Selects the button that the pointer is at
 *
 * @param[in,out] pUseKey Cleared when the pointer is at a button
 * @param[out] pBack Set when the pointer is at the back button
 */
void RPSportsRimoconEntryMgr::UpdatePointer(bool* pUseKey, bool* pBack) {
    EGG::Vector2f pos =
        RP_GET_INSTANCE(RPSysCursorDrawMgr)->getActiveCursorPos();
    int button = -1;

    for (int i = 0; i < 5; i++) {
        if (mpLyt->IsInsideButton(i, pos) && *pUseKey) {
            *pUseKey = false;
            button = i;
            mButton = i;

            if (IsButtonEnabled(i)) {
                mpLyt->SetButtonState(i,
                                      RPSportsLytRimoconEntry::EButtonState_On);
            }
        } else if (i == mButton && mpCursor->IsEnable()) {
            if (IsButtonEnabled(i)) {
                mpLyt->SetButtonState(i,
                                      RPSportsLytRimoconEntry::EButtonState_On);
            }
        } else {
            mpLyt->SetButtonState(i, RPSportsLytRimoconEntry::EButtonState_Off);
        }
    }

    if (mpMenuFrame->IsInsideBack(pos)) {
        *pUseKey = false;
        button = 6;
        *pBack = true;
        mpMenuFrame->FocusBack(true, -1);
    } else {
        mpMenuFrame->FocusBack(false, -1);
    }

    if (!*pUseKey) {
        mpCursor->SetEnable(false);
    }

    if (button >= 0 && button != mPointButton) {
        RPSysCoreController::getActiveController()->rumble(
            RPSysCoreController::cRumblePattern_Cursor);
        PlayCursorSe(pos, button == RPSportsLytRimoconEntry::EButton_Entry);
    }

    mPointButton = button;
}

/**
 * @brief Handles the selection screen's button input
 *
 * @param useKey Whether the pointer is not at any button
 * @param back Whether the pointer is at the back button
 */
void RPSportsRimoconEntryMgr::UpdateSelect(bool useKey, bool back) {
    RPSysCoreController* pController =
        RPSysCoreController::getActiveController();

    const u32 trigs[4] = {
        EGG::cCORE_FSSTICK_UP | EGG::cCORE_BUTTON_UP,
        EGG::cCORE_FSSTICK_RIGHT | EGG::cCORE_BUTTON_RIGHT,
        EGG::cCORE_FSSTICK_DOWN | EGG::cCORE_BUTTON_DOWN,
        EGG::cCORE_FSSTICK_LEFT | EGG::cCORE_BUTTON_LEFT,
    };

    for (int i = 0; i < 4; i++) {
        u32 trig = pController->getCursorTrig();
        if (trig & trigs[i]) {
            if (mpCursor->IsEnable()) {
                int next = sNextButtons[mIsFourPlayer][mButton][i];
                if (mButton != next) {
                    PlayButtonSe(
                        next == RPSportsLytRimoconEntry::EButton_Entry);
                }
                mButton = next;
            } else if (useKey) {
                mpCursor->SetEnable(true);

                if (IsButtonEnabled(mButton)) {
                    mpLyt->SetButtonState(
                        mButton, RPSportsLytRimoconEntry::EButtonState_On);
                }

                PlayButtonSe(
                    mButton == RPSportsLytRimoconEntry::EButton_Entry ? true
                                                                      : false);
            }
            return;
        }
    }

    if (pController->downTrigger(EGG::cCORE_BUTTON_B |
                                 EGG::cCORE_BUTTON_MINUS)) {
        if (mpMenuFrame->IsBackWait()) {
            for (int i = 0; i < 6; i++) {
                mpLyt->SetButtonState(
                    i, RPSportsLytRimoconEntry::EButtonState_Off);
            }

            mpMenuFrame->PushBack(
                RP_GET_INSTANCE(RPSysPlayerMgr)->getSpeakerFlag(-1));
            mpCursor->SetEnable(false);
            mState = EState_PushBack;
        }
    } else if (pController->downTrigger(EGG::cCORE_BUTTON_A)) {
        if (mpCursor->IsEnable() || !useKey) {
            if (back) {
                if (mpMenuFrame->IsBackWait()) {
                    mpMenuFrame->PushBack(
                        RP_GET_INSTANCE(RPSysPlayerMgr)->getSpeakerFlag(-1));
                    mState = EState_PushBack;
                }
            } else if (mButton == RPSportsLytRimoconEntry::EButton_Entry) {
                if (IsButtonEnabled(mButton)) {
                    mpCursor->SetEnable(false);
                    mpLyt->SetButtonState(
                        mButton, RPSportsLytRimoconEntry::EButtonState_Push);
                    PlayDecideSe();
                    mState = EState_PushEntry;
                } else {
                    PlayNgSe();
                }
            } else if (mButton < RPSportsLytRimoconEntry::EButton_Entry) {
                if (IsLackRemote(mButton)) {
                    RPSysSystemWinMgr* pWinMgr =
                        RP_GET_INSTANCE(RPSysSystemWinMgr);
                    wchar_t player[8];
                    RPSysStringUtility::GetStringHalfSizeNumber(mButton + 1,
                                                                player, 8);
                    pWinMgr->setSystemWindow(
                        RPSysSystemWinMgr::E_WINDOW_TYPE_TEXT, 200, NULL, 1,
                        player);
                    pWinMgr->setCursors();
                    mState = EState_LackWindow;
                } else if (IsShareRemote(mButton)) {
                    RPSysSystemWinMgr* pWinMgr =
                        RP_GET_INSTANCE(RPSysSystemWinMgr);
                    wchar_t player[8];
                    RPSysStringUtility::GetStringHalfSizeNumber(mButton + 1,
                                                                player, 8);
                    wchar_t remote[8];
                    RPSysStringUtility::GetStringHalfSizeNumber(mRemoteNum,
                                                                remote, 8);
                    u16 group = mRemoteNum > 1 ? 211 : 210;
                    pWinMgr->setSystemWindow(
                        RPSysSystemWinMgr::E_WINDOW_TYPE_TEXT, group, NULL, 2,
                        remote, player);
                    pWinMgr->setCursors();
                    mState = EState_ShareWindow;
                } else {
                    mpCursor->SetEnable(false);
                    mpLyt->SetButtonState(
                        mButton, RPSportsLytRimoconEntry::EButtonState_Push);
                    PlayDecideSe();
                    mState = EState_PushPlayer;
                }
            }
        }
    }
}

/**
 * @brief Handles the registration panel's button input
 *
 * @param pointed Whether the pointer is at the end button
 */
void RPSportsRimoconEntryMgr::UpdateEntry(bool pointed) {
    RPSysCoreController* pController =
        RPSysCoreController::getActiveController();

    const u32 trigs[4] = {
        EGG::cCORE_FSSTICK_UP | EGG::cCORE_BUTTON_UP,
        EGG::cCORE_FSSTICK_RIGHT | EGG::cCORE_BUTTON_RIGHT,
        EGG::cCORE_FSSTICK_DOWN | EGG::cCORE_BUTTON_DOWN,
        EGG::cCORE_FSSTICK_LEFT | EGG::cCORE_BUTTON_LEFT,
    };

    for (int i = 0; i < 4; i++) {
        u32 trig = pController->getCursorTrig();
        if (trig & trigs[i]) {
            if (!pointed && !mpCursor->IsEnable()) {
                mpCursor->SetEnable(true);
                PlayButtonSe(false);
            }
            return;
        }
    }

    if (pController->downTrigger(EGG::cCORE_BUTTON_A)) {
        if (pointed || mpCursor->IsEnable()) {
            mpCursor->SetEnable(false);
            mpLyt->SetButtonState(RPSportsLytRimoconEntry::EButton_EntryEnd,
                                  RPSportsLytRimoconEntry::EButtonState_Push);
            RPSysCoreController::disableConnection();
            PlayDecideSe();
            mState = EState_PushEnd;
        }
    }
}

/**
 * @brief Changes the menu frame's caption
 *
 * @param id Message group ID (Wii Sports uses one for each sport)
 */
void RPSportsRimoconEntryMgr::ChangeCaption(u32 id) {
    if (RP_GET_INSTANCE(RPSysProjectLocal)->getPack() ==
        RPSysSceneCreator::EPackID_SportsPack) {
        s32 scene = RP_GET_INSTANCE(RPSysGameOption)->getNextSceneID();

        if (scene == RPSysSceneCreator::ESceneID_RPTnsScene) {
            mpMenuFrame->ChangeCaption(402, false, mpMessage, 402, 0, 0);
        } else if (scene == RPSysSceneCreator::ESceneID_RPBsbScene) {
            mpMenuFrame->ChangeCaption(403, false, mpMessage, 403, 0, 0);
        } else if (scene == RPSysSceneCreator::ESceneID_RPBowScene) {
            mpMenuFrame->ChangeCaption(404, false, mpMessage, 404, 0, 0);
        } else if (scene ==
                   RPSysSceneCreator::ESceneID_RPGolCourseSelectScene) {
            mpMenuFrame->ChangeCaption(405, false, mpMessage, 405, 0, 0);
        } else if (scene == RPSysSceneCreator::ESceneID_RPBoxScene) {
            mpMenuFrame->ChangeCaption(406, false, mpMessage, 406, 0, 0);
        } else if (scene ==
                   RPSysSceneCreator::ESceneID_RPSportsTrainingMenuScene) {
            mpMenuFrame->ChangeCaption(407, false, mpMessage, 407, 0, 0);
        } else if (scene ==
                   RPSysSceneCreator::ESceneID_RPSportsPhysicalMenuScene) {
            mpMenuFrame->ChangeCaption(408, false, mpMessage, 408, 0, 0);
        }
    } else {
        mpMenuFrame->ChangeCaption(id, false, mpMessage, id, 0, 0);
    }
}

/**
 * @brief Plays the sound effect of a button that cannot be pressed
 */
void RPSportsRimoconEntryMgr::PlayNgSe() {
    RP_GET_INSTANCE(RPSndAudioMgr)
        ->startSystemSeWithRemote("RP_COMMON_SE_KEY_NG_01_CTSP",
                                  GetSpeakerFlag());
    RP_GET_INSTANCE(RPSndAudioMgr)
        ->startSystemSeWithRemote("RP_COMMON_SE_KEY_NG_01_TVSP",
                                  GetSpeakerFlag());
}

/**
 * @brief Plays the button press sound effect
 */
void RPSportsRimoconEntryMgr::PlayDecideSe() {
    RP_GET_INSTANCE(RPSndAudioMgr)
        ->startSystemSeWithRemote("RP_COMMON_SE_KEY_A_02_CTSP",
                                  GetSpeakerFlag());
    RP_GET_INSTANCE(RPSndAudioMgr)
        ->startSystemSeWithRemote("RP_COMMON_SE_KEY_A_02_TVSP",
                                  GetSpeakerFlag());
}

/**
 * @brief Plays the cursor sound effect at the pointer
 *
 * @param rPos Pointer position
 * @param isEntry Whether the pointer is at the registration button
 */
void RPSportsRimoconEntryMgr::PlayCursorSe(const EGG::Vector2f& rPos,
                                           bool isEntry) {
    nw4r::math::VEC2 pos;
    pos.x = rPos.x / (u16)(EGG::Screen::GetSizeXMax() / 2);
    pos.y = rPos.y / (u16)(EGG::Screen::GetSizeYMax() / 2);

    if (isEntry) {
        RP_GET_INSTANCE(RPSndAudioMgr)
            ->startPointCursorSe("RP_COMMON_SE_KEY_CURSOR_02", pos, 0.5f, 0);
    } else {
        RP_GET_INSTANCE(RPSndAudioMgr)
            ->startPointCursorSe("RP_COMMON_SE_KEY_CURSOR_01", pos, 0.5f, 0);
    }
}

/**
 * @brief Plays the cursor sound effect at the selected button
 *
 * @param isEntry Whether to use the registration button's sound effect
 */
void RPSportsRimoconEntryMgr::PlayButtonSe(bool isEntry) {
    nw4r::lyt::Pane* pPane = mpLyt->GetButtonPane(mButton);
    nw4r::math::VEC2 pos(
        pPane->GetGlobalMtx()._03 / (u16)(EGG::Screen::GetSizeXMax() / 2),
        pPane->GetGlobalMtx()._13 / (u16)(EGG::Screen::GetSizeYMax() / 2));

    if (isEntry) {
        RP_GET_INSTANCE(RPSndAudioMgr)
            ->startPointCursorSe("RP_COMMON_SE_KEY_CURSOR_02", pos, 0.5f, 0);
    } else {
        RP_GET_INSTANCE(RPSndAudioMgr)
            ->startPointCursorSe("RP_COMMON_SE_KEY_CURSOR_01", pos, 0.5f, 0);
    }
}

/**
 * @brief Gets the players whose remotes play the sound effects
 *
 * @return Player flags
 */
u32 RPSportsRimoconEntryMgr::GetSpeakerFlag() {
    return RP_GET_INSTANCE(RPSysPlayerMgr)->getSpeakerFlag(-1);
}

/**
 * @brief Deselects all buttons of the selection screen
 */
void RPSportsRimoconEntryMgr::ClearButtons() {
    for (int i = 0; i < 5; i++) {
        mpLyt->SetButtonState(i, RPSportsLytRimoconEntry::EButtonState_Off);
    }
}

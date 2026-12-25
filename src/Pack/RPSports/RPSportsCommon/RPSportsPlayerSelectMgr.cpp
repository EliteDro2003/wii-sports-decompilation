#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPKernel/RPSysController.h>
#include <Pack/RPKernel/RPSysCursorDrawMgr.h>
#include <Pack/RPKernel/RPSysEffectBase.h>
#include <Pack/RPKernel/RPSysSystemWinMgr.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsKokeshiMgr.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytMenuFrame.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytPlayerSelect.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayerSelectMgr.h>
#include <Pack/RPSystem/RPSysGameOption.h>
#include <Pack/RPSystem/RPSysPlayerMgr.h>
#include <Pack/RPSystem/RPSysProjectLocal.h>
#include <Pack/RPSystem/RPSysSceneMgr.h>
#include <Pack/RPUtility/RPUtlLytFrameCursor.h>
#include <Pack/RPUtility/RPUtlLytFrameCursorCircle.h>

#include <egg/core.h>
#include <egg/gfxe.h>
#include <egg/math.h>

//! Button to select for each tab, button and direction (up, right, down, left).
//! 0 to 2 are the tabs, 3 and 4 the right and left arrow, 5 to 9 the upper row
//! of Miis and 10 to 14 the lower row. A button that points at itself has no
//! neighbor there
static const s32 sMoveTable[3][RPSportsLytPlayerSelect::EButton_Max][4] = {
    {
        {0, 1, 5, 0}, // 0
        {1, 2, 5, 0}, // 1
        {2, 2, 5, 1}, // 2
        {3, 3, 3, 3}, // 3
        {4, 4, 4, 4}, // 4
        {0, 6, 10, 4}, // 5
        {0, 7, 11, 5}, // 6
        {0, 8, 12, 6}, // 7
        {0, 9, 13, 7}, // 8
        {0, 3, 14, 8}, // 9
        {5, 11, 10, 4}, // 10
        {6, 12, 11, 10}, // 11
        {7, 13, 12, 11}, // 12
        {8, 14, 13, 12}, // 13
        {9, 3, 14, 13}, // 14
    },
    {
        {0, 1, 6, 0}, // 0
        {1, 2, 6, 0}, // 1
        {2, 2, 6, 1}, // 2
        {3, 3, 3, 3}, // 3
        {4, 4, 4, 4}, // 4
        {1, 6, 10, 5}, // 5
        {1, 7, 11, 5}, // 6
        {1, 8, 12, 6}, // 7
        {1, 9, 13, 7}, // 8
        {1, 9, 14, 8}, // 9
        {5, 11, 10, 10}, // 10
        {6, 12, 11, 10}, // 11
        {7, 13, 12, 11}, // 12
        {8, 14, 13, 12}, // 13
        {9, 14, 14, 13}, // 14
    },
    {
        {0, 1, 5, 0}, // 0
        {1, 2, 5, 0}, // 1
        {2, 2, 5, 1}, // 2
        {3, 3, 3, 3}, // 3
        {4, 4, 4, 4}, // 4
        {2, 6, 10, 5}, // 5
        {2, 7, 11, 5}, // 6
        {2, 8, 12, 6}, // 7
        {2, 9, 13, 7}, // 8
        {2, 9, 14, 8}, // 9
        {5, 11, 10, 10}, // 10
        {6, 12, 11, 10}, // 11
        {7, 13, 12, 11}, // 12
        {8, 14, 13, 12}, // 13
        {9, 14, 14, 13}, // 14
    },
};

/**
 * @brief Gets the Mii group of the open tab (RPSportsKokeshiMgr::EGroup)
 */
inline int RPSportsPlayerSelectMgr::GetGroup() {
    switch (mTab) {
    case ETab_Wii: {
        return RPSportsKokeshiMgr::EGroup_Official;
    }
    case ETab_Guest: {
        return RPSportsKokeshiMgr::EGroup_Default;
    }
    case ETab_Remote: {
        return RP_GET_CORE_CTRL(mChannel)->getChannelID() +
               RPSportsKokeshiMgr::EGroup_Controller1;
    }
    }

    return RPSportsKokeshiMgr::EGroup_Default;
}

/**
 * @brief Tests whether there is no page to the left
 */
inline bool RPSportsPlayerSelectMgr::IsFirstPage() {
    if (mTab == ETab_Wii) {
        return mpGroups[mTab].page == 0;
    }

    return true;
}

/**
 * @brief Tests whether there is no page to the right
 */
inline bool RPSportsPlayerSelectMgr::IsLastPage() {
    if (mTab == ETab_Wii) {
        return mpGroups[mTab].page >= mpGroups[mTab].pageNum - 1;
    }

    return true;
}

/**
 * @brief Tests whether a player before this one uses the Mii of the selected
 * button
 *
 * @param button Selected button. The Mii itself comes from mButton
 */
inline bool RPSportsPlayerSelectMgr::IsTaken(int button) {
    if (button >= RPSportsLytPlayerSelect::EButton_Face &&
        button < RPSportsLytPlayerSelect::EButton_Max) {
        int group = GetGroup();
        int index = GetMiiIndex(group);
        return mpKokeshiMgr->IsSelected(group, index, mPlayer);
    }

    return false;
}

/**
 * @brief Shows the circle cursor if a tab button is selected
 *
 * @param hide Whether to hide it in any case
 */
inline void RPSportsPlayerSelectMgr::UpdateCursorCircle(bool hide) {
    if (hide) {
        mpCursorCircle->SetEnable(false);
    } else if (mButton >= RPSportsLytPlayerSelect::EButton_Console &&
               mButton <= RPSportsLytPlayerSelect::EButton_Remote) {
        mpCursorCircle->SetEnable(true);
    } else {
        mpCursorCircle->SetEnable(false);
    }
}

/**
 * @brief Shows the name of the selected Mii in the menu frame
 *
 * @param hide Whether to clear the name
 */
void RPSportsPlayerSelectMgr::UpdateName(bool hide) {
    if (hide) {
        mpMenuFrame->SetPlayerName(mpMessage, 0x1C7, 0, L"");
    } else if (mButton >= RPSportsLytPlayerSelect::EButton_Face &&
               mButton <= RPSportsLytPlayerSelect::EButton_Max - 1) {
        int group = GetGroup();
        mpMenuFrame->SetPlayerName(mpMessage, 0x1C7, 0,
                                   mpKokeshiMgr->GetName(
                                       group, GetMiiIndex(group)));
    } else {
        mpMenuFrame->SetPlayerName(mpMessage, 0x1C7, 0, L"");
    }
}

/**
 * @brief Handles the pointer and the buttons of the remote
 */
inline void RPSportsPlayerSelectMgr::CalcSelect() {
    bool canUseCursor = true;
    bool isBack = false;
    CalcPointing(&canUseCursor, &isBack);
    CalcInput(canUseCursor, isBack);
}

/**
 * @brief Gets the remote speaker flag of the player
 */
inline u32 RPSportsPlayerSelectMgr::GetSpeakerFlag() {
    return RP_GET_INSTANCE(RPSysPlayerMgr)->getSpeakerFlag(mPlayer);
}

/**
 * @brief Tests whether the player has to confirm a Mii that is not from the
 * console
 * @details Only the Party Pack goes without it, when two players have a remote
 * each.
 */
static inline bool IsGuestWindowNeeded() {
    if (RP_GET_INSTANCE(RPSysProjectLocal)->getPack() ==
            RPSysSceneCreator::EPackID_PartyPack &&
        RP_GET_INSTANCE(RPSysPlayerMgr)->getPlayerNum() == 2 &&
        RP_GET_INSTANCE(RPSysPlayerMgr)->getRemoteNum() == 2) {
        return false;
    }

    return true;
}

/**
 * @brief Constructor
 *
 * @param pMenuFrame Menu frame
 * @param pCursor Cursor
 * @param pCursorCircle Cursor of the tab buttons
 * @param pKokeshiMgr Mii manager
 */
RPSportsPlayerSelectMgr::RPSportsPlayerSelectMgr(
    RPSportsLytMenuFrame* pMenuFrame, RPUtlLytFrameCursor* pCursor,
    RPUtlLytFrameCursorCircle* pCursorCircle, RPSportsKokeshiMgr* pKokeshiMgr) {
    mpMessage = NULL;
    mState = EState_None;
    mpKokeshiMgr = pKokeshiMgr;
    mpMenuFrame = pMenuFrame;
    mpCursor = pCursor;
    mpCursorCircle = pCursorCircle;

    mpGroups = new Group[GROUP_NUM];
    mpLayout = new RPSportsLytPlayerSelect();

    InitGroups(false, 0);
}

/**
 * @brief Loads the layout
 *
 * @param pArchive Archive holding playerSelect.arc
 * @param pMessage Common messages
 */
void RPSportsPlayerSelectMgr::Load(EGG::Archive* pArchive,
                                   RPSysMessage* pMessage) {
    mpMessage = pMessage;
    mpLayout->Load(pArchive);
}

/**
 * @brief Opens the first page of the console's Miis
 */
inline void RPSportsPlayerSelectMgr::InitWiiGroup() {
    ETab group = ETab_Wii;
    mpGroups[group].isValid = true;
    mpGroups[group].first = 0;
    mpGroups[group].num = mpKokeshiMgr->GetHeadNum(group);
    mpGroups[group].page = 0;
    mpGroups[group].pageNum = (mpGroups[group].num - 1) / PAGE_SIZE + 1;
    mpGroups[group].dispNum =
        mpGroups[group].num < PAGE_SIZE ? mpGroups[group].num : PAGE_SIZE;
}

/**
 * @brief Prepares the selection of the specified player
 * @details The Miis of the remotes stay loaded from one player to the next.
 *
 * @param player Player index
 */
void RPSportsPlayerSelectMgr::Reset(int player) {
    mPlayer = player;
    mChannel = RP_GET_INSTANCE(RPSysPlayerMgr)->getChannel(player);

    InitWiiGroup();

    ETab group = ETab_Guest;
    mpGroups[group].isValid = true;
    mpGroups[group].first = 0;
    mpGroups[group].num = mpKokeshiMgr->GetHeadNum(group);
    mpGroups[group].page = 0;
    mpGroups[group].pageNum = 1;
    mpGroups[group].dispNum = mpKokeshiMgr->GetHeadNum(group);

    SelectStartTab();

    mState = EState_In;
    mWindow = EWindow_None;
    mPointButton = RPSportsLytPlayerSelect::EButton_Max;

    mpMenuFrame->FocusBack(false, -1);
    mpCursor->Reset();
    mpCursorCircle->Reset();

    mpLayout->Reset();
    mpLayout->SetPlayer(mpMessage, mPlayer,
                        RP_GET_INSTANCE(RPSysPlayerMgr)->getPlayerNum() == 1);
    mpLayout->SetButtonState(mTab, RPSportsLytPlayerSelect::EButtonState_Push,
                             true);

    if (mpGroups[GetGroup()].pageNum > 1) {
        mpLayout->ShowArrow(1, true, false);
    }

    mpLayout->SetMessage(mpMessage);
    PlaceMiis(0);

    mpKokeshiMgr->SetVisible(true);
    mpKokeshiMgr->UpdateHighlight(mPlayer);
}

/**
 * @brief Updates the state
 * @details Until the scene has faded in, only EState_In is updated.
 *
 * @param isSceneDisplay Whether the scene has finished fading in
 */
void RPSportsPlayerSelectMgr::Calc(bool isSceneDisplay) {
    if (mState == EState_In) {
        CalcIn(isSceneDisplay);
    } else if (isSceneDisplay) {
        if (mState == EState_Select) {
            CalcSelect();
        } else if (mState == EState_ArrowActive) {
            // The +Control Pad moved to an arrow. Push it without the A Button
            if (mpLayout->IsFinishedActive()) {
                mpLayout->SetButtonState(
                    mButton, RPSportsLytPlayerSelect::EButtonState_Push, false);

                if (mButton == RPSportsLytPlayerSelect::EButton_ArrowR ||
                    mButton == RPSportsLytPlayerSelect::EButton_ArrowL) {
                    StartCursorSe(mButton, NULL);
                }

                mState = EState_ArrowPush;
            }
        } else if (mState == EState_ArrowPush) {
            CalcArrowPush();
        } else if (mState == EState_Slide) {
            CalcSlide();
        } else if (mState == EState_TabPush) {
            if (mpLayout->IsFinishedPush()) {
                mState = EState_Select;
            }
        } else if (mState == EState_TabChange) {
            if (mpLayout->IsFinishedPush()) {
                mpKokeshiMgr->SetVisible(false);

                // Hide the arrows. The second call was probably meant for the
                // left one, which now hides with its animation, not at once
                if (mpGroups[GetGroup()].pageNum == 1) {
                    mpLayout->ShowArrow(1, false, true);
                }
                if (mpGroups[GetGroup()].pageNum == 1) {
                    mpLayout->ShowArrow(1, false, true);
                }

                mpLayout->ShowArrow(1, false, false);
                mpLayout->ShowArrow(0, false, false);
                mState = EState_TabFadeOut;
            }
        } else if (mState == EState_TabFadeOut) {
            CalcTabFadeOut();
        } else if (mState == EState_LoadTextIn) {
            // Load the Miis of the remote, and show a text meanwhile
            if (!mpLayout->IsPlayingText()) {
                mpLayout->StartMoveText();

                if (RP_GET_CORE_CTRL(mChannel)->isCoreBaseDevice()) {
                    mpKokeshiMgr->RequestLoad(
                        RP_GET_CORE_CTRL(mChannel)->getChannelID());
                }

                mState = EState_Load;
            }
        } else if (mState == EState_Load) {
            int channel = RP_GET_CORE_CTRL(mChannel)->getChannelID();

            if (!RP_GET_CORE_CTRL(mChannel)->isCoreBaseDevice() ||
                mpKokeshiMgr->IsFinish(channel)) {
                mpLayout->StartText(false);
                mState = EState_LoadTextOut;
            }
        } else if (mState == EState_LoadTextOut) {
            if (!mpLayout->IsPlayingText()) {
                int channel = RP_GET_CORE_CTRL(mChannel)->getChannelID();

                if (RP_GET_CORE_CTRL(mChannel)->isCoreBaseDevice() &&
                    !mpKokeshiMgr->IsErrorOccured(channel)) {
                    InitGroups(true, channel);

                    if (mpGroups[channel +
                                 RPSportsKokeshiMgr::EGroup_Controller1]
                            .num > 0) {
                        mState = EState_TabFadeInInit;
                    } else {
                        OpenWindow(EWindow_NoRemoteMii);
                    }
                } else {
                    OpenWindow(EWindow_LoadError);
                }
            }
        } else if (mState == EState_TabFadeInInit) {
            CalcTabFadeInInit();
        } else if (mState == EState_TabFadeIn) {
            CalcTabFadeIn();
        } else if (mState == EState_Decide) {
            // A Mii was selected. Hide the layout
            if (mpLayout->IsFinishedPush()) {
                mpKokeshiMgr->SetVisible(false);
                mpMenuFrame->HidePlayer();
                mpLayout->StartOut();
                mState = EState_DecideOut;
            }
        } else if (mState == EState_DecideOut) {
            if (!mpLayout->IsPlayingInOut()) {
                mState = EState_DecideEnd;
            }
        } else if (mState == EState_DecideEnd) {
            ;
        } else if (mState == EState_Back) {
            // The back button was pushed. Hide the layout
            if (mpMenuFrame->IsBackNotPushed()) {
                mpKokeshiMgr->SetVisible(false);
                mpMenuFrame->HidePlayer();
                mpLayout->StartOut();
                mState = EState_BackOut;
            }
        } else if (mState == EState_BackOut) {
            if (!mpLayout->IsPlayingInOut()) {
                mState = EState_BackEnd;
            }
        } else if (mState == EState_BackEnd) {
            ;
        } else if (mState == EState_Window) {
            // Wait for the answer. Two of the windows have only one button
            int result = RP_GET_INSTANCE(RPSysSystemWinMgr)->getResult();

            if (mWindow == EWindow_NoRemoteMii ||
                mWindow == EWindow_LoadError) {
                if (result == RPSysSystemWinMgr::RESULT_CONTINUE) {
                    HandleWindowResult(true);
                }
            } else if (result == RPSysSystemWinMgr::RESULT_LEFT ||
                       result == RPSysSystemWinMgr::RESULT_YES) {
                HandleWindowResult(true);
            } else if (result == RPSysSystemWinMgr::RESULT_RIGHT ||
                       result == RPSysSystemWinMgr::RESULT_NO) {
                HandleWindowResult(false);
            }
        }
    }

    mpLayout->Calc();

    // The cursors follow their buttons
    if (mCursorButton >= 0 &&
        mCursorButton < RPSportsLytPlayerSelect::EButton_Max) {
        mpCursor->SetTarget(mpLayout->GetButtonPane(mCursorButton));
    }

    if (mButton >= RPSportsLytPlayerSelect::EButton_Console &&
        mButton <= RPSportsLytPlayerSelect::EButton_Remote) {
        mpCursorCircle->SetTarget(mpLayout->GetButtonPane(mButton));
    }
}

/**
 * @brief Draws the layout
 */
void RPSportsPlayerSelectMgr::Draw() {
    if (mState < EState_In) {
        return;
    }
    if (mState == EState_DecideEnd) {
        return;
    }
    if (mState == EState_BackEnd) {
        return;
    }

    mpLayout->Draw();
}

/**
 * @brief Draws the parts in front of the Miis
 */
void RPSportsPlayerSelectMgr::DrawFront() {
    if (mState >= EState_In && mState != EState_DecideEnd &&
        mState != EState_BackEnd) {
        mpLayout->DrawArrow();
        mpCursorCircle->Draw();
        mpCursor->Draw();
    }
}

/**
 * @brief Gets the selected Mii
 */
RPSportsPlayerSelectMgr::Selection RPSportsPlayerSelectMgr::GetSelection() {
    Selection selection;
    selection.group = GetGroup();
    selection.index = GetMiiIndex(selection.group);
    return selection;
}

/**
 * @brief Waits for the layout to appear
 * @details Before the fitness test the menu frame shows the player only at the
 * end of this state, otherwise at once.
 *
 * @param isSceneDisplay Whether the scene has finished fading in
 */
void RPSportsPlayerSelectMgr::CalcIn(bool isSceneDisplay) {
    bool canUseCursor = true;
    bool isBack = false;
    CalcPointing(&canUseCursor, &isBack);

    bool isLateFrame = false;
    if (RP_GET_INSTANCE(RPSysProjectLocal)->getPack() ==
            RPSysSceneCreator::EPackID_SportsPack &&
        RP_GET_INSTANCE(RPSysGameOption)->getNextSceneID() ==
            RPSysSceneCreator::ESceneID_RPSportsPhysicalMenuScene) {
        isLateFrame = true;
    } else {
        mpMenuFrame->SetPlayer(mPlayer);
    }

    if (!mpLayout->IsPlayingInOut() && isSceneDisplay) {
        if (canUseCursor && !isBack) {
            mpCursor->SetEnable(true);
        }

        if (isLateFrame) {
            mpMenuFrame->SetPlayer(mPlayer);
        }

        mState = EState_Select;
    }
}

/**
 * @brief Starts to slide the page after an arrow was pushed
 * @details An arrow appears when there is a page on its side, and disappears at
 * the last one.
 */
void RPSportsPlayerSelectMgr::CalcArrowPush() {
    if (mpLayout->IsFinishedPush()) {
        bool wasFirst = IsFirstPage();
        bool wasLast = IsLastPage();

        if (mButton == RPSportsLytPlayerSelect::EButton_ArrowR) {
            mpLayout->StartSlide(true);
            PlaceMiis(1);

            if (mpGroups[GetGroup()].pageNum > 1) {
                if (wasFirst) {
                    mpLayout->ShowArrow(0, true, false);
                }
                if (IsLastPage()) {
                    mpLayout->ShowArrow(1, false, false);
                }
            }
        } else {
            mpLayout->StartSlide(false);
            PlaceMiis(-1);

            if (mpGroups[GetGroup()].pageNum > 1) {
                if (wasLast) {
                    mpLayout->ShowArrow(1, true, false);
                }
                if (IsFirstPage()) {
                    mpLayout->ShowArrow(0, false, false);
                }
            }
        }

        mState = EState_Slide;
    }
}

/**
 * @brief Selects a button after the page has slid
 * @details The button under the pointer has priority over GetSlideButton.
 */
void RPSportsPlayerSelectMgr::CalcSlide() {
    if (!mpLayout->IsPlayingSlide()) {
        mpLayout->StopSlide(true);
        PlaceMiis(0);

        EGG::Vector2f pos =
            RP_GET_INSTANCE(RPSysCursorDrawMgr)
                ->getPlayerCursorPos(
                    static_cast<RPSysCursorDrawMgr::EPlayer>(mPlayer));

        for (int i = 0; i < RPSportsLytPlayerSelect::EButton_Max; i++) {
            mpLayout->SetButtonState(
                i, RPSportsLytPlayerSelect::EButtonState_Idle, false);
        }

        mCursorButton = mButton = GetSlideButton();
        mpCursor->SetEnable(true);

        for (int i = 0; i < RPSportsLytPlayerSelect::EButton_Max; i++) {
            if (IsUsableButton(i) && mpLayout->IsInsideButton(i, pos)) {
                mButton = i;
                mpCursor->SetEnable(false);
            }
        }

        if (!IsTaken(mButton)) {
            mpLayout->SetButtonState(
                mButton, RPSportsLytPlayerSelect::EButtonState_Active, false);
        }

        if (mButton != RPSportsLytPlayerSelect::EButton_ArrowR &&
            mButton != RPSportsLytPlayerSelect::EButton_ArrowL) {
            mCursorButton = mButton;
        }

        mState = EState_Select;
    }
}

/**
 * @brief Waits for the Miis of the old tab to disappear, then opens the new one
 * @details The first time, the Miis of a remote have to be loaded. A window
 * opens if the console or the remote has no Miis.
 */
void RPSportsPlayerSelectMgr::CalcTabFadeOut() {
    if (mpKokeshiMgr->GetAlpha() == 0) {
        for (int i = 0; i < GROUP_NUM; i++) {
            mpKokeshiMgr->HideGroup(i);
        }

        for (int i = 0; i < RPSportsLytPlayerSelect::EButton_Max; i++) {
            mpLayout->SetButtonState(
                i, RPSportsLytPlayerSelect::EButtonState_Idle, false);
        }

        if (mButton == RPSportsLytPlayerSelect::EButton_Console) {
            if (mpGroups[mButton].num > 0) {
                mState = EState_TabFadeInInit;
            } else {
                OpenWindow(EWindow_NoWiiMii);
            }
        } else if (mButton == RPSportsLytPlayerSelect::EButton_Guest) {
            mState = EState_TabFadeInInit;
        } else {
            int group = RP_GET_CORE_CTRL(mChannel)->getChannelID() +
                        RPSportsKokeshiMgr::EGroup_Controller1;

            if (mpGroups[group].isValid) {
                if (mpGroups[group].num > 0) {
                    mState = EState_TabFadeInInit;
                } else {
                    OpenWindow(EWindow_NoRemoteMii);
                }
            } else {
                mpLayout->StartText(true);
                mState = EState_LoadTextIn;
            }
        }
    }
}

/**
 * @brief Sets up the Miis of the new tab
 * @details Selects a free Mii, or the tab button if there are no Miis.
 */
void RPSportsPlayerSelectMgr::CalcTabFadeInInit() {
    PlaceMiis(0);
    mpKokeshiMgr->SetVisible(true);

    if (!IsFirstPage()) {
        mpLayout->ShowArrow(0, true, false);
    }
    if (!IsLastPage()) {
        mpLayout->ShowArrow(1, true, false);
    }

    if (mpGroups[GetGroup()].num > 0) {
        mCursorButton = mButton = GetFreeButton();
    } else {
        mCursorButton = mButton = mTab;
        mpLayout->SetButtonState(
            mButton, RPSportsLytPlayerSelect::EButtonState_Active, false);

        for (int i = RPSportsLytPlayerSelect::EButton_Face;
             i < RPSportsLytPlayerSelect::EButton_Max; i++) {
            mpLayout->SetButtonState(
                i, RPSportsLytPlayerSelect::EButtonState_Idle, false);
        }
    }

    mState = EState_TabFadeIn;
}

/**
 * @brief Selects a button after the Miis of the new tab have appeared
 * @details The button under the pointer has priority over the free Mii.
 */
void RPSportsPlayerSelectMgr::CalcTabFadeIn() {
    if (mpKokeshiMgr->GetAlpha() == 255) {
        GetGroup();

        EGG::Vector2f pos =
            RP_GET_INSTANCE(RPSysCursorDrawMgr)
                ->getPlayerCursorPos(
                    static_cast<RPSysCursorDrawMgr::EPlayer>(mPlayer));

        mpCursor->SetEnable(true);

        for (int i = 0; i < RPSportsLytPlayerSelect::EButton_Max; i++) {
            if (IsUsableButton(i) && mpLayout->IsInsideButton(i, pos)) {
                mButton = i;
                mpCursor->SetEnable(false);
            }
        }

        if (!IsTaken(mButton)) {
            mpLayout->SetButtonState(
                mButton, RPSportsLytPlayerSelect::EButtonState_Active, false);
        }

        if (mButton != RPSportsLytPlayerSelect::EButton_ArrowR &&
            mButton != RPSportsLytPlayerSelect::EButton_ArrowL) {
            mCursorButton = mButton;
        }

        mState = EState_Select;
    }
}

/**
 * @brief Opens a system window
 * @details Only the player who selects can answer it.
 *
 * @param window Window (EWindow)
 */
void RPSportsPlayerSelectMgr::OpenWindow(int window) {
    RPSysSystemWinMgr* pWinMgr = RP_GET_INSTANCE(RPSysSystemWinMgr);

    if (window == EWindow_Guest) {
        if (RP_GET_INSTANCE(RPSysProjectLocal)->getPack() ==
            RPSysSceneCreator::EPackID_SportsPack) {
            pWinMgr->setSystemWindow(RPSysSystemWinMgr::E_WINDOW_TYPE_TEXT,
                                     0x104, NULL, 0);
            pWinMgr->setDefaultCursor(RPSysSystemWinMgr::BUTTON_LEFT);
        } else {
            pWinMgr->setSystemWindow(RPSysSystemWinMgr::E_WINDOW_TYPE_TEXT,
                                     0x105, NULL, 0);
            pWinMgr->setDefaultCursor(RPSysSystemWinMgr::BUTTON_LEFT);
        }
    } else if (window == EWindow_NoRemoteMii) {
        pWinMgr->setSystemWindow(RPSysSystemWinMgr::E_WINDOW_TYPE_TEXT, 0xFB,
                                 NULL, 0);
    } else if (window == EWindow_NoWiiMii) {
        pWinMgr->setSystemWindow(RPSysSystemWinMgr::E_WINDOW_TYPE_TEXT, 0xFA,
                                 NULL, 0);
        pWinMgr->setDefaultCursor(RPSysSystemWinMgr::BUTTON_LEFT);
    } else if (window == EWindow_LoadError) {
        pWinMgr->setSystemWindow(RPSysSystemWinMgr::E_WINDOW_TYPE_TEXT, 0xA1,
                                 NULL, 0);
    }

    pWinMgr->setPlayerSeparate(
        static_cast<RPSysCursorDrawMgr::EPlayer>(mPlayer));

    mWindow = window;
    mState = EState_Window;
}

/**
 * @brief Continues after a system window was closed
 * @details "To Wii Menu" in the window about a console without Miis leaves the
 * game.
 *
 * @param yes Whether the left or the only button was selected
 */
void RPSportsPlayerSelectMgr::HandleWindowResult(bool yes) {
    if (mWindow == EWindow_Guest) {
        if (yes) {
            mpLayout->SetButtonState(
                mButton, RPSportsLytPlayerSelect::EButtonState_Push, false);
            mpCursor->SetEnable(false);
            StartDecideEffect(mPlayer, mButton);
            mState = EState_Decide;
        } else {
            mState = EState_Select;
        }
    } else if (mWindow == EWindow_NoRemoteMii) {
        mState = EState_TabFadeInInit;
    } else if (mWindow == EWindow_NoWiiMii) {
        if (yes) {
            mState = EState_TabFadeInInit;
        } else {
            RP_GET_INSTANCE(RPSysSceneMgr)->returnToMenu(false);
            mState = EState_ReturnToMenu;
        }
    } else if (mWindow == EWindow_LoadError) {
        mState = EState_TabFadeInInit;
    }
}

/**
 * @brief Selects the button at which the player is pointing
 * @details Pointing at a button turns the +Control Pad cursor off. A new button
 * under the pointer plays a sound and lets the remote rumble.
 *
 * @param[in,out] pCanUseCursor Set to false if the pointer is on a button.
 * Callers start with true
 * @param[in,out] pIsBack Set to true if the pointer is on the back button.
 * Callers start with false
 */
void RPSportsPlayerSelectMgr::CalcPointing(bool* pCanUseCursor,
                                           bool* pIsBack) {
    EGG::Vector2f pos = RP_GET_INSTANCE(RPSysCursorDrawMgr)
                            ->getPlayerCursorPos(
                                static_cast<RPSysCursorDrawMgr::EPlayer>(
                                    mPlayer));
    int pointButton = -1;

    for (int i = 0; i < RPSportsLytPlayerSelect::EButton_Max; i++) {
        if (IsUsableButton(i)) {
            if (mpLayout->IsInsideButton(i, pos) && *pCanUseCursor) {
                *pCanUseCursor = false;
                pointButton = i;
                mButton = i;

                if (!IsTaken(i)) {
                    mpLayout->SetButtonState(
                        i, RPSportsLytPlayerSelect::EButtonState_Active, false);
                }
            } else if (i == mButton && mpCursor->IsEnable()) {
                if (!IsTaken(mButton)) {
                    mpLayout->SetButtonState(
                        i, RPSportsLytPlayerSelect::EButtonState_Active, false);
                }
            } else {
                mpLayout->SetButtonState(
                    i, RPSportsLytPlayerSelect::EButtonState_Idle, false);
            }
        } else {
            mpLayout->SetButtonState(
                i, RPSportsLytPlayerSelect::EButtonState_Idle, false);
        }
    }

    if (mpMenuFrame->IsInsideBack(pos)) {
        *pCanUseCursor = false;
        pointButton = RPSportsLytPlayerSelect::EButton_Max;
        *pIsBack = true;
        mpMenuFrame->FocusBack(true, -1);
    } else {
        mpMenuFrame->FocusBack(false, -1);
    }

    if (!*pCanUseCursor) {
        mpCursor->SetEnable(false);
    }

    if (mButton != RPSportsLytPlayerSelect::EButton_ArrowR &&
        mButton != RPSportsLytPlayerSelect::EButton_ArrowL) {
        mCursorButton = mButton;
    }

    if (pointButton >= 0 && pointButton != mPointButton) {
        s32 channel = RP_GET_INSTANCE(RPSysCursorDrawMgr)
                          ->getPlayerCursorChannel(
                              static_cast<RPSysCursorDrawMgr::EPlayer>(
                                  mPlayer));
        RP_GET_CORE_CTRL(channel)->rumble(
            RPSysCoreController::cRumblePattern_Cursor);

        if (mButton != RPSportsLytPlayerSelect::EButton_ArrowR &&
            mButton != RPSportsLytPlayerSelect::EButton_ArrowL) {
            StartCursorSe(mButton, &pos);
        } else {
            StartCursorSe(RPSportsLytPlayerSelect::EButton_Face, &pos);
        }
    }

    mPointButton = pointButton;
}

/**
 * @brief Handles the buttons of the remote
 *
 * @param canUseCursor Whether the +Control Pad cursor may be used, because the
 * pointer is on no button
 * @param isBack Whether the player is pointing at the back button
 */
void RPSportsPlayerSelectMgr::CalcInput(bool canUseCursor, bool isBack) {
    const u32 buttonMasks[4] = {
        EGG::cCORE_BUTTON_UP | EGG::cCORE_FSSTICK_UP,
        EGG::cCORE_BUTTON_RIGHT | EGG::cCORE_FSSTICK_RIGHT,
        EGG::cCORE_BUTTON_DOWN | EGG::cCORE_FSSTICK_DOWN,
        EGG::cCORE_BUTTON_LEFT | EGG::cCORE_FSSTICK_LEFT,
    };

    // +Control Pad. The first press only brings back the cursor
    for (int i = 0; i < 4; i++) {
        u32 trig = RP_GET_CORE_CTRL(mChannel)->getCursorTrig();

        if (trig & buttonMasks[i]) {
            if (mpCursor->IsEnable()) {
                int next = sMoveTable[mTab][mButton][i];

                if (IsUsableButton(next)) {
                    if (mButton != next &&
                        next != RPSportsLytPlayerSelect::EButton_ArrowR &&
                        next != RPSportsLytPlayerSelect::EButton_ArrowL) {
                        StartCursorSe(next, NULL);
                    }

                    if (next == RPSportsLytPlayerSelect::EButton_ArrowR ||
                        next == RPSportsLytPlayerSelect::EButton_ArrowL) {
                        // An arrow is pushed at once
                        mButton = next;

                        for (int j = 0;
                             j < RPSportsLytPlayerSelect::EButton_Max; j++) {
                            mpLayout->SetButtonState(
                                j, RPSportsLytPlayerSelect::EButtonState_Idle,
                                false);
                        }
                        mpLayout->SetButtonState(
                            mButton,
                            RPSportsLytPlayerSelect::EButtonState_Active,
                            false);

                        mpCursor->SetEnable(false);
                        mState = EState_ArrowActive;
                    } else if (mButton <
                                   RPSportsLytPlayerSelect::EButton_ArrowR &&
                               next > RPSportsLytPlayerSelect::EButton_ArrowL) {
                        // From the tabs down to the Miis
                        mCursorButton = mButton = GetFreeButton();
                    } else {
                        mCursorButton = mButton = next;
                    }
                }
            } else {
                mButton = mCursorButton;

                if (canUseCursor) {
                    mpCursor->SetEnable(true);

                    for (int j = 0; j < RPSportsLytPlayerSelect::EButton_Max;
                         j++) {
                        mpLayout->SetButtonState(
                            j, RPSportsLytPlayerSelect::EButtonState_Idle,
                            false);
                    }
                    mpLayout->SetButtonState(
                        mCursorButton,
                        RPSportsLytPlayerSelect::EButtonState_Active, false);

                    StartCursorSe(mCursorButton, NULL);
                }
            }

            UpdateCursorCircle(false);
            UpdateName(false);
            return;
        }
    }

    // Name and tab cursor, if a button is selected
    if ((!canUseCursor && !isBack) || mpCursor->IsEnable()) {
        UpdateCursorCircle(false);
        UpdateName(false);
    } else {
        UpdateCursorCircle(true);
        UpdateName(true);
    }

    // B and the - Button go back
    if (RP_GET_CORE_CTRL(mChannel)->downTrigger(EGG::cCORE_BUTTON_B |
                                                EGG::cCORE_BUTTON_MINUS)) {
        if (mpMenuFrame->IsBackWait()) {
            for (int i = 0; i < RPSportsLytPlayerSelect::EButton_Max; i++) {
                mpLayout->SetButtonState(
                    i, RPSportsLytPlayerSelect::EButtonState_Idle, false);
            }

            mpMenuFrame->PushBack(RP_GET_INSTANCE(RPSysPlayerMgr)
                                      ->getSpeakerFlag(mPlayer));
            mpCursor->SetEnable(false);
            mpCursorCircle->SetEnable(false);
            mState = EState_Back;
        }
    } else if (RP_GET_CORE_CTRL(mChannel)->downTrigger(EGG::cCORE_BUTTON_A)) {
        // A pushes the selected button
        if (mpCursor->IsEnable() || !canUseCursor) {
            if (isBack) {
                if (mpMenuFrame->IsBackWait()) {
                    mpMenuFrame->PushBack(RP_GET_INSTANCE(RPSysPlayerMgr)
                                              ->getSpeakerFlag(mPlayer));
                    mpCursor->SetEnable(false);
                    mState = EState_Back;
                }
            } else if (mButton < RPSportsLytPlayerSelect::EButton_ArrowR) {
                // Tab
                mpLayout->SetButtonState(
                    mButton, RPSportsLytPlayerSelect::EButtonState_Push, false);

                RP_GET_INSTANCE(RPSndAudioMgr)
                    ->startSystemSeWithRemote("RP_COMMON_SE_KEY_A_03_CTSP",
                                              GetSpeakerFlag());
                RP_GET_INSTANCE(RPSndAudioMgr)
                    ->startSystemSeWithRemote("RP_COMMON_SE_KEY_A_03_TVSP",
                                              GetSpeakerFlag());

                if (mButton == mTab) {
                    int group = GetGroup();

                    if (mpGroups[group].isValid) {
                        if (mpGroups[group].num == 0) {
                            if (mButton ==
                                RPSportsLytPlayerSelect::EButton_Console) {
                                OpenWindow(EWindow_NoWiiMii);
                            } else {
                                OpenWindow(EWindow_NoRemoteMii);
                            }
                        } else {
                            mState = EState_TabPush;
                        }
                    } else {
                        // Miis of the remote are not loaded. Try again
                        mpCursor->SetEnable(false);
                        mState = EState_TabChange;
                    }
                } else {
                    mpLayout->SetButtonState(
                        mTab, RPSportsLytPlayerSelect::EButtonState_Idle, true);
                    mTab = mButton;
                    mpCursor->SetEnable(false);
                    mState = EState_TabChange;
                }
            } else if (mButton < RPSportsLytPlayerSelect::EButton_Face) {
                // Arrow
                mpLayout->SetButtonState(
                    mButton, RPSportsLytPlayerSelect::EButtonState_Push, false);
                StartCursorSe(mButton, NULL);
                mState = EState_ArrowPush;
            } else if (mButton < RPSportsLytPlayerSelect::EButton_Max) {
                // Mii. Another player may have taken it
                if (mTab == ETab_Wii) {
                    if (IsTaken(mButton)) {
                        RP_GET_INSTANCE(RPSndAudioMgr)
                            ->startSystemSeWithRemote(
                                "RP_COMMON_SE_KEY_NG_01_CTSP",
                                GetSpeakerFlag());
                        RP_GET_INSTANCE(RPSndAudioMgr)
                            ->startSystemSeWithRemote(
                                "RP_COMMON_SE_KEY_NG_01_TVSP",
                                GetSpeakerFlag());
                    } else {
                        mpLayout->SetButtonState(
                            mButton, RPSportsLytPlayerSelect::EButtonState_Push,
                            false);
                        mpCursor->SetEnable(false);
                        StartDecideEffect(mPlayer, mButton);
                        mState = EState_Decide;
                    }
                } else {
                    if (IsTaken(mButton)) {
                        RP_GET_INSTANCE(RPSndAudioMgr)
                            ->startSystemSeWithRemote(
                                "RP_COMMON_SE_KEY_NG_01_CTSP",
                                GetSpeakerFlag());
                        RP_GET_INSTANCE(RPSndAudioMgr)
                            ->startSystemSeWithRemote(
                                "RP_COMMON_SE_KEY_NG_01_TVSP",
                                GetSpeakerFlag());
                    } else if (IsGuestWindowNeeded()) {
                        OpenWindow(EWindow_Guest);
                    } else {
                        mpLayout->SetButtonState(
                            mButton, RPSportsLytPlayerSelect::EButtonState_Push,
                            false);
                        mpCursor->SetEnable(false);
                        StartDecideEffect(mPlayer, mButton);
                        mState = EState_Decide;
                    }
                }
            }
        }

        UpdateCursorCircle(isBack || !mpCursor->IsEnable());
    }
}

/**
 * @brief Sets up the Mii groups of the remotes
 *
 * @param add Whether to set up one loaded group instead of clearing them all
 * @param channel Channel of the remote to add
 */
void RPSportsPlayerSelectMgr::InitGroups(bool add, int channel) {
    if (add) {
        int group = channel + RPSportsKokeshiMgr::EGroup_Controller1;

        if (!mpGroups[group].isValid) {
            mpGroups[group].isValid = true;
            mpGroups[group].first = 0;
            mpGroups[group].num = mpKokeshiMgr->GetHeadNum(group);
            mpGroups[group].page = 0;
            mpGroups[group].pageNum = 1;
            mpGroups[group].dispNum = mpKokeshiMgr->GetHeadNum(group);
        }
    } else {
        for (int i = RPSportsKokeshiMgr::EGroup_Controller1; i < GROUP_NUM;
             i++) {
            mpGroups[i].isValid = false;
            mpGroups[i].first = 0;
            mpGroups[i].num = 0;
            mpGroups[i].page = 0;
            mpGroups[i].pageNum = 1;
            mpGroups[i].dispNum = 0;
        }
    }
}

/**
 * @brief Places the Miis of the console on the layout
 * @details While the page slides, the Miis of the old and of the new page are
 * shown. The call with 0 after the slide hides all others.
 *
 * @param direction Direction of the slide: 1 to the next page, -1 to the
 * previous one, 0 if the page does not slide
 */
inline void RPSportsPlayerSelectMgr::PlaceWii(int direction) {
    nw4r::lyt::Pane* pModelPane;
    int i;
    int index = mpGroups[mTab].first;
    int button = 0;
    int dispNum = mpGroups[mTab].dispNum;
    int num = mpGroups[mTab].num;
    int end;

    if (direction == -1) {
        end = index + dispNum;
        index -= PAGE_SIZE;
        mpGroups[mTab].first = index;
        mpGroups[mTab].dispNum = PAGE_SIZE;
        mpGroups[mTab].page--;
    } else if (direction == 1) {
        if (index + PAGE_SIZE * 2 < num) {
            num = index + PAGE_SIZE * 2;
        }
        end = num;
        mpGroups[mTab].first = index + PAGE_SIZE;
        mpGroups[mTab].dispNum = end - PAGE_SIZE - index;
        mpGroups[mTab].page++;
    } else {
        end = index + dispNum;

        for (i = 0; i < index; i++) {
            mpKokeshiMgr->Hide(mTab, i);
        }
        for (i = end; i < num; i++) {
            mpKokeshiMgr->Hide(mTab, i);
        }
    }

    for (; index < end; button++, index++) {
        pModelPane = mpLayout->GetModelPane(button);
        nw4r::lyt::Pane* pFacePane = mpLayout->GetFacePane(button);
        mpKokeshiMgr->Show(pModelPane, pFacePane, mTab, index);
    }
}

/**
 * @brief Places the Miis of the open tab on the layout
 * @details The six guests use the middle three places of each row.
 *
 * @param direction Direction of the slide: 1 to the next page, -1 to the
 * previous one, 0 if the page does not slide
 */
// MATCH: The registers of the last loop need GetMiiNum and "group" as s32.
void RPSportsPlayerSelectMgr::PlaceMiis(int direction) {
    if (mTab == ETab_Wii) {
        PlaceWii(direction);
    } else if (mTab == ETab_Guest) {
        mpGroups[mTab].first = 0;
        int index = 0;

        for (int i = 1; i < 4; i++, index++) {
            nw4r::lyt::Pane* pModelPane = mpLayout->GetModelPane(i);
            nw4r::lyt::Pane* pFacePane = mpLayout->GetFacePane(i);
            mpKokeshiMgr->Show(pModelPane, pFacePane, mTab, index);
        }
        for (int i = 6; i < 9; i++, index++) {
            nw4r::lyt::Pane* pModelPane = mpLayout->GetModelPane(i);
            nw4r::lyt::Pane* pFacePane = mpLayout->GetFacePane(i);
            mpKokeshiMgr->Show(pModelPane, pFacePane, mTab, index);
        }
    } else {
        s32 group = GetGroup();
        mpGroups[group].first = 0;

        for (int i = 0; i < GetMiiNum(group); i++) {
            nw4r::lyt::Pane* pModelPane = mpLayout->GetModelPane(i);
            nw4r::lyt::Pane* pFacePane = mpLayout->GetFacePane(i);
            mpKokeshiMgr->Show(pModelPane, pFacePane, group, i);
        }
    }
}

/**
 * @brief Opens the first tab and selects a Mii
 * @details It is the console tab, or the guest tab if the players before this
 * one have taken every Mii of the console.
 */
void RPSportsPlayerSelectMgr::SelectStartTab() {
    int num = 0;

    for (int i = 0; i < mPlayer; i++) {
        RPSportsKokeshiMgr::Entry entry = *mpKokeshiMgr->GetEntry(i);

        if (entry.group == RPSportsKokeshiMgr::EGroup_Official ||
            entry.dataSource == RFLDataSource_Official) {
            num++;
        }
    }

    if (mpGroups[RPSportsKokeshiMgr::EGroup_Official].num > num) {
        mTab = ETab_Wii;
    } else {
        mTab = ETab_Guest;
    }

    mCursorButton = mButton = GetFreeButton();
}

/**
 * @brief Tests whether a button can be selected
 * @details The tabs always can. An arrow needs a page on its side, and a Mii
 * button needs a Mii.
 *
 * @param button Button (EButton)
 */
bool RPSportsPlayerSelectMgr::IsUsableButton(int button) {
    if (button == RPSportsLytPlayerSelect::EButton_Console) {
        return true;
    }
    if (button == RPSportsLytPlayerSelect::EButton_Guest) {
        return true;
    }
    if (button == RPSportsLytPlayerSelect::EButton_Remote) {
        return true;
    }
    if (button < RPSportsLytPlayerSelect::EButton_ArrowR) {
        return true;
    }

    if (button == RPSportsLytPlayerSelect::EButton_ArrowR) {
        return !IsLastPage();
    }
    if (button == RPSportsLytPlayerSelect::EButton_ArrowL) {
        return !IsFirstPage();
    }

    if (mTab == ETab_Wii) {
        return mpGroups[RPSportsKokeshiMgr::EGroup_Official].dispNum +
                   RPSportsLytPlayerSelect::EButton_Face - button >
               0;
    }
    if (mTab == ETab_Guest) {
        // Middle three buttons of each row
        return (button >= 6 && button < 9) || (button >= 11 && button < 14);
    }

    int group = RP_GET_CORE_CTRL(mChannel)->getChannelID() +
                RPSportsKokeshiMgr::EGroup_Controller1;
    return button - RPSportsLytPlayerSelect::EButton_Face <
           mpGroups[group].dispNum;
}

/**
 * @brief Gets the index of the selected Mii in its group
 *
 * @param group Mii group of the open tab
 * @return Mii index, or -1 if a guest button is not selected. The other groups
 * do not check the button
 */
int RPSportsPlayerSelectMgr::GetMiiIndex(int group) {
    if (group == RPSportsKokeshiMgr::EGroup_Default) {
        if (mButton > 5 && mButton < 9) {
            return mButton - 6;
        }
        if (mButton > 10 && mButton < 14) {
            return mButton - 8;
        }
        return -1;
    }

    return mButton + mpGroups[group].page * PAGE_SIZE -
           RPSportsLytPlayerSelect::EButton_Face;
}

/**
 * @brief Gets the first button whose Mii is not in use
 * @details Looks only at the first four Miis of the page. The players before
 * this one use at most three.
 *
 * @return Button, or the first Mii button if none of them is free
 */
int RPSportsPlayerSelectMgr::GetFreeButton() {
    int group = GetGroup();

    for (int i = 0; i < 4; i++) {
        int index = i + mpGroups[group].page * PAGE_SIZE;

        if (i < mpGroups[group].dispNum &&
            !mpKokeshiMgr->IsSelected(group, index, mPlayer)) {
            if (group == RPSportsKokeshiMgr::EGroup_Default) {
                return i < 3 ? i + 6 : 11;
            }

            return i + RPSportsLytPlayerSelect::EButton_Face;
        }
    }

    int button = RPSportsLytPlayerSelect::EButton_Face;
    if (group == RPSportsKokeshiMgr::EGroup_Default) {
        button = 6;
    }
    return button;
}

/**
 * @brief Gets the button to select after the page has slid
 * @details It is on the side where the new page came in: the last button of a
 * row after the left arrow, the first after the right arrow. The row stays the
 * same if it has Miis.
 *
 * @bug The test for the left arrow leaves out the last lower button (14). If it
 * was selected last, the cursor goes to the upper row. This needs the pointer
 * on the arrow, because the +Control Pad reaches it only from buttons 5 and 10.
 */
int RPSportsPlayerSelectMgr::GetSlideButton() {
    if (mButton == RPSportsLytPlayerSelect::EButton_ArrowL) {
        if (mCursorButton >= 10 && mCursorButton < 14) {
            return 14;
        }
        return 9;
    }

    if (mButton == RPSportsLytPlayerSelect::EButton_ArrowR) {
        if (mCursorButton >= 10 && mCursorButton <= 14) {
            return mpGroups[GetGroup()].dispNum <= 5 ? 5 : 10;
        }
        return 5;
    }

    return 5;
}

/**
 * @brief Plays the effect and the sound of a selected Mii
 *
 * @param player Player index
 * @param button Button (EButton)
 */
void RPSportsPlayerSelectMgr::StartDecideEffect(int player, int button) {
    const char* names[4] = {
        "Seq_choice_mii_blue",
        "Seq_choice_mii_red",
        "Seq_choice_mii_green",
        "Seq_choice_mii_yellow",
    };

    RPSysEffect effect(names[player], 3, 0);
    effect.create();

    EGG::Vector2f facePos = mpLayout->GetFacePos(button);
    effect.setPos(nw4r::math::VEC3(facePos.x, facePos.y, 0.0f));
    effect.update();

    RP_GET_INSTANCE(RPSndAudioMgr)
        ->startSystemSeWithRemote("RP_COMMON_SE_KEY_A_02_CTSP",
                                  GetSpeakerFlag());
    RP_GET_INSTANCE(RPSndAudioMgr)
        ->startSystemSeWithRemote("RP_COMMON_SE_KEY_A_02_TVSP",
                                  GetSpeakerFlag());
}

/**
 * @brief Plays the sound for moving to a tab or a Mii, or for pushing an arrow
 *
 * @param button Button (EButton)
 * @param pPos Cursor position, or NULL to use the position of the button
 */
void RPSportsPlayerSelectMgr::StartCursorSe(int button,
                                            const EGG::Vector2f* pPos) {
    EGG::Vector2f pos;

    if (pPos != NULL) {
        pos.x = pPos->x / (u16)(EGG::Screen::GetSizeXMax() / 2);
        pos.y = pPos->y / (u16)(EGG::Screen::GetSizeYMax() / 2);
    } else {
        nw4r::lyt::Pane* pPane = mpLayout->GetButtonPane(button);
        pos.set(pPane->GetGlobalMtx()._03 /
                    (u16)(EGG::Screen::GetSizeXMax() / 2),
                pPane->GetGlobalMtx()._13 /
                    (u16)(EGG::Screen::GetSizeYMax() / 2));
    }

    if (button < RPSportsLytPlayerSelect::EButton_ArrowR) {
        RP_GET_INSTANCE(RPSndAudioMgr)
            ->startPointCursorSe("RP_COMMON_SE_KEY_CURSOR_02", pos, 0.5f, 0);
    } else if (button < RPSportsLytPlayerSelect::EButton_Face) {
        RP_GET_INSTANCE(RPSndAudioMgr)
            ->startSystemSeWithRemote("RP_COMMON_SE_KEY_A_04_CTSP",
                                      GetSpeakerFlag());
        RP_GET_INSTANCE(RPSndAudioMgr)
            ->startSystemSeWithRemote("RP_COMMON_SE_KEY_A_04_TVSP",
                                      GetSpeakerFlag());
    } else {
        RP_GET_INSTANCE(RPSndAudioMgr)
            ->startPointCursorSe("RP_COMMON_SE_KEY_CURSOR_05", pos, 0.5f, 0);
    }
}

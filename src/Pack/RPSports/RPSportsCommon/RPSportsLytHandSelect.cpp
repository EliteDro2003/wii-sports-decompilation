#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPKernel/RPSysController.h>
#include <Pack/RPKernel/RPSysCursorDrawMgr.h>
#include <Pack/RPKernel/RPSysLayout.h>
#include <Pack/RPKernel/RPSysLytAnmObj.h>
#include <Pack/RPKernel/RPSysLytResAccessor.h>
#include <Pack/RPKernel/RPSysLytTextBox.h>
#include <Pack/RPKernel/RPSysLytWindow.h>
#include <Pack/RPKernel/RPSysMessage.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLayoutButtonMgr.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytHandSelect.h>
#include <Pack/RPSystem/RPSysResourceManager.h>
#include <Pack/RPUtility/RPUtlLytButton.h>

#include <egg/core.h>
#include <egg/gfxe/eggScreen.h>
#include <nw4r/lyt.h>

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

// MWCC emits this file's functions in reverse source order, so the
// definitions run from the highest address down.

// TODO: These belong to RPSportsLytMenuFrame. Use the real members
// once that unit is merged.
extern "C" bool fn_801D71E0(RPSportsLytMenuFrame* pFrame);
extern "C" void fn_801D7210(RPSportsLytMenuFrame* pFrame, u32 playerFlag);
extern "C" bool fn_801D7220(RPSportsLytMenuFrame* pFrame, bool on, int player);
extern "C" bool fn_801D72EC(RPSportsLytMenuFrame* pFrame,
                            const EGG::Vector2f& rPos);
extern "C" bool fn_801D7374(RPSportsLytMenuFrame* pFrame);

//! Gets the speaker flag of a controller
extern "C" u32 fn_801D0120(s32 controller);

//! Pane, bounding pane and text box of each button
static const char* sButtonNames[][3] = {
    {"P_LR_00", "B_LR_00", "T_LR_00"},
    {"P_LR_01", "B_LR_01", "T_LR_01"},
    {"P_LR_02", "B_LR_02", "T_LR_02"},
    {"P_LR_03", "B_LR_03", "T_LR_03"},
    {"P_LR_04", "B_LR_04", "T_LR_04"},
    {"P_LR_05", "B_LR_05", "T_LR_05"},
    {"P_LR_06", "B_LR_06", "T_LR_06"},
    {"P_LR_07", "B_LR_07", "T_LR_07"},
    {"P_LR_08", "B_LR_08", "T_LR_08"},
    {"P_LR_09", "B_LR_09", "T_LR_09"},
    {"P_LR_10", "B_LR_10", "T_LR_10"},
    {"P_LR_11", "B_LR_11", "T_LR_11"},
    {"P_okButton_00", "B_okButton_00", "T_ok_00"},
};

static const char* sBarNames[] = {"P_LRbg_00", "P_LRbg_01", "P_LRbg_02",
                           "P_LRbg_03", "P_LRbg_04", "P_LRbg_05"};

static const char* sButtonAnmNames[] = {
    "playerSelect_01_activeLR_00.brlan",
    "playerSelect_01_activeLR_01.brlan",
    "playerSelect_01_pushLR_00.brlan",
    "playerSelect_01_pushLR_01.brlan",
    "playerSelect_01_activeButton_00.brlan",
    "playerSelect_01_pushButton_00.brlan",
    "playerSelect_01_offButton_00.brlan",
};

static const char* sBarAnmName = "playerSelect_01_activeBar_00.brlan";
static const char* sSportAnmName = "playerSelect_01_onOffSports_00.brlan";

static const char* sTitleNames[] = {
    "T_handSelect", "T_tennis_00", "T_baseball_00", "T_bowling_00",
    "T_golf_00",    "T_boxing_00", "T_title_00",    "T_title_01",
    "T_title_02",   "T_title_03",  "T_title_04",    "T_title_05",
};

static const char* sSportPaneNames[] = {
    "N_tennis_00", "N_baseball_00", "N_bowling_00", "N_golf_00", "N_boxing_00"};

static const char* sRowPaneNames[] = {
    "N_tennis_00", "N_baseThrow_00", "N_baseHit_00",  "N_bowling_00",
    "N_golf_00",   "N_boxing_00",    "N_baseball_00"};

struct MessageID {
    u32 id;    // at 0x0
    u32 index; // at 0x4
};

static const MessageID sButtonMessages[] = {{0x140, 0}, {0x141, 0}, {0x14A, 0}};

static const MessageID sTitleMessages[] = {
    {0x12C, 0}, {0x12D, 0}, {0x12E, 0}, {0x12F, 0}, {0x130, 0}, {0x131, 0},
    {0x136, 0}, {0x137, 0}, {0x138, 0}, {0x139, 0}, {0x13A, 0}, {0x13B, 0},
};

RPSportsLytHandSelect* RPSportsLytHandSelect::spInstance;

/**
 * @brief Resets both buttons of a row to the "no choice" animation
 */
inline void RPSportsLytHandSelect::DisableRow(int row) {
    mpButtons[row * 2]->SetDefaultAnm(EAnm_ActiveNone);
    mpButtons[row * 2 + 1]->SetDefaultAnm(EAnm_ActiveNone);
    mpButtons[row * 2]->ResetAnm(mpLayout);
    mpButtons[row * 2 + 1]->ResetAnm(mpLayout);
}

/**
 * @brief Finds the button to select after a hand was pushed
 */
inline int RPSportsLytHandSelect::GetNextButton(int button) {
    if (mSport != ESport_All && mSport != ESport_Baseball) {
        return EButton_Ok;
    }

    int next = button % 2;
    int row = button / 2;
    row = CheckRow(row + 1);
    next += row * 2;
    if (row == ERow_Max) {
        next = row * 2;
    }
    return next;
}

/**
 * @brief Starts the push animation of a button
 */
inline void RPSportsLytHandSelect::StartPush(int button) {
    mpButtonMgr->StartAnm(button, GetPushAnm(button), mpLayout);
    mTimer = mpButtonMgr->GetAnmFrameNum(button);
}

/**
 * @brief Plays a sound effect at the cursor or the pointer
 */
inline void RPSportsLytHandSelect::PlayPushSe(const char* pName) {
    if (mIsPad == true) {
        RP_GET_INSTANCE(RPSndAudioMgr)
            ->startPointCursorSe(pName, mFrameCursor.GetTargetScreenPos(), 0.5f,
                                 fn_801D0120(mController));
    } else {
        RP_GET_INSTANCE(RPSndAudioMgr)
            ->startPointCursorSe(pName, mNormalizedPos, 0.5f,
                                 fn_801D0120(mController));
    }
}

/**
 * @brief Creates the instance
 */
void RPSportsLytHandSelect::CreateInstance() {
    spInstance = new RPSportsLytHandSelect();
}

/**
 * @brief Destroys the instance
 */
void RPSportsLytHandSelect::DestroyInstance() {
    delete spInstance;
    spInstance = NULL;
}

/**
 * @brief Destructor
 */
RPSportsLytHandSelect::~RPSportsLytHandSelect() {}

/**
 * @brief Creates the resource accessor
 */
void RPSportsLytHandSelect::Init() {
    mpAccessor = RPSysLytResAccessor::create(NULL);
    mController = 0;
    mPlayer = 0;
    mSport = ESport_All;
}

/**
 * @brief Loads the layout, its animations and the messages
 *
 * @param pArchive Layout archive
 * @param pCommonArchive Archive of the frame cursors
 */
void RPSportsLytHandSelect::Load(EGG::Archive* pArchive,
                                 EGG::Archive* pCommonArchive) {
    void* pBinary = RPSysResourceManager::GetFileFromArchive(
        pArchive, "playerSelect.arc", NULL);
    mpAccessor->mountArchive(pBinary, NULL);

    mpLayout = RPSysLayout::create(NULL, mpAccessor, "playerSelect_01.brlyt");

    mpInAnm = mpLayout->createAnmObj(NULL, mpAccessor,
                                     "playerSelect_01_inFrame_00.brlan");
    mpInAnm->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);
    mpLayout->bindAnmObjToPane(mpInAnm, "N_scene_00", true);
    mTimer = mpInAnm->getEndFrame() - mpInAnm->getStartFrame();

    CreateButtons(mpLayout);

    mFrameCursor.Load(pCommonArchive);
    mCircleCursor.Load(pCommonArchive);

    mpRootPane = mpLayout->findPane("N_scene_00");

    void* pMessage =
        RPSysResourceManager::GetMessageResource("common_message.bmg");
    mpMessage = new RPSysMessage(pMessage);
}

/**
 * @brief Hides the layout
 *
 * @param pMenuFrame Menu frame that owns the back button
 */
void RPSportsLytHandSelect::Reset(RPSportsLytMenuFrame* pMenuFrame) {
    mTimer = mpInAnm->getEndFrame() - mpInAnm->getStartFrame();
    mpInAnm->play();
    mState = EState_End;

    mPadButton = 0;
    mCurrentButton = 0;
    mLastButton = 0;
    SetupButtons(mpLayout);
    mIsPointerValid = true;
    mIsPad = false;

    mFrameCursor.Reset();
    mCircleCursor.Reset();
    mpBoundingPane = NULL;

    if (pMenuFrame != NULL) {
        mpMenuFrame = pMenuFrame;
    }

    ResetButtons();
    mpRootPane->SetVisible(false);
    SetupMessages();

    mController = 0;
    mPlayer = 0;
    mIsCursorSe = false;
    unk608 = 2;
}

/**
 * @brief Updates the state and the layout
 */
void RPSportsLytHandSelect::Calc() {
    mIsPointerValid = CalcPointer();
    CalcState();
    mpLayout->calc();

    if (mpBoundingPane != NULL) {
        mFrameCursor.SetTarget(mpBoundingPane);
        mCircleCursor.SetTarget(mpBoundingPane);
    }

    mFrameCursor.Calc();
    mCircleCursor.Calc();
}

/**
 * @brief Draws the layout
 */
void RPSportsLytHandSelect::Draw() {
    mpLayout->draw();
}

/**
 * @brief Draws the frame cursors
 */
void RPSportsLytHandSelect::DrawCursor() {
    mCircleCursor.Draw();
    mFrameCursor.Draw();
}

void RPSportsLytHandSelect::VF_0x1C() {}

/**
 * @brief Updates the state
 */
void RPSportsLytHandSelect::CalcState() {
    switch (mState) {
    case EState_End: {
        break;
    }

    case EState_In: {
        if (mTimer < 0) {
            mState = EState_Select;
            ClearSelection();
            CalcPointer();

            int button = GetPointedButton(mPointerPos);
            if (button == EButton_None) {
                if (!fn_801D72EC(mpMenuFrame, mPointerPos)) {
                    mIsPad = true;
                    Select(mPadButton);
                }
            } else if (button != EButton_None) {
                Select(button);
                mFrameCursor.SetEnable(false);
                PlayCursorSe(button, mNormalizedPos);
                SetCurrent(button);
            }

            mTimer--;
        } else {
            mpRootPane->SetVisible(true);
            mTimer--;
        }
        break;
    }

    case EState_Select: {
        CalcSelect();
        break;
    }
    }
}

/**
 * @brief Handles the input
 */
void RPSportsLytHandSelect::CalcSelect() {
    if (mSelectState == ESelect_PushOk) {
        if (--mTimer < 0) {
            mState = EState_End;
            mpRootPane->SetVisible(false);
            mFrameCursor.SetEnable(false);
        }
    } else if (mSelectState == ESelect_PushPad) {
        if (--mTimer < 0) {
            mSelectState = ESelect_Input;

            int button = GetNextButton(mCurrentButton);

            Select(button);
            mPadButton = button;
            SetCurrent(button);

            int pointed = GetPointedButton(mPointerPos);
            if (pointed != EButton_None) {
                mIsPad = false;
            }
        }
    } else if (mSelectState == ESelect_PushPointer) {
        if (--mTimer < 0) {
            mSelectState = ESelect_Input;

            int button = GetPointedButton(mPointerPos);
            if (button == mCurrentButton) {
                mCurrentButton = EButton_None;
                Select(button);
            } else {
                mIsPad = true;
                Select(button);
            }
            mCurrentButton = button;
        }
    } else if (mSelectState == ESelect_Back) {
        if (fn_801D71E0(mpMenuFrame)) {
            mState = EState_Back;
        }
    } else {
        if (RP_GET_CORE_CTRL(mController)
                ->downTrigger(EGG::cCORE_BUTTON_B | EGG::cCORE_BUTTON_MINUS) &&
            fn_801D7374(mpMenuFrame)) {
            Select(EButton_None);
            mFrameCursor.SetEnable(false);
            mCircleCursor.SetEnable(false);
            mSelectState = ESelect_Back;
            fn_801D7210(mpMenuFrame, fn_801D0120(mController));
            return;
        }

        mFrameCursor.SetEnable(false);
        mCircleCursor.SetEnable(false);

        if (RP_GET_CORE_CTRL(mController)->downTrigger(EGG::cCORE_BUTTON_A) &&
            mCurrentButton != EButton_None) {
            if (mCurrentButton == EButton_Ok) {
                PlayPushSe("RP_COMMON_SE_KEY_A_02_CTSP");
                PlayPushSe("RP_COMMON_SE_KEY_A_02_TVSP");
                mSelectState = ESelect_PushOk;
            } else {
                PlayPushSe("RP_COMMON_SE_KEY_A_03_CTSP");
                PlayPushSe("RP_COMMON_SE_KEY_A_03_TVSP");

                if (!mIsPad) {
                    mSelectState = ESelect_PushPointer;
                } else {
                    mSelectState = ESelect_PushPad;
                }

                int current = mCurrentButton;
                int offset = 1;
                if (current % 2 == 1) {
                    offset = -1;
                }
                int other = current + offset;

                mHands[current] = true;
                mHands[other] = false;
                mpButtons[current]->SetDefaultAnm(EAnm_ActiveOff);
                mpButtons[other]->SetDefaultAnm(EAnm_OtherOff);
                mpButtons[other]->ResetAnm(mpLayout);
                mpButtonMgr->StartAnm(current, EAnm_ActiveOn, mpLayout);
            }

            StartPush(mCurrentButton);
            return;
        }

        RP_GET_CORE_CTRL(mController);

        int button = GetPointedButton(mPointerPos);
        if (button != EButton_None) {
            mIsMoved = true;

            if (button != EButton_Ok) {
                mCircleCursor.SetEnable(true);
            }

            if (button != mCurrentButton || mIsPad == true) {
                RP_GET_CORE_CTRL(mController)
                    ->rumble(RPSysCoreController::cRumblePattern_Cursor);
                PlayCursorSe(button, mNormalizedPos);
            }

            mIsPad = false;
            Select(button);
            mBackCursorState = 2;
        } else if (button == EButton_None) {
            if (fn_801D72EC(mpMenuFrame, mPointerPos)) {
                mIsMoved = true;
                mIsPad = false;
                Select(button);

                if (RP_GET_CORE_CTRL(mController)
                        ->downTrigger(EGG::cCORE_BUTTON_A) &&
                    fn_801D7374(mpMenuFrame)) {
                    mSelectState = ESelect_Back;
                    fn_801D7210(mpMenuFrame, fn_801D0120(mController));
                } else if (mBackCursorState == 2) {
                    mBackCursorState = 0;
                    RP_GET_CORE_CTRL(mController)
                        ->rumble(RPSysCoreController::cRumblePattern_Cursor);
                    fn_801D7220(mpMenuFrame, true, -1);
                    PlayCursorSe(0, mNormalizedPos);
                }
            } else {
                mBackCursorState = 2;
                fn_801D7220(mpMenuFrame, false, -1);

                button = CalcPad(button);
                if (mIsPad == true) {
                    mFrameCursor.SetEnable(true);
                    if (button != EButton_Ok) {
                        mCircleCursor.SetEnable(true);
                    }
                }

                Select(button);
                if (button != mCurrentButton && button != EButton_None) {
                    EGG::Vector2f pos = mFrameCursor.GetTargetScreenPos();
                    PlayCursorSe(button, pos);
                }
            }
        }

        SetCurrent(button);
    }
}

/**
 * @brief Moves the highlight and the cursors to a button
 *
 * @param button Button index, or -1 for none
 */
void RPSportsLytHandSelect::Select(int button) {
    if (mCurrentButton == button) {
        return;
    }

    if (mCurrentButton != EButton_None) {
        int anm = GetOffAnm(mCurrentButton);
        mpButtonMgr->StartAnm(mCurrentButton, anm, mpLayout);
    }

    if (button != EButton_None) {
        mpButtonMgr->StartAnm(button, GetOnAnm(button), mpLayout);

        mpBoundingPane = mpButtonMgr->GetBoundingPane(button);
        if (mpBoundingPane != NULL) {
            mFrameCursor.SetTarget(mpBoundingPane);
            mCircleCursor.SetTarget(mpBoundingPane);

            if (button == EButton_Ok) {
                mFrameCursor.SetFrame(0);
            } else {
                mFrameCursor.SetFrame(1);
            }
        }

        int row = button / 2;
        RPSysLayout::becomeYoungestChild(mpRowPanes[row]);
        if (row == ERow_BaseThrow || row == ERow_BaseHit) {
            RPSysLayout::becomeYoungestChild(mpRowPanes[ERow_Max]);
        }
    }

    if (mCurrentButton != EButton_None && mCurrentButton < LR_BUTTON_MAX &&
        (mCurrentButton + 2) / 2 != (button + 2) / 2) {
        mpBarMgr->StartAnm(mCurrentButton / 2, EAnm_ActiveOff, mpLayout);
    }

    if (button != EButton_None && button < LR_BUTTON_MAX &&
        (mCurrentButton + 2) / 2 != (button + 2) / 2) {
        mpBarMgr->StartAnm(button / 2, EAnm_ActiveOn, mpLayout);
    }
}

/**
 * @brief Shows the chosen hands and turns every highlight off
 */
void RPSportsLytHandSelect::ResetButtons() {
    for (int i = 0; i < LR_BUTTON_MAX; i++) {
        if (mHands[i] == true) {
            mpButtons[i]->SetDefaultAnm(EAnm_ActiveOff);
        } else {
            mpButtons[i]->SetDefaultAnm(EAnm_OtherOff);
        }
        mpButtons[i]->ResetAnm(mpLayout);
    }

    mpButtons[EButton_Ok]->SetDefaultAnm(EAnm_ActiveOff);
    mpButtons[EButton_Ok]->ResetAnm(mpLayout);

    for (int i = 0; i < ERow_Max; i++) {
        mpBars[i]->SetDefaultAnm(EAnm_ActiveOff);
        mpBars[i]->ResetAnm(mpLayout);
    }

    mFrameCursor.SetEnable(false);
    mCircleCursor.SetEnable(false);
}

/**
 * @brief Prepares the in animation
 */
void RPSportsLytHandSelect::ResetIn() {
    mTimer = mpInAnm->getEndFrame() - mpInAnm->getStartFrame();
    mpInAnm->play();
    mpInAnm->setFrame(0.0f);
    mState = EState_End;

    ClearSelection();
    mpBoundingPane = NULL;
    ResetButtons();
    mpRootPane->SetVisible(false);

    mSelectState = ESelect_Input;
    mBackCursorState = 2;
    mIsCursorSe = false;
    mColumn = 0;
}

/**
 * @brief Creates the buttons and their animations
 *
 * @param pLayout Layout
 */
void RPSportsLytHandSelect::CreateButtons(RPSysLayout* pLayout) {
    mpButtonMgr = new RPSportsLayoutButtonMgr();

    for (int i = 0; i < EButton_Max; i++) {
        mpButtons[i] = new RPUtlLytButton();

        if (i != EButton_Ok) {
            mpButtons[i]->SetAnmObj(
                EAnm_OtherOn,
                pLayout->createAnmObj(NULL, mpAccessor, sButtonAnmNames[0]));
            mpButtons[i]->SetAnmObj(
                EAnm_ActiveOn,
                pLayout->createAnmObj(NULL, mpAccessor, sButtonAnmNames[1]));
            mpButtons[i]->SetAnmObj(
                EAnm_OtherPush,
                pLayout->createAnmObj(NULL, mpAccessor, sButtonAnmNames[2]));
            mpButtons[i]->SetAnmObj(
                EAnm_Push,
                pLayout->createAnmObj(NULL, mpAccessor, sButtonAnmNames[3]));
            mpButtons[i]->SetAnmObj(
                EAnm_OtherOff,
                pLayout->createAnmObj(NULL, mpAccessor, sButtonAnmNames[0]));
            mpButtons[i]->SetAnmObj(
                EAnm_ActiveOff,
                pLayout->createAnmObj(NULL, mpAccessor, sButtonAnmNames[1]));
            mpButtons[i]->SetAnmObj(
                EAnm_ActiveNone,
                pLayout->createAnmObj(NULL, mpAccessor, sButtonAnmNames[6]));
            mpButtons[i]->SetKeepFrame(true);
        } else {
            mpButtons[i]->SetAnmObj(
                EAnm_ActiveOff,
                pLayout->createAnmObj(NULL, mpAccessor, sButtonAnmNames[4]));
            mpButtons[i]->SetAnmObj(
                EAnm_ActiveOn,
                pLayout->createAnmObj(NULL, mpAccessor, sButtonAnmNames[4]));
            mpButtons[i]->SetAnmObj(
                EAnm_Push,
                pLayout->createAnmObj(NULL, mpAccessor, sButtonAnmNames[5]));
            mpButtons[i]->SetKeepFrame(true);
        }

        mpButtons[i]->SetBringToFront(true);
    }

    mpBarMgr = new RPSportsLayoutButtonMgr();

    for (int i = 0; i < ERow_Max; i++) {
        mpBars[i] = new RPUtlLytButton();
        mpBars[i]->SetAnmObj(
            EAnm_ActiveOff,
            pLayout->createAnmObj(NULL, mpAccessor, sBarAnmName));
        mpBars[i]->SetAnmObj(
            EAnm_ActiveOn,
            pLayout->createAnmObj(NULL, mpAccessor, sBarAnmName));
        mpBars[i]->SetBringToFront(false);
    }

    for (int i = 0; i < ESport_Max; i++) {
        mpSportAnms[i] =
            mpLayout->createAnmObj(NULL, mpAccessor, sSportAnmName);
    }
}

/**
 * @brief Connects the buttons to the panes and clears the choices
 *
 * @param pLayout Layout
 */
void RPSportsLytHandSelect::SetupButtons(RPSysLayout* pLayout) {
    mSelectState = ESelect_Input;

    for (int i = 0; i < EButton_Max; i++) {
        mpButtons[i]->SetPane(pLayout->findPane(sButtonNames[i][0]));
        mpButtons[i]->SetBoundingPane(pLayout->findPane(sButtonNames[i][1]));
        mpButtonMgr->Add(i, mpButtons[i]);
    }

    for (int i = 0; i < ERow_Max; i++) {
        mpBars[i]->SetPane(pLayout->findPane(sBarNames[i]));
        mpBarMgr->Add(i, mpBars[i]);
    }

    for (int i = 0; i < ERow_Max; i++) {
        mHands[i * 2 + 1] = true;
        mHands[i * 2] = false;
    }

    for (int i = 0; i < ERow_Max + 1; i++) {
        mpRowPanes[i] = pLayout->findPane(sRowPaneNames[i]);
    }
}

/**
 * @brief Greys out the sports that are not played
 */
void RPSportsLytHandSelect::SetupSport() {
    if (mSport == ESport_All) {
        return;
    }

    for (int i = 0; i < ESport_Max; i++) {
        if (mSport != i) {
            nw4r::lyt::Pane* pPane = mpLayout->findPane(sSportPaneNames[i]);
            RPSysLytAnmObj* pAnm = mpSportAnms[i];
            mpLayout->unbindAnmObj(pAnm);
            pAnm->setFrame(pAnm->getEndFrame());
            RPSysLayout::bindAnmObjToPane(pAnm, pPane, true);

            if (i == ESport_Tennis) {
                DisableRow(i);
            } else if (i == ESport_Baseball) {
                DisableRow(i);
                DisableRow(i + 1);
            } else {
                DisableRow(i + 1);
            }
        }
    }

    mpLayout->findWindow("W_baseLine_02")->applyPlayerColor(mPlayer, false);
    mpLayout->findWindow("W_baseLine_01")->applyPlayerColor(mPlayer, false);
}

/**
 * @brief Sets the texts
 */
void RPSportsLytHandSelect::SetupMessages() {
    for (int i = 0; i < EButton_Max; i++) {
        if (i == EButton_Ok) {
            mpButtonTextBoxes[i] = mpLayout->findTextBox(sButtonNames[i][2]);
            mpButtonTextBoxes[i]->setMessage(mpMessage, sButtonMessages[2].id,
                                             sButtonMessages[2].index, 0);
        } else {
            mpButtonTextBoxes[i] = mpLayout->findTextBox(sButtonNames[i][2]);
            mpButtonTextBoxes[i]->setMessage(mpMessage,
                                             sButtonMessages[i % 2].id,
                                             sButtonMessages[i % 2].index, 0);
        }
    }

    // BUG: Overwrites the text boxes of the buttons
    for (int i = 0; i < LR_BUTTON_MAX; i++) {
        mpButtonTextBoxes[i] = mpLayout->findTextBox(sTitleNames[i]);
        mpButtonTextBoxes[i]->setMessage(mpMessage, sTitleMessages[i].id,
                                         sTitleMessages[i].index, 0);
    }
}

/**
 * @brief Finds the usable button under the pointer
 *
 * @param pos Pointer position
 * @return Button index, or -1 if there is none
 */
int RPSportsLytHandSelect::GetPointedButton(EGG::Vector2f pos) {
    EGG::Vector2f pointer = pos;
    return CheckButton(mpButtonMgr->GetButtonAt(pointer, mpLayout));
}

/**
 * @brief Filters out the buttons of the sports that are not played
 *
 * @param button Button index
 * @return Button index, or -1 if it is not usable
 */
int RPSportsLytHandSelect::CheckButton(int button) const {
    if (button == EButton_Ok || mSport == ESport_All) {
        return button;
    }

    int first;
    int last;
    if (mSport == ESport_Tennis) {
        first = mSport * 2;
        last = (mSport + 1) * 2;
    } else if (mSport == ESport_Baseball) {
        first = mSport * 2;
        last = (mSport + 2) * 2;
    } else {
        first = (mSport + 1) * 2;
        last = (mSport + 2) * 2;
    }

    if (first <= button && button < last) {
        return button;
    }

    return EButton_None;
}

/**
 * @brief Moves between the buttons with the +Control Pad
 *
 * @param button Button under the pointer
 * @return New button index
 */
int RPSportsLytHandSelect::CalcPad(int button) {
    if (mIsPad == true) {
        int column = mColumn;
        int row = mPadButton / 2;

        if (RP_GET_CORE_CTRL(mController)->getCursorTrig() &
            (EGG::cCORE_BUTTON_UP | EGG::cCORE_FSSTICK_UP)) {
            row--;
        }
        if (RP_GET_CORE_CTRL(mController)
                ->downTrigger(EGG::cCORE_BUTTON_LEFT |
                              EGG::cCORE_FSSTICK_LEFT) &&
            column == 1) {
            column--;
        }
        if (RP_GET_CORE_CTRL(mController)
                ->downTrigger(EGG::cCORE_BUTTON_RIGHT |
                              EGG::cCORE_FSSTICK_RIGHT) &&
            column == 0) {
            column++;
        }
        if (RP_GET_CORE_CTRL(mController)->getCursorTrig() &
            (EGG::cCORE_BUTTON_DOWN | EGG::cCORE_FSSTICK_DOWN)) {
            row++;
        }

        if (!mIsMoved && mPadButton == EButton_Ok && row != mPadButton / 2) {
            int first;
            if (mHands[0] == true) {
                first = 1;
                mColumn = first;
            } else {
                first = 0;
                mColumn = first;
            }
            mPadButton = first;
            mIsMoved = true;
            return mPadButton;
        }

        int newColumn = (column + COLUMN_MAX) % COLUMN_MAX;
        int newRow = (row + (ERow_Max + 1)) % (ERow_Max + 1);
        if (newRow != ERow_Max) {
            mColumn = newColumn;
        }

        newRow = MoveRow(newRow, mPadButton / 2);
        if (newRow == ERow_Max) {
            newColumn = 0;
        }

        mPadButton = newColumn + newRow * 2;
        return mPadButton;
    }

    if (RP_GET_CORE_CTRL(mController)->getCursorTrig() &
            (EGG::cCORE_BUTTON_UP | EGG::cCORE_FSSTICK_UP) ||
        RP_GET_CORE_CTRL(mController)->getCursorTrig() &
            (EGG::cCORE_BUTTON_DOWN | EGG::cCORE_FSSTICK_DOWN) ||
        RP_GET_CORE_CTRL(mController)->getCursorTrig() &
            (EGG::cCORE_BUTTON_LEFT | EGG::cCORE_FSSTICK_LEFT) ||
        RP_GET_CORE_CTRL(mController)->getCursorTrig() &
            (EGG::cCORE_BUTTON_RIGHT | EGG::cCORE_FSSTICK_RIGHT)) {
        mIsPad = true;
        int last = mLastButton;
        mPadButton = last;
        if (last != EButton_Ok) {
            mColumn = last % 2;
        }
        return last;
    }

    return button;
}

/**
 * @brief Finds the row to move to
 *
 * @param row Wanted row
 * @param prevRow Current row
 * @return Row index
 */
int RPSportsLytHandSelect::MoveRow(int row, int prevRow) const {
    if (mSport == ESport_All || row == prevRow) {
        return row;
    }

    if (mSport == ESport_Baseball) {
        if (prevRow == ERow_Max) {
            return row == 0 ? mSport : mSport + 1;
        }
        return CheckRow(row);
    }

    if (prevRow == ERow_Max) {
        return mSport == ESport_Tennis ? mSport : mSport + 1;
    }

    return ERow_Max;
}

/**
 * @brief Filters out the rows of the sports that are not played
 *
 * @param row Row index
 * @return Row index, or the row of the OK button if it is not usable
 */
int RPSportsLytHandSelect::CheckRow(int row) const {
    if (mSport == ESport_All) {
        return row;
    }

    int first;
    int last;
    if (mSport == ESport_Tennis) {
        first = mSport;
        last = mSport + 1;
    } else if (mSport == ESport_Baseball) {
        first = mSport;
        last = mSport + 2;
    } else {
        first = mSport + 1;
        last = mSport + 2;
    }

    if (first <= row && row < last) {
        return row;
    }

    return ERow_Max;
}

/**
 * @brief Reads the pointer
 *
 * @return Whether the pointer is on the screen
 */
bool RPSportsLytHandSelect::CalcPointer() {
    EGG::CoreStatus status = *RP_GET_CORE_CTRL(mController)->getCoreStatus();

    ClearPointer();

    if (status.dpd_valid_fg > 0) {
        mPointerPos =
            RP_GET_INSTANCE(RPSysCursorDrawMgr)
                ->getPlayerCursorPos(
                    static_cast<RPSysCursorDrawMgr::EPlayer>(mPlayer));
        mNormalizedPos = Normalize(mPointerPos);
        return true;
    }

    return false;
}

/**
 * @brief Tests whether the choice was confirmed
 */
bool RPSportsLytHandSelect::IsEnd() const {
    return mState == EState_End;
}

/**
 * @brief Tests whether the back button was pushed
 */
bool RPSportsLytHandSelect::IsBack() const {
    return mState == EState_Back;
}

/**
 * @brief Shows the layout
 */
void RPSportsLytHandSelect::Start() {
    ResetIn();
    SetupSport();
    mIsMoved = false;
    mState = EState_In;
}

/**
 * @brief Chooses the hand of a row
 *
 * @param row Row index
 * @param isLeft Whether the left column is chosen
 */
void RPSportsLytHandSelect::SetHand(int row, bool isLeft) {
    if (isLeft == true) {
        mHands[row * 2] = true;
        mHands[row * 2 + 1] = false;
    } else {
        mHands[row * 2] = false;
        mHands[row * 2 + 1] = true;
    }
}

/**
 * @brief Tests whether the left column of a row is chosen
 *
 * @param row Row index
 */
bool RPSportsLytHandSelect::GetHand(int row) const {
    return mHands[row * 2];
}

/**
 * @brief Plays the cursor sound effect
 * @details The first call after the reset is silent.
 *
 * @param button Button index
 * @param pos Position (unused)
 */
void RPSportsLytHandSelect::PlayCursorSe(int button, EGG::Vector2f pos) {
    // Unused, but the original also makes this copy
    EGG::Vector2f sePos = pos;

    if (mIsCursorSe == true) {
        if (mLastButton / 2 != button / 2) {
            RP_GET_INSTANCE(RPSndAudioMgr)
                ->startSystemSe("RP_COMMON_SE_KEY_CURSOR_02");
        } else {
            RP_GET_INSTANCE(RPSndAudioMgr)
                ->startSystemSe("RP_COMMON_SE_KEY_CURSOR_01");
        }
    } else {
        mIsCursorSe = true;
    }
}

/**
 * @brief Converts a screen position to the range from -1 to 1
 *
 * @param pos Screen position
 */
EGG::Vector2f
RPSportsLytHandSelect::Normalize(EGG::Vector2f pos) const {
    EGG::Vector2f out;
    out.x = pos.x / static_cast<u16>(EGG::Screen::GetSizeXMax() / 2);
    out.y = pos.y / static_cast<u16>(EGG::Screen::GetSizeYMax() / 2);
    return out;
}

/**
 * @brief Sets who chooses
 *
 * @param controller Controller index
 * @param player Player index
 */
void RPSportsLytHandSelect::SetPlayer(int controller, int player) {
    mController = controller;
    mPlayer = player;
}

/**
 * @brief Moves the pointer off the screen
 */
void RPSportsLytHandSelect::ClearPointer() {
    mPointerPos.x = -5000.0f;
    mPointerPos.y = -5000.0f;
}

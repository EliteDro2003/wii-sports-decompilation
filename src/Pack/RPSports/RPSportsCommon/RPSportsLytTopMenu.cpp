#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPKernel/RPSysController.h>
#include <Pack/RPKernel/RPSysCursorDrawMgr.h>
#include <Pack/RPKernel/RPSysLayout.h>
#include <Pack/RPKernel/RPSysLytAnmObj.h>
#include <Pack/RPKernel/RPSysLytResAccessor.h>
#include <Pack/RPKernel/RPSysLytTextBox.h>
#include <Pack/RPKernel/RPSysMessage.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLayoutButtonMgr.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytMenuFrame.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytTopMenu.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsTrainingMenuScene/RPSportsTrainingMenuScene.h>
#include <Pack/RPSystem/RPSysGameOption.h>
#include <Pack/RPSystem/RPSysResourceManager.h>
#include <Pack/RPSystem/RPSysSceneCreator.h>
#include <Pack/RPUtility/RPUtlLytButton.h>

#include <egg/core.h>
#include <egg/gfxe/eggScreen.h>
#include <nw4r/lyt.h>

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses. MWCC emits this file's functions in reverse source
// order, so the definitions run from the highest address down.

extern "C" u32 RPSportsLytAButtonGetSpeakerFlag(s32 player);

namespace {

/**
 * @brief Message group and index pair
 */
struct MsgId {
    u32 group; // at 0x0
    u32 idx;   // at 0x4
};

/**
 * @brief Names of a button's panes
 */
struct ButtonPanes {
    const char* pPane;     // at 0x0
    const char* pBounding; // at 0x4
    const char* pUnknown;  // at 0x8
};

} // namespace

RPSportsLytTopMenu* RPSportsLytTopMenu::spInstance = NULL;

//! Button messages (sports_message.bmg), then the caption (common_message.bmg)
static const MsgId sMessages[RPSportsLytTopMenu::EButton_Max + 1] = {
    {0x74CC, 0}, {0x74CD, 0}, {0x74CE, 0}, {0x74CF, 0},
    {0x74D0, 0}, {0x74D6, 0}, {0x74D7, 0}, {0x199, 0},
};

static const s32 sSceneIds[RPSportsLytTopMenu::EButton_Max] = {
    RPSysSceneCreator::ESceneID_RPTnsScene,
    RPSysSceneCreator::ESceneID_RPBsbScene,
    RPSysSceneCreator::ESceneID_RPBowScene,
    RPSysSceneCreator::ESceneID_RPGolCourseSelectScene,
    RPSysSceneCreator::ESceneID_RPBoxScene,
    RPSysSceneCreator::ESceneID_RPSportsTrainingMenuScene,
    RPSysSceneCreator::ESceneID_RPSportsPhysicalMenuScene,
};

static ButtonPanes sButtonPanes[RPSportsLytTopMenu::EButton_Max] = {
    {"P_button_00", "B_button_00", "???????"},
    {"P_button_01", "B_button_01", "???????"},
    {"P_button_02", "B_button_02", "???????"},
    {"P_button_03", "B_button_03", "???????"},
    {"P_button_04", "B_button_04", "???????"},
    {"P_buttonS_00", "B_buttonS_00", "???????"},
    {"P_buttonS_01", "B_buttonS_01", "???????"},
};

// Each table holds the unfocus, focus and push animations
static const char* sSportsAnmNames[3] = {
    "sportsTop_00_activeButton_00.brlan",
    "sportsTop_00_activeButton_00.brlan",
    "sportsTop_00_pushButton_00.brlan",
};

static const char* sTrainingAnmNames[3] = {
    "sportsTop_00_activeButtonS_00.brlan",
    "sportsTop_00_activeButtonS_00.brlan",
    "sportsTop_00_pushButtonS_00.brlan",
};

static const char* sPhysicalAnmNames[3] = {
    "sportsTop_00_activeButtonP_00.brlan",
    "sportsTop_00_activeButtonP_00.brlan",
    "sportsTop_00_pushButtonP_00.brlan",
};

static const char* sFrameAnmNames[RPSportsLytTopMenu::EFramePane_Max] = {
    "sportsTop_00_tevFrame_00.brlan",
    "sportsTop_00_tpa_43_00.brlan",
    "sportsTop_00_tpa_169_00.brlan",
    "sportsTop_00_titleBg_00.brlan",
};

static const char* sFramePaneNames[RPSportsLytTopMenu::EFramePane_Max] = {
    "P_tevLine_00",
    "P_image43_00",
    "P_image169_00",
    "W_textBg_00",
};

static const char* sTextBoxNames[RPSportsLytTopMenu::EButton_Max + 1] = {
    "T_bName_00", "T_bName_01", "T_bName_02", "T_bName_03",
    "T_bName_04", "T_title_00", "T_title_01", "??????",
};

/**
 * @brief Creates the instance
 */
void RPSportsLytTopMenu::CreateInstance() {
    spInstance = new RPSportsLytTopMenu();
}

/**
 * @brief Destroys the instance
 */
void RPSportsLytTopMenu::DestroyInstance() {
    delete spInstance;
    spInstance = NULL;
}

/**
 * @brief Destructor
 */
RPSportsLytTopMenu::~RPSportsLytTopMenu() {}

/**
 * @brief Creates the layout resource accessor
 */
void RPSportsLytTopMenu::Init() {
    mpAccessor = RPSysLytResAccessor::create(NULL);
}

/**
 * @brief Loads the layout
 *
 * @param pLocal Archive holding sportsTop.arc
 * @param pStaticLocal Archive holding the cursor layout
 */
void RPSportsLytTopMenu::LoadResource(EGG::Archive* pLocal,
                                      EGG::Archive* pStaticLocal) {
    mpAccessor->mountArchive(
        RPSysResourceManager::GetFileFromArchive(pLocal, "sportsTop.arc", NULL),
        NULL);
    mpLayout = RPSysLayout::create(NULL, mpAccessor, "sportsTop_00.brlyt");

    mpInAnm = mpLayout->createAnmObj(NULL, mpAccessor,
                                     "sportsTop_00_inFrame_00.brlan");
    mpInAnm->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);
    mpLayout->bindAnmObjToPane(mpInAnm, "N_scene_00", true);
    mTimer = mpInAnm->getEndFrame() - mpInAnm->getStartFrame();

    LoadButtons(mpLayout);
    mFrameCursor.Load(pStaticLocal);

    void* pSports =
        RPSysResourceManager::GetMessageResource("sports_message.bmg");
    mpSportsMessage = new RPSysMessage(pSports);

    void* pCommon =
        RPSysResourceManager::GetMessageResource("common_message.bmg");
    mpCommonMessage = new RPSysMessage(pCommon);
}

/**
 * @brief Finds the text boxes of the buttons and sets their messages
 */
inline void RPSportsLytTopMenu::InitTextBoxes() {
    for (int i = 0; i < EButton_Max; i++) {
        mpTextBoxes[i] = mpLayout->findTextBox(sTextBoxNames[i]);
        mpTextBoxes[i]->setMessage(mpSportsMessage, sMessages[i].group,
                                   sMessages[i].idx);
    }
}

/**
 * @brief Starts the menu
 *
 * @param pFrame Menu frame that shows the caption
 */
void RPSportsLytTopMenu::Reset(RPSportsLytMenuFrame* pFrame) {
    mTimer = mpInAnm->getEndFrame() - mpInAnm->getStartFrame();
    mpInAnm->play();
    mState = EState_In;
    mpMenuFrame = pFrame;

    mInitialSelect = GetInitialButton();
    mKeySelect = mInitialSelect;
    mSelect = 0;
    mLastSelect = 0;

    InitButtons(mpLayout);

    mpTargetPane = NULL;
    mIsPointerValid = true;
    mIsKeyMode = false;
    mFrameCursor.Reset();
    mpMenuFrame->Reset();
    mFrameDelay = 20;
    mpButtonMgr->ResetAnm(mpLayout);

    InitTextBoxes();

    mIsCursorSe = false;
    mPointerPos.x = 0.0f;
    mPointerPos.y = 0.0f;
    mPointerRatio.x = 0.0f;
    mPointerRatio.y = 0.0f;

    mAlphaCtrl.SetFadeInFrame(40);
    mAlphaCtrl.SetState(RPSportsAlphaCtrl::EState_FadeIn);

    RP_GET_INSTANCE(RPSndAudioMgr)->startStreamOnce("STRM_SportsPackSelect");
}

/**
 * @brief Updates the menu
 */
void RPSportsLytTopMenu::Calc() {
    UpdateState();

    if (mFrameDelay == 0) {
        mpMenuFrame->OpenFrame();
        mpMenuFrame->SetCaption(0, mpCommonMessage,
                                sMessages[EButton_Max].group,
                                sMessages[EButton_Max].idx, 0);
        mFrameDelay--;
    } else if (mFrameDelay > 0) {
        mFrameDelay--;
    }

    mpLayout->calc();

    if (mpTargetPane != NULL) {
        mFrameCursor.SetTarget(mpTargetPane);
    }

    mFrameCursor.Calc();
    mpMenuFrame->Calc();
}

/**
 * @brief Draws the menu
 */
void RPSportsLytTopMenu::Draw() {
    mpLayout->draw();
    mpMenuFrame->Draw();
    mFrameCursor.Draw();
}

void RPSportsLytTopMenu::Exit() {}

/**
 * @brief Updates the state
 */
void RPSportsLytTopMenu::UpdateState() {
    mIsPointerValid = UpdatePointer();

    switch (mState) {
    case EState_In: {
        if (mTimer < 0) {
            mState = EState_Active;
            mIsPointerValid = false;
            mIsKeyMode = true;
            mSelect = -1;
            mKeySelect = mInitialSelect;
            mIsCursorSe = false;
            mAlphaCtrl.SetState(RPSportsAlphaCtrl::EState_FadeIn);

            UpdatePointer();

            int select = GetButtonAt(mPointerPos);
            if (select == -1) {
                ChangeSelect(select);
            }

            if (select != -1) {
                mIsKeyMode = true;
                UpdateButtons();
                PlayCursorSe(select, mPointerRatio);
                mFrameCursor.SetEnable(false);
            }
        } else {
            mTimer--;
        }
        break;
    }

    case EState_Active: {
        UpdateButtons();
        break;
    }

    case EState_End: {
        break;
    }
    }
}

/**
 * @brief Changes the selected button's animations, cursor and image
 *
 * @param next Next button, or -1 if there is none
 */
inline void RPSportsLytTopMenu::ChangeSelect(int next) {
    if (mSelect == next) {
        return;
    }

    if (mSelect != -1) {
        mpButtonMgr->StartAnm(mSelect, 2, mpLayout);
    }

    if (next != -1) {
        mpButtonMgr->StartAnm(next, 1, mpLayout);

        mpTargetPane = mpButtonMgr->GetBoundingPane(next);
        if (mpTargetPane != NULL) {
            mFrameCursor.SetTarget(mpTargetPane);
        }
    }

    UpdateImage(next);
}

/**
 * @brief Plays a sound effect at the pointer or the selected button
 *
 * @param pName Sound name
 */
inline void RPSportsLytTopMenu::PlayDecideSe(const char* pName) {
    if (mIsKeyMode == true) {
        EGG::Vector2f pos = mFrameCursor.GetTargetScreenPos();
        RP_GET_INSTANCE(RPSndAudioMgr)
            ->startPointCursorSe(
                pName, pos, 0.5f,
                RPSportsLytAButtonGetSpeakerFlag(
                    RPSysCoreController::getActiveController()->getPlayerNo()));
    } else {
        RP_GET_INSTANCE(RPSndAudioMgr)
            ->startPointCursorSe(
                pName, mPointerRatio, 0.5f,
                RPSportsLytAButtonGetSpeakerFlag(
                    RPSysCoreController::getActiveController()->getPlayerNo()));
    }
}

/**
 * @brief Starts the push animation of a button
 *
 * @param select Button index
 */
inline void RPSportsLytTopMenu::PushButton(int select) {
    mButtonState = 4;
    mpButtonMgr->StartAnm(select, 3, mpLayout);
    mTimer = mpButtonMgr->GetAnmFrameNum(select);
}

/**
 * @brief Updates the selection
 */
void RPSportsLytTopMenu::UpdateButtons() {
    if (mButtonState == 4) {
        if (--mTimer < 0) {
            mState = EState_End;
        }
        return;
    }

    mFrameCursor.SetEnable(false);

    if (RPSysCoreController::getActiveController()->downTrigger(
            EGG::cCORE_BUTTON_A) &&
        mSelect != -1) {
        PlayDecideSe("RP_COMMON_SE_KEY_A_02_CTSP");
        PlayDecideSe("RP_COMMON_SE_KEY_A_02_TVSP");

        PushButton(mSelect);

        if (mSelect == EButton_Physical) {
            RP_GET_INSTANCE(RPSndAudioMgr)->stopStream(30);
        } else if (mSelect == EButton_Training) {
            RP_GET_INSTANCE(RPSndAudioMgr)->stopStream(30);
        }
        return;
    }

    int select = GetButtonAt(mPointerPos);

    if (select != -1) {
        if (select != mSelect || mIsKeyMode == true) {
            RPSysCoreController::getActiveController()->rumble(
                RPSysCoreController::cRumblePattern_Cursor);
            PlayCursorSe(select, mPointerRatio);
        }

        mIsKeyMode = false;
        ChangeSelect(select);
    } else if (select == -1) {
        select = SelectByKey(select);

        if (mIsKeyMode == true) {
            mFrameCursor.SetEnable(true);
        }

        ChangeSelect(select);

        if (select != mSelect && select != -1) {
            EGG::Vector2f pos = mFrameCursor.GetTargetScreenPos();
            PlayCursorSe(select, pos);
        }
    }

    mSelect = select;
    if (select != -1) {
        mLastSelect = select;
    }

    for (int i = 0; i < EFramePane_Max; i++) {
        mpFramePanes[i]->SetAlpha(mAlphaCtrl.Calc());
    }
}

/**
 * @brief Shows the image and title of a button
 *
 * @param next Next button, or -1 if there is none
 */
void RPSportsLytTopMenu::UpdateImage(int next) {
    int prevPane = -1;
    int nextPane = -1;
    int frame = 0;

    if (mSelect != -1) {
        if (mSelect < EButton_SportsMax) {
            if (RPSportsTrainingMenuScene::GetTVMode() ==
                EGG::Screen::TV_MODE_STD) {
                prevPane = EFramePane_Image43;
            } else {
                prevPane = EFramePane_Image169;
            }
        } else if (mSelect < EButton_Max) {
            prevPane = EFramePane_TextBg;
        }
    }

    if (next != -1) {
        if (next < EButton_SportsMax) {
            if (RPSportsTrainingMenuScene::GetTVMode() ==
                EGG::Screen::TV_MODE_STD) {
                nextPane = EFramePane_Image43;
            } else {
                nextPane = EFramePane_Image169;
            }
        } else if (next < EButton_Max) {
            nextPane = EFramePane_TextBg;
            if (RPSportsTrainingMenuScene::GetTVMode() ==
                EGG::Screen::TV_MODE_STD) {
                frame = (next - EButton_SportsMax) * 10;
            } else {
                frame = (next - EButton_SportsMax) * 10 + 20;
            }
        }
    }

    if (prevPane != -1) {
        mpFramePanes[prevPane]->SetVisible(false);
    }

    if (next != mSelect) {
        mAlphaCtrl.SetState(RPSportsAlphaCtrl::EState_FadeIn);
    }

    if (nextPane != -1) {
        RPSysLytAnmObj* pAnm = mpFrameAnms[nextPane];
        mpFramePanes[nextPane]->SetVisible(true);

        if (nextPane < EFramePane_TextBg) {
            pAnm->stop();
            pAnm->setFrame(next * 10);
        } else {
            mpTextBoxes[next]->setMessage(mpSportsMessage,
                                          sMessages[next].group,
                                          sMessages[next].idx);
            pAnm->stop();
            pAnm->setFrame(frame);
        }
    }
}

/**
 * @brief Creates the buttons and their animations
 *
 * @param pLayout Layout
 */
void RPSportsLytTopMenu::LoadButtons(RPSysLayout* pLayout) {
    mpButtonMgr = new RPSportsLayoutButtonMgr();

    for (int i = 0; i < EButton_Max; i++) {
        mpButtons[i] = new RPUtlLytButton();

        if (i < EButton_SportsMax) {
            mpButtons[i]->SetAnmObj(
                2, pLayout->createAnmObj(NULL, mpAccessor,
                                         sSportsAnmNames[0]));
            mpButtons[i]->SetAnmObj(
                1, pLayout->createAnmObj(NULL, mpAccessor,
                                         sSportsAnmNames[1]));
            mpButtons[i]->SetAnmObj(
                3, pLayout->createAnmObj(NULL, mpAccessor,
                                         sSportsAnmNames[2]));
            mpButtons[i]->SetLoopFrame(1, 2);
            mpButtons[i]->SetStartFrame(2, 2);
            mpButtons[i]->SetKeepFrame(true);
        } else if (i < EButton_Max) {
            if (i == EButton_Training) {
                mpButtons[i]->SetAnmObj(
                    2, pLayout->createAnmObj(NULL, mpAccessor,
                                             sTrainingAnmNames[0]));
                mpButtons[i]->SetAnmObj(
                    1, pLayout->createAnmObj(NULL, mpAccessor,
                                             sTrainingAnmNames[1]));
                mpButtons[i]->SetAnmObj(
                    3, pLayout->createAnmObj(NULL, mpAccessor,
                                             sTrainingAnmNames[2]));
                mpButtons[i]->SetLoopFrame(1, 2);
                mpButtons[i]->SetStartFrame(2, 2);
                mpButtons[i]->SetForceBind(false);
                mpButtons[i]->SetKeepFrame(true);
            } else {
                mpButtons[i]->SetAnmObj(
                    2, pLayout->createAnmObj(NULL, mpAccessor,
                                             sPhysicalAnmNames[0]));
                mpButtons[i]->SetAnmObj(
                    1, pLayout->createAnmObj(NULL, mpAccessor,
                                             sPhysicalAnmNames[1]));
                mpButtons[i]->SetAnmObj(
                    3, pLayout->createAnmObj(NULL, mpAccessor,
                                             sPhysicalAnmNames[2]));
                mpButtons[i]->SetLoopFrame(1, 2);
                mpButtons[i]->SetStartFrame(2, 2);
                mpButtons[i]->SetForceBind(false);
            }
        }
    }

    for (int i = 0; i < EFramePane_Max; i++) {
        mpFrameAnms[i] = pLayout->createAnmObj(NULL, mpAccessor,
                                               sFrameAnmNames[i]);
    }
}

/**
 * @brief Connects the buttons to their panes
 *
 * @param pLayout Layout
 */
void RPSportsLytTopMenu::InitButtons(RPSysLayout* pLayout) {
    mButtonState = 0;

    for (int i = 0; i < EButton_Max; i++) {
        mpButtons[i]->SetPane(pLayout->findPane(sButtonPanes[i].pPane));
        mpButtons[i]->SetBoundingPane(
            pLayout->findPane(sButtonPanes[i].pBounding));
        mpButtonMgr->Add(i, mpButtons[i]);
    }

    for (int i = 0; i < EFramePane_Max; i++) {
        mpFramePanes[i] = pLayout->findPane(sFramePaneNames[i]);
        RPSysLayout::bindAnmObjToPane(mpFrameAnms[i], mpFramePanes[i], true);
        mpFramePanes[i]->SetVisible(false);
    }

    mpFramePanes[EFramePane_TvLine]->SetVisible(true);
    mpFrameAnms[EFramePane_TvLine]->play();
    mpFrameAnms[EFramePane_TvLine]->setPlayMode(
        RPSysFrameCtrl::cPlayMode_Loop);

    for (int i = 0; i < cColumnMax; i++) {
        if (i == 0 && mInitialSelect < EButton_SportsMax) {
            mColumnPos[i] = mInitialSelect;
        } else {
            mColumnPos[i] = 0;
        }
    }

    mColumnNum[0] = EButton_SportsMax;
    mColumnNum[1] = 1;
    mColumnNum[2] = 1;
}

/**
 * @brief Gets the button at a screen position
 *
 * @return Button index, or -1 if there is none
 */
int RPSportsLytTopMenu::GetButtonAt(EGG::Vector2f pos) {
    EGG::Vector2f buttonPos = pos;
    return mpButtonMgr->GetButtonAt(buttonPos, mpLayout);
}

/**
 * @brief Moves the selection with the +Control Pad or the control stick
 *
 * @param select Current button
 * @return Next button
 */
int RPSportsLytTopMenu::SelectByKey(int select) {
    int column;
    int x = 0;
    int y = 0;

    if (mIsKeyMode == true) {
        if (mKeySelect < EButton_SportsMax) {
            x = 0;
            y = 0;
        } else if (mKeySelect < EButton_Max) {
            x = mKeySelect - EButton_SportsMax + 1;
            y = 0;
        }

        u32 trig = RPSysCoreController::getActiveController()->getCursorTrig();
        if (trig & (EGG::cCORE_BUTTON_UP | EGG::cCORE_FSSTICK_UP)) {
            y--;
        }
        if (trig & (EGG::cCORE_BUTTON_LEFT | EGG::cCORE_FSSTICK_LEFT)) {
            x--;
        }
        if (trig & (EGG::cCORE_BUTTON_RIGHT | EGG::cCORE_FSSTICK_RIGHT)) {
            x++;
        }
        if (trig & (EGG::cCORE_BUTTON_DOWN | EGG::cCORE_FSSTICK_DOWN)) {
            y++;
        }

        column = (x + cColumnMax) % cColumnMax;
        int pos = (mColumnPos[column] + (y + mColumnNum[column])) %
                  mColumnNum[column];

        if (column == 0) {
            mKeySelect = pos;
            mColumnPos[0] = pos;
        } else if (column < cColumnMax) {
            mKeySelect = column + EButton_SportsMax - 1;
            mColumnPos[1] = 0;
            mColumnPos[2] = 0;
        }

        return mKeySelect;
    }

    u32 trig = RPSysCoreController::getActiveController()->getCursorTrig();
    if ((trig & (EGG::cCORE_BUTTON_UP | EGG::cCORE_FSSTICK_UP)) ||
        (trig & (EGG::cCORE_BUTTON_DOWN | EGG::cCORE_FSSTICK_DOWN)) ||
        (trig & (EGG::cCORE_BUTTON_LEFT | EGG::cCORE_FSSTICK_LEFT)) ||
        (trig & (EGG::cCORE_BUTTON_RIGHT | EGG::cCORE_FSSTICK_RIGHT))) {
        select = mLastSelect;
        mIsKeyMode = true;
        mKeySelect = select;

        if (select < EButton_SportsMax) {
            mColumnPos[0] = select;
        } else if (select < EButton_Max) {
            mColumnPos[1] = 0;
            mColumnPos[2] = 0;
        }

        return select;
    }

    return select;
}

/**
 * @brief Updates the pointer position
 *
 * @return Whether the pointer is on the screen
 */
bool RPSportsLytTopMenu::UpdatePointer() {
    EGG::CoreStatus status =
        *RPSysCoreController::getActiveController()->getCoreStatus();

    mPointerPos.x = -5000.0f;
    mPointerPos.y = -5000.0f;

    if (status.getDPDValidFlag() > 0) {
        mPointerPos = RP_GET_INSTANCE(RPSysCursorDrawMgr)->getActiveCursorPos();
        mPointerRatio = ToScreenRatio(mPointerPos);
        return true;
    }

    return false;
}

/**
 * @brief Converts a position to the range from -1 to 1
 */
EGG::Vector2f RPSportsLytTopMenu::ToScreenRatio(EGG::Vector2f pos) {
    EGG::Vector2f ret;
    ret.x = pos.x / (u16)(EGG::Screen::GetSizeXMax() / 2);
    ret.y = pos.y / (u16)(EGG::Screen::GetSizeYMax() / 2);
    return ret;
}

bool RPSportsLytTopMenu::IsEnd() const {
    return mState == EState_End;
}

s32 RPSportsLytTopMenu::SetNextScene() {
    // The original also checks an impossible range here
    if (mSelect < 0 && mSelect >= EButton_Max) {
        mSelect = 0;
    }

    RP_GET_INSTANCE(RPSysGameOption)->setNextSceneID(sSceneIds[mSelect]);
    return 1;
}

void RPSportsLytTopMenu::SetScreen(RPGrpScreen* pScreen) {
    mpScreen = pScreen;
}

/**
 * @brief Plays the sound effect for a change of the selection
 *
 * @param select Next button
 */
void RPSportsLytTopMenu::PlayCursorSe(int select, EGG::Vector2f pos) {
    EGG::Vector2f sePos = pos;

    if (mIsCursorSe == true) {
        if (select >= EButton_SportsMax ||
            (select < EButton_SportsMax && mSelect >= EButton_SportsMax) ||
            mLastSelect >= EButton_SportsMax) {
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
 * @brief Gets the button of the last scene
 */
int RPSportsLytTopMenu::GetInitialButton() {
    switch (RP_GET_INSTANCE(RPSysGameOption)->getNextSceneID()) {
    case RPSysSceneCreator::ESceneID_RPTnsScene:
        return EButton_Tennis;
    case RPSysSceneCreator::ESceneID_RPBsbScene:
        return EButton_Baseball;
    case RPSysSceneCreator::ESceneID_RPBowScene:
        return EButton_Bowling;
    case RPSysSceneCreator::ESceneID_RPGolScene:
    case RPSysSceneCreator::ESceneID_RPGolCourseSelectScene:
        return EButton_Golf;
    case RPSysSceneCreator::ESceneID_RPBoxScene:
        return EButton_Boxing;
    case RPSysSceneCreator::ESceneID_RPSportsTrainingMenuScene:
        return EButton_Training;
    case RPSysSceneCreator::ESceneID_RPSportsPhysicalMenuScene:
    case RPSysSceneCreator::ESceneID_RPSportsPhysicalPreviewScene:
    case RPSysSceneCreator::ESceneID_RPSportsPhysicalResultScene:
        return EButton_Physical;
    default:
        return EButton_Tennis;
    }
}

// Not in the final game (stripped by the linker), but needed to place -5000.0f
// and the signed conversion constant first in .sdata2. The name and body are
// guesses.
void RPSportsLytTopMenuStripped(EGG::Vector2f* pPos, RPSysLytAnmObj* pAnm,
                                int frame) {
    pPos->x = -5000.0f;
    pPos->y = -5000.0f;
    pAnm->setFrame(frame);
}

#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPKernel/RPSysController.h>
#include <Pack/RPKernel/RPSysCursorDrawMgr.h>
#include <Pack/RPKernel/RPSysKokeshiGenInfo.h>
#include <Pack/RPKernel/RPSysKokeshiIcon.h>
#include <Pack/RPKernel/RPSysLayout.h>
#include <Pack/RPKernel/RPSysLytAnmObj.h>
#include <Pack/RPKernel/RPSysLytResAccessor.h>
#include <Pack/RPKernel/RPSysMessage.h>
#include <Pack/RPKernel/RPSysSystemWinMgr.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsAlphaCtrl.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLayoutButtonMgr.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLayoutUtility.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytBackButton.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytPhysicalMenu.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPhysicalGraph.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPhysicalMgr.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPhysicalText.h>
#include <Pack/RPSystem/RPSysResourceManager.h>
#include <Pack/RPSystem/RPSysSceneCreator.h>
#include <Pack/RPUtility/RPUtlLytButton.h>

#include <egg/core.h>
#include <nw4r/lyt.h>

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses. MWCC emits this file's functions in reverse source
// order, so the definitions run from the highest address down.

extern "C" u32 RPSportsLytAButtonGetSpeakerFlag(s32 player);

//! Message groups in sports_message.bmg
static const int MSG_BOXING = 7000;    //!< Can you use the Nunchuk?
static const int MSG_NO_BOXING = 7006; //!< Events without the Nunchuk
static const int MSG_DONE = 7010;      //!< Only one test a day
static const int MSG_FIRST = 7030;     //!< Explanation of the test

/**
 * @brief Names of the panes of a button or text
 */
struct ButtonPanes {
    const char* pPane;     // at 0x0
    const char* pBounding; // at 0x4
    const char* pUnknown;  // at 0x8, never read
};

//! The buttons, then the texts
static ButtonPanes sButtonPanes[4] = {
    {"P_button_01", "B_button_01", "???????"},
    {"N_lGraphAll_00", "B_lGraphBase_00", "??????????"},
    {"T_measure_00", "?????????", "??????????"},
    {"N_spAgeResult_00", "??????????", "?????????"},
};

static const char* sPaneNames[RPSportsLytPhysicalMenu::EPane_Max] = {
    "N_lGraph1_00", "N_lGraph2_00",     "N_lGraph3_00",   "T_measure_00",
    "N_result_00",  "N_button_01",      "T_spAge_00",     "T_spAge_01",
    "T_spAge_02",   "N_spAgeResult_00", "N_resultAge_00",
};

static const char* sScenePaneName = "N_scene_00";
static const char* sPlayerPaneName = "N_plyar_00";

static const char* sButtonAnmNames[3] = {
    "spFTest_00_activeButton_00.brlan",
    "spFTest_00_activeNgButton_00.brlan",
    "spFTest_00_pushButton_00.brlan",
};

static const char* sGraphAnmNames[2] = {
    "spFTest_00_activeLGraph_00.brlan",
    "spFTest_00_pushLGraph_00.brlan",
};

static const char* sMeasureAnmName = "spFTest_00_measure_00.brlan";
static const char* sSpAgeAnmName = "spFTest_00_spAgeResult_00.brlan";
static const char* sPointTextureName = "msy_point08_00.bti";

/**
 * @brief Creates the objects that the screen uses
 */
void RPSportsLytPhysicalMenu::Init() {
    mpAccessor = RPSysLytResAccessor::create(NULL);
    mpText = new RPSportsPhysicalText();

    mpGraph = new RPSportsPhysicalGraph(FALSE);

    mpBackButton = new RPSportsLytBackButton(1);

    mpAlphaCtrl = new RPSportsAlphaCtrl();

    RPSysKokeshiGenInfo genInfo;
    genInfo.SetGenType(RPSysKokeshiManager::cGenType_Player);
    genInfo.SetPlayerNo(0);
    genInfo.SetIconView(RPSysKokeshiManager::cIconView_CloseUp);
    genInfo.SetWidth(96);
    genInfo.SetHeight(96);
    mpIcon = new RPSysKokeshiIcon(&genInfo);
}

/**
 * @brief Loads the layouts, animations and messages
 *
 * @param pCommon Archive that holds the graph's point texture
 * @param pLocal Archive that holds spFTest.arc
 * @param pStaticLocal Archive that holds the cursor layout
 */
void RPSportsLytPhysicalMenu::LoadResource(EGG::Archive* pCommon,
                                           EGG::Archive* pLocal,
                                           EGG::Archive* pStaticLocal) {
    mpPointTexture = RPSysResourceManager::GetFileFromArchive(
        pCommon, sPointTextureName, NULL);

    mpAccessor->mountArchive(
        RPSysResourceManager::GetFileFromArchive(pLocal, "spFTest.arc", NULL),
        NULL);
    mpLayout = RPSysLayout::create(NULL, mpAccessor, "spFTest_00.brlyt");
    mpFrontLayout = RPSysLayout::create(NULL, mpAccessor, "spFTest_01.brlyt");

    mpInAnm =
        mpLayout->createAnmObj(NULL, mpAccessor, "spFTest_00_in_00.brlan");
    mpInAnm->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);
    mpLayout->bindAnmObjToPane(mpInAnm, "N_scene_00", true);
    mTimer = mpInAnm->getEndFrame() - mpInAnm->getStartFrame();

    mpFrontInAnm = mpFrontLayout->createAnmObj(NULL, mpAccessor,
                                               "spFTest_01_in_01.brlan");
    mpFrontInAnm->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);
    mpFrontLayout->bindAnmObjToPane(mpFrontInAnm, "N_scene_00", true);

    LoadButtons(mpLayout);
    mFrameCursor.Load(pStaticLocal);

    // The (unused) parameter is really the archive
    mpText->CreateMessage(reinterpret_cast<EGG::Heap*>(pStaticLocal));

    void* pBinary =
        RPSysResourceManager::GetMessageResource("sports_message.bmg");
    mpMessage = new RPSysMessage(pBinary);

    mpBackButton->Load(pLocal);
    mpLayout->calc();

    mpPlayerPane = mpLayout->findPane(sPlayerPaneName);
    mpIcon->LoadResource();
}

/**
 * @brief Prepares the screen and loads the past results
 *
 * @param pScreen Screen that the graph is drawn to
 */
void RPSportsLytPhysicalMenu::Reset(RPGrpScreen* pScreen) {
    mKeySelect = 0;
    mSelect = 0;
    mLastSelect = 0;
    mAlpha = 0;

    InitButtons(mpLayout);

    mIsKeyMode = false;
    mIsPointerValid = true;
    mFrameCursor.Reset();
    mpTargetPane = NULL;
    mState = EState_Active;
    mUnk76 = false;
    mpWinMgr = RP_GET_INSTANCE(RPSysSystemWinMgr);

    mpGraph->SetLayout(mpLayout);
    mpGraph->SetResource(pScreen, mpPointTexture, mpText);
    mpScreen = pScreen;

    mpText->SetLayout(mpLayout, mpFrontLayout);
    mpText->Init();
    mpText->SetName(mpIcon->GetName());

    mpGraph->Load(NULL);
    if (!mpGraph->IsNewDate()) {
        mpButtons[EButton_Test]->SetDefaultAnm(EAnm_NotAvailable);
    }

    mpButtonMgr->ResetAnm(mpLayout);
    mFrameCursor.SetEnable(false);
    mpBackButton->Reset();
    mpBackButton->Open();

    // Hide the fitness age when the graph has no results
    if (mpGraph->IsEmpty()) {
        mpPanes[EPane_SpAge0] = mpLayout->findPane(sPaneNames[EPane_SpAge0]);
        mpPanes[EPane_SpAge0]->SetVisible(false);
        mpPanes[EPane_SpAge1] = mpLayout->findPane(sPaneNames[EPane_SpAge1]);
        mpPanes[EPane_SpAge1]->SetVisible(false);
        mpPanes[EPane_SpAge2] = mpLayout->findPane(sPaneNames[EPane_SpAge2]);
        mpPanes[EPane_SpAge2]->SetVisible(false);
    }
}

/**
 * @brief Updates the pointer position
 *
 * @return Whether the pointer is on the screen
 */
bool RPSportsLytPhysicalMenu::UpdatePointer() {
    EGG::CoreStatus status =
        *RPSysCoreController::getActiveController()->getCoreStatus();

    // Without a pointer the position is far away from every button
    mPointerPos.x = -5000.0f;
    mPointerPos.y = -5000.0f;

    if (status.getDPDValidFlag() > 0) {
        mPointerPos = RP_GET_INSTANCE(RPSysCursorDrawMgr)->getActiveCursorPos();
        mPointerRatio = RPSportsLayoutUtility::ToScreenRatio(mPointerPos);
        return true;
    }

    return false;
}

/**
 * @brief Gets the button at a screen position
 *
 * @return Button index, or -1 if there is none
 */
int RPSportsLytPhysicalMenu::GetButtonAt(EGG::Vector2f pos) {
    EGG::Vector2f buttonPos = pos;
    return mpButtonMgr->GetButtonAt(buttonPos, mpLayout);
}

/**
 * @brief Moves the selection with the +Control Pad or the control stick
 * @details The graph is above the test button. The first press only turns the
 * key mode on and selects the last button again.
 *
 * @param select Button under the pointer. The caller passes -1 (none)
 * @return Next button
 */
int RPSportsLytPhysicalMenu::SelectByKey(int select) {
    if (mIsKeyMode == true) {
        int key = mKeySelect;
        u32 trig = RPSysCoreController::getActiveController()
                       ->getCoreStatus()
                       ->getTrigger();

        if ((trig & (EGG::cCORE_BUTTON_UP | EGG::cCORE_FSSTICK_UP)) &&
            key == EButton_Test) {
            key++;
        } else if ((trig &
                    (EGG::cCORE_BUTTON_DOWN | EGG::cCORE_FSSTICK_DOWN)) &&
                   key == EButton_Graph) {
            key--;
        }

        key %= EButton_Max;
        mKeySelect = key;
        return key;
    }

    u32 trig = RPSysCoreController::getActiveController()
                   ->getCoreStatus()
                   ->getTrigger();
    if ((trig & (EGG::cCORE_BUTTON_UP | EGG::cCORE_FSSTICK_UP)) ||
        (trig & (EGG::cCORE_BUTTON_DOWN | EGG::cCORE_FSSTICK_DOWN)) ||
        (trig & (EGG::cCORE_BUTTON_LEFT | EGG::cCORE_FSSTICK_LEFT)) ||
        (trig & (EGG::cCORE_BUTTON_RIGHT | EGG::cCORE_FSSTICK_RIGHT))) {
        mIsKeyMode = true;
        mKeySelect = mLastSelect;
        return mKeySelect;
    }

    return select;
}

/**
 * @brief Starts the in animation
 */
void RPSportsLytPhysicalMenu::Start() {
    mMenuState = EMenuState_In;
    if (RPSportsPhysicalMgr::IsFirstTest()) {
        mMenuState = EMenuState_FirstIn;
    }

    mState = EState_Active;
    mTimer = mpInAnm->getEndFrame() - mpInAnm->getStartFrame();
    mpInAnm->play();
    mpFrontInAnm->play();

    if (!mpGraph->IsNewDate()) {
        mpButtonMgr->StartAnm(EButton_Test, EAnm_NotAvailable, mpLayout);
    }

    mpBackButton->Unfocus();
    mpBackButton->Calc();
    mpBackButton->Calc();
    mpBackButton->Calc();

    mpAlphaCtrl->SetFadeInFrame(mTimer + 2);
    mpAlphaCtrl->SetState(RPSportsAlphaCtrl::EState_FadeIn);
}

bool RPSportsLytPhysicalMenu::IsBack() const {
    return mState == EState_Back;
}

bool RPSportsLytPhysicalMenu::IsEnd() const {
    return mState == EState_End;
}

/**
 * @brief Highlights the next button and moves the cursor to it
 * @details The test button keeps its gray look when today's test is taken. The
 * caller sets mSelect.
 *
 * @param next Next button, or -1 if there is none
 */
inline void RPSportsLytPhysicalMenu::ChangeSelect(int next) {
    if (mSelect == next) {
        return;
    }

    if (mSelect != -1) {
        if (mpGraph->IsNewDate() || mSelect == EButton_Graph) {
            mpButtonMgr->StartAnm(mSelect, EAnm_ActiveOff, mpLayout);
        }
    }

    if (next != -1) {
        if (mpGraph->IsNewDate() || next == EButton_Graph) {
            mpButtonMgr->StartAnm(next, EAnm_ActiveOn, mpLayout);
        }

        mpTargetPane = mpButtonMgr->GetBoundingPane(next);
        if (mpTargetPane != NULL) {
            mFrameCursor.SetTarget(mpTargetPane);
        }
    }
}

/**
 * @brief Plays a sound effect at the pointer or the selected button
 *
 * @param pName Sound name
 */
inline void RPSportsLytPhysicalMenu::PlayDecideSe(const char* pName) {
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

inline void RPSportsLytPhysicalMenu::PushButton(int select) {
    mpButtonMgr->StartAnm(select, EAnm_Push, mpLayout);
    mTimer = mpButtonMgr->GetAnmFrameNum(select);
}

/**
 * @brief Starts the push animation of the graph
 */
inline void RPSportsLytPhysicalMenu::PushGraph(int select) {
    if (mpGraph->IsNewDate() || select == EButton_Graph) {
        // StartAnm ignores the current animation. Change to another one first,
        // so that a second push starts the animation again
        mpButtonMgr->StartAnm(select, EAnm_ActiveOn, mpLayout);
        mpButtonMgr->StartAnm(select, EAnm_Push, mpLayout);
        mTimer = mpButtonMgr->GetAnmFrameNum(select);
    }
}

inline void RPSportsLytPhysicalMenu::OpenWindow(u32 group) {
    mpWinMgr->setSystemWindow(RPSysSystemWinMgr::E_WINDOW_TYPE_TEXT, group,
                              mpMessage, 0);
    mpWinMgr->setCursors();
}

/**
 * @brief Runs the current step: animations, windows and the input of the player
 */
void RPSportsLytPhysicalMenu::UpdateState() {
    mIsPointerValid = UpdatePointer();

    if (mState != EState_Active) {
        return;
    }

    // Not used: no code sets this state
    if (mMenuState == EMenuState_Push) {
        if (--mTimer < 0) {
            mState = EState_End;
        }
    } else if (mMenuState == EMenuState_BoxingPush) {
        // Boxing is one of the events: ask for the Nunchuk after the animation
        if (mTimer < 0) {
            OpenWindow(MSG_BOXING);
            mMenuState = EMenuState_BoxingWindow;
        } else {
            mTimer--;
        }
    } else if (mMenuState == EMenuState_BoxingWindow) {
        switch (mpWinMgr->getResult()) {
        case RPSysSystemWinMgr::RESULT_YES: {
            mMenuState = EMenuState_Save;
            RPSportsPhysicalMgr::StartAsync(mSports, mGames);
            break;
        }

        case RPSysSystemWinMgr::RESULT_NO: {
            mMenuState = EMenuState_NoBoxingWindow;
            OpenWindow(MSG_NO_BOXING);
            break;
        }
        }
    } else if (mMenuState == EMenuState_NoBoxingWindow) {
        // Select the events again, without Boxing
        if (mpWinMgr->getResult() == RPSysSystemWinMgr::RESULT_CONTINUE) {
            mMenuState = EMenuState_Save;
            RPSportsPhysicalMgr::SelectEvents(mSports, mGames, FALSE);
            RPSportsPhysicalMgr::StartAsync(mSports, mGames);
        }
    } else if (mMenuState == EMenuState_Back) {
        // Leave when the push animation has ended
        if (mpBackButton->IsActive()) {
            mState = EState_Back;
        }
    } else if (mMenuState == EMenuState_DoneWindow) {
        switch (mpWinMgr->getResult()) {
        case RPSysSystemWinMgr::RESULT_CONTINUE: {
            mMenuState = EMenuState_Select;
            break;
        }
        }
    } else if (mMenuState == EMenuState_FirstIn) {
        // Explain the test after the in animation
        if (mTimer < 0) {
            OpenWindow(MSG_FIRST);
            mMenuState = EMenuState_FirstWindow;
        } else {
            mTimer--;
        }
    } else if (mMenuState == EMenuState_FirstWindow) {
        switch (mpWinMgr->getResult()) {
        case RPSysSystemWinMgr::RESULT_CONTINUE: {
            mMenuState = EMenuState_In;
            mTimer = -1; // the in animation has played already
            break;
        }
        }
    } else if (mMenuState == EMenuState_In) {
        if (mTimer < 0) {
            // Select the button under the pointer. Without one, select the test
            // button, or the graph when today's test is taken. Select nothing
            // when the pointer is on the back button
            mMenuState = EMenuState_Select;
            mIsPointerValid = false;
            mIsKeyMode = true;
            mSelect = -1;
            mKeySelect = EButton_Test;
            mBackState = EBackState_Off;
            mUnk76 = false;

            if (!mpGraph->IsNewDate()) {
                mKeySelect = EButton_Graph;
            }

            UpdatePointer();

            int select = GetButtonAt(mPointerPos);
            if (select == -1) {
                if (!mpBackButton->IsInside(mPointerPos)) {
                    ChangeSelect(mKeySelect);
                    select = mKeySelect;
                }
            } else if (select != -1) {
                ChangeSelect(select);
                mFrameCursor.SetEnable(false);
            }

            mSelect = select;
            if (select != -1) {
                mLastSelect = select;
            }

            mpAlphaCtrl->SetState(RPSportsAlphaCtrl::EState_None);
        } else {
            mTimer--;
        }
    } else if (mMenuState == EMenuState_Save) {
        if (RPSportsPhysicalMgr::IsSaveFinish()) {
            RP_GET_INSTANCE(RPSysSceneCreator)
                ->changeSceneAfterFade(
                    RPSysSceneCreator::ESceneID_RPSportsPhysicalPreviewScene);
        }
    } else {
        // Waiting for a button
        mFrameCursor.SetEnable(false);

        // B or -: go back
        if (RPSysCoreController::getActiveController()->downTrigger(
                EGG::cCORE_BUTTON_B | EGG::cCORE_BUTTON_MINUS)) {
            if (!mpGraph->IsNewDate()) {
                mpButtons[EButton_Test]->SetDefaultAnm(EAnm_NotAvailable);
            }

            mpButtonMgr->ResetAnm(mpLayout);
            mFrameCursor.SetEnable(false);
            mMenuState = EMenuState_Back;
            mpBackButton->Push();
            RP_GET_INSTANCE(RPSndAudioMgr)->stopStream(30);
            return;
        }

        // A: push the selected button
        if (RPSysCoreController::getActiveController()->downTrigger(
                EGG::cCORE_BUTTON_A) &&
            mSelect != -1) {
            if (mSelect == EButton_Test) {
                if (!mpGraph->IsNewDate()) {
                    PlayDecideSe("RP_COMMON_SE_KEY_NG_Decide_CTSP");
                    PlayDecideSe("RP_COMMON_SE_KEY_NG_Decide_TVSP");
                    mMenuState = EMenuState_DoneWindow;
                    OpenWindow(MSG_DONE);
                    return;
                }

                PlayDecideSe("RP_COMMON_SE_KEY_A_02_CTSP");
                PlayDecideSe("RP_COMMON_SE_KEY_A_02_TVSP");
                PushButton(mSelect);

                RPSportsPhysicalMgr::SelectEvents(mSports, mGames, TRUE);
                if (RPSportsPhysicalMgr::HasBowling(mSports)) {
                    mMenuState = EMenuState_BoxingPush;
                } else {
                    mMenuState = EMenuState_Save;
                    RPSportsPhysicalMgr::StartAsync(mSports, mGames);
                }
                return;
            }

            PlayDecideSe("RP_COMMON_SE_KEY_A_03_CTSP");
            PlayDecideSe("RP_COMMON_SE_KEY_A_03_TVSP");
            PushGraph(mSelect);
            mpGraph->ChangeMonthNum();
        }

        // Change the selection. The pointer comes before the +Control Pad
        int select = GetButtonAt(mPointerPos);

        if (select != -1) {
            if (select != mSelect || mIsKeyMode == true) {
                RPSysCoreController::getActiveController()->rumble(
                    RPSysCoreController::cRumblePattern_Cursor);
                PlayCursorSe(mPointerRatio);
            }

            mIsKeyMode = false;
            mBackState = EBackState_Off;
            mpBackButton->Unfocus();
            ChangeSelect(select);
        } else if (select == -1) {
            if (mpBackButton->IsInside(mPointerPos)) {
                mIsKeyMode = false;
                ChangeSelect(select);

                if (RPSysCoreController::getActiveController()->downTrigger(
                        EGG::cCORE_BUTTON_A)) {
                    mMenuState = EMenuState_Back;
                    mpBackButton->Push();
                    RP_GET_INSTANCE(RPSndAudioMgr)->stopStream(30);
                } else if (mBackState == EBackState_Off) {
                    mBackState = EBackState_On;
                    mpBackButton->Focus(
                        RPSysCoreController::getActiveController()
                            ->getPlayerNo());
                }
            } else {
                mBackState = EBackState_Off;
                mpBackButton->Unfocus();
                select = SelectByKey(select);

                if (mIsKeyMode == true) {
                    mFrameCursor.SetEnable(true);
                }

                ChangeSelect(select);

                if (select != mSelect && select != -1) {
                    EGG::Vector2f pos = mFrameCursor.GetTargetScreenPos();
                    PlayCursorSe(pos);
                }
            }
        }

        mSelect = select;
        if (select != -1) {
            mLastSelect = select;
        }
    }
}

/**
 * @brief Creates the buttons and the texts, and their animations
 */
void RPSportsLytPhysicalMenu::LoadButtons(RPSysLayout* pLayout) {
    mpButtonMgr = new RPSportsLayoutButtonMgr();

    mpButtons[EButton_Test] = new RPUtlLytButton();
    mpButtons[EButton_Test]->SetAnmObj(
        EAnm_ActiveOff,
        pLayout->createAnmObj(NULL, mpAccessor, sButtonAnmNames[0]));
    mpButtons[EButton_Test]->SetAnmObj(
        EAnm_ActiveOn,
        pLayout->createAnmObj(NULL, mpAccessor, sButtonAnmNames[0]));
    mpButtons[EButton_Test]->SetAnmObj(
        EAnm_Push,
        pLayout->createAnmObj(NULL, mpAccessor, sButtonAnmNames[2]));
    mpButtons[EButton_Test]->SetAnmObj(
        EAnm_NotAvailable,
        pLayout->createAnmObj(NULL, mpAccessor, sButtonAnmNames[1]));
    mpButtons[EButton_Test]->SetKeepFrame(true);
    mpButtons[EButton_Test]->SetForceBind(false);
    mpButtons[EButton_Test]->SetBringToFront(false);

    mpButtons[EButton_Graph] = new RPUtlLytButton();
    mpButtons[EButton_Graph]->SetAnmObj(
        EAnm_ActiveOff,
        pLayout->createAnmObj(NULL, mpAccessor, sGraphAnmNames[0]));
    mpButtons[EButton_Graph]->SetAnmObj(
        EAnm_ActiveOn,
        pLayout->createAnmObj(NULL, mpAccessor, sGraphAnmNames[0]));
    mpButtons[EButton_Graph]->SetAnmObj(
        EAnm_Push,
        pLayout->createAnmObj(NULL, mpAccessor, sGraphAnmNames[1]));
    mpButtons[EButton_Graph]->SetForceBind(false);
    mpButtons[EButton_Graph]->SetBringToFront(false);
    mpButtons[EButton_Graph]->SetKeepFrame(true);

    mpTextMgr = new RPSportsLayoutButtonMgr();

    mpTexts[EText_Measure] = new RPUtlLytButton();
    mpTexts[EText_Measure]->SetAnmObj(
        EAnm_ActiveOff,
        pLayout->createAnmObj(NULL, mpAccessor, sMeasureAnmName));
    mpTexts[EText_Measure]->SetAnmObj(
        EAnm_ActiveOn,
        pLayout->createAnmObj(NULL, mpAccessor, sMeasureAnmName));
    mpTexts[EText_Measure]->SetForceBind(false);
    mpTexts[EText_Measure]->SetBringToFront(false);
    mpTexts[EText_Measure]->SetResetFrame(30);

    mpTexts[EText_SpAgeResult] = new RPUtlLytButton();
    mpTexts[EText_SpAgeResult]->SetAnmObj(
        EAnm_ActiveOff,
        pLayout->createAnmObj(NULL, mpAccessor, sSpAgeAnmName));
    mpTexts[EText_SpAgeResult]->SetAnmObj(
        EAnm_ActiveOn,
        pLayout->createAnmObj(NULL, mpAccessor, sSpAgeAnmName));
    mpTexts[EText_SpAgeResult]->SetResetFrame(15);
    mpTexts[EText_SpAgeResult]->SetForceBind(false);
    mpTexts[EText_SpAgeResult]->SetBringToFront(false);
}

/**
 * @brief Connects the buttons and texts to their panes and sets which panes the
 * screen shows
 */
void RPSportsLytPhysicalMenu::InitButtons(RPSysLayout* pLayout) {
    mMenuState = EMenuState_Reset;

    for (int i = 0; i < EButton_Max; i++) {
        mpButtons[i]->SetBringToFront(false);
        mpButtons[i]->SetForceBind(false);
        mpButtons[i]->SetPane(pLayout->findPane(sButtonPanes[i].pPane));
        mpButtons[i]->SetBoundingPane(
            pLayout->findPane(sButtonPanes[i].pBounding));
        mpButtonMgr->Add(i, mpButtons[i]);
    }

    for (int i = 0; i < EText_Max; i++) {
        mpTexts[i]->SetPane(
            pLayout->findPane(sButtonPanes[i + EButton_Max].pPane));
        mpTextMgr->Add(i, mpTexts[i]);
    }
    mpTextMgr->ResetAnm(mpLayout);

    mpPanes[EPane_Graph1] = pLayout->findPane(sPaneNames[EPane_Graph1]);
    mpPanes[EPane_Graph1]->SetVisible(true);
    mpPanes[EPane_Graph2] = pLayout->findPane(sPaneNames[EPane_Graph2]);
    mpPanes[EPane_Graph2]->SetVisible(false);
    mpPanes[EPane_Graph3] = pLayout->findPane(sPaneNames[EPane_Graph3]);
    mpPanes[EPane_Graph3]->SetVisible(false);
    mpGraph->SetMonthPanes(mpPanes[EPane_Graph1], mpPanes[EPane_Graph2],
                          mpPanes[EPane_Graph3]);

    mpPanes[EPane_Measure] = pLayout->findPane(sPaneNames[EPane_Measure]);
    mpPanes[EPane_Measure]->SetVisible(false);
    mpPanes[EPane_Result] = pLayout->findPane(sPaneNames[EPane_Result]);
    mpPanes[EPane_Result]->SetVisible(false);
    mpPanes[EPane_Button] = pLayout->findPane(sPaneNames[EPane_Button]);
    mpPanes[EPane_Button]->SetVisible(true);
    mpPanes[EPane_SpAgeResult] =
        pLayout->findPane(sPaneNames[EPane_SpAgeResult]);
    mpPanes[EPane_SpAgeResult]->SetVisible(false);
    mpPanes[EPane_ResultAge] =
        mpFrontLayout->findPane(sPaneNames[EPane_ResultAge]);
    mpPanes[EPane_ResultAge]->SetVisible(false);
}

/**
 * @brief Updates the layouts, the graph and the cursor
 */
void RPSportsLytPhysicalMenu::Calc() {
    mpBackButton->Calc();
    mpLayout->calc();

    mpGraph->UpdateCorners(mpLayout);
    mpGraph->Calc();

    if (mpTargetPane != NULL) {
        mFrameCursor.SetTarget(mpTargetPane);
    }
    mFrameCursor.Calc();

    mAlpha = static_cast<u8>(mpAlphaCtrl->Calc());
    mpFrontLayout->calc();
}

/**
 * @brief Draws the main layout, the back button and the Mii of the player
 */
void RPSportsLytPhysicalMenu::Draw() {
    mpBackButton->Draw();
    mpLayout->draw();
    mFrameCursor.Draw();

    GXColor color;
    color.r = 255;
    color.g = 255;
    color.b = 255;
    color.a = mAlpha;
    RPSysLayout::drawKokeshiIcon(mpScreen, mpPlayerPane, mpIcon, color);
    mpPlayerPane->SetAlpha(mAlpha);
}

/**
 * @brief Draws the layout that is over the graph (spFTest_01.brlyt)
 */
void RPSportsLytPhysicalMenu::DrawFront() {
    mpFrontLayout->draw();
}

/**
 * @brief Draws the lines of the graph and the triangle of the statistics
 */
void RPSportsLytPhysicalMenu::DrawGraph3D() {
    mpGraph->Draw3D(mAlpha);
}

/**
 * @brief Draws the points of the graph
 */
void RPSportsLytPhysicalMenu::DrawGraph() {
    mpGraph->DrawPoints(mAlpha);
}

void RPSportsLytPhysicalMenu::Exit() {}

void RPSportsLytPhysicalMenu::PlayCursorSe(EGG::Vector2f pos) {
    EGG::Vector2f sePos = pos;
    RP_GET_INSTANCE(RPSndAudioMgr)->startSystemSe("RP_COMMON_SE_KEY_CURSOR_02");
}

// MATCH: Puts -5000.0f first in .sdata2. The linker strips the function. Its
// name and body are guesses.
void RPSportsLytPhysicalMenuStripped(EGG::Vector2f* pPos) {
    pPos->x = -5000.0f;
    pPos->y = -5000.0f;
}

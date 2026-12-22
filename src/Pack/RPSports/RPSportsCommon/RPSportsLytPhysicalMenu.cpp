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

// NOTE: RPSportsPhysicalGraph's unit is not decompiled yet, so only what this
// layout uses is declared here.

//! Graph of the past fitness test results (RPSportsPhysicalGraph)
class RPSportsPhysicalGraph {
public:
    /**
     * @brief Sets the objects that the graph draws with
     */
    void SetResource(RPGrpScreen* pScreen, void* pPointTexture,
                     RPSportsPhysicalText* pText) {
        mpScreen = pScreen;
        mpPointTexture = pPointTexture;
        mpText = pText;
    }

private:
    char _0000[0x1970];
    void* mpPointTexture;         // at 0x1970
    RPGrpScreen* mpScreen;        // at 0x1974
    RPSportsPhysicalText* mpText; // at 0x1978
    char _197C[0x19F8 - 0x197C];
};

extern "C" RPSportsPhysicalGraph* fn_8020F530(void* pMem, BOOL isResult);
extern "C" void fn_8020F030(RPSportsPhysicalGraph* pGraph,
                            RPSysLayout* pLayout);
extern "C" void fn_8020EF88(RPSportsPhysicalGraph* pGraph,
                            nw4r::lyt::Pane* pPane1, nw4r::lyt::Pane* pPane2,
                            nw4r::lyt::Pane* pPane3);
extern "C" void fn_8020EB6C(RPSportsPhysicalGraph* pGraph,
                            RPSysKokeshiIcon* pIcon);
extern "C" void fn_8020EDBC(RPSportsPhysicalGraph* pGraph,
                            RPSysLayout* pLayout);
extern "C" void fn_8020DED4(RPSportsPhysicalGraph* pGraph);
extern "C" void fn_8020EEA4(RPSportsPhysicalGraph* pGraph);
extern "C" BOOL fn_8020E918(RPSportsPhysicalGraph* pGraph);
extern "C" BOOL fn_8020BAA4(RPSportsPhysicalGraph* pGraph);
extern "C" void fn_8020D0EC(RPSportsPhysicalGraph* pGraph, u8 alpha);
extern "C" void fn_8020D6E0(RPSportsPhysicalGraph* pGraph, u8 alpha);

// TODO: Use the real member once RPSysSystemWinMgr is decompiled. It gives the
// window to the active controller.
extern "C" void fn_801A214C(RPSysSystemWinMgr* pWinMgr);

// The symbol is named after RPSportsAlphaCtrl::Reset, but it is used as the
// constructor here (the result is kept).
extern "C" RPSportsAlphaCtrl* Reset__17RPSportsAlphaCtrlFv(void* pMem);

extern "C" u32 fn_801D0120(s32 player);

/**
 * @brief Names of a button's panes
 */
struct ButtonPanes {
    const char* pPane;     // at 0x0
    const char* pBounding; // at 0x4
    const char* pUnknown;  // at 0x8
};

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
 * @brief Creates the objects that the layout uses
 */
void RPSportsLytPhysicalMenu::Init() {
    mpAccessor = RPSysLytResAccessor::create(NULL);
    mpText = new RPSportsPhysicalText();

    void* pGraph = operator new(sizeof(RPSportsPhysicalGraph));
    if (pGraph != NULL) {
        pGraph = fn_8020F530(pGraph, FALSE);
    }
    mpGraph = static_cast<RPSportsPhysicalGraph*>(pGraph);

    mpBackButton = new RPSportsLytBackButton(1);

    void* pAlphaCtrl = operator new(sizeof(RPSportsAlphaCtrl));
    if (pAlphaCtrl != NULL) {
        pAlphaCtrl = Reset__17RPSportsAlphaCtrlFv(pAlphaCtrl);
    }
    mpAlphaCtrl = static_cast<RPSportsAlphaCtrl*>(pAlphaCtrl);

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
    mpButtonLayout = RPSysLayout::create(NULL, mpAccessor, "spFTest_01.brlyt");

    mpInAnm =
        mpLayout->createAnmObj(NULL, mpAccessor, "spFTest_00_in_00.brlan");
    mpInAnm->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);
    mpLayout->bindAnmObjToPane(mpInAnm, "N_scene_00", true);
    mTimer = mpInAnm->getEndFrame() - mpInAnm->getStartFrame();

    mpButtonInAnm = mpButtonLayout->createAnmObj(NULL, mpAccessor,
                                                 "spFTest_01_in_01.brlan");
    mpButtonInAnm->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);
    mpButtonLayout->bindAnmObjToPane(mpButtonInAnm, "N_scene_00", true);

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
 * @brief Resets the menu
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

    fn_8020F030(mpGraph, mpLayout);
    mpGraph->SetResource(pScreen, mpPointTexture, mpText);
    mpScreen = pScreen;

    mpText->SetLayout(mpLayout, mpButtonLayout);
    mpText->Init();
    mpText->SetName(mpIcon->GetName());

    fn_8020EB6C(mpGraph, NULL);
    if (!fn_8020BAA4(mpGraph)) {
        mpButtons[EButton_Test]->SetDefaultAnm(0);
    }

    mpButtonMgr->ResetAnm(mpLayout);
    mFrameCursor.SetEnable(false);
    mpBackButton->Reset();
    mpBackButton->Open();

    if (fn_8020E918(mpGraph)) {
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
 *
 * @param select Current button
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
 * @brief Starts the opening animation
 */
void RPSportsLytPhysicalMenu::Start() {
    mMenuState = EMenuState_In;
    if (RPSportsPhysicalMgr::IsFirstTest()) {
        mMenuState = EMenuState_FirstIn;
    }

    mState = EState_Active;
    mTimer = mpInAnm->getEndFrame() - mpInAnm->getStartFrame();
    mpInAnm->play();
    mpButtonInAnm->play();

    if (!fn_8020BAA4(mpGraph)) {
        mpButtonMgr->StartAnm(EButton_Test, 0, mpLayout);
    }

    mpBackButton->Unfocus();
    mpBackButton->Calc();
    mpBackButton->Calc();
    mpBackButton->Calc();

    mpAlphaCtrl->SetOutFrame(mTimer + 2);
    mpAlphaCtrl->SetState(RPSportsAlphaCtrl::EState_Out);
}

/**
 * @brief Tests whether the player went back
 */
bool RPSportsLytPhysicalMenu::IsBack() const {
    return mState == EState_Back;
}

/**
 * @brief Tests whether a test is about to start
 */
bool RPSportsLytPhysicalMenu::IsEnd() const {
    return mState == EState_End;
}

/**
 * @brief Changes the selected button's animations and the cursor
 *
 * @param next Next button, or -1 if there is none
 */
inline void RPSportsLytPhysicalMenu::ChangeSelect(int next) {
    if (mSelect == next) {
        return;
    }

    if (mSelect != -1) {
        if (fn_8020BAA4(mpGraph) || mSelect == EButton_Graph) {
            mpButtonMgr->StartAnm(mSelect, 2, mpLayout);
        }
    }

    if (next != -1) {
        if (fn_8020BAA4(mpGraph) || next == EButton_Graph) {
            mpButtonMgr->StartAnm(next, 1, mpLayout);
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
                fn_801D0120(RPSysCoreController::getActiveController()
                                ->getPlayerNo()));
    } else {
        RP_GET_INSTANCE(RPSndAudioMgr)
            ->startPointCursorSe(
                pName, mPointerRatio, 0.5f,
                fn_801D0120(RPSysCoreController::getActiveController()
                                ->getPlayerNo()));
    }
}

/**
 * @brief Starts the push animation of the test button
 */
inline void RPSportsLytPhysicalMenu::PushButton(int select) {
    mpButtonMgr->StartAnm(select, 3, mpLayout);
    mTimer = mpButtonMgr->GetAnmFrameNum(select);
}

/**
 * @brief Starts the push animation of the graph
 */
inline void RPSportsLytPhysicalMenu::PushGraph(int select) {
    if (fn_8020BAA4(mpGraph) || select == EButton_Graph) {
        mpButtonMgr->StartAnm(select, 1, mpLayout);
        mpButtonMgr->StartAnm(select, 3, mpLayout);
        mTimer = mpButtonMgr->GetAnmFrameNum(select);
    }
}

/**
 * @brief Opens a system window
 *
 * @param group Message group
 */
inline void RPSportsLytPhysicalMenu::OpenWindow(u32 group) {
    mpWinMgr->setSystemWindow(RPSysSystemWinMgr::E_WINDOW_TYPE_TEXT, group,
                              mpMessage, 0);
    fn_801A214C(mpWinMgr);
}

/**
 * @brief Handles the input
 */
void RPSportsLytPhysicalMenu::UpdateState() {
    mIsPointerValid = UpdatePointer();

    if (mState != EState_Active) {
        return;
    }

    if (mMenuState == EMenuState_Push) {
        if (--mTimer < 0) {
            mState = EState_End;
        }
    } else if (mMenuState == EMenuState_BowlingPush) {
        if (mTimer < 0) {
            OpenWindow(0x1B58);
            mMenuState = EMenuState_BowlingWindow;
        } else {
            mTimer--;
        }
    } else if (mMenuState == EMenuState_BowlingWindow) {
        switch (mpWinMgr->getResult()) {
        case RPSysSystemWinMgr::RESULT_YES: {
            mMenuState = EMenuState_Save;
            RPSportsPhysicalMgr::StartAsync(mSports, mGames);
            break;
        }

        case RPSysSystemWinMgr::RESULT_NO: {
            mMenuState = EMenuState_NoBowlingWindow;
            OpenWindow(0x1B5E);
            break;
        }
        }
    } else if (mMenuState == EMenuState_NoBowlingWindow) {
        if (mpWinMgr->getResult() == RPSysSystemWinMgr::RESULT_CONTINUE) {
            mMenuState = EMenuState_Save;
            RPSportsPhysicalMgr::SelectEvents(mSports, mGames, FALSE);
            RPSportsPhysicalMgr::StartAsync(mSports, mGames);
        }
    } else if (mMenuState == EMenuState_Back) {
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
        if (mTimer < 0) {
            OpenWindow(0x1B76);
            mMenuState = EMenuState_FirstWindow;
        } else {
            mTimer--;
        }
    } else if (mMenuState == EMenuState_FirstWindow) {
        switch (mpWinMgr->getResult()) {
        case RPSysSystemWinMgr::RESULT_CONTINUE: {
            mMenuState = EMenuState_In;
            mTimer = -1;
            break;
        }
        }
    } else if (mMenuState == EMenuState_In) {
        if (mTimer < 0) {
            mMenuState = EMenuState_Select;
            mIsPointerValid = false;
            mIsKeyMode = true;
            mSelect = -1;
            mKeySelect = EButton_Test;
            mBackState = 2;
            mUnk76 = false;

            if (!fn_8020BAA4(mpGraph)) {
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
        mFrameCursor.SetEnable(false);

        if (RPSysCoreController::getActiveController()->downTrigger(
                EGG::cCORE_BUTTON_B | EGG::cCORE_BUTTON_MINUS)) {
            if (!fn_8020BAA4(mpGraph)) {
                mpButtons[EButton_Test]->SetDefaultAnm(0);
            }

            mpButtonMgr->ResetAnm(mpLayout);
            mFrameCursor.SetEnable(false);
            mMenuState = EMenuState_Back;
            mpBackButton->Push();
            RP_GET_INSTANCE(RPSndAudioMgr)->stopStream(30);
            return;
        }

        if (RPSysCoreController::getActiveController()->downTrigger(
                EGG::cCORE_BUTTON_A) &&
            mSelect != -1) {
            if (mSelect == EButton_Test) {
                if (!fn_8020BAA4(mpGraph)) {
                    PlayDecideSe("RP_COMMON_SE_KEY_NG_Decide_CTSP");
                    PlayDecideSe("RP_COMMON_SE_KEY_NG_Decide_TVSP");
                    mMenuState = EMenuState_DoneWindow;
                    OpenWindow(0x1B62);
                    return;
                }

                PlayDecideSe("RP_COMMON_SE_KEY_A_02_CTSP");
                PlayDecideSe("RP_COMMON_SE_KEY_A_02_TVSP");
                PushButton(mSelect);

                RPSportsPhysicalMgr::SelectEvents(mSports, mGames, TRUE);
                if (RPSportsPhysicalMgr::HasBowling(mSports)) {
                    mMenuState = EMenuState_BowlingPush;
                } else {
                    mMenuState = EMenuState_Save;
                    RPSportsPhysicalMgr::StartAsync(mSports, mGames);
                }
                return;
            }

            PlayDecideSe("RP_COMMON_SE_KEY_A_03_CTSP");
            PlayDecideSe("RP_COMMON_SE_KEY_A_03_TVSP");
            PushGraph(mSelect);
            fn_8020EEA4(mpGraph);
        }

        int select = GetButtonAt(mPointerPos);

        if (select != -1) {
            if (select != mSelect || mIsKeyMode == true) {
                RPSysCoreController::getActiveController()->rumble(
                    RPSysCoreController::cRumblePattern_Cursor);
                PlayCursorSe(mPointerRatio);
            }

            mIsKeyMode = false;
            mBackState = 2;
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
                } else if (mBackState == 2) {
                    mBackState = 0;
                    mpBackButton->Focus(
                        RPSysCoreController::getActiveController()
                            ->getPlayerNo());
                }
            } else {
                mBackState = 2;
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
 * @brief Creates the buttons and their animations
 *
 * @param pLayout Layout
 */
void RPSportsLytPhysicalMenu::LoadButtons(RPSysLayout* pLayout) {
    mpButtonMgr = new RPSportsLayoutButtonMgr();

    mpButtons[EButton_Test] = new RPUtlLytButton();
    mpButtons[EButton_Test]->SetAnmObj(
        2, pLayout->createAnmObj(NULL, mpAccessor, sButtonAnmNames[0]));
    mpButtons[EButton_Test]->SetAnmObj(
        1, pLayout->createAnmObj(NULL, mpAccessor, sButtonAnmNames[0]));
    mpButtons[EButton_Test]->SetAnmObj(
        3, pLayout->createAnmObj(NULL, mpAccessor, sButtonAnmNames[2]));
    mpButtons[EButton_Test]->SetAnmObj(
        0, pLayout->createAnmObj(NULL, mpAccessor, sButtonAnmNames[1]));
    mpButtons[EButton_Test]->SetKeepFrame(true);
    mpButtons[EButton_Test]->SetForceBind(false);
    mpButtons[EButton_Test]->SetBringToFront(false);

    mpButtons[EButton_Graph] = new RPUtlLytButton();
    mpButtons[EButton_Graph]->SetAnmObj(
        2, pLayout->createAnmObj(NULL, mpAccessor, sGraphAnmNames[0]));
    mpButtons[EButton_Graph]->SetAnmObj(
        1, pLayout->createAnmObj(NULL, mpAccessor, sGraphAnmNames[0]));
    mpButtons[EButton_Graph]->SetAnmObj(
        3, pLayout->createAnmObj(NULL, mpAccessor, sGraphAnmNames[1]));
    mpButtons[EButton_Graph]->SetForceBind(false);
    mpButtons[EButton_Graph]->SetBringToFront(false);
    mpButtons[EButton_Graph]->SetKeepFrame(true);

    mpTextMgr = new RPSportsLayoutButtonMgr();

    mpTexts[0] = new RPUtlLytButton();
    mpTexts[0]->SetAnmObj(
        2, pLayout->createAnmObj(NULL, mpAccessor, sMeasureAnmName));
    mpTexts[0]->SetAnmObj(
        1, pLayout->createAnmObj(NULL, mpAccessor, sMeasureAnmName));
    mpTexts[0]->SetForceBind(false);
    mpTexts[0]->SetBringToFront(false);
    mpTexts[0]->SetResetFrame(30);

    mpTexts[1] = new RPUtlLytButton();
    mpTexts[1]->SetAnmObj(
        2, pLayout->createAnmObj(NULL, mpAccessor, sSpAgeAnmName));
    mpTexts[1]->SetAnmObj(
        1, pLayout->createAnmObj(NULL, mpAccessor, sSpAgeAnmName));
    mpTexts[1]->SetResetFrame(15);
    mpTexts[1]->SetForceBind(false);
    mpTexts[1]->SetBringToFront(false);
}

/**
 * @brief Connects the buttons to their panes
 *
 * @param pLayout Layout
 */
void RPSportsLytPhysicalMenu::InitButtons(RPSysLayout* pLayout) {
    mMenuState = EMenuState_0;

    for (int i = 0; i < EButton_Max; i++) {
        mpButtons[i]->SetBringToFront(false);
        mpButtons[i]->SetForceBind(false);
        mpButtons[i]->SetPane(pLayout->findPane(sButtonPanes[i].pPane));
        mpButtons[i]->SetBoundingPane(
            pLayout->findPane(sButtonPanes[i].pBounding));
        mpButtonMgr->Add(i, mpButtons[i]);
    }

    for (int i = 0; i < 2; i++) {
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
    fn_8020EF88(mpGraph, mpPanes[EPane_Graph1], mpPanes[EPane_Graph2],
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
        mpButtonLayout->findPane(sPaneNames[EPane_ResultAge]);
    mpPanes[EPane_ResultAge]->SetVisible(false);
}

void RPSportsLytPhysicalMenu::Calc() {
    mpBackButton->Calc();
    mpLayout->calc();

    fn_8020EDBC(mpGraph, mpLayout);
    fn_8020DED4(mpGraph);

    if (mpTargetPane != NULL) {
        mFrameCursor.SetTarget(mpTargetPane);
    }
    mFrameCursor.Calc();

    mAlpha = static_cast<u8>(mpAlphaCtrl->Calc());
    mpButtonLayout->calc();
}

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
 * @brief Draws the button layout (spFTest_01.brlyt)
 */
void RPSportsLytPhysicalMenu::DrawButton() {
    mpButtonLayout->draw();
}

/**
 * @brief Draws the lines of the graph
 */
void RPSportsLytPhysicalMenu::DrawGraph3D() {
    fn_8020D6E0(mpGraph, mAlpha);
}

/**
 * @brief Draws the points of the graph
 */
void RPSportsLytPhysicalMenu::DrawGraph() {
    fn_8020D0EC(mpGraph, mAlpha);
}

void RPSportsLytPhysicalMenu::Exit() {}

/**
 * @brief Plays the sound effect for a change of the selection
 */
void RPSportsLytPhysicalMenu::PlayCursorSe(EGG::Vector2f pos) {
    EGG::Vector2f sePos = pos;
    RP_GET_INSTANCE(RPSndAudioMgr)->startSystemSe("RP_COMMON_SE_KEY_CURSOR_02");
}

// Not in the final game (stripped by the linker), but needed to place -5000.0f
// first in .sdata2. The name and body are guesses.
void RPSportsLytPhysicalMenuStripped(EGG::Vector2f* pPos) {
    pPos->x = -5000.0f;
    pPos->y = -5000.0f;
}

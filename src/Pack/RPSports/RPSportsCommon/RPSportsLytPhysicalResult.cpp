#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPKernel/RPSysController.h>
#include <Pack/RPKernel/RPSysCursorDrawMgr.h>
#include <Pack/RPKernel/RPSysEffectBase.h>
#include <Pack/RPKernel/RPSysEffectCreator.h>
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
#include <Pack/RPSports/RPSportsCommon/RPSportsLytAButton.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytPhysicalResult.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPhysicalMgr.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPhysicalResultScene/RPSportsPhysicalResultScene.h>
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
    char _197C[0x1994 - 0x197C];

public:
    s32 mUnk1994; // at 0x1994

private:
    char _1998[0x19E0 - 0x1998];

public:
    bool mIsCrash; // at 0x19E0 (the shown age falls over)

private:
    char _19E1[0x19F8 - 0x19E1];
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
extern "C" BOOL fn_8020E994(RPSportsPhysicalGraph* pGraph);
extern "C" void fn_8020E3F8(RPSportsPhysicalGraph* pGraph);
extern "C" void fn_8020C78C(RPSportsPhysicalGraph* pGraph);
extern "C" void fn_8020D0EC(RPSportsPhysicalGraph* pGraph, u8 alpha);
extern "C" void fn_8020BC40(RPSportsPhysicalGraph* pGraph, u8 alpha);
extern "C" void fn_8020D6E0(RPSportsPhysicalGraph* pGraph, u8 alpha);

// TODO: These belong to RPSportsMailMgr. Use the real members once that unit
// is decompiled.
extern "C" void* lbl_804BF760;
extern "C" void fn_80214318(void* pMailMgr);
extern "C" void fn_8021431C(void* pMailMgr);
extern "C" void fn_80214320(void* pMailMgr, RPSysMessage* pMessage,
                            EGG::Heap* pHeap);
extern "C" void fn_802143E8();
extern "C" void fn_8021442C();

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

// Unused, but their strings are in the final game
static const char* const sModeNames[3] = {"Normal", "Training", "Physical"};
static const char* const sSportNames[5] = {"TNS", "BSB", "BOW", "GOL", "BOX"};

static ButtonPanes sButtonPanes[RPSportsLytPhysicalResult::EButton_Max] = {
    {"N_button_01", "B_button_01", "???????"},
    {"N_lGraphAll_00", "B_lGraphBase_00", "??????????"},
};

static ButtonPanes sTextPanes[RPSportsLytPhysicalResult::EText_Max] = {
    {"T_measure_00", "?????????", "??????????"},
    {"N_spAgeResult_00", "??????????", "?????????"},
    {"N_result_00", "???????", "???????????"},
    {"N_spAge_00", "????????", "?????????"},
    {"N_resultBnr_00", "???????", "???????????"},
    {"N_resultAge_00", "????????", "?????????"},
    {"N_resultSpAge_00", "????????", "?????????"},
    {"N_resultBnr_02", "????????", "?????????"},
};

static const char* sPaneNames[RPSportsLytPhysicalResult::EPane_Max] = {
    "N_lGraph1_00", "N_lGraph2_00", "N_lGraph3_00",
    "T_measure_00", "N_result_00",  "N_button_01",
};

static const char* sScenePaneName = "N_scene_00";
static const char* sPlayerPaneName = "N_plyar_00";

static const char* sButtonAnmNames[4] = {
    "spFTest_00_activeButton_00.brlan",
    "spFTest_00_activeNgButton_00.brlan",
    "spFTest_00_pushButton_00.brlan",
    "spFTest_00_inButton_00.brlan",
};

static const char* sGraphAnmNames[3] = {
    "spFTest_00_activeLGraph_00.brlan",
    "spFTest_00_pushLGraph_00.brlan",
    "spFTest_00_onLGraph_00.brlan",
};

static const char* sTextAnmNames[5] = {
    "spFTest_00_measure_00.brlan",   "spFTest_00_spAgeResult_00.brlan",
    "spFTest_00_result_00.brlan",    "spFTest_00_result_01.brlan",
    "spFTest_01_resultBnr_00.brlan",
};

static const char* sAgeAnmNames[4] = {
    "spFTest_01_inAge_00.brlan",
    "spFTest_01_outAge_00.brlan",
    "spFTest_01_inCrash_00.brlan",
    "spFTest_01_outCrash_00.brlan",
};

static const char* sSpAgeAnmNames[2] = {
    "spFTest_01_inSpAge_00.brlan",
    "spFTest_01_outSpAge_00.brlan",
};

static const char* sBackAnmNames[2] = {
    "spFTest_01_inBack_00.brlan",
    "spFTest_01_outBack_00.brlan",
};

static const char* sPointTextureName = "msy_point08_00.bti";
static const char* sEffectPaneName = "N_effect_00";

/**
 * @brief Creates the objects that the layout uses
 */
void RPSportsLytPhysicalResult::Init() {
    mpAccessor = RPSysLytResAccessor::create(NULL);
    mpText = new RPSportsPhysicalText();

    void* pGraph = operator new(sizeof(RPSportsPhysicalGraph));
    if (pGraph != NULL) {
        pGraph = fn_8020F530(pGraph, TRUE);
    }
    mpGraph = static_cast<RPSportsPhysicalGraph*>(pGraph);

    mpAButton = new RPSportsLytAButton();

    void* pAlphaCtrl = operator new(sizeof(RPSportsAlphaCtrl));
    if (pAlphaCtrl != NULL) {
        pAlphaCtrl = Reset__17RPSportsAlphaCtrlFv(pAlphaCtrl);
    }
    mpAlphaCtrl = static_cast<RPSportsAlphaCtrl*>(pAlphaCtrl);

    {
        RPSysKokeshiGenInfo genInfo;
        genInfo.SetGenType(RPSysKokeshiManager::cGenType_Player);
        genInfo.SetPlayerNo(0);
        genInfo.SetIconView(RPSysKokeshiManager::cIconView_CloseUp);
        genInfo.SetWidth(96);
        genInfo.SetHeight(96);
        mpIcon = new RPSysKokeshiIcon(&genInfo);
    }

    fn_8021442C();
}

/**
 * @brief Loads the layouts, animations, messages and effects
 *
 * @param pCommon Archive that holds the point texture and the effects
 * @param pLocal Archive that holds spFTest.arc
 * @param pStaticLocal Archive that holds the cursor layout
 */
void RPSportsLytPhysicalResult::LoadResource(EGG::Archive* pCommon,
                                             EGG::Archive* pLocal,
                                             EGG::Archive* pStaticLocal) {
    mpPointTexture = RPSysResourceManager::GetFileFromArchive(
        pCommon, sPointTextureName, NULL);

    mpAccessor->mountArchive(
        RPSysResourceManager::GetFileFromArchive(pLocal, "spFTest.arc", NULL),
        NULL);
    mpLayout = RPSysLayout::create(NULL, mpAccessor, "spFTest_00.brlyt");
    mpAgeLayout = RPSysLayout::create(NULL, mpAccessor, "spFTest_01.brlyt");

    mpInAnm =
        mpLayout->createAnmObj(NULL, mpAccessor, "spFTest_00_in_00.brlan");
    mpInAnm->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);
    mpLayout->bindAnmObjToPane(mpInAnm, "N_scene_00", true);
    mTimer = mpInAnm->getEndFrame() - mpInAnm->getStartFrame();

    mpAgeInAnm =
        mpAgeLayout->createAnmObj(NULL, mpAccessor, "spFTest_01_in_01.brlan");
    mpAgeInAnm->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);
    mpAgeLayout->bindAnmObjToPane(mpAgeInAnm, "N_scene_00", true);

    LoadButtons(mpLayout);
    mFrameCursor.Load(pStaticLocal);

    // The (unused) parameter is really the archive
    mpText->CreateMessage(reinterpret_cast<EGG::Heap*>(pStaticLocal));

    void* pBinary =
        RPSysResourceManager::GetMessageResource("sports_message.bmg");
    mpMessage = new RPSysMessage(pBinary);

    mpLayout->calc();
    mpPlayerPane = mpLayout->findPane(sPlayerPaneName);
    mpIcon->LoadResource();
    mpAButton->Init(pStaticLocal, NULL);

    void* pEffect = RPSysResourceManager::GetFileFromArchive(
        pCommon, "Effect/sports_physical.breff", NULL);
    void* pTexture = RPSysResourceManager::GetFileFromArchive(
        pCommon, "Effect/sports_physical.breft", NULL);
    RPSportsPhysicalResultScene::instance()
        ->getEffectCreator()
        ->setEffectResource(pEffect, pTexture);

    mpSmokeEffect = new RPSysEffect("Sph_age_smoke01", 5, 0);
    mpAppearEffect = new RPSysEffect("Sph_age_appear01", 5, 0);

    fn_80214320(lbl_804BF760, mpMessage, NULL);
}

/**
 * @brief Resets the results
 *
 * @param pScreen Screen that the graph is drawn to
 */
void RPSportsLytPhysicalResult::Reset(RPGrpScreen* pScreen) {
    mKeySelect = 0;
    mSelect = 0;
    mLastSelect = 0;

    InitButtons(mpLayout);

    mIsKeyMode = false;
    mIsPointerValid = true;
    mFrameCursor.Reset();
    mpTargetPane = NULL;
    mState = EState_Active;
    mUnk72 = false;
    mpWinMgr = RP_GET_INSTANCE(RPSysSystemWinMgr);

    fn_8020F030(mpGraph, mpLayout);
    mpGraph->SetResource(pScreen, mpPointTexture, mpText);
    mpScreen = pScreen;

    mpText->SetLayout(mpLayout, mpAgeLayout);
    mpText->Init();
    mpText->SetButtonText();
    mpText->SetName(mpIcon->GetName());

    mpAButton->Reset();
    mAlpha = 0;

    mpTexts[EText_SpAgeResult]->SetVisible(false);
    mpTexts[EText_ResultSpAge]->SetVisible(false);
    mpTexts[EText_ResultAge]->SetVisible(false);

    fn_8020EB6C(mpGraph, mpIcon);
}

/**
 * @brief Updates the pointer position
 *
 * @return Whether the pointer is on the screen
 */
bool RPSportsLytPhysicalResult::UpdatePointer() {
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
int RPSportsLytPhysicalResult::GetButtonAt(EGG::Vector2f pos) {
    EGG::Vector2f buttonPos = pos;
    return mpButtonMgr->GetButtonAt(buttonPos, mpLayout);
}

/**
 * @brief Moves the selection with the +Control Pad or the control stick
 *
 * @param select Current button
 * @return Next button
 */
int RPSportsLytPhysicalResult::SelectByKey(int select) {
    if (mIsKeyMode == true) {
        int key = mKeySelect;
        u32 trig = RPSysCoreController::getActiveController()
                       ->getCoreStatus()
                       ->getTrigger();

        if ((trig & (EGG::cCORE_BUTTON_UP | EGG::cCORE_FSSTICK_UP)) &&
            key == EButton_End) {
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
void RPSportsLytPhysicalResult::Start() {
    mMenuState = EMenuState_In;
    mState = EState_Active;
    mTimer = mpInAnm->getFrameCtrl()->getEndFrame() -
             mpInAnm->getFrameCtrl()->getStartFrame();
    mpInAnm->play();
    mpAgeInAnm->play();

    mpPanes[EPane_Button]->SetVisible(false);

    mpAlphaCtrl->SetOutFrame(mTimer + 2);
    mpAlphaCtrl->SetState(RPSportsAlphaCtrl::EState_Out);
}

/**
 * @brief Tests whether the player has left the results
 */
bool RPSportsLytPhysicalResult::IsEnd() const {
    return mState == EState_End;
}

/**
 * @brief Changes the selected button's animations and the cursor
 *
 * @param next Next button, or -1 if there is none
 */
inline void RPSportsLytPhysicalResult::ChangeSelect(int next) {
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
}

/**
 * @brief Plays a sound effect at the pointer or the selected button
 *
 * @param pName Sound name
 */
inline void RPSportsLytPhysicalResult::PlayDecideSe(const char* pName) {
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
 * @brief Starts the push animation of a button
 */
inline void RPSportsLytPhysicalResult::PushButton(int select) {
    mpButtonMgr->StartAnm(select, 3, mpLayout);
    mTimer = mpButtonMgr->GetAnmFrameNum(select);
}

/**
 * @brief Starts the push animation of the graph
 */
inline void RPSportsLytPhysicalResult::PushGraph(int select) {
    mpButtonMgr->StartAnm(select, 1, mpLayout);
    mpButtonMgr->StartAnm(select, 3, mpLayout);
    mTimer = mpButtonMgr->GetAnmFrameNum(select);
}

/**
 * @brief Gets the position of an effect that is shown on a pane
 */
static inline nw4r::math::VEC3 GetEffectPos(nw4r::lyt::Pane* pPane) {
    nw4r::math::VEC2 center = RPSportsLayoutUtility::GetPaneCenter(pPane);
    return nw4r::math::VEC3(center.x, center.y, -120.0f);
}

/**
 * @brief Updates the sequence and handles the input
 */
void RPSportsLytPhysicalResult::UpdateState() {
    mIsPointerValid = UpdatePointer();

    if (mState != EState_Active) {
        return;
    }

    if (mMenuState == EMenuState_Push) {
        if (--mTimer < 0) {
            mState = EState_End;
        }
    } else if (mMenuState == EMenuState_In) {
        if (--mTimer < 0) {
            mMenuState = EMenuState_GraphIn;
        }
    } else if (mMenuState == EMenuState_GraphIn) {
        if (fn_8020E994(mpGraph)) {
            mpPanes[EPane_Measure]->SetVisible(true);
            mpPanes[EPane_Result]->SetVisible(false);
            mTimer = 310;

            mpTextMgr->StartAnm(EText_Banner, 1, mpLayout);
            mpTexts[EText_Banner]->SetVisible(true);
            fn_8020C78C(mpGraph);
            RP_GET_INSTANCE(RPSndAudioMgr)
                ->startSystemSe("RP_COMMON_SE_TR_StartMeasureAge");
            mMenuState = EMenuState_Measure;
        }
    } else if (mMenuState == EMenuState_Measure) {
        if (mTimer < 0) {
            mMenuState = EMenuState_Age;
            mpTexts[EText_ResultSpAge]->SetVisible(true);
            mpTexts[EText_ResultAge]->SetVisible(true);
            mpTextMgr->StartAnm(EText_ResultSpAge, 1, mpLayout);
            mpTextMgr->StartAnm(EText_ResultAge, 1, mpLayout);
            mpTextMgr->StartAnm(EText_Back, 1, mpLayout);
            mpTexts[EText_Measure]->ResetAnm(mpLayout);
            RP_GET_INSTANCE(RPSndAudioMgr)
                ->startSystemSe("RP_COMMON_SE_TR_AgeDisp");

            if (mpGraph->mIsCrash) {
                mTimer = 180;
            } else {
                mTimer = 240;
            }
        } else {
            if ((mTimer == 250 || (mTimer < 250 && mTimer % 50 == 0)) &&
                mTimer > 0) {
                mpTextMgr->StartAnm(EText_Measure, 1, mpLayout);
                RP_GET_INSTANCE(RPSndAudioMgr)
                    ->startSystemSe("RP_COMMON_SE_TR_MeasureAgeCount");
            }

            mTimer--;
        }
    } else if (mMenuState == EMenuState_Age) {
        if (mTimer < 0) {
            if (mpGraph->mIsCrash) {
                mpTextMgr->StartAnm(EText_ResultAge, 5, mpLayout);
                mMenuState = EMenuState_Tilt;
                mTimer = 165;
                RP_GET_INSTANCE(RPSndAudioMgr)
                    ->startSystemSe("RP_COMMON_SE_TR_AgeKatamuku");
            } else {
                mpTextMgr->StartAnm(EText_ResultSpAge, 0, mpLayout);
                mpTextMgr->StartAnm(EText_ResultAge, 0, mpLayout);
                mpTextMgr->StartAnm(EText_Back, 0, mpLayout);
                mMenuState = EMenuState_AgeOut;
                mTimer = 40;
            }
        } else {
            if ((mpGraph->mIsCrash && mTimer == 170) ||
                (!mpGraph->mIsCrash && mTimer == 230)) {
                mpAppearEffect->create();
                mpAppearEffect->setDisableCalcDraw(false);

                nw4r::math::VEC3 pos =
                    GetEffectPos(mpAgeLayout->findPane("N_effect_00"));
                mpAppearEffect->setPos(pos);
            } else if (!mpGraph->mIsCrash && mTimer == 145) {
                RP_GET_INSTANCE(RPSndAudioMgr)
                    ->startStreamOnce("STRM_Measurement_Result");
            }

            mTimer--;
        }

        mAgeFrame++;
    } else if (mMenuState == EMenuState_Tilt) {
        if (--mTimer < 0) {
            mpSmokeEffect->create();
            mpSmokeEffect->setDisableCalcDraw(false);

            nw4r::math::VEC3 pos =
                GetEffectPos(mpAgeLayout->findPane("N_effect_00"));
            mpSmokeEffect->setPos(pos);

            RP_GET_INSTANCE(RPSndAudioMgr)
                ->startSystemSe("RP_COMMON_SE_TR_AgeSmoke");
            RP_GET_INSTANCE(RPSndAudioMgr)
                ->startSystemSe("RP_COMMON_SE_TR_AgePush");
            mMenuState = EMenuState_Crash;
            mTimer = 160;
        }
    } else if (mMenuState == EMenuState_Crash) {
        if (--mTimer < 0) {
            mpTextMgr->StartAnm(EText_ResultSpAge, 0, mpLayout);
            mpTextMgr->StartAnm(EText_ResultAge, 4, mpLayout);
            mpTextMgr->StartAnm(EText_Back, 0, mpLayout);
            mMenuState = EMenuState_CrashOut;
            mTimer = 40;
        } else if (mTimer == 65) {
            RP_GET_INSTANCE(RPSndAudioMgr)
                ->startStreamOnce("STRM_Measurement_Result");
        }
    } else if (mMenuState == EMenuState_CrashOut) {
        if (--mTimer < 0) {
            mMenuState = EMenuState_Wait;
            mpPanes[EPane_Measure]->SetVisible(false);
            mpPanes[EPane_Result]->SetVisible(true);
            mpTexts[EText_ResultAge]->SetVisible(false);
            mpTexts[EText_ResultSpAge]->SetVisible(false);
            mTimer = 60;

            mpTexts[EText_SpAgeResult]->SetVisible(true);
            mpTextMgr->StartAnm(EText_SpAgeResult, 1, mpLayout);
            mpTextMgr->StartAnm(EText_Result, 1, mpLayout);
            mpTextMgr->StartAnm(EText_SpAge, 1, mpLayout);
            mpAButton->Open(mpLayout->findPane("N_ABuPosition_00"), 0.0f, 0.0f);

            fn_8020E3F8(mpGraph);
            mpGraph->mUnk1994 = 1;
            RP_GET_INSTANCE(RPSndAudioMgr)
                ->startSystemSe("RP_COMMON_SE_TR_AgeStop");
        }
    } else if (mMenuState == EMenuState_AgeOut) {
        if (--mTimer < 0) {
            mMenuState = EMenuState_Wait;
            mpPanes[EPane_Measure]->SetVisible(false);
            mpPanes[EPane_Result]->SetVisible(true);
            mpTexts[EText_ResultAge]->SetVisible(false);
            mpTexts[EText_ResultSpAge]->SetVisible(false);
            mTimer = 60;

            mpTexts[EText_SpAgeResult]->SetVisible(true);
            mpTextMgr->StartAnm(EText_SpAgeResult, 1, mpLayout);
            mpTextMgr->StartAnm(EText_Result, 1, mpLayout);
            mpTextMgr->StartAnm(EText_SpAge, 1, mpLayout);
            mpAButton->Open(mpLayout->findPane("N_ABuPosition_00"), 0.0f, 0.0f);

            fn_8020E3F8(mpGraph);
            mpGraph->mUnk1994 = 1;
            RP_GET_INSTANCE(RPSndAudioMgr)
                ->startSystemSe("RP_COMMON_SE_TR_AgeStop");
        }
    } else if (mMenuState == EMenuState_Wait) {
        if (mTimer == 0) {
            mTimer--;
        } else if (mTimer < 0) {
            if (RPSysCoreController::getActiveController()->downTrigger(
                    EGG::cCORE_BUTTON_A) &&
                mpAButton->IsWait()) {
                mMenuState = EMenuState_ButtonIn;
                mpPanes[EPane_Button]->SetVisible(true);
                mpButtonMgr->StartAnm(EButton_End, 0, mpLayout);
                mpButtonMgr->StartAnm(EButton_Graph, 0, mpLayout);
                mpTexts[EText_SpAgeResult]->ResetAnm(mpLayout);
                mpTextMgr->StartAnm(EText_Result, 2, mpLayout);
                mpTexts[EText_SpAgeResult]->SetVisible(false);
                mTimer = mpTexts[EText_Result]->GetAnmFrameNum();
                mpAButton->Close();

                RP_GET_INSTANCE(RPSndAudioMgr)
                    ->startSystemSeWithRemote(
                        "RP_COMMON_SE_TR_Decide_CTSP",
                        fn_801D0120(RPSysCoreController::getActiveController()
                                        ->getPlayerNo()));
                RP_GET_INSTANCE(RPSndAudioMgr)
                    ->startSystemSeWithRemote(
                        "RP_COMMON_SE_TR_Decide_TVSP",
                        fn_801D0120(RPSysCoreController::getActiveController()
                                        ->getPlayerNo()));
            }
        } else {
            mTimer--;
        }
    } else if (mMenuState == EMenuState_ButtonIn) {
        if (mTimer < 0) {
            mpPanes[EPane_Result]->SetVisible(false);
            mMenuState = EMenuState_Select;
            mIsPointerValid = false;
            mIsKeyMode = true;
            mSelect = -1;
            mKeySelect = EButton_End;
            mBackState = 2;
            mUnk72 = false;

            UpdatePointer();

            int select = GetButtonAt(mPointerPos);
            if (select == -1) {
                ChangeSelect(mKeySelect);
                select = mKeySelect;
            } else if (select != EButton_Graph) {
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
                EGG::cCORE_BUTTON_A) &&
            mSelect != -1) {
            if (mSelect == EButton_End) {
                PlayDecideSe("RP_COMMON_SE_KEY_A_02_CTSP");
                PlayDecideSe("RP_COMMON_SE_KEY_A_02_TVSP");
                mMenuState = EMenuState_Push;
                PushButton(mSelect);
                RP_GET_INSTANCE(RPSndAudioMgr)->stopStream(60);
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
            ChangeSelect(select);
        } else if (select == -1) {
            mBackState = 2;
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

        mSelect = select;
        if (select != -1) {
            mLastSelect = select;
        }
    }
}

/**
 * @brief Gets the length of the measurement
 *
 * @param type Kind of measurement (0, 1 or other)
 */
int RPSportsLytPhysicalResult::GetMeasureFrame(int type) {
    int frame = 310;

    switch (type) {
    case 0: {
        frame = 550;
        break;
    }

    case 1: {
        frame = 815;
        break;
    }
    }

    return frame + 40;
}

/**
 * @brief Creates the buttons and their animations
 *
 * @param pLayout Layout
 */
void RPSportsLytPhysicalResult::LoadButtons(RPSysLayout* pLayout) {
    mpButtonMgr = new RPSportsLayoutButtonMgr();

    mpButtons[EButton_End] = new RPUtlLytButton();
    mpButtons[EButton_End]->SetAnmObj(
        2, pLayout->createAnmObj(NULL, mpAccessor, sButtonAnmNames[0]));
    mpButtons[EButton_End]->SetAnmObj(
        1, pLayout->createAnmObj(NULL, mpAccessor, sButtonAnmNames[0]));
    mpButtons[EButton_End]->SetAnmObj(
        3, pLayout->createAnmObj(NULL, mpAccessor, sButtonAnmNames[2]));
    mpButtons[EButton_End]->SetAnmObj(
        0, pLayout->createAnmObj(NULL, mpAccessor, sButtonAnmNames[3]));
    mpButtons[EButton_End]->SetKeepFrame(true);
    mpButtons[EButton_End]->SetForceBind(false);
    mpButtons[EButton_End]->SetBringToFront(false);

    mpButtons[EButton_Graph] = new RPUtlLytButton();
    mpButtons[EButton_Graph]->SetAnmObj(
        2, pLayout->createAnmObj(NULL, mpAccessor, sGraphAnmNames[0]));
    mpButtons[EButton_Graph]->SetAnmObj(
        1, pLayout->createAnmObj(NULL, mpAccessor, sGraphAnmNames[0]));
    mpButtons[EButton_Graph]->SetAnmObj(
        3, pLayout->createAnmObj(NULL, mpAccessor, sGraphAnmNames[1]));
    mpButtons[EButton_Graph]->SetAnmObj(
        0, pLayout->createAnmObj(NULL, mpAccessor, sGraphAnmNames[2]));
    mpButtons[EButton_Graph]->SetForceBind(false);
    mpButtons[EButton_Graph]->SetBringToFront(false);
    mpButtons[EButton_Graph]->SetKeepFrame(true);

    mpTextMgr = new RPSportsLayoutButtonMgr();

    for (int i = 0; i < EText_Banner; i++) {
        mpTexts[i] = new RPUtlLytButton();

        if (i == EText_Measure) {
            RPSysLytAnmObj* pAnmObj =
                pLayout->createAnmObj(NULL, mpAccessor, sTextAnmNames[i]);
            pAnmObj->setRate((pAnmObj->getEndFrame() -
                              pAnmObj->getStartFrame()) /
                             50.0f);

            mpTexts[i]->SetAnmObj(
                2, pLayout->createAnmObj(NULL, mpAccessor, sTextAnmNames[i]));
            mpTexts[i]->SetAnmObj(1, pAnmObj);
        } else {
            mpTexts[i]->SetAnmObj(
                2, pLayout->createAnmObj(NULL, mpAccessor, sTextAnmNames[i]));
            mpTexts[i]->SetAnmObj(
                1, pLayout->createAnmObj(NULL, mpAccessor, sTextAnmNames[i]));
        }

        if (i == EText_Measure || i == EText_SpAgeResult) {
            mpTexts[i]->SetLoopFrame(1, 0);
        }

        mpTexts[i]->SetForceBind(false);
        mpTexts[i]->SetBringToFront(false);

        if (i == EText_Measure) {
            mpTexts[i]->SetResetFrame(30);
        } else if (i == EText_SpAgeResult) {
            mpTexts[i]->SetResetFrame(15);
        }
    }

    mpTexts[EText_Banner] = new RPUtlLytButton();
    mpTexts[EText_Banner]->SetAnmObj(
        2, mpAgeLayout->createAnmObj(NULL, mpAccessor, sTextAnmNames[4]));
    mpTexts[EText_Banner]->SetAnmObj(
        1, mpAgeLayout->createAnmObj(NULL, mpAccessor, sTextAnmNames[4]));
    mpTexts[EText_Banner]->SetForceBind(false);
    mpTexts[EText_Banner]->SetBringToFront(false);

    mpTexts[EText_ResultAge] = new RPUtlLytButton();
    mpTexts[EText_ResultAge]->SetAnmObj(
        0, mpAgeLayout->createAnmObj(NULL, mpAccessor, sAgeAnmNames[1]));
    mpTexts[EText_ResultAge]->SetAnmObj(
        1, mpAgeLayout->createAnmObj(NULL, mpAccessor, sAgeAnmNames[0]));
    mpTexts[EText_ResultAge]->SetAnmObj(
        4, mpAgeLayout->createAnmObj(NULL, mpAccessor, sAgeAnmNames[3]));
    mpTexts[EText_ResultAge]->SetAnmObj(
        5, mpAgeLayout->createAnmObj(NULL, mpAccessor, sAgeAnmNames[2]));
    mpTexts[EText_ResultAge]->SetForceBind(false);
    mpTexts[EText_ResultAge]->SetBringToFront(false);

    mpTexts[EText_ResultSpAge] = new RPUtlLytButton();
    mpTexts[EText_ResultSpAge]->SetAnmObj(
        0, mpAgeLayout->createAnmObj(NULL, mpAccessor, sSpAgeAnmNames[1]));
    mpTexts[EText_ResultSpAge]->SetAnmObj(
        1, mpAgeLayout->createAnmObj(NULL, mpAccessor, sSpAgeAnmNames[0]));
    mpTexts[EText_ResultSpAge]->SetForceBind(false);
    mpTexts[EText_ResultSpAge]->SetBringToFront(false);

    mpTexts[EText_Back] = new RPUtlLytButton();
    mpTexts[EText_Back]->SetAnmObj(
        0, mpAgeLayout->createAnmObj(NULL, mpAccessor, sBackAnmNames[1]));
    mpTexts[EText_Back]->SetAnmObj(
        1, mpAgeLayout->createAnmObj(NULL, mpAccessor, sBackAnmNames[0]));
    mpTexts[EText_Back]->SetForceBind(false);
    mpTexts[EText_Back]->SetBringToFront(false);
}

/**
 * @brief Connects the buttons to their panes
 *
 * @param pLayout Layout
 */
void RPSportsLytPhysicalResult::InitButtons(RPSysLayout* pLayout) {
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
        if (i < EText_Banner) {
            mpTexts[i]->SetPane(pLayout->findPane(sTextPanes[i].pPane));
        } else {
            mpTexts[i]->SetPane(mpAgeLayout->findPane(sTextPanes[i].pPane));
        }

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
}

void RPSportsLytPhysicalResult::Calc() {
    mpLayout->calc();
    mpAgeLayout->calc();

    fn_8020EDBC(mpGraph, mpLayout);
    fn_8020DED4(mpGraph);

    if (mpTargetPane != NULL) {
        mFrameCursor.SetTarget(mpTargetPane);
    }
    mFrameCursor.Calc();
    mpAButton->Calc();

    mAlpha = static_cast<u8>(mpAlphaCtrl->Calc());
    mpSmokeEffect->update();
    mpAppearEffect->update();

    fn_80214318(lbl_804BF760);
}

void RPSportsLytPhysicalResult::Draw() {
    mpLayout->draw();
    mFrameCursor.Draw();
    mpAButton->Draw();

    GXColor color;
    color.r = 255;
    color.g = 255;
    color.b = 255;
    color.a = mAlpha;
    RPSysLayout::drawKokeshiIcon(mpScreen, mpPlayerPane, mpIcon, color);
    mpPlayerPane->SetAlpha(mAlpha);
}

/**
 * @brief Draws the age layout (spFTest_01.brlyt)
 */
void RPSportsLytPhysicalResult::DrawAge() {
    mpAgeLayout->draw();
}

/**
 * @brief Draws the lines of the graph
 */
void RPSportsLytPhysicalResult::DrawGraph3D() {
    fn_8020D6E0(mpGraph, mAlpha);
}

/**
 * @brief Draws the points of the graph
 */
void RPSportsLytPhysicalResult::DrawGraph() {
    fn_8020D0EC(mpGraph, mAlpha);
    fn_8020BC40(mpGraph, mAlpha);
}

void RPSportsLytPhysicalResult::Exit() {
    fn_8021431C(lbl_804BF760);
    fn_802143E8();
}

// Not in the final game (stripped by the linker), but needed to place -5000.0f,
// 50.0f and -120.0f first in .sdata2 and "N_ABuPosition_00" early in the string
// pool. The name and body are guesses.
void RPSportsLytPhysicalResultStripped(EGG::Vector2f* pPos,
                                       RPSysLytAnmObj* pAnmObj,
                                       RPSysEffect* pEffect,
                                       RPSysLayout* pLayout) {
    pPos->x = -5000.0f;
    pPos->y = -5000.0f;
    pAnmObj->setRate(pAnmObj->getFrame() / 50.0f);

    nw4r::math::VEC3 pos = GetEffectPos(pLayout->findPane("N_ABuPosition_00"));
    pEffect->setPos(pos);
}

/**
 * @brief Plays the sound effect for a change of the selection
 */
void RPSportsLytPhysicalResult::PlayCursorSe(EGG::Vector2f pos) {
    EGG::Vector2f sePos = pos;
    RP_GET_INSTANCE(RPSndAudioMgr)->startSystemSe("RP_COMMON_SE_KEY_CURSOR_02");
}

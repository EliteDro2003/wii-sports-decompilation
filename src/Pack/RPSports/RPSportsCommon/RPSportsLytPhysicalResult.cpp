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
#include <Pack/RPSports/RPSportsCommon/RPSportsMailMgr.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPhysicalGraph.h>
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

extern "C" u32 RPSportsLytAButtonGetSpeakerFlag(s32 player);

//! Start value of mTimer in each step (frames)
static const int MEASURE_FRAME = 310;
static const int AGE_FRAME = 240;
static const int AGE_CRASH_FRAME = 180; //!< Wrong age, before the crash
static const int TILT_FRAME = 165;
static const int CRASH_FRAME = 160;
static const int OUT_FRAME = 40;
static const int WAIT_FRAME = 60; //!< Before the A button works

//! Frames left in the measurement at the first count, and from count to count
static const int COUNT_START = 250;
static const int COUNT_INTERVAL = 50;

//! Delay of the effect on the large age (frames)
static const int APPEAR_DELAY = 10;

//! Frames left in the step when the music of the results starts
static const int AGE_MUSIC_TIMER = 145;
static const int CRASH_MUSIC_TIMER = 65;

/**
 * @brief Names of the panes of a button or text
 */
struct ButtonPanes {
    const char* pPane;     // at 0x0
    const char* pBounding; // at 0x4
    const char* pUnknown;  // at 0x8, never read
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
 * @brief Creates the objects that the screen uses
 */
void RPSportsLytPhysicalResult::Init() {
    mpAccessor = RPSysLytResAccessor::create(NULL);
    mpText = new RPSportsPhysicalText();

    mpGraph = new RPSportsPhysicalGraph(TRUE);

    mpAButton = new RPSportsLytAButton();

    mpAlphaCtrl = new RPSportsAlphaCtrl();

    {
        RPSysKokeshiGenInfo genInfo;
        genInfo.SetGenType(RPSysKokeshiManager::cGenType_Player);
        genInfo.SetPlayerNo(0);
        genInfo.SetIconView(RPSysKokeshiManager::cIconView_CloseUp);
        genInfo.SetWidth(96);
        genInfo.SetHeight(96);
        mpIcon = new RPSysKokeshiIcon(&genInfo);
    }

    RPSportsMailMgr::CreateInstance();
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
    mpFrontLayout = RPSysLayout::create(NULL, mpAccessor, "spFTest_01.brlyt");

    mpInAnm =
        mpLayout->createAnmObj(NULL, mpAccessor, "spFTest_00_in_00.brlan");
    mpInAnm->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);
    mpLayout->bindAnmObjToPane(mpInAnm, "N_scene_00", true);
    mTimer = mpInAnm->getEndFrame() - mpInAnm->getStartFrame();

    mpFrontInAnm =
        mpFrontLayout->createAnmObj(NULL, mpAccessor, "spFTest_01_in_01.brlan");
    mpFrontInAnm->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);
    mpFrontLayout->bindAnmObjToPane(mpFrontInAnm, "N_scene_00", true);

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

    RPSportsMailMgr::GetInstance()->Init(mpMessage, NULL);
}

/**
 * @brief Prepares the screen and loads the results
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

    mpGraph->SetLayout(mpLayout);
    mpGraph->SetResource(pScreen, mpPointTexture, mpText);
    mpScreen = pScreen;

    mpText->SetLayout(mpLayout, mpFrontLayout);
    mpText->Init();
    mpText->SetButtonText();
    mpText->SetName(mpIcon->GetName());

    mpAButton->Reset();
    mAlpha = 0;

    mpTexts[EText_SpAgeResult]->SetVisible(false);
    mpTexts[EText_ResultSpAge]->SetVisible(false);
    mpTexts[EText_ResultAge]->SetVisible(false);

    mpGraph->Load(mpIcon);
}

/**
 * @brief Updates the pointer position
 *
 * @return Whether the pointer is on the screen
 */
bool RPSportsLytPhysicalResult::UpdatePointer() {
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
int RPSportsLytPhysicalResult::GetButtonAt(EGG::Vector2f pos) {
    EGG::Vector2f buttonPos = pos;
    return mpButtonMgr->GetButtonAt(buttonPos, mpLayout);
}

/**
 * @brief Moves the selection with the +Control Pad or the control stick
 * @details The graph is above the end button. The first press only turns the
 * key mode on and selects the last button again.
 *
 * @param select Button under the pointer. The caller passes -1 (none)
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
 * @brief Starts the in animation
 */
void RPSportsLytPhysicalResult::Start() {
    mMenuState = EMenuState_In;
    mState = EState_Active;
    mTimer = mpInAnm->getFrameCtrl()->getEndFrame() -
             mpInAnm->getFrameCtrl()->getStartFrame();
    mpInAnm->play();
    mpFrontInAnm->play();

    mpPanes[EPane_Button]->SetVisible(false);

    mpAlphaCtrl->SetFadeInFrame(mTimer + 2);
    mpAlphaCtrl->SetState(RPSportsAlphaCtrl::EState_FadeIn);
}

bool RPSportsLytPhysicalResult::IsEnd() const {
    return mState == EState_End;
}

/**
 * @brief Highlights the next button and moves the cursor to it
 * @details The caller sets mSelect.
 *
 * @param next Next button, or -1 if there is none
 */
inline void RPSportsLytPhysicalResult::ChangeSelect(int next) {
    if (mSelect == next) {
        return;
    }

    if (mSelect != -1) {
        mpButtonMgr->StartAnm(mSelect, EAnm_ActiveOff, mpLayout);
    }

    if (next != -1) {
        mpButtonMgr->StartAnm(next, EAnm_ActiveOn, mpLayout);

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

inline void RPSportsLytPhysicalResult::PushButton(int select) {
    mpButtonMgr->StartAnm(select, EAnm_Push, mpLayout);
    mTimer = mpButtonMgr->GetAnmFrameNum(select);
}

/**
 * @brief Starts the push animation of the graph
 */
inline void RPSportsLytPhysicalResult::PushGraph(int select) {
    // StartAnm ignores the current animation. Change to another one first, so
    // that a second push starts the animation again
    mpButtonMgr->StartAnm(select, EAnm_ActiveOn, mpLayout);
    mpButtonMgr->StartAnm(select, EAnm_Push, mpLayout);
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
 * @brief Runs the current step: the sequence of the results, then the input of
 * the player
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
        // Start the measurement when the test is saved and the graph is ready
        if (mpGraph->LoadGraph()) {
            mpPanes[EPane_Measure]->SetVisible(true);
            mpPanes[EPane_Result]->SetVisible(false);
            mTimer = MEASURE_FRAME;

            mpTextMgr->StartAnm(EText_Banner, ETextAnm_In, mpLayout);
            mpTexts[EText_Banner]->SetVisible(true);
            mpGraph->StartAnm();
            RP_GET_INSTANCE(RPSndAudioMgr)
                ->startSystemSe("RP_COMMON_SE_TR_StartMeasureAge");
            mMenuState = EMenuState_Measure;
        }
    } else if (mMenuState == EMenuState_Measure) {
        // Blink and count, then show the large age
        if (mTimer < 0) {
            mMenuState = EMenuState_Age;
            mpTexts[EText_ResultSpAge]->SetVisible(true);
            mpTexts[EText_ResultAge]->SetVisible(true);
            mpTextMgr->StartAnm(EText_ResultSpAge, ETextAnm_In, mpLayout);
            mpTextMgr->StartAnm(EText_ResultAge, ETextAnm_In, mpLayout);
            mpTextMgr->StartAnm(EText_Back, ETextAnm_In, mpLayout);
            mpTexts[EText_Measure]->ResetAnm(mpLayout);
            RP_GET_INSTANCE(RPSndAudioMgr)
                ->startSystemSe("RP_COMMON_SE_TR_AgeDisp");

            if (mpGraph->IsCrash()) {
                mTimer = AGE_CRASH_FRAME;
            } else {
                mTimer = AGE_FRAME;
            }
        } else {
            if ((mTimer == COUNT_START ||
                 (mTimer < COUNT_START && mTimer % COUNT_INTERVAL == 0)) &&
                mTimer > 0) {
                mpTextMgr->StartAnm(EText_Measure, ETextAnm_In, mpLayout);
                RP_GET_INSTANCE(RPSndAudioMgr)
                    ->startSystemSe("RP_COMMON_SE_TR_MeasureAgeCount");
            }

            mTimer--;
        }
    } else if (mMenuState == EMenuState_Age) {
        // Hide the age after a while, or let it tilt when there is a crash
        if (mTimer < 0) {
            if (mpGraph->IsCrash()) {
                mpTextMgr->StartAnm(EText_ResultAge, ETextAnm_Crash, mpLayout);
                mMenuState = EMenuState_Tilt;
                mTimer = TILT_FRAME;
                RP_GET_INSTANCE(RPSndAudioMgr)
                    ->startSystemSe("RP_COMMON_SE_TR_AgeKatamuku");
            } else {
                mpTextMgr->StartAnm(EText_ResultSpAge, ETextAnm_Out, mpLayout);
                mpTextMgr->StartAnm(EText_ResultAge, ETextAnm_Out, mpLayout);
                mpTextMgr->StartAnm(EText_Back, ETextAnm_Out, mpLayout);
                mMenuState = EMenuState_AgeOut;
                mTimer = OUT_FRAME;
            }
        } else {
            if ((mpGraph->IsCrash() &&
                 mTimer == AGE_CRASH_FRAME - APPEAR_DELAY) ||
                (!mpGraph->IsCrash() && mTimer == AGE_FRAME - APPEAR_DELAY)) {
                mpAppearEffect->create();
                mpAppearEffect->setDisableCalcDraw(false);

                nw4r::math::VEC3 pos =
                    GetEffectPos(mpFrontLayout->findPane("N_effect_00"));
                mpAppearEffect->setPos(pos);
            } else if (!mpGraph->IsCrash() && mTimer == AGE_MUSIC_TIMER) {
                RP_GET_INSTANCE(RPSndAudioMgr)
                    ->startStreamOnce("STRM_Measurement_Result");
            }

            mTimer--;
        }

        mAgeFrame++;
    } else if (mMenuState == EMenuState_Tilt) {
        // The real age hits the wrong one at the end of this step
        if (--mTimer < 0) {
            mpSmokeEffect->create();
            mpSmokeEffect->setDisableCalcDraw(false);

            nw4r::math::VEC3 pos =
                GetEffectPos(mpFrontLayout->findPane("N_effect_00"));
            mpSmokeEffect->setPos(pos);

            RP_GET_INSTANCE(RPSndAudioMgr)
                ->startSystemSe("RP_COMMON_SE_TR_AgeSmoke");
            RP_GET_INSTANCE(RPSndAudioMgr)
                ->startSystemSe("RP_COMMON_SE_TR_AgePush");
            mMenuState = EMenuState_Crash;
            mTimer = CRASH_FRAME;
        }
    } else if (mMenuState == EMenuState_Crash) {
        if (--mTimer < 0) {
            mpTextMgr->StartAnm(EText_ResultSpAge, ETextAnm_Out, mpLayout);
            mpTextMgr->StartAnm(EText_ResultAge, ETextAnm_CrashOut, mpLayout);
            mpTextMgr->StartAnm(EText_Back, ETextAnm_Out, mpLayout);
            mMenuState = EMenuState_CrashOut;
            mTimer = OUT_FRAME;
        } else if (mTimer == CRASH_MUSIC_TIMER) {
            RP_GET_INSTANCE(RPSndAudioMgr)
                ->startStreamOnce("STRM_Measurement_Result");
        }
    } else if (mMenuState == EMenuState_CrashOut) {
        // Show the age next to the graph and the text of the results
        if (--mTimer < 0) {
            mMenuState = EMenuState_Wait;
            mpPanes[EPane_Measure]->SetVisible(false);
            mpPanes[EPane_Result]->SetVisible(true);
            mpTexts[EText_ResultAge]->SetVisible(false);
            mpTexts[EText_ResultSpAge]->SetVisible(false);
            mTimer = WAIT_FRAME;

            mpTexts[EText_SpAgeResult]->SetVisible(true);
            mpTextMgr->StartAnm(EText_SpAgeResult, ETextAnm_In, mpLayout);
            mpTextMgr->StartAnm(EText_Result, ETextAnm_In, mpLayout);
            mpTextMgr->StartAnm(EText_SpAge, ETextAnm_In, mpLayout);
            mpAButton->Open(mpLayout->findPane("N_ABuPosition_00"), 0.0f, 0.0f);

            mpGraph->UpdateSpAge();
            mpGraph->SetFinished();
            RP_GET_INSTANCE(RPSndAudioMgr)
                ->startSystemSe("RP_COMMON_SE_TR_AgeStop");
        }
    } else if (mMenuState == EMenuState_AgeOut) {
        // The same as EMenuState_CrashOut
        if (--mTimer < 0) {
            mMenuState = EMenuState_Wait;
            mpPanes[EPane_Measure]->SetVisible(false);
            mpPanes[EPane_Result]->SetVisible(true);
            mpTexts[EText_ResultAge]->SetVisible(false);
            mpTexts[EText_ResultSpAge]->SetVisible(false);
            mTimer = WAIT_FRAME;

            mpTexts[EText_SpAgeResult]->SetVisible(true);
            mpTextMgr->StartAnm(EText_SpAgeResult, ETextAnm_In, mpLayout);
            mpTextMgr->StartAnm(EText_Result, ETextAnm_In, mpLayout);
            mpTextMgr->StartAnm(EText_SpAge, ETextAnm_In, mpLayout);
            mpAButton->Open(mpLayout->findPane("N_ABuPosition_00"), 0.0f, 0.0f);

            mpGraph->UpdateSpAge();
            mpGraph->SetFinished();
            RP_GET_INSTANCE(RPSndAudioMgr)
                ->startSystemSe("RP_COMMON_SE_TR_AgeStop");
        }
    } else if (mMenuState == EMenuState_Wait) {
        // Replace the text of the results by the buttons after the A button
        if (mTimer == 0) {
            mTimer--;
        } else if (mTimer < 0) {
            if (RPSysCoreController::getActiveController()->downTrigger(
                    EGG::cCORE_BUTTON_A) &&
                mpAButton->IsWait()) {
                mMenuState = EMenuState_ButtonIn;
                mpPanes[EPane_Button]->SetVisible(true);
                mpButtonMgr->StartAnm(EButton_End, EAnm_In, mpLayout);
                mpButtonMgr->StartAnm(EButton_Graph, EAnm_In, mpLayout);
                mpTexts[EText_SpAgeResult]->ResetAnm(mpLayout);
                mpTextMgr->StartAnm(EText_Result, ETextAnm_InBack, mpLayout);
                mpTexts[EText_SpAgeResult]->SetVisible(false);
                mTimer = mpTexts[EText_Result]->GetAnmFrameNum();
                mpAButton->Close();

                RP_GET_INSTANCE(RPSndAudioMgr)
                    ->startSystemSeWithRemote(
                        "RP_COMMON_SE_TR_Decide_CTSP",
                        RPSportsLytAButtonGetSpeakerFlag(
                            RPSysCoreController::getActiveController()
                                ->getPlayerNo()));
                RP_GET_INSTANCE(RPSndAudioMgr)
                    ->startSystemSeWithRemote(
                        "RP_COMMON_SE_TR_Decide_TVSP",
                        RPSportsLytAButtonGetSpeakerFlag(
                            RPSysCoreController::getActiveController()
                                ->getPlayerNo()));
            }
        } else {
            mTimer--;
        }
    } else if (mMenuState == EMenuState_ButtonIn) {
        if (mTimer < 0) {
            mpPanes[EPane_Result]->SetVisible(false);
            // Select the button under the pointer, or the end button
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
                //! @bug The test should be against -1, as in
                //! RPSportsLytPhysicalMenu. When the pointer is already on the
                //! graph, mSelect changes without ChangeSelect. The graph then
                //! has no highlight until the player selects it again or pushes
                //! it.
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
        // Not used: no code sets this state
        if (RPSportsPhysicalMgr::IsSaveFinish()) {
            RP_GET_INSTANCE(RPSysSceneCreator)
                ->changeSceneAfterFade(
                    RPSysSceneCreator::ESceneID_RPSportsPhysicalPreviewScene);
        }
    } else {
        // Waiting for a button
        mFrameCursor.SetEnable(false);

        // A: push the selected button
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
 * @brief Gets the time from the start of the measurement until the large age is
 * gone
 * @details The sum of the timers. The steps really take a few frames more.
 *
 * @param isCrash Whether a wrong age comes first
 * @return Time (frames)
 */
int RPSportsLytPhysicalResult::GetMeasureFrame(int isCrash) {
    int frame = MEASURE_FRAME;

    switch (isCrash) {
    case FALSE: {
        frame = MEASURE_FRAME + AGE_FRAME;
        break;
    }

    case TRUE: {
        frame = MEASURE_FRAME + AGE_CRASH_FRAME + TILT_FRAME + CRASH_FRAME;
        break;
    }
    }

    return frame + OUT_FRAME;
}

/**
 * @brief Creates the buttons and the texts, and their animations
 */
void RPSportsLytPhysicalResult::LoadButtons(RPSysLayout* pLayout) {
    mpButtonMgr = new RPSportsLayoutButtonMgr();

    // The buttons
    mpButtons[EButton_End] = new RPUtlLytButton();
    mpButtons[EButton_End]->SetAnmObj(
        EAnm_ActiveOff,
        pLayout->createAnmObj(NULL, mpAccessor, sButtonAnmNames[0]));
    mpButtons[EButton_End]->SetAnmObj(
        EAnm_ActiveOn,
        pLayout->createAnmObj(NULL, mpAccessor, sButtonAnmNames[0]));
    mpButtons[EButton_End]->SetAnmObj(
        EAnm_Push,
        pLayout->createAnmObj(NULL, mpAccessor, sButtonAnmNames[2]));
    mpButtons[EButton_End]->SetAnmObj(
        EAnm_In,
        pLayout->createAnmObj(NULL, mpAccessor, sButtonAnmNames[3]));
    mpButtons[EButton_End]->SetKeepFrame(true);
    mpButtons[EButton_End]->SetForceBind(false);
    mpButtons[EButton_End]->SetBringToFront(false);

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
    mpButtons[EButton_Graph]->SetAnmObj(
        EAnm_In,
        pLayout->createAnmObj(NULL, mpAccessor, sGraphAnmNames[2]));
    mpButtons[EButton_Graph]->SetForceBind(false);
    mpButtons[EButton_Graph]->SetBringToFront(false);
    mpButtons[EButton_Graph]->SetKeepFrame(true);

    mpTextMgr = new RPSportsLayoutButtonMgr();

    // The texts of spFTest_00.brlyt
    for (int i = 0; i < EText_Banner; i++) {
        mpTexts[i] = new RPUtlLytButton();

        if (i == EText_Measure) {
            // One blink from count to count (COUNT_INTERVAL)
            RPSysLytAnmObj* pAnmObj =
                pLayout->createAnmObj(NULL, mpAccessor, sTextAnmNames[i]);
            pAnmObj->setRate((pAnmObj->getEndFrame() -
                              pAnmObj->getStartFrame()) /
                             50.0f);

            mpTexts[i]->SetAnmObj(
                ETextAnm_InBack,
                pLayout->createAnmObj(NULL, mpAccessor, sTextAnmNames[i]));
            mpTexts[i]->SetAnmObj(ETextAnm_In, pAnmObj);
        } else {
            mpTexts[i]->SetAnmObj(
                ETextAnm_InBack,
                pLayout->createAnmObj(NULL, mpAccessor, sTextAnmNames[i]));
            mpTexts[i]->SetAnmObj(
                ETextAnm_In,
                pLayout->createAnmObj(NULL, mpAccessor, sTextAnmNames[i]));
        }

        if (i == EText_Measure || i == EText_SpAgeResult) {
            mpTexts[i]->SetLoopFrame(ETextAnm_In, 0);
        }

        mpTexts[i]->SetForceBind(false);
        mpTexts[i]->SetBringToFront(false);

        if (i == EText_Measure) {
            mpTexts[i]->SetResetFrame(30);
        } else if (i == EText_SpAgeResult) {
            mpTexts[i]->SetResetFrame(15);
        }
    }

    // The texts of spFTest_01.brlyt
    mpTexts[EText_Banner] = new RPUtlLytButton();
    mpTexts[EText_Banner]->SetAnmObj(
        ETextAnm_InBack,
        mpFrontLayout->createAnmObj(NULL, mpAccessor, sTextAnmNames[4]));
    mpTexts[EText_Banner]->SetAnmObj(
        ETextAnm_In,
        mpFrontLayout->createAnmObj(NULL, mpAccessor, sTextAnmNames[4]));
    mpTexts[EText_Banner]->SetForceBind(false);
    mpTexts[EText_Banner]->SetBringToFront(false);

    mpTexts[EText_ResultAge] = new RPUtlLytButton();
    mpTexts[EText_ResultAge]->SetAnmObj(
        ETextAnm_Out,
        mpFrontLayout->createAnmObj(NULL, mpAccessor, sAgeAnmNames[1]));
    mpTexts[EText_ResultAge]->SetAnmObj(
        ETextAnm_In,
        mpFrontLayout->createAnmObj(NULL, mpAccessor, sAgeAnmNames[0]));
    mpTexts[EText_ResultAge]->SetAnmObj(
        ETextAnm_CrashOut,
        mpFrontLayout->createAnmObj(NULL, mpAccessor, sAgeAnmNames[3]));
    mpTexts[EText_ResultAge]->SetAnmObj(
        ETextAnm_Crash,
        mpFrontLayout->createAnmObj(NULL, mpAccessor, sAgeAnmNames[2]));
    mpTexts[EText_ResultAge]->SetForceBind(false);
    mpTexts[EText_ResultAge]->SetBringToFront(false);

    mpTexts[EText_ResultSpAge] = new RPUtlLytButton();
    mpTexts[EText_ResultSpAge]->SetAnmObj(
        ETextAnm_Out,
        mpFrontLayout->createAnmObj(NULL, mpAccessor, sSpAgeAnmNames[1]));
    mpTexts[EText_ResultSpAge]->SetAnmObj(
        ETextAnm_In,
        mpFrontLayout->createAnmObj(NULL, mpAccessor, sSpAgeAnmNames[0]));
    mpTexts[EText_ResultSpAge]->SetForceBind(false);
    mpTexts[EText_ResultSpAge]->SetBringToFront(false);

    mpTexts[EText_Back] = new RPUtlLytButton();
    mpTexts[EText_Back]->SetAnmObj(
        ETextAnm_Out,
        mpFrontLayout->createAnmObj(NULL, mpAccessor, sBackAnmNames[1]));
    mpTexts[EText_Back]->SetAnmObj(
        ETextAnm_In,
        mpFrontLayout->createAnmObj(NULL, mpAccessor, sBackAnmNames[0]));
    mpTexts[EText_Back]->SetForceBind(false);
    mpTexts[EText_Back]->SetBringToFront(false);
}

/**
 * @brief Connects the buttons and texts to their panes and sets which panes the
 * screen shows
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
            mpTexts[i]->SetPane(mpFrontLayout->findPane(sTextPanes[i].pPane));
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
    mpGraph->SetMonthPanes(mpPanes[EPane_Graph1], mpPanes[EPane_Graph2],
                          mpPanes[EPane_Graph3]);

    mpPanes[EPane_Measure] = pLayout->findPane(sPaneNames[EPane_Measure]);
    mpPanes[EPane_Measure]->SetVisible(false);
    mpPanes[EPane_Result] = pLayout->findPane(sPaneNames[EPane_Result]);
    mpPanes[EPane_Result]->SetVisible(false);
    mpPanes[EPane_Button] = pLayout->findPane(sPaneNames[EPane_Button]);
    mpPanes[EPane_Button]->SetVisible(true);
}

/**
 * @brief Updates the layouts, the graph, the cursor and the effects
 */
void RPSportsLytPhysicalResult::Calc() {
    mpLayout->calc();
    mpFrontLayout->calc();

    mpGraph->UpdateCorners(mpLayout);
    mpGraph->Calc();

    if (mpTargetPane != NULL) {
        mFrameCursor.SetTarget(mpTargetPane);
    }
    mFrameCursor.Calc();
    mpAButton->Calc();

    mAlpha = static_cast<u8>(mpAlphaCtrl->Calc());
    mpSmokeEffect->update();
    mpAppearEffect->update();

    RPSportsMailMgr::GetInstance()->Calc();
}

/**
 * @brief Draws the main layout, the A button and the Mii of the player
 */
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
 * @brief Draws the layout that is over the graph (spFTest_01.brlyt)
 */
void RPSportsLytPhysicalResult::DrawFront() {
    mpFrontLayout->draw();
}

/**
 * @brief Draws the lines of the graph and the triangle of the statistics
 */
void RPSportsLytPhysicalResult::DrawGraph3D() {
    mpGraph->Draw3D(mAlpha);
}

/**
 * @brief Draws the points of the graph, and the moving point of the new result
 */
void RPSportsLytPhysicalResult::DrawGraph() {
    mpGraph->DrawPoints(mAlpha);
    mpGraph->DrawPointAnm(mAlpha);
}

void RPSportsLytPhysicalResult::Exit() {
    RPSportsMailMgr::GetInstance()->Exit();
    RPSportsMailMgr::DestroyInstance();
}

// MATCH: Puts -5000.0f, 50.0f and -120.0f first in .sdata2, and
// "N_ABuPosition_00" early in the string pool. The linker strips the function.
// Its name and body are guesses.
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

void RPSportsLytPhysicalResult::PlayCursorSe(EGG::Vector2f pos) {
    EGG::Vector2f sePos = pos;
    RP_GET_INSTANCE(RPSndAudioMgr)->startSystemSe("RP_COMMON_SE_KEY_CURSOR_02");
}

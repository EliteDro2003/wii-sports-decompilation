#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPGraphics/RPGrpRenderer.h>
#include <Pack/RPKernel/RPSysController.h>
#include <Pack/RPKernel/RPSysCursorDrawMgr.h>
#include <Pack/RPKernel/RPSysMessage.h>
#include <Pack/RPKernel/RPSysSystemWinMgr.h>
#include <Pack/RPKernel/RPSysTextWriter.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsBuildTimeViewer.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytTitle.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPackTitleScene/RPSportsPackTitleScene.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsTitleBgCamera.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsTitleBgModel.h>
#include <Pack/RPSystem/RPSysGameOption.h>
#include <Pack/RPSystem/RPSysResourceManager.h>
#include <Pack/RPSystem/RPSysSceneCreator.h>
#include <Pack/RPUtility/RPUtlGameResourceMgr.h>

#include <revolution/WPAD.h>

//! Time without battery checks after the window was closed (frames, five
//! minutes)
static const int BATTERY_CHECK_INTERVAL = 18000;
//! Time until an unanswered battery request is sent again (frames)
static const int BATTERY_REQUEST_TIMEOUT = 600;
//! Delay between the buttons and the loading of the save data (frames)
static const int END_FRAME = 10;

//! Message of the window: "The batteries in the Wii Remote are running low..."
static const u32 MSG_LOW_BATTERY = 0x96;

RPSportsPackTitleScene* RPSportsPackTitleScene::spInstance = NULL;

/**
 * @brief Fades in from white after the boot scene, otherwise from black
 */
inline void RPSportsPackTitleScene::InitFadeColor() {
    if (getCreatorSceneID() == RPSysSceneCreator::ESceneID_RPSysBootScene) {
        setFadeColor(nw4r::ut::Color(nw4r::ut::Color::WHITE));
    } else {
        setFadeColor(nw4r::ut::Color(nw4r::ut::Color::BLACK));
    }
}

RPSportsPackTitleScene::~RPSportsPackTitleScene() {}

/**
 * @brief Creates the objects of the scene
 */
void RPSportsPackTitleScene::Configure() {
    InitLoadSaveData();
    spInstance = this;

    mpBgCamera = new RPSportsTitleBgCamera();

    RPUtlGameResourceMgr::CreateInstance();

    mpBgModel = new RPSportsTitleBgModel();

    mpLytTitle = new RPSportsLytTitle();

    mpBuildTimeViewer = new RPSportsBuildTimeViewer();

    mState = EState_WaitFade;

    RP_GET_INSTANCE(RPSysCursorDrawMgr)->startDpdCheck();
    RP_GET_INSTANCE(RPSysCursorDrawMgr)->createActiveCursor();

    ResetCheckers();

    InitFadeColor();
}

/**
 * @brief Loads the messages, the background and the title layout
 */
void RPSportsPackTitleScene::LoadResource() {
    fn_801CCB48();

    void* pCommonBmg =
        RPSysResourceManager::GetMessageResource("common_message.bmg");
    mpCommonMessage = new RPSysMessage(pCommonBmg);
    // "Wii Sports", for the window that asks to create the save data
    mGameName = reinterpret_cast<u32>(mpCommonMessage->GetMsg(20, 0));

    RPUtlGameResourceMgr::instance()->Load(NULL);

    void* pSportsBmg =
        RPSysResourceManager::GetMessageResource("sports_message.bmg");
    mpSportsMessage = new RPSysMessage(pSportsBmg);

    mpBgModel->loadResource();
    mpLytTitle->LoadResource();
}

/**
 * @brief Starts the scene from the beginning, with the title music
 */
void RPSportsPackTitleScene::Reset() {
    fn_801CCB44();
    mState = EState_WaitFade;

    RP_GET_INSTANCE(RPSysCursorDrawMgr)->startDpdCheck();
    RP_GET_INSTANCE(RPSysCursorDrawMgr)->createActiveCursor();

    ResetCheckers();

    InitFadeColor();

    mpBgCamera->Reset();
    mpBgModel->initAnm();
    mpLytTitle->Reset();

    RP_GET_INSTANCE(RPSndAudioMgr)->startStreamOnce("STRM_SportsPackTittle");

    mTimer = 0;

    int i = CHECKER_NUM - 1;
    do {
        mCheckers[i].Reset();
        mCheckers[i].SetControllerNo(i);
    } while (--i >= 0);

    RP_GET_INSTANCE(RPSysGameOption)->reset();
}

/**
 * @brief Runs the state machine and updates the objects
 */
void RPSportsPackTitleScene::Calculate() {
    // States of the base class: check, create and load the save data
    UpdateState();

    switch (mState) {
    case EState_WaitFade: {
        if (isSceneDisplay()) {
            mState = EState_BgAnm;
            mpBgModel->startAnm();
            mpLytTitle->StartLogo();
        }
        break;
    }
    case EState_BgAnm: {
        // True early in the animation, from its frame 49
        if (mpBgModel->isAnmEnd()) {
            mState = EState_LytAnm;
            mpLytTitle->StartPush();
        }
        break;
    }
    case EState_LytAnm: {
        if (mpLytTitle->GetPush()->GetState() ==
            RPSportsLytTitlePush::EState_Wait) {
            mState = EState_WaitButton;
            mTimer = 0;
        }
        break;
    }
    case EState_BatteryWindow: {
        switch (mpSystemWinMgr->getResult()) {
        case RPSysSystemWinMgr::RESULT_CONTINUE: {
            mState = EState_WaitButton;
            mTimer = BATTERY_CHECK_INTERVAL;
            break;
        }
        }
        break;
    }
    case EState_WaitButton: {
        CalcWait();
        break;
    }
    case EState_End: {
        if (--mTimer < 0) {
            RP_GET_INSTANCE(RPSndAudioMgr)->stopStream(30);
            setFadeColor(nw4r::ut::Color(nw4r::ut::Color::BLACK));
            StartState();
        }
        break;
    }
    }

    mpBgModel->calc();
    mpBgCamera->Calc();
    mpLytTitle->Calc();
    mpBuildTimeViewer->Calc();
}

/**
 * @brief Draws the title layout, and the build time after the cheat code
 * @details The background model is drawn by the renderer.
 */
void RPSportsPackTitleScene::UserDraw() {
    fn_801CCA08();
    mpBgCamera->Draw();

    if (RPGrpRenderer::GetCurrentViewID() == 1 &&
        RPGrpRenderer::GetDrawPass() == RPGrpRenderer::RENDERPASS_DRAW2D) {
        // Prints nothing. drawTimeStamp sets the writer up again
        RPSysTextWriter* pWriter = RP_GET_INSTANCE(RPSysTextWriter);
        pWriter->Begin();
        pWriter->SetDrawFlag(RPSysTextWriter::DRAWFLAG_ALIGN_TEXT_CENTER |
                             RPSysTextWriter::DRAWFLAG_ALIGN_H_CENTER |
                             RPSysTextWriter::DRAWFLAG_ALIGN_V_CENTER);
        pWriter->SetTextColor(nw4r::ut::Color(nw4r::ut::Color::WHITE));
        pWriter->End();

        if (mpBuildTimeViewer->IsVisible()) {
            drawTimeStamp(nw4r::ut::Color(nw4r::ut::Color::BLACK));
        }
    }
}

/**
 * @brief Destroys the resource manager of the scene
 */
void RPSportsPackTitleScene::Exit() {
    RPUtlGameResourceMgr::DestroyInstance();
    spInstance = NULL;
    fn_801CCA04();
}

/**
 * @brief Checks the batteries and waits until the A and B buttons are held
 * @details The batteries of all controllers count, but only the buttons of the
 * active controller.
 */
void RPSportsPackTitleScene::CalcWait() {
    // Without an interval, the checkers run in every frame
    if (--mTimer < 0) {
        mTimer = 0;

        bool isLow = false;
        int i = CHECKER_NUM - 1;
        do {
            switch (mCheckers[i].Calc()) {
            case BatteryChecker::EState_BatteryLow: {
                isLow = true;
                break;
            }
            }
        } while (--i >= 0);

        if (isLow) {
            mState = EState_BatteryWindow;
            mpSystemWinMgr->setSystemWindow(
                RPSysSystemWinMgr::E_WINDOW_TYPE_ERROR, MSG_LOW_BATTERY, NULL,
                0);
            ResetCheckers();
            return;
        }
    }

    RPSysCoreController* pController =
        RPSysCoreController::getActiveController();
    bool holdA = pController->down(WPAD_BUTTON_A);
    bool holdB = pController->down(WPAD_BUTTON_B);
    mpLytTitle->GetPush()->SetHoldA(holdA);
    mpLytTitle->GetPush()->SetHoldB(holdB);

    if (mpLytTitle->GetPush()->GetState() == RPSportsLytTitlePush::EState_End) {
        mState = EState_End;
        mTimer = END_FRAME;
    }
}

/**
 * @brief Changes to the main menu once the save data is ready
 */
void RPSportsPackTitleScene::CalcReady() {
    RP_GET_INSTANCE(RPSysSceneCreator)
        ->changeSceneAfterFade(RPSysSceneCreator::ESceneID_RPSportsMainScene);
}

/**
 * @brief Asks the controller for its battery level and waits for the answer
 * @details The request fails while the controller is not connected, so the
 * checker tries again in the next call. After an answer, each call returns the
 * same result until Reset.
 *
 * @return EState_BatteryOk or EState_BatteryLow, or the state while there is no
 * answer. A failed answer counts as EState_BatteryOk
 */
s32 RPSportsPackTitleScene::BatteryChecker::Calc() {
    RPSysCoreController* pController = RP_GET_CORE_CTRL(mControllerNo);

    switch (mState) {
    case EState_Request: {
        if (pController->requestCoreInfoAsync()) {
            mState = EState_Wait;
            mTimer = 0;
        }
        break;
    }
    case EState_Wait: {
        const RPSysCoreInfo& rInfo = pController->getCoreInfo();
        if (rInfo.isGetInfoFinish()) {
            return rInfo.isLowBattery() ? EState_BatteryLow : EState_BatteryOk;
        }

        if (++mTimer > BATTERY_REQUEST_TIMEOUT) {
            mTimer = 0;
            mState = EState_Request;
        }
        break;
    }
    }

    return mState;
}

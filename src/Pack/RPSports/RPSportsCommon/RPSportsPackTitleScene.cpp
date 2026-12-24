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

RPSportsPackTitleScene* RPSportsPackTitleScene::spInstance = NULL;

inline void RPSportsPackTitleScene::InitFadeColor() {
    if (getCreatorSceneID() == RPSysSceneCreator::ESceneID_RPSysBootScene) {
        setFadeColor(nw4r::ut::Color(nw4r::ut::Color::WHITE));
    } else {
        setFadeColor(nw4r::ut::Color(nw4r::ut::Color::BLACK));
    }
}

RPSportsPackTitleScene::~RPSportsPackTitleScene() {}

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

void RPSportsPackTitleScene::LoadResource() {
    fn_801CCB48();

    void* pCommonBmg =
        RPSysResourceManager::GetMessageResource("common_message.bmg");
    mpCommonMessage = new RPSysMessage(pCommonBmg);
    mGameName = reinterpret_cast<u32>(mpCommonMessage->GetMsg(20, 0));

    RPUtlGameResourceMgr::instance()->Load(NULL);

    void* pSportsBmg =
        RPSysResourceManager::GetMessageResource("sports_message.bmg");
    mpSportsMessage = new RPSysMessage(pSportsBmg);

    mpBgModel->loadResource();
    mpLytTitle->LoadResource();
}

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
        mCheckers[i].SetChannel(i);
    } while (--i >= 0);

    RP_GET_INSTANCE(RPSysGameOption)->reset();
}

void RPSportsPackTitleScene::Calculate() {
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
            mTimer = 18000;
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

void RPSportsPackTitleScene::UserDraw() {
    fn_801CCA08();
    mpBgCamera->Draw();

    if (RPGrpRenderer::GetCurrentViewID() == 1 &&
        RPGrpRenderer::GetDrawPass() == RPGrpRenderer::RENDERPASS_DRAW2D) {
        RPSysTextWriter* pWriter = RP_GET_INSTANCE(RPSysTextWriter);
        pWriter->Begin();
        pWriter->SetDrawFlag(0x111);
        pWriter->SetTextColor(nw4r::ut::Color(nw4r::ut::Color::WHITE));
        pWriter->End();

        if (mpBuildTimeViewer->IsVisible()) {
            drawTimeStamp(nw4r::ut::Color(nw4r::ut::Color::BLACK));
        }
    }
}

void RPSportsPackTitleScene::Exit() {
    RPUtlGameResourceMgr::DestroyInstance();
    spInstance = NULL;
    fn_801CCA04();
}

void RPSportsPackTitleScene::CalcWait() {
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
                RPSysSystemWinMgr::E_WINDOW_TYPE_ERROR, 0x96, NULL, 0);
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
        mTimer = 10;
    }
}

void RPSportsPackTitleScene::CalcReady() {
    RP_GET_INSTANCE(RPSysSceneCreator)
        ->changeSceneAfterFade(RPSysSceneCreator::ESceneID_RPSportsMainScene);
}

s32 RPSportsPackTitleScene::BatteryChecker::Calc() {
    RPSysCoreController* pController = RP_GET_CORE_CTRL(mChannel);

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

        if (++mTimer > 600) {
            mTimer = 0;
            mState = EState_Request;
        }
        break;
    }
    }

    return mState;
}

#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPGraphics/RPGrpRenderer.h>
#include <Pack/RPKernel/RPSysController.h>
#include <Pack/RPKernel/RPSysCursorDrawMgr.h>
#include <Pack/RPKernel/RPSysMessage.h>
#include <Pack/RPKernel/RPSysSystemWinMgr.h>
#include <Pack/RPKernel/RPSysTextWriter.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsBuildTimeViewer.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPackTitleScene/RPSportsPackTitleScene.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsTitleBgModel.h>
#include <Pack/RPSystem/RPSysGameOption.h>
#include <Pack/RPSystem/RPSysResourceManager.h>
#include <Pack/RPSystem/RPSysSceneCreator.h>
#include <Pack/RPUtility/RPUtlGameResourceMgr.h>

#include <revolution/WPAD.h>

// NOTE: The classes below are being decompiled in their own units
// (RPSportsTitleBgCamera, RPSportsLytTitle). Only what this scene uses is
// declared here.

//! Title background camera (RPSportsTitleBgCamera)
class RPSportsTitleBgCamera;

//! Title layout (RPSportsLytTitle)
class RPSportsLytTitle {
public:
    //! The layout's A and B button prompt
    struct Button {
        enum EState {
            EState_Ready = 2, //!< The intro has finished
            EState_End = 3,   //!< Both buttons were pressed
        };

        char _00[0x3C];
        s32 mState; // at 0x3C
        char _40[0x48 - 0x40];
        BOOL mHoldA; // at 0x48
        BOOL mHoldB; // at 0x4C
    };

    char _00[0x8];
    Button* mpButton; // at 0x8
};

extern "C" RPSportsTitleBgCamera* fn_8020A2F8(void* pMem);
extern "C" void fn_8020A2F4(RPSportsTitleBgCamera* pCamera);
extern "C" void fn_8020A1D8(RPSportsTitleBgCamera* pCamera);
extern "C" void fn_8020A1A8(RPSportsTitleBgCamera* pCamera);

extern "C" RPSportsLytTitle* fn_8020B294(void* pMem);
extern "C" void fn_8020B218(RPSportsLytTitle* pLyt);
extern "C" void fn_8020B19C(RPSportsLytTitle* pLyt);
extern "C" void fn_8020B160(RPSportsLytTitle* pLyt);
extern "C" void fn_8020B09C(RPSportsLytTitle* pLyt);
extern "C" void fn_8020B044(RPSportsLytTitle* pLyt);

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

    void* pCamera = operator new(0xC);
    if (pCamera != NULL) {
        pCamera = fn_8020A2F8(pCamera);
    }
    mpBgCamera = static_cast<RPSportsTitleBgCamera*>(pCamera);

    RPUtlGameResourceMgr::CreateInstance();

    mpBgModel = new RPSportsTitleBgModel();

    void* pLyt = operator new(0xC);
    if (pLyt != NULL) {
        pLyt = fn_8020B294(pLyt);
    }
    mpLytTitle = static_cast<RPSportsLytTitle*>(pLyt);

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
    unk48 = reinterpret_cast<u32>(mpCommonMessage->GetMsg(20, 0));

    RPUtlGameResourceMgr::instance()->Load(NULL);

    void* pSportsBmg =
        RPSysResourceManager::GetMessageResource("sports_message.bmg");
    mpSportsMessage = new RPSysMessage(pSportsBmg);

    mpBgModel->loadResource();
    fn_8020B218(mpLytTitle);
}

void RPSportsPackTitleScene::Reset() {
    fn_801CCB44();
    mState = EState_WaitFade;

    RP_GET_INSTANCE(RPSysCursorDrawMgr)->startDpdCheck();
    RP_GET_INSTANCE(RPSysCursorDrawMgr)->createActiveCursor();

    ResetCheckers();

    InitFadeColor();

    fn_8020A2F4(mpBgCamera);
    mpBgModel->initAnm();
    fn_8020B19C(mpLytTitle);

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
            fn_8020B09C(mpLytTitle);
        }
        break;
    }
    case EState_BgAnm: {
        if (mpBgModel->isAnmEnd()) {
            mState = EState_LytAnm;
            fn_8020B044(mpLytTitle);
        }
        break;
    }
    case EState_LytAnm: {
        if (mpLytTitle->mpButton->mState ==
            RPSportsLytTitle::Button::EState_Ready) {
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
    fn_8020A1D8(mpBgCamera);
    fn_8020B160(mpLytTitle);
    mpBuildTimeViewer->Calc();
}

void RPSportsPackTitleScene::UserDraw() {
    fn_801CCA08();
    fn_8020A1A8(mpBgCamera);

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
    mpLytTitle->mpButton->mHoldA = holdA;
    mpLytTitle->mpButton->mHoldB = holdB;

    if (mpLytTitle->mpButton->mState == RPSportsLytTitle::Button::EState_End) {
        mState = EState_End;
        mTimer = 10;
    }
}

void RPSportsPackTitleScene::VF_0xB4() {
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

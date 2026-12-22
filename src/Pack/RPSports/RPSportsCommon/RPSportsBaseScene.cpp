#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPGraphics/RPGrpModelResManager.h>
#include <Pack/RPGraphics/RPGrpRenderer.h>
#include <Pack/RPGraphics/RPGrpScreen.h>
#include <Pack/RPKernel/RPSysController.h>
#include <Pack/RPKernel/RPSysMessage.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsBaseScene.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytABPress.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytGameStart.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytPlayerIntro.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytReplay.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytTrainingRanking.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytTrainingResult.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytVsPlayer.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsMailMgr.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsResultSequence.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsSkipAButton.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsStaticMem.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsWipeText3D.h>
#include <Pack/RPSystem/RPSysPauseMgr.h>
#include <Pack/RPSystem/RPSysResourceManager.h>
#include <Pack/RPSystem/RPSysSceneCreator.h>
#include <RPSports/RPSportsCommon/RPSportsCpuData.h>
#include <RPSports/RPSportsCommon/RPSportsPlayerMgr.h>

#include <egg/core.h>

// NOTE: This class lives in a unit that is not decompiled yet. The function
// names are the ones in symbols.txt.

// RPSportsLytSkillGraph
extern "C" void* fn_801F1190(void* pMem); // Constructor
extern "C" void fn_801F0E00(RPSportsLytSkillGraph* pLyt, EGG::Archive* pArchive,
                            RPSysMessage* pMessage);
extern "C" void fn_801F0B24(RPSportsLytSkillGraph* pLyt); // Reset
extern "C" void fn_801F062C(RPSportsLytSkillGraph* pLyt); // Calc
extern "C" void fn_801EFB68(RPSportsLytSkillGraph* pLyt); // Draw

extern "C" bool fn_8018CF28(RPSysPauseMgr* pPauseMgr, s32 chan);
extern "C" void fn_801AF58C(RPGrpRenderer* pRenderer, int id,
                            RPGrpScreen* pScreen);

//! View used by the common layouts
static const u8 VIEW_LAYOUT = 28;
//! Views used by the wipes and the 3D text
static const u8 VIEW_WIPE_0 = 26;
static const u8 VIEW_WIPE_1 = 25;
static const u8 VIEW_WIPE_2 = 24;

//! Time limit of a stream sound, in seconds
static const u32 STREAM_TIME_MAX = 10 * 60;

// Unused debug names; only the strings are left in the DOL.
static const char* const MODE_NAMES[] = {"Normal", "Training", "Physical"};
static const char* const SPORT_NAMES[] = {"TNS", "BSB", "BOW", "GOL", "BOX"};

RPSportsBaseScene* RPSportsBaseScene::spInstance;

// The functions are written in reverse address order (-inline deferred).

void RPSportsBaseScene::OnConfigure() {}

void RPSportsBaseScene::Configure() {
    spInstance = this;
    ConfigureCommon();
    OnConfigure();
}

void RPSportsBaseScene::OnLoadResource() {}

void RPSportsBaseScene::LoadResource() {
    LoadResourceCommon();
    OnLoadResource();
}

void RPSportsBaseScene::OnReset() {}

void RPSportsBaseScene::Reset() {
    ResetCommon();
    OnReset();
}

void RPSportsBaseScene::OnCalculate() {}

void RPSportsBaseScene::Calculate() {
    OnCalculate();
    CalculateCommon();
}

void RPSportsBaseScene::OnUserDraw() {}

void RPSportsBaseScene::UserDraw() {
    OnUserDraw();
    UserDrawCommon();
}

void RPSportsBaseScene::OnDebugDraw() {}

void RPSportsBaseScene::DebugDraw() {
    OnDebugDraw();
}

void RPSportsBaseScene::OnExit() {}

void RPSportsBaseScene::Exit() {
    OnExit();

    RPSportsPlayerMgr::DestroyInstance();
    RPSportsMailMgr::DestroyInstance();

    spInstance = NULL;
}

void RPSportsBaseScene::ConfigureCommon() {
    mIsPauseEnable = FALSE;
    mpLytSkillGraph = NULL;
    mpWipeText3D = NULL;
    mpLytGameStart = NULL;
    mpLytPlayerIntro = NULL;
    mpLytVsPlayer = NULL;
    mpSkipAButton = NULL;
    mpLytTrainingResult = NULL;
    mpLytTrainingRanking = NULL;
    mpLytReplay = NULL;

    RPSportsStaticMem* pStaticMem = RPSportsStaticMem::instance();

    switch (pStaticMem->mMode) {
    case 2: {
        mMode = EMode_Normal;
        break;
    }
    case 0: {
        mMode = EMode_Training;
        break;
    }
    case 1: {
        mMode = EMode_Physical;
        break;
    }
    }

    if (mMode == EMode_Normal) {
        mLevel = ELevel_None;
    } else {
        switch (pStaticMem->mUnkC) {
        case 0: {
            mLevel = ELevel_0;
            break;
        }
        case 1: {
            mLevel = ELevel_1;
            break;
        }
        case 2: {
            mLevel = ELevel_2;
            break;
        }
        }
    }

    mSport = RP_GET_INSTANCE(RPSysSceneCreator)->getSportID();

    RPGrpModelResManager::GetCurrent()->CreateResourceList(1024);

    RPSportsPlayerMgr::CreateInstance();
    RPSportsPlayerMgr::GetInstance()->SetSport(mSport);
    RPSportsPlayerMgr::GetInstance()->CreateIcons();

    mpResultSequence = new RPSportsResultSequence();

    void* pBinary =
        RPSysResourceManager::GetMessageResource("sports_message.bmg");
    mpMessage = new RPSysMessage(pBinary);

    pBinary = RPSysResourceManager::GetMessageResource("common_message.bmg");
    mpCommonMessage = new RPSysMessage(pBinary);

    mpCpuData = new RPSportsCpuData();
    mpCpuData->LoadResource(
        RP_GET_INSTANCE(RPSysResourceManager)->GetStaticCommonArchive());

    mpWipeText3D = new RPSportsWipeText3D(mSport);
    mpWipeText3D->Configure();

    u16 width = RPGrpScreen::GetSizeXMax();
    u16 height = RPGrpScreen::GetSizeYMax();
    RPGrpScreen* pScreen = new RPGrpScreen(0.0f, 0.0f, width, height);
    pScreen->SetCanvasMode(RPGrpScreen::CANVAS_CC);
    fn_801AF58C(RPGrpRenderer::GetCurrent(), VIEW_LAYOUT, pScreen);

    RPGrpView* pView = RPGrpRenderer::GetCurrent()->GetView(VIEW_LAYOUT);
    pView->SetDrawScene(0);
    pView->CreateScreenEffect();

    mpWipeText3D->CreateView(VIEW_WIPE_0, VIEW_WIPE_1, VIEW_WIPE_2);

    mpLytGameStart = new RPSportsLytGameStart();
    mpSkipAButton = new RPSportsSkipAButton();
    mpLytReplay = new RPSportsLytReplay();

    switch (mMode) {
    case EMode_Normal: {
        void* pGraph = operator new(0xA4);
        if (pGraph != NULL) {
            pGraph = fn_801F1190(pGraph);
        }
        mpLytSkillGraph = static_cast<RPSportsLytSkillGraph*>(pGraph);

        mpLytVsPlayer = new RPSportsLytVsPlayer();
        break;
    }

    case EMode_Training: {
        mpLytPlayerIntro = new RPSportsLytPlayerIntro();

        mpLytTrainingResult = new RPSportsLytTrainingResult();

        mpLytTrainingRanking = new RPSportsLytTrainingRanking();
        break;
    }

    case EMode_Physical: {
        break;
    }
    }

    RPSportsMailMgr::CreateInstance();
    RPSportsMailMgr::GetInstance()->Init(mpMessage, NULL);

    mpLytABPress = new RPSportsLytABPress();
    mpLytABPress->Configure(true);
}

void RPSportsBaseScene::LoadResourceCommon() {
    EGG::Archive* pArchive =
        RP_GET_INSTANCE(RPSysResourceManager)->GetStaticLocalArchive();

    RPSportsPlayerMgr::GetInstance()->LoadIcons();

    if (mpLytSkillGraph != NULL) {
        fn_801F0E00(mpLytSkillGraph, pArchive, mpMessage);
    }

    mpWipeText3D->LoadResource();
    mpLytGameStart->Init(pArchive, mpMessage);

    if (mpLytPlayerIntro != NULL) {
        mpLytPlayerIntro->Init(pArchive, mpMessage);
    }
    if (mpLytVsPlayer != NULL) {
        mpLytVsPlayer->Init(pArchive, mpMessage);
    }

    mpSkipAButton->Init(pArchive);

    if (mpLytTrainingResult != NULL) {
        mpLytTrainingResult->Load(pArchive, mpMessage);
    }
    if (mpLytTrainingRanking != NULL) {
        mpLytTrainingRanking->Load(pArchive, mpMessage);
    }

    mpLytReplay->Init(pArchive, mpMessage);
    mpLytABPress->Init(pArchive, mpCommonMessage, true);
}

void RPSportsBaseScene::ResetCommon() {
    switch (mMode) {
    case EMode_Training:
    case EMode_Normal: {
        mIsPauseEnable = TRUE;
        break;
    }
    case EMode_Physical: {
        mIsPauseEnable = FALSE;
        break;
    }
    }

    RPSysCoreController::disableDpdCtrlAll();
    mpResultSequence->Reset();

    mIsBlur = FALSE;
    mBlurRatio = 0.0f;

    mpWipeText3D->Reset();

    if (mpLytSkillGraph != NULL) {
        fn_801F0B24(mpLytSkillGraph);
    }

    mpLytGameStart->Reset();

    if (mpLytPlayerIntro != NULL) {
        mpLytPlayerIntro->Reset();
    }
    if (mpLytVsPlayer != NULL) {
        mpLytVsPlayer->Reset();
    }

    mpSkipAButton->Reset();

    if (mpLytTrainingResult != NULL) {
        mpLytTrainingResult->Reset();
    }
    if (mpLytTrainingRanking != NULL) {
        mpLytTrainingRanking->Reset();
    }

    mpLytReplay->Reset();
    mpLytABPress->Reset();

    mIsFirstFrame = TRUE;
}

void RPSportsBaseScene::CalculateCommon() {
    mpResultSequence->Calc();
    mpWipeText3D->Calc();
    mpLytGameStart->Calc();

    if (mpLytPlayerIntro != NULL) {
        mpLytPlayerIntro->Calc();
    }
    if (mpLytVsPlayer != NULL) {
        mpLytVsPlayer->Calc();
    }
    if (mpLytSkillGraph != NULL) {
        fn_801F062C(mpLytSkillGraph);
    }
    if (mpLytTrainingResult != NULL) {
        mpLytTrainingResult->Update();
    }
    if (mpLytTrainingRanking != NULL) {
        mpLytTrainingRanking->Calc();
    }

    mpLytReplay->Calc();
    mpSkipAButton->Calc();

    if (mIsBlur) {
        mBlurRatio += 0.05f;
        if (mBlurRatio > 1.0f) {
            mBlurRatio = 1.0f;
        }
    } else {
        mBlurRatio = 0.0f;
    }

    RPGrpRenderer::GetCurrent()
        ->GetView(VIEW_LAYOUT)
        ->GetScreenEffect()
        ->SetBlurAlpha(255.0f * mBlurRatio);

    RPSportsMailMgr::GetInstance()->Calc();
    mpLytABPress->Calc();

    mIsFirstFrame = FALSE;
}

void RPSportsBaseScene::UserDrawCommon() {
    mpWipeText3D->UserDraw();

    switch (RPGrpRenderer::GetCurrentViewID()) {
    case VIEW_LAYOUT: {
        switch (RPGrpRenderer::GetDrawPass()) {
        case RPGrpRenderer::RENDERPASS_DRAW2D: {
            if (mpLytSkillGraph != NULL) {
                fn_801EFB68(mpLytSkillGraph);
            }

            mpLytGameStart->Draw();

            if (mpLytPlayerIntro != NULL) {
                mpLytPlayerIntro->Draw();
            }
            if (mpLytVsPlayer != NULL) {
                mpLytVsPlayer->Draw();
            }

            mpSkipAButton->Draw();

            if (mpLytTrainingResult != NULL) {
                mpLytTrainingResult->Draw();
            }
            if (mpLytTrainingRanking != NULL) {
                mpLytTrainingRanking->Draw();
            }

            mpLytReplay->Draw();
            mpResultSequence->Draw();
            mpLytABPress->Draw();
            break;
        }

        case RPGrpRenderer::RENDERPASS_DRAW: {
            // The common layouts have not been calculated yet
            if (mIsFirstFrame) {
                RPGrpRenderer::GetCurrentScreen()->FillBufferGX(
                    RPGrpScreen::FILLBUFFER_COLOR, getFadeColor());
            }
            break;
        }
        }
        break;
    }
    }
}

void RPSportsBaseScene::StartNormalResult() {
    mpResultSequence->StartNormal();
}

void RPSportsBaseScene::StartTrainingResult() {
    mpResultSequence->StartTraining();
}

/**
 * @brief Tests whether the specified remote pressed the skip button this frame
 *
 * @param chan Controller channel
 */
static inline bool IsSkipTrigger(s32 chan) {
    if (!fn_8018CF28(RP_GET_INSTANCE(RPSysPauseMgr), chan)) {
        return false;
    }

    return EGG_GET_INSTANCE(EGG::CoreControllerMgr)
        ->getNthController(chan)
        ->downTrigger(EGG::cCORE_BUTTON_MINUS);
}

bool RPSportsBaseScene::IsSkipDemoAny() {
    int i = RPSportsPlayerMgr::GetInstance()->GetPlayerNum();

    while (--i >= 0) {
        s32 chan = RPSportsPlayerMgr::GetInstance()->GetChannel(i);
        if (IsSkipDemo(chan)) {
            return true;
        }
    }

    return false;
}

bool RPSportsBaseScene::IsSkipDemo(s32 chan) {
    if (IsSkipTrigger(chan)) {
        RP_GET_INSTANCE(RPSndAudioMgr)
            ->startSystemSeWithRemote("SE_TR_Common_Sports_DemoSkipButton",
                                      1 << chan);
        RP_GET_INSTANCE(RPSndAudioMgr)
            ->startSystemSeWithRemote("SE_TR_Common_Sports_DemoSkipButton_TVSP",
                                      0xF);
        return true;
    }

    return false;
}

void RPSportsBaseScene::SetPauseEnable(BOOL enable) {
    if (mMode != EMode_Physical) {
        mIsPauseEnable = enable;
    }
}

void RPSportsBaseScene::StartTurnSe() {
    s32 player = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
    s32 chan = RPSportsPlayerMgr::GetInstance()->GetChannel(player);

    RP_GET_INSTANCE(RPSndAudioMgr)
        ->startSystemSeWithRemote("SE_TR_Common_Jyunban", 1 << chan);
    RP_GET_INSTANCE(RPSndAudioMgr)
        ->startSystemSeWithRemote("SE_TR_Common_Jyunban_TVSP", 0xF);
}

bool RPSportsBaseScene::StopLongStream() {
    if (!RP_GET_INSTANCE(RPSndAudioMgr)->isStreamPlaying()) {
        return false;
    }

    if (RP_GET_INSTANCE(RPSndAudioMgr)->getStreamPlaySecond() >=
        STREAM_TIME_MAX) {
        RP_GET_INSTANCE(RPSndAudioMgr)->stopStream(STREAM_TIME_MAX);
        return true;
    }

    return false;
}

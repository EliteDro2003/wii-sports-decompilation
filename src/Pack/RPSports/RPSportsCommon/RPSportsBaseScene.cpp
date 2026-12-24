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
#include <RPSports/RPSportsCommon/RPSportsLytSkillGraph.h>
#include <RPSports/RPSportsCommon/RPSportsPlayerMgr.h>

#include <egg/core.h>

//! View used by the common layouts
static const u8 VIEW_LAYOUT = 28;
//! Views used by the wipes and the 3D text
static const u8 VIEW_WIPE_0 = 26;
static const u8 VIEW_WIPE_1 = 25;
static const u8 VIEW_WIPE_2 = 24;

//! Time limit of a stream sound, in seconds
static const u32 STREAM_TIME_MAX = 10 * 60;
//! Fade-out of a stream that reached the limit, in frames
static const int STREAM_FADE_FRAME = 10 * 60;

// Debug names without a use. Only the strings are left in the game
static const char* const MODE_NAMES[] = {"Normal", "Training", "Physical"};
static const char* const SPORT_NAMES[] = {"TNS", "BSB", "BOW", "GOL", "BOX"};

RPSportsBaseScene* RPSportsBaseScene::spInstance;

// MATCH: The functions are written in reverse address order (-inline deferred).

void RPSportsBaseScene::OnConfigure() {}

/**
 * @brief Creates the shared parts, then the parts of the sport
 */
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

/**
 * @brief Updates the sport, then the shared parts
 */
void RPSportsBaseScene::Calculate() {
    OnCalculate();
    CalculateCommon();
}

void RPSportsBaseScene::OnUserDraw() {}

/**
 * @brief Draws the sport, then the shared parts
 */
void RPSportsBaseScene::UserDraw() {
    OnUserDraw();
    UserDrawCommon();
}

void RPSportsBaseScene::OnDebugDraw() {}

void RPSportsBaseScene::DebugDraw() {
    OnDebugDraw();
}

void RPSportsBaseScene::OnExit() {}

/**
 * @brief Ends the sport and destroys the player and mail managers
 */
void RPSportsBaseScene::Exit() {
    OnExit();

    RPSportsPlayerMgr::DestroyInstance();
    RPSportsMailMgr::DestroyInstance();

    spInstance = NULL;
}

/**
 * @brief Gets the mode and event from RPSportsStaticMem and creates the shared
 * parts
 * @details Some layouts exist only in one mode. Their pointers stay NULL in the
 * other modes.
 */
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

    // What the player chose in the menus
    RPSportsStaticMem* pStaticMem = RPSportsStaticMem::instance();

    switch (pStaticMem->mMode) {
    case EMode_Normal: {
        mMode = EMode_Normal;
        break;
    }
    case EMode_Training: {
        mMode = EMode_Training;
        break;
    }
    case EMode_Physical: {
        mMode = EMode_Physical;
        break;
    }
    }

    if (mMode == EMode_Normal) {
        mLevel = ELevel_None;
    } else {
        switch (pStaticMem->mUnkC) {
        case ELevel_0: {
            mLevel = ELevel_0;
            break;
        }
        case ELevel_1: {
            mLevel = ELevel_1;
            break;
        }
        case ELevel_2: {
            mLevel = ELevel_2;
            break;
        }
        }
    }

    mSport =
        static_cast<ESport>(RP_GET_INSTANCE(RPSysSceneCreator)->getSportID());

    RPGrpModelResManager::GetCurrent()->CreateResourceList(1024);

    // Players, messages and CPU players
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

    // Views of the wipes and layouts
    mpWipeText3D = new RPSportsWipeText3D(mSport);
    mpWipeText3D->Configure();

    u16 width = RPGrpScreen::GetSizeXMax();
    u16 height = RPGrpScreen::GetSizeYMax();
    RPGrpScreen* pScreen = new RPGrpScreen(0.0f, 0.0f, width, height);
    pScreen->SetCanvasMode(RPGrpScreen::CANVAS_CC);
    RPGrpRenderer::GetCurrent()->CreateView2D(VIEW_LAYOUT, pScreen);

    RPGrpView* pView = RPGrpRenderer::GetCurrent()->GetView(VIEW_LAYOUT);
    pView->SetDrawScene(0);
    pView->CreateScreenEffect();

    mpWipeText3D->CreateView(VIEW_WIPE_0, VIEW_WIPE_1, VIEW_WIPE_2);

    // Layouts
    mpLytGameStart = new RPSportsLytGameStart();
    mpSkipAButton = new RPSportsSkipAButton();
    mpLytReplay = new RPSportsLytReplay();

    switch (mMode) {
    case EMode_Normal: {
        mpLytSkillGraph = new RPSportsLytSkillGraph();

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

/**
 * @brief Loads the player icons and builds the layouts
 */
void RPSportsBaseScene::LoadResourceCommon() {
    EGG::Archive* pArchive =
        RP_GET_INSTANCE(RPSysResourceManager)->GetStaticLocalArchive();

    RPSportsPlayerMgr::GetInstance()->LoadIcons();

    if (mpLytSkillGraph != NULL) {
        mpLytSkillGraph->Load(pArchive, mpMessage);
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

/**
 * @brief Resets the shared parts
 * @details The pause menu is off in the fitness test only.
 */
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
        mpLytSkillGraph->Reset();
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

/**
 * @brief Updates the result sequence, the layouts, the screen blur and the
 * mail
 */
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
        mpLytSkillGraph->Calc();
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

/**
 * @brief Draws the wipes, and the layouts in their own view
 */
void RPSportsBaseScene::UserDrawCommon() {
    mpWipeText3D->UserDraw();

    switch (RPGrpRenderer::GetCurrentViewID()) {
    case VIEW_LAYOUT: {
        switch (RPGrpRenderer::GetDrawPass()) {
        case RPGrpRenderer::RENDERPASS_DRAW2D: {
            if (mpLytSkillGraph != NULL) {
                mpLytSkillGraph->Draw();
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
            // The layouts have not been calculated yet, so hide the screen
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

/**
 * @brief Starts the result sequence of a normal game
 */
void RPSportsBaseScene::StartNormalResult() {
    mpResultSequence->StartNormal();
}

/**
 * @brief Starts the result sequence of a training game
 */
void RPSportsBaseScene::StartTrainingResult() {
    mpResultSequence->StartTraining();
}

/**
 * @brief Tests whether the specified remote pressed the Minus button this
 * frame
 * @details The press does not count while the remote is moved.
 *
 * @param chan Controller channel
 */
static inline bool IsSkipTrigger(s32 chan) {
    if (!RP_GET_INSTANCE(RPSysPauseMgr)->isStable(chan)) {
        return false;
    }

    return EGG_GET_INSTANCE(EGG::CoreControllerMgr)
        ->getNthController(chan)
        ->downTrigger(EGG::cCORE_BUTTON_MINUS);
}

/**
 * @brief Tests whether any player skips the current demo, and plays the skip
 * sound if so
 */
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

/**
 * @brief Tests whether the specified remote skips the current demo, and plays
 * the skip sound if so
 *
 * @param chan Controller channel
 */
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

/**
 * @brief Sets whether the game can be paused
 * @details The fitness test can never be paused.
 *
 * @param enable Whether to enable the pause menu
 */
void RPSportsBaseScene::SetPauseEnable(BOOL enable) {
    if (mMode != EMode_Physical) {
        mIsPauseEnable = enable;
    }
}

/**
 * @brief Plays the sound for the start of the current player's turn
 */
void RPSportsBaseScene::StartTurnSe() {
    s32 player = RPSportsPlayerMgr::GetInstance()->GetCurrentPlayer();
    s32 chan = RPSportsPlayerMgr::GetInstance()->GetChannel(player);

    RP_GET_INSTANCE(RPSndAudioMgr)
        ->startSystemSeWithRemote("SE_TR_Common_Jyunban", 1 << chan);
    RP_GET_INSTANCE(RPSndAudioMgr)
        ->startSystemSeWithRemote("SE_TR_Common_Jyunban_TVSP", 0xF);
}

/**
 * @brief Fades out the current stream once it has played for ten minutes
 *
 * @return Whether the stream has reached the time limit
 */
bool RPSportsBaseScene::StopLongStream() {
    if (!RP_GET_INSTANCE(RPSndAudioMgr)->isStreamPlaying()) {
        return false;
    }

    if (RP_GET_INSTANCE(RPSndAudioMgr)->getStreamPlaySecond() >=
        STREAM_TIME_MAX) {
        RP_GET_INSTANCE(RPSndAudioMgr)->stopStream(STREAM_FADE_FRAME);
        return true;
    }

    return false;
}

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
#include <Pack/RPSports/RPSportsCommon/RPSportsSkipAButton.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsStaticMem.h>
#include <Pack/RPSystem/RPSysPauseMgr.h>
#include <Pack/RPSystem/RPSysResourceManager.h>
#include <Pack/RPSystem/RPSysSceneCreator.h>
#include <RPSports/RPSportsCommon/RPSportsCpuData.h>
#include <RPSports/RPSportsCommon/RPSportsPlayerMgr.h>

#include <egg/core.h>

// NOTE: The classes below live in units that are not decompiled yet. The
// function names are the ones in symbols.txt.

//! Mail manager (RPSportsMailMgr)
class RPSportsMailMgr;
extern "C" RPSportsMailMgr* lbl_804BF760;
extern "C" void fn_8021442C();                      // CreateInstance
extern "C" void fn_802143E8();                      // DestroyInstance
extern "C" void fn_80214320(RPSportsMailMgr* pMgr, RPSysMessage* pMessage,
                            EGG::Heap* pHeap);      // Configure
extern "C" void fn_80214318(RPSportsMailMgr* pMgr); // Calc

// RPSportsPlayerMgr
extern "C" RPSportsPlayerMgr* lbl_804BF740;
extern "C" void fn_801F94C8();                              // CreateInstance
extern "C" void fn_801F9484();                              // DestroyInstance
extern "C" void fn_801F9430(RPSportsPlayerMgr* pMgr);       // CreateIcons
extern "C" void fn_801F941C(RPSportsPlayerMgr* pMgr);       // LoadIcons
extern "C" s32 fn_801F9410(RPSportsPlayerMgr* pMgr);        // GetPlayerNum
extern "C" s32 fn_801F93FC(RPSportsPlayerMgr* pMgr);        // GetCurrentPlayer
extern "C" s32 fn_801F93C4(RPSportsPlayerMgr* pMgr, int i); // GetChannel
extern "C" void fn_801F90D8(RPSportsPlayerMgr* pMgr, int sport); // SetSport

// RPSportsLytSkillGraph
extern "C" void* fn_801F1190(void* pMem); // Constructor
extern "C" void fn_801F0E00(RPSportsLytSkillGraph* pLyt, EGG::Archive* pArchive,
                            RPSysMessage* pMessage);
extern "C" void fn_801F0B24(RPSportsLytSkillGraph* pLyt); // Reset
extern "C" void fn_801F062C(RPSportsLytSkillGraph* pLyt); // Calc
extern "C" void fn_801EFB68(RPSportsLytSkillGraph* pLyt); // Draw

// RPSportsWipeText3D
extern "C" void* fn_801F67CC(void* pMem, u8 sport);       // Constructor
extern "C" void fn_801F67C8(RPSportsWipeText3D* pWipe);   // Configure
extern "C" void fn_801F6680(RPSportsWipeText3D* pWipe, u8 viewNo0, u8 viewNo1,
                            u8 viewNo2);                  // CreateView
extern "C" void fn_801F63CC(RPSportsWipeText3D* pWipe);   // LoadResource
extern "C" void fn_801F60F4(RPSportsWipeText3D* pWipe);   // Reset
extern "C" void fn_801F5C00(RPSportsWipeText3D* pWipe);   // Calc
extern "C" void fn_801F5724(RPSportsWipeText3D* pWipe);   // UserDraw

// RPSportsLytVsPlayer
extern "C" void* fn_801FD2B4(void* pMem); // Constructor
extern "C" void fn_801FD0D0(RPSportsLytVsPlayer* pLyt, EGG::Archive* pArchive,
                            RPSysMessage* pMessage);
extern "C" void fn_801FD088(RPSportsLytVsPlayer* pLyt); // Reset
extern "C" void fn_801FCDD4(RPSportsLytVsPlayer* pLyt); // Calc
extern "C" void fn_801FCDBC(RPSportsLytVsPlayer* pLyt); // Draw

// RPSportsLytTrainingResult
extern "C" void* fn_802030CC(void* pMem); // Constructor
extern "C" void fn_80202F04(RPSportsLytTrainingResult* pLyt,
                            EGG::Archive* pArchive, RPSysMessage* pMessage);
extern "C" void fn_80202E20(RPSportsLytTrainingResult* pLyt); // Reset
extern "C" void fn_80202D34(RPSportsLytTrainingResult* pLyt); // Calc
extern "C" void fn_80202C08(RPSportsLytTrainingResult* pLyt); // Draw

// RPSportsLytTrainingRanking
extern "C" void* fn_80201194(void* pMem); // Constructor
extern "C" void fn_80200D38(RPSportsLytTrainingRanking* pLyt,
                            EGG::Archive* pArchive, RPSysMessage* pMessage);
extern "C" void fn_80200A88(RPSportsLytTrainingRanking* pLyt); // Reset
extern "C" void fn_80200600(RPSportsLytTrainingRanking* pLyt); // Calc
extern "C" void fn_801FFEE0(RPSportsLytTrainingRanking* pLyt); // Draw

// RPSportsResultSequence
extern "C" void* fn_801FBA3C(void* pMem);                  // Constructor
extern "C" void fn_801FB91C(RPSportsResultSequence* pSeq); // Reset
extern "C" void fn_801FB8D8(RPSportsResultSequence* pSeq); // Calc
extern "C" void fn_801FB8D4(RPSportsResultSequence* pSeq); // Draw
extern "C" void fn_801FAC60(RPSportsResultSequence* pSeq); // Start (normal)
extern "C" void fn_801FAC10(RPSportsResultSequence* pSeq); // Start (training)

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

    fn_801F9484();
    fn_802143E8();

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

    fn_801F94C8();
    fn_801F90D8(lbl_804BF740, mSport);
    fn_801F9430(lbl_804BF740);

    void* pSequence = operator new(0x114);
    if (pSequence != NULL) {
        pSequence = fn_801FBA3C(pSequence);
    }
    mpResultSequence = static_cast<RPSportsResultSequence*>(pSequence);

    void* pBinary =
        RPSysResourceManager::GetMessageResource("sports_message.bmg");
    mpMessage = new RPSysMessage(pBinary);

    pBinary = RPSysResourceManager::GetMessageResource("common_message.bmg");
    mpCommonMessage = new RPSysMessage(pBinary);

    mpCpuData = new RPSportsCpuData();
    mpCpuData->LoadResource(
        RP_GET_INSTANCE(RPSysResourceManager)->GetStaticCommonArchive());

    void* pWipe = operator new(0xB8);
    if (pWipe != NULL) {
        pWipe = fn_801F67CC(pWipe, mSport);
    }
    mpWipeText3D = static_cast<RPSportsWipeText3D*>(pWipe);
    fn_801F67C8(mpWipeText3D);

    u16 width = RPGrpScreen::GetSizeXMax();
    u16 height = RPGrpScreen::GetSizeYMax();
    RPGrpScreen* pScreen = new RPGrpScreen(0.0f, 0.0f, width, height);
    pScreen->SetCanvasMode(RPGrpScreen::CANVAS_CC);
    fn_801AF58C(RPGrpRenderer::GetCurrent(), VIEW_LAYOUT, pScreen);

    RPGrpView* pView = RPGrpRenderer::GetCurrent()->GetView(VIEW_LAYOUT);
    pView->SetDrawScene(0);
    pView->CreateScreenEffect();

    fn_801F6680(mpWipeText3D, VIEW_WIPE_0, VIEW_WIPE_1, VIEW_WIPE_2);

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

        void* pVsPlayer = operator new(0x78);
        if (pVsPlayer != NULL) {
            pVsPlayer = fn_801FD2B4(pVsPlayer);
        }
        mpLytVsPlayer = static_cast<RPSportsLytVsPlayer*>(pVsPlayer);
        break;
    }

    case EMode_Training: {
        mpLytPlayerIntro = new RPSportsLytPlayerIntro();

        void* pResult = operator new(0x260);
        if (pResult != NULL) {
            pResult = fn_802030CC(pResult);
        }
        mpLytTrainingResult = static_cast<RPSportsLytTrainingResult*>(pResult);

        void* pRanking = operator new(0x88);
        if (pRanking != NULL) {
            pRanking = fn_80201194(pRanking);
        }
        mpLytTrainingRanking =
            static_cast<RPSportsLytTrainingRanking*>(pRanking);
        break;
    }

    case EMode_Physical: {
        break;
    }
    }

    fn_8021442C();
    fn_80214320(lbl_804BF760, mpMessage, NULL);

    mpLytABPress = new RPSportsLytABPress();
    mpLytABPress->Configure(true);
}

void RPSportsBaseScene::LoadResourceCommon() {
    EGG::Archive* pArchive =
        RP_GET_INSTANCE(RPSysResourceManager)->GetStaticLocalArchive();

    fn_801F941C(lbl_804BF740);

    if (mpLytSkillGraph != NULL) {
        fn_801F0E00(mpLytSkillGraph, pArchive, mpMessage);
    }

    fn_801F63CC(mpWipeText3D);
    mpLytGameStart->Init(pArchive, mpMessage);

    if (mpLytPlayerIntro != NULL) {
        mpLytPlayerIntro->Init(pArchive, mpMessage);
    }
    if (mpLytVsPlayer != NULL) {
        fn_801FD0D0(mpLytVsPlayer, pArchive, mpMessage);
    }

    mpSkipAButton->Init(pArchive);

    if (mpLytTrainingResult != NULL) {
        fn_80202F04(mpLytTrainingResult, pArchive, mpMessage);
    }
    if (mpLytTrainingRanking != NULL) {
        fn_80200D38(mpLytTrainingRanking, pArchive, mpMessage);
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
    fn_801FB91C(mpResultSequence);

    mIsBlur = FALSE;
    mBlurRatio = 0.0f;

    fn_801F60F4(mpWipeText3D);

    if (mpLytSkillGraph != NULL) {
        fn_801F0B24(mpLytSkillGraph);
    }

    mpLytGameStart->Reset();

    if (mpLytPlayerIntro != NULL) {
        mpLytPlayerIntro->Reset();
    }
    if (mpLytVsPlayer != NULL) {
        fn_801FD088(mpLytVsPlayer);
    }

    mpSkipAButton->Reset();

    if (mpLytTrainingResult != NULL) {
        fn_80202E20(mpLytTrainingResult);
    }
    if (mpLytTrainingRanking != NULL) {
        fn_80200A88(mpLytTrainingRanking);
    }

    mpLytReplay->Reset();
    mpLytABPress->Reset();

    mIsFirstFrame = TRUE;
}

void RPSportsBaseScene::CalculateCommon() {
    fn_801FB8D8(mpResultSequence);
    fn_801F5C00(mpWipeText3D);
    mpLytGameStart->Calc();

    if (mpLytPlayerIntro != NULL) {
        mpLytPlayerIntro->Calc();
    }
    if (mpLytVsPlayer != NULL) {
        fn_801FCDD4(mpLytVsPlayer);
    }
    if (mpLytSkillGraph != NULL) {
        fn_801F062C(mpLytSkillGraph);
    }
    if (mpLytTrainingResult != NULL) {
        fn_80202D34(mpLytTrainingResult);
    }
    if (mpLytTrainingRanking != NULL) {
        fn_80200600(mpLytTrainingRanking);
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

    fn_80214318(lbl_804BF760);
    mpLytABPress->Calc();

    mIsFirstFrame = FALSE;
}

void RPSportsBaseScene::UserDrawCommon() {
    fn_801F5724(mpWipeText3D);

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
                fn_801FCDBC(mpLytVsPlayer);
            }

            mpSkipAButton->Draw();

            if (mpLytTrainingResult != NULL) {
                fn_80202C08(mpLytTrainingResult);
            }
            if (mpLytTrainingRanking != NULL) {
                fn_801FFEE0(mpLytTrainingRanking);
            }

            mpLytReplay->Draw();
            fn_801FB8D4(mpResultSequence);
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
    fn_801FAC60(mpResultSequence);
}

void RPSportsBaseScene::StartTrainingResult() {
    fn_801FAC10(mpResultSequence);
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
    int i = fn_801F9410(lbl_804BF740);

    while (--i >= 0) {
        s32 chan = fn_801F93C4(lbl_804BF740, i);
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
    s32 chan = fn_801F93C4(lbl_804BF740, fn_801F93FC(lbl_804BF740));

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

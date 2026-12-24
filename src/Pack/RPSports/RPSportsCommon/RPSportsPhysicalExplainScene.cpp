#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPGraphics/RPGrpModelManager.h>
#include <Pack/RPGraphics/RPGrpModelResManager.h>
#include <Pack/RPGraphics/RPGrpRenderer.h>
#include <Pack/RPGraphics/RPGrpScreen.h>
#include <Pack/RPKernel/RPSysCursorDrawMgr.h>
#include <Pack/RPKernel/RPSysLayout.h>
#include <Pack/RPKernel/RPSysLytResAccessor.h>
#include <Pack/RPKernel/RPSysSystemWinMgr.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytPhysicalExplain.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsMenuBgModel.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPhysicalPreviewScene/RPSportsPhysicalPreviewScene.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsRenderUtility.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsStaticMem.h>
#include <Pack/RPSystem/RPSysResourceManager.h>
#include <Pack/RPSystem/RPSysSceneCreator.h>

RPSportsPhysicalPreviewScene::~RPSportsPhysicalPreviewScene() {}

/**
 * @brief Creates the objects of the scene and selects the next event
 */
void RPSportsPhysicalPreviewScene::Configure() {
    RPGrpRenderer* pRenderer = RPGrpRenderer::GetCurrent();

    RPGrpModelResManager::GetCurrent()->CreateResourceList(256);
    RPGrpModelManager::GetCurrent()->CreateModelScene(0, 0, 1);

    mpScreen = new RPGrpScreen();
    mpScreen->SetCanvasMode(RPGrpScreen::CANVAS_CC);
    pRenderer->CreateView2D(1, mpScreen);

    mpExplainLyt = new RPSportsLytPhysicalExplain();
    mpExplainLyt->Create();

    mpBgModel = new RPSportsMenuBgModel(0, 0, 1);

    pRenderer->Configure();

    mEventNo = RPSportsStaticMem::instance()->StartPhysicalEvent();
}

/**
 * @brief Loads the explanation, the background model and the background layout
 */
void RPSportsPhysicalPreviewScene::LoadResource() {
    EGG::Archive* pLocal = RPSysResourceManager::LoadGameLocalArchive();

    mpExplainLyt->Load(
        pLocal, RP_GET_INSTANCE(RPSysResourceManager)->GetStaticLocalArchive());
    mpBgModel->createData(NULL);

    RPSysLytResAccessor* pAccessor = RPSysLytResAccessor::create(NULL);
    pAccessor->mountArchive(
        RPSysResourceManager::GetFileFromArchive(pLocal, "menuCommon.arc",
                                                 NULL),
        NULL);
    mpBgLayout = RPSysLayout::create(NULL, pAccessor, "menuBg_00.brlyt");
}

/**
 * @brief Shows the explanation of the event and starts the music
 * @details The first event of the test has its own music. The others have the
 * music of their sport.
 */
void RPSportsPhysicalPreviewScene::Reset() {
    mpExplainLyt->Reset();
    mpBgModel->initCamera();

    int event = GetEventIndex();
    mpExplainLyt->SetEventNo(mEventNo - 1);
    mpExplainLyt->SetEvent(event);

    mState = EState_Explain;
    mpSystemWinMgr = RP_GET_INSTANCE(RPSysSystemWinMgr);

    if (RPSportsStaticMem::instance()->GetPhysicalNo() != 1) {
        switch (event / 3) {
        case 0: {
            RP_GET_INSTANCE(RPSndAudioMgr)
                ->startStreamOnce("STRM_Measurement_Tns");
            break;
        }
        case 1: {
            RP_GET_INSTANCE(RPSndAudioMgr)
                ->startStreamOnce("STRM_Measurement_Bsb");
            break;
        }
        case 2: {
            RP_GET_INSTANCE(RPSndAudioMgr)
                ->startStreamOnce("STRM_Measurement_Bow");
            break;
        }
        case 3: {
            RP_GET_INSTANCE(RPSndAudioMgr)
                ->startStreamOnce("STRM_Measurement_Gol");
            break;
        }
        case 4: {
            RP_GET_INSTANCE(RPSndAudioMgr)
                ->startStreamOnce("STRM_Measurement_Box");
            break;
        }
        }
    } else {
        RP_GET_INSTANCE(RPSndAudioMgr)
            ->startStreamOnce("STRM_Measurement_Start");
    }
}

/**
 * @brief Gets the index of the current event in the tables of
 * RPSportsLytPhysicalExplain
 *
 * @return 3 times the sport, plus the number of the training game (0 to 2). The
 * sports are in the order of the music in Reset
 */
int RPSportsPhysicalPreviewScene::GetEventIndex() {
    RPSportsStaticMem* pStaticMem = RPSportsStaticMem::instance();
    int sport = 0;
    int game = 0;

    if (pStaticMem->mUnk4 == RPSysSceneCreator::ESportID_Bsb) {
        sport = 1;
    } else if (pStaticMem->mUnk4 == RPSysSceneCreator::ESportID_Tns) {
        sport = 0;
    } else if (pStaticMem->mUnk4 == RPSysSceneCreator::ESportID_Gol) {
        sport = 3;
    } else if (pStaticMem->mUnk4 == RPSysSceneCreator::ESportID_Box) {
        sport = 4;
    } else if (pStaticMem->mUnk4 == RPSysSceneCreator::ESportID_Bow) {
        sport = 2;
    }

    if (pStaticMem->mUnkC == 0) {
        game = 0;
    } else if (pStaticMem->mUnkC == 1) {
        game = 1;
    } else if (pStaticMem->mUnkC == 2) {
        game = 2;
    }

    int event = game + sport * 3;
    if (event < 0 || event >= 15) {
        event = 0;
    }

    return event;
}

/**
 * @brief Updates the explanation until the player presses the A button, then
 * changes to the Nunchuk check
 * @details The Nunchuk check goes on to the scene of the sport. Nothing sets
 * EState_2 to EState_ChangeScene, so the change to the sport from here is not
 * used.
 */
void RPSportsPhysicalPreviewScene::Calculate() {
    mpBgModel->calcView();
    mpBgLayout->calc();

    if (mState == EState_2) {
        mState = EState_ChangeScene;
    } else if (mState == EState_3) {
    } else if (mState == EState_4) {
    } else if (mState == EState_5) {
    } else if (mState == EState_ChangeScene) {
        s32 id = RP_GET_INSTANCE(RPSysSceneCreator)
                     ->getSceneID(static_cast<RPSysSceneCreator::ESportID>(
                         RPSportsStaticMem::instance()->mUnk4));
        RP_GET_INSTANCE(RPSysSceneCreator)->changeSceneAfterFade(id);
    } else if (mpExplainLyt->IsEnd()) {
        // The result is not used
        RP_GET_INSTANCE(RPSysSceneCreator)
            ->getSceneID(static_cast<RPSysSceneCreator::ESportID>(
                RPSportsStaticMem::instance()->mUnk4));
        RP_GET_INSTANCE(RPSysSceneCreator)
            ->changeSceneAfterFade(
                RPSysSceneCreator::ESceneID_RPSysNunchukCheckScene);
    } else {
        mpExplainLyt->Calc();
        mpExplainLyt->UpdateButton();
    }
}

/**
 * @brief Draws the background layout and the explanation
 * @details The renderer draws the background model, in view 0.
 */
void RPSportsPhysicalPreviewScene::UserDraw() {
    if (RPSportsRenderUtility::GetCurrentViewID() == 1 &&
        RPSportsRenderUtility::GetDrawPass() ==
            RPGrpRenderer::RENDERPASS_DRAW2D) {
        mpBgLayout->draw();
        mpExplainLyt->Draw();
    }
}

void RPSportsPhysicalPreviewScene::Exit() {
    mpExplainLyt->VF_0x1C();
}

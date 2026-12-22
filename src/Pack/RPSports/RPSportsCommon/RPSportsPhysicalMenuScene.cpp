#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPGraphics/RPGrpModelManager.h>
#include <Pack/RPGraphics/RPGrpModelResManager.h>
#include <Pack/RPGraphics/RPGrpRenderer.h>
#include <Pack/RPGraphics/RPGrpScreen.h>
#include <Pack/RPKernel/RPSysCursorDrawMgr.h>
#include <Pack/RPKernel/RPSysLayout.h>
#include <Pack/RPKernel/RPSysLytResAccessor.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytMenuFrame.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytPhysicalMenu.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsMenuBgModel.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPhysicalMenuScene/RPSportsPhysicalMenuScene.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsRenderUtility.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsStaticMem.h>
#include <Pack/RPSystem/RPSysResourceManager.h>
#include <Pack/RPSystem/RPSysSceneCreator.h>

extern "C" void fn_801AE1B4(RPGrpModelManager* pManager, u8 scene, int, int,
                            int, int);
extern "C" void fn_801AF58C(RPGrpRenderer* pRenderer, int id,
                            RPGrpScreen* pScreen);
extern "C" void fn_801AF454(RPGrpRenderer* pRenderer);

RPSportsPhysicalMenuScene::~RPSportsPhysicalMenuScene() {}

void RPSportsPhysicalMenuScene::Configure() {
    RPGrpRenderer* pRenderer = RPGrpRenderer::GetCurrent();

    RPGrpModelResManager::GetCurrent()->CreateResourceList(256);

    RPGrpModelManager* pModelMgr = RPGrpModelManager::GetCurrent();
    fn_801AE1B4(pModelMgr, 2, 0, 1, 0, 0);
    fn_801AE1B4(pModelMgr, 0, 0, 1, 0, 0);

    mpScreen = new RPGrpScreen();
    mpScreen->SetCanvasMode(RPGrpScreen::CANVAS_CC);
    pRenderer->CreateView3D(2, NULL, mpScreen);
    fn_801AF58C(pRenderer, 1, mpScreen);
    fn_801AF58C(pRenderer, 3, mpScreen);

    mpResAccessor = RPSysLytResAccessor::create(NULL);

    pRenderer->GetView(2)->SetDrawScene(2);
    pRenderer->GetView(2)->SetProjType(RPGrpView::EProjType_Ortho);

    mpMenuFrame = new RPSportsLytMenuFrame(0);

    mpMenuLyt = new RPSportsLytPhysicalMenu();
    mpMenuLyt->Init();

    mpBgModel = new RPSportsMenuBgModel(0, 0, 1);

    RPGrpScreen* pScreen = new RPGrpScreen();
    pScreen->SetCanvasMode(RPGrpScreen::CANVAS_CC);
    fn_801AF58C(RPGrpRenderer::GetCurrent(), 4, pScreen);
    RPGrpRenderer::GetCurrent()->GetView(4)->SetDrawScene(4);

    fn_801AF454(pRenderer);
}

void RPSportsPhysicalMenuScene::LoadResource() {
    EGG::Archive* pCommon = RPSysResourceManager::LoadGameCommonArchive();
    EGG::Archive* pLocal = RPSysResourceManager::LoadGameLocalArchive();

    mpMenuLyt->LoadResource(
        pCommon, pLocal,
        RP_GET_INSTANCE(RPSysResourceManager)->GetStaticLocalArchive());
    mpMenuLyt->SetMenuFrame(mpMenuFrame);

    mpBgModel->createData(NULL);

    RPSysLytResAccessor* pAccessor = RPSysLytResAccessor::create(NULL);
    pAccessor->mountArchive(
        RPSysResourceManager::GetFileFromArchive(pLocal, "menuCommon.arc",
                                                 NULL),
        NULL);
    mpBgLayout = RPSysLayout::create(NULL, pAccessor, "menuBg_00.brlyt");
}

void RPSportsPhysicalMenuScene::Reset() {
    RPSportsStaticMem* pStaticMem = RPSportsStaticMem::instance();
    pStaticMem->Reset();
    pStaticMem->mMode = 1;

    mpMenuLyt->Reset(mpScreen);
    mpMenuLyt->SetMenuFrame(mpMenuFrame);
    mpMenuLyt->Start();

    RP_GET_INSTANCE(RPSysCursorDrawMgr)->startDpdCheck();
    RP_GET_INSTANCE(RPSysCursorDrawMgr)->createActiveCursor();

    mpBgModel->initCamera();

    RP_GET_INSTANCE(RPSndAudioMgr)->startStreamOnce("STRM_Measurement_Start");
}

void RPSportsPhysicalMenuScene::Calculate() {
    mpBgLayout->calc();

    mpMenuLyt->UpdateState();
    mpMenuLyt->Calc();

    if (mpMenuLyt->IsEnd()) {
        RP_GET_INSTANCE(RPSysSceneCreator)
            ->changeSceneAfterFade(
                RPSysSceneCreator::ESceneID_RPSportsPhysicalPreviewScene);
    } else if (mpMenuLyt->IsBack()) {
        RP_GET_INSTANCE(RPSysSceneCreator)
            ->changeSceneAfterFade(
                RPSysSceneCreator::ESceneID_RPSportsMainScene);
    }

    mpBgModel->calcView();
}

void RPSportsPhysicalMenuScene::UserDraw() {
    if (RPSportsRenderUtility::GetCurrentViewID() == 1 &&
        RPSportsRenderUtility::GetDrawPass() ==
            RPGrpRenderer::RENDERPASS_DRAW2D) {
        mpBgLayout->draw();
        mpMenuLyt->Draw();
    }

    if (RPSportsRenderUtility::GetCurrentViewID() == 2 &&
        RPSportsRenderUtility::GetDrawPass() ==
            RPGrpRenderer::RENDERPASS_3DOPA) {
        mpMenuLyt->DrawGraph3D();
    }

    if (RPSportsRenderUtility::GetCurrentViewID() == 3 &&
        RPSportsRenderUtility::GetDrawPass() ==
            RPGrpRenderer::RENDERPASS_DRAW2D) {
        mpMenuLyt->DrawGraph();
    }

    if (RPSportsRenderUtility::GetCurrentViewID() == 4 &&
        RPSportsRenderUtility::GetDrawPass() ==
            RPGrpRenderer::RENDERPASS_DRAW2D) {
        mpMenuLyt->DrawButton();
    }
}

void RPSportsPhysicalMenuScene::Exit() {}

#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPGraphics/RPGrpModelManager.h>
#include <Pack/RPGraphics/RPGrpModelResManager.h>
#include <Pack/RPGraphics/RPGrpRenderer.h>
#include <Pack/RPGraphics/RPGrpScreen.h>
#include <Pack/RPKernel/RPSysCursorDrawMgr.h>
#include <Pack/RPKernel/RPSysLayout.h>
#include <Pack/RPKernel/RPSysLytResAccessor.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsBaseScene.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytMenuFrame.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytPhysicalMenu.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsMenuBgModel.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPhysicalMenuScene/RPSportsPhysicalMenuScene.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsRenderUtility.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsStaticMem.h>
#include <Pack/RPSystem/RPSysResourceManager.h>
#include <Pack/RPSystem/RPSysSceneCreator.h>

/**
 * @brief Views of the scene. The renderer draws them in this order
 */
enum {
    VIEW_BG_MODEL,     //!< Background model
    VIEW_LAYOUT,       //!< Background layout and menu
    VIEW_GRAPH_LINES,  //!< Triangle and lines of the graphs (3D)
    VIEW_GRAPH_POINTS, //!< Points of the age graph
    VIEW_FRONT,        //!< Layout over the graphs
};

RPSportsPhysicalMenuScene::~RPSportsPhysicalMenuScene() {}

/**
 * @brief Creates the views and the objects of the scene
 */
void RPSportsPhysicalMenuScene::Configure() {
    RPGrpRenderer* pRenderer = RPGrpRenderer::GetCurrent();

    RPGrpModelResManager::GetCurrent()->CreateResourceList(256);

    RPGrpModelManager* pModelMgr = RPGrpModelManager::GetCurrent();
    pModelMgr->CreateModelScene(2, 0, 1);
    pModelMgr->CreateModelScene(0, 0, 1);

    mpScreen = new RPGrpScreen();
    mpScreen->SetCanvasMode(RPGrpScreen::CANVAS_CC);
    pRenderer->CreateView3D(VIEW_GRAPH_LINES, NULL, mpScreen);
    pRenderer->CreateView2D(VIEW_LAYOUT, mpScreen);
    pRenderer->CreateView2D(VIEW_GRAPH_POINTS, mpScreen);

    mpResAccessor = RPSysLytResAccessor::create(NULL);

    pRenderer->GetView(VIEW_GRAPH_LINES)->SetDrawScene(2);
    pRenderer->GetView(VIEW_GRAPH_LINES)
        ->SetProjType(RPGrpView::EProjType_Ortho);

    mpMenuFrame = new RPSportsLytMenuFrame(0);

    mpMenuLyt = new RPSportsLytPhysicalMenu();
    mpMenuLyt->Init();

    mpBgModel = new RPSportsMenuBgModel(VIEW_BG_MODEL, 0, 1);

    RPGrpScreen* pScreen = new RPGrpScreen();
    pScreen->SetCanvasMode(RPGrpScreen::CANVAS_CC);
    RPGrpRenderer::GetCurrent()->CreateView2D(VIEW_FRONT, pScreen);
    RPGrpRenderer::GetCurrent()->GetView(VIEW_FRONT)->SetDrawScene(4);

    pRenderer->Configure();
}

/**
 * @brief Loads the menu, the background model and the background layout
 */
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

/**
 * @brief Clears the state of the last game or test and opens the menu
 */
void RPSportsPhysicalMenuScene::Reset() {
    RPSportsStaticMem* pStaticMem = RPSportsStaticMem::instance();
    pStaticMem->Reset();
    pStaticMem->mMode = RPSportsBaseScene::EMode_Physical;

    mpMenuLyt->Reset(mpScreen);
    mpMenuLyt->SetMenuFrame(mpMenuFrame);
    mpMenuLyt->Start();

    RP_GET_INSTANCE(RPSysCursorDrawMgr)->startDpdCheck();
    RP_GET_INSTANCE(RPSysCursorDrawMgr)->createActiveCursor();

    mpBgModel->initCamera();

    RP_GET_INSTANCE(RPSndAudioMgr)->startStreamOnce("STRM_Measurement_Start");
}

/**
 * @brief Updates the menu and changes the scene when the player leaves it
 * @details RPSportsLytPhysicalMenu changes to the first event itself. Its IsEnd
 * is never true.
 */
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

/**
 * @brief Draws the parts of the menu into their views
 */
void RPSportsPhysicalMenuScene::UserDraw() {
    if (RPSportsRenderUtility::GetCurrentViewID() == VIEW_LAYOUT &&
        RPSportsRenderUtility::GetDrawPass() ==
            RPGrpRenderer::RENDERPASS_DRAW2D) {
        mpBgLayout->draw();
        mpMenuLyt->Draw();
    }

    if (RPSportsRenderUtility::GetCurrentViewID() == VIEW_GRAPH_LINES &&
        RPSportsRenderUtility::GetDrawPass() ==
            RPGrpRenderer::RENDERPASS_3DOPA) {
        mpMenuLyt->DrawGraph3D();
    }

    if (RPSportsRenderUtility::GetCurrentViewID() == VIEW_GRAPH_POINTS &&
        RPSportsRenderUtility::GetDrawPass() ==
            RPGrpRenderer::RENDERPASS_DRAW2D) {
        mpMenuLyt->DrawGraph();
    }

    if (RPSportsRenderUtility::GetCurrentViewID() == VIEW_FRONT &&
        RPSportsRenderUtility::GetDrawPass() ==
            RPGrpRenderer::RENDERPASS_DRAW2D) {
        mpMenuLyt->DrawFront();
    }
}

void RPSportsPhysicalMenuScene::Exit() {}

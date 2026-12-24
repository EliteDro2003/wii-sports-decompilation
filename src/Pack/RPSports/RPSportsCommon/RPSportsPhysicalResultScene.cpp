#include <Pack/RPGraphics/RPGrpModelManager.h>
#include <Pack/RPGraphics/RPGrpModelResManager.h>
#include <Pack/RPGraphics/RPGrpRenderer.h>
#include <Pack/RPGraphics/RPGrpScreen.h>
#include <Pack/RPKernel/RPSysCursorDrawMgr.h>
#include <Pack/RPKernel/RPSysLayout.h>
#include <Pack/RPKernel/RPSysLytResAccessor.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytPhysicalResult.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsMenuBgModel.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPhysicalResultScene/RPSportsPhysicalResultScene.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsRenderUtility.h>
#include <Pack/RPSystem/RPSysResourceManager.h>
#include <Pack/RPSystem/RPSysSceneCreator.h>

/**
 * @brief Views of the scene. The renderer draws them in this order
 */
enum {
    VIEW_BG_MODEL,     //!< Background model
    VIEW_LAYOUT,       //!< Background layout and results
    VIEW_GRAPH_LINES,  //!< Triangle and lines of the graphs (3D)
    VIEW_GRAPH_POINTS, //!< Points of the age graph
    VIEW_FRONT,        //!< Layout over the graphs
    VIEW_EFFECT,       //!< Smoke and appear effects of the age
};

//! Duration of the fades of the scene, in frames
static const u16 FADE_FRAME = 60;

RPSportsPhysicalResultScene* RPSportsPhysicalResultScene::spInstance = NULL;

RPSportsPhysicalResultScene::~RPSportsPhysicalResultScene() {}

/**
 * @brief Creates the views and the objects of the scene
 */
void RPSportsPhysicalResultScene::Configure() {
    spInstance = this;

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

    mpResultLyt = new RPSportsLytPhysicalResult();
    mpResultLyt->Init();

    mpBgModel = new RPSportsMenuBgModel(VIEW_BG_MODEL, 0, 1);

    RPGrpScreen* pScreen = new RPGrpScreen();
    pScreen->SetCanvasMode(RPGrpScreen::CANVAS_CC);
    RPGrpRenderer::GetCurrent()->CreateView2D(VIEW_FRONT, pScreen);
    RPGrpRenderer::GetCurrent()->GetView(VIEW_FRONT)->SetDrawScene(4);

    pScreen = new RPGrpScreen();
    pScreen->SetCanvasMode(RPGrpScreen::CANVAS_CC);
    RPGrpRenderer::GetCurrent()->CreateView2D(VIEW_EFFECT, pScreen);
    RPGrpRenderer::GetCurrent()->GetView(VIEW_EFFECT)->SetDrawScene(5);

    pRenderer->Configure();
}

/**
 * @brief Loads the results, the background model and the background layout
 */
void RPSportsPhysicalResultScene::LoadResource() {
    EGG::Archive* pCommon = RPSysResourceManager::LoadGameCommonArchive();
    EGG::Archive* pLocal = RPSysResourceManager::LoadGameLocalArchive();

    mpResultLyt->LoadResource(
        pCommon, pLocal,
        RP_GET_INSTANCE(RPSysResourceManager)->GetStaticLocalArchive());
    mpBgModel->createData(NULL);

    RPSysLytResAccessor* pAccessor = RPSysLytResAccessor::create(NULL);
    pAccessor->mountArchive(
        RPSysResourceManager::GetFileFromArchive(pLocal, "menuCommon.arc",
                                                 NULL),
        NULL);
    mpBgLayout = RPSysLayout::create(NULL, pAccessor, "menuBg_00.brlyt");
}

/**
 * @brief Starts the results, the cursor and the camera of the background
 */
void RPSportsPhysicalResultScene::Reset() {
    mpResultLyt->Reset(mpScreen);
    mpResultLyt->Start();

    RP_GET_INSTANCE(RPSysCursorDrawMgr)->startDpdCheck();
    RP_GET_INSTANCE(RPSysCursorDrawMgr)->createActiveCursor();

    mpBgModel->initCamera();
    setFadeFrame(FADE_FRAME);
}

/**
 * @brief Updates the results, and changes to the main menu after them
 */
void RPSportsPhysicalResultScene::Calculate() {
    mpBgLayout->calc();

    mpResultLyt->UpdateState();
    mpResultLyt->Calc();

    if (mpResultLyt->IsEnd()) {
        RP_GET_INSTANCE(RPSysSceneCreator)
            ->changeSceneAfterFade(
                RPSysSceneCreator::ESceneID_RPSportsMainScene);
    }

    mpBgModel->calcView();
}

/**
 * @brief Draws the parts of the results into their views
 */
void RPSportsPhysicalResultScene::UserDraw() {
    if (RPSportsRenderUtility::GetCurrentViewID() == VIEW_LAYOUT &&
        RPSportsRenderUtility::GetDrawPass() ==
            RPGrpRenderer::RENDERPASS_DRAW2D) {
        mpBgLayout->draw();
        mpResultLyt->Draw();
    }

    if (RPSportsRenderUtility::GetCurrentViewID() == VIEW_GRAPH_LINES &&
        RPSportsRenderUtility::GetDrawPass() ==
            RPGrpRenderer::RENDERPASS_3DOPA) {
        mpResultLyt->DrawGraph3D();
    }

    if (RPSportsRenderUtility::GetCurrentViewID() == VIEW_GRAPH_POINTS &&
        RPSportsRenderUtility::GetDrawPass() ==
            RPGrpRenderer::RENDERPASS_DRAW2D) {
        mpResultLyt->DrawGraph();
    }

    if (RPSportsRenderUtility::GetCurrentViewID() == VIEW_FRONT &&
        RPSportsRenderUtility::GetDrawPass() ==
            RPGrpRenderer::RENDERPASS_DRAW2D) {
        mpResultLyt->DrawFront();
    }
}

void RPSportsPhysicalResultScene::Exit() {
    mpResultLyt->Exit();
}

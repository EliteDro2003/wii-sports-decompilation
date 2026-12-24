#include <Pack/RPGraphics/RPGrpModelManager.h>
#include <Pack/RPGraphics/RPGrpModelResManager.h>
#include <Pack/RPGraphics/RPGrpRenderer.h>
#include <Pack/RPGraphics/RPGrpScreen.h>
#include <Pack/RPKernel/RPSysCursorDrawMgr.h>
#include <Pack/RPKernel/RPSysLayout.h>
#include <Pack/RPKernel/RPSysLytResAccessor.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsBaseScene.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLogoModel.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytMenuFrame.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytTopMenu.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsMainScene/RPSportsMainScene.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsMenuBgModel.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsRenderUtility.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsStaticMem.h>
#include <Pack/RPSystem/RPSysResourceManager.h>
#include <Pack/RPSystem/RPSysSceneCreator.h>

#include <egg/math.h>

/**
 * @brief Renderer view of the scene
 */
enum EView {
    EView_Bg,     //!< Background model
    EView_Layout, //!< Layouts
    EView_Logo,   //!< Logo model
};

RPSportsMainScene::~RPSportsMainScene() {}

/**
 * @brief Creates the views, the models and the layouts
 */
void RPSportsMainScene::Configure() {
    RPGrpRenderer* pRenderer = RPGrpRenderer::GetCurrent();
    mpLogoModel = NULL;

    RPGrpModelResManager::GetCurrent()->CreateResourceList(256);

    RPGrpModelManager* pModelMgr = RPGrpModelManager::GetCurrent();
    pModelMgr->CreateModelScene(0, 0, 1);
    pModelMgr->CreateModelScene(1, 0, 1);

    mpScreen = new RPGrpScreen();
    mpScreen->SetCanvasMode(RPGrpScreen::CANVAS_CC);
    pRenderer->CreateView2D(EView_Layout, mpScreen);

    mpBgModel = new RPSportsMenuBgModel(EView_Bg, 0, 0);

    mpLogoModel = new RPSportsLogoModel(EView_Logo, 1);

    RPSportsLytTopMenu::CreateInstance();
    RP_GET_INSTANCE(RPSportsLytTopMenu)->Init();

    mpMenuFrame = new RPSportsLytMenuFrame(0);

    pRenderer->Configure();
}

/**
 * @brief Loads the models and the layouts
 */
void RPSportsMainScene::LoadResource() {
    mpBgModel->createData(NULL);

    EGG::Archive* pCommon = RPSysResourceManager::LoadGameCommonArchive();
    EGG::Archive* pLocal = RPSysResourceManager::LoadGameLocalArchive();

    RP_GET_INSTANCE(RPSportsLytTopMenu)->LoadResource(
        pLocal, RP_GET_INSTANCE(RPSysResourceManager)->GetStaticLocalArchive());
    mpLogoModel->createData(pCommon);
    mpMenuFrame->Load(pLocal);

    RPSysLytResAccessor* pAccessor = RPSysLytResAccessor::create(NULL);
    pAccessor->mountArchive(
        RPSysResourceManager::GetFileFromArchive(pLocal, "menuCommon.arc",
                                                 NULL),
        NULL);
    mpBgLayout = RPSysLayout::create(NULL, pAccessor, "menuBg_00.brlyt");
}

/**
 * @brief Starts the menu, and clears what was chosen in the menus before
 */
void RPSportsMainScene::Reset() {
    mpBgModel->initCamera();
    mpLogoModel->initCamera();
    RP_GET_INSTANCE(RPSportsLytTopMenu)->SetScreen(mpScreen);
    RP_GET_INSTANCE(RPSportsLytTopMenu)->Reset(mpMenuFrame);

    RP_GET_INSTANCE(RPSysCursorDrawMgr)->startDpdCheck();
    RP_GET_INSTANCE(RPSysCursorDrawMgr)->createActiveCursor();

    RPSportsStaticMem::instance()->Reset();
    RPSportsStaticMem::instance()->mMode = RPSportsBaseScene::EMode_Normal;
}

/**
 * @brief Updates the menu, and changes the scene when the player has chosen
 */
void RPSportsMainScene::Calculate() {
    mpBgModel->calcView();

    // Keep the logo on its place in the frame
    EGG::Vector2f pos = mpMenuFrame->GetLogoPos();
    mpLogoModel->setScreenPos(pos);
    mpLogoModel->calcView();

    mpBgLayout->calc();

    if (RP_GET_INSTANCE(RPSportsLytTopMenu)->IsEnd()) {
        s32 id = RP_GET_INSTANCE(RPSportsLytTopMenu)->SetNextScene();
        RP_GET_INSTANCE(RPSysSceneCreator)->changeSceneAfterFade(id);
    } else {
        RP_GET_INSTANCE(RPSportsLytTopMenu)->Calc();
    }
}

/**
 * @brief Draws the background layout and the menu
 */
void RPSportsMainScene::UserDraw() {
    if (RPSportsRenderUtility::GetCurrentViewID() == EView_Layout &&
        RPSportsRenderUtility::GetDrawPass() ==
            RPGrpRenderer::RENDERPASS_DRAW2D) {
        mpBgLayout->draw();
        RP_GET_INSTANCE(RPSportsLytTopMenu)->Draw();
    }
}

void RPSportsMainScene::Exit() {
    RP_GET_INSTANCE(RPSportsLytTopMenu)->Exit();
    RPSportsLytTopMenu::DestroyInstance();
}

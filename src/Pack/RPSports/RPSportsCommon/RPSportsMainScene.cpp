#include <Pack/RPGraphics/RPGrpModelManager.h>
#include <Pack/RPGraphics/RPGrpModelResManager.h>
#include <Pack/RPGraphics/RPGrpRenderer.h>
#include <Pack/RPGraphics/RPGrpScreen.h>
#include <Pack/RPKernel/RPSysCursorDrawMgr.h>
#include <Pack/RPKernel/RPSysLayout.h>
#include <Pack/RPKernel/RPSysLytResAccessor.h>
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

extern "C" void fn_801AE1B4(RPGrpModelManager* pManager, u8 scene, int, int,
                            int, int);
extern "C" void fn_801AF58C(RPGrpRenderer* pRenderer, int id,
                            RPGrpScreen* pScreen);
extern "C" void fn_801AF454(RPGrpRenderer* pRenderer);

RPSportsMainScene::~RPSportsMainScene() {}

void RPSportsMainScene::Configure() {
    RPGrpRenderer* pRenderer = RPGrpRenderer::GetCurrent();
    mpLogoModel = NULL;

    RPGrpModelResManager::GetCurrent()->CreateResourceList(256);

    RPGrpModelManager* pModelMgr = RPGrpModelManager::GetCurrent();
    fn_801AE1B4(pModelMgr, 0, 0, 1, 0, 0);
    fn_801AE1B4(pModelMgr, 1, 0, 1, 0, 0);

    mpScreen = new RPGrpScreen();
    mpScreen->SetCanvasMode(RPGrpScreen::CANVAS_CC);
    fn_801AF58C(pRenderer, 1, mpScreen);

    mpBgModel = new RPSportsMenuBgModel(0, 0, 0);

    mpLogoModel = new RPSportsLogoModel(2, 1);

    RPSportsLytTopMenu::CreateInstance();
    RP_GET_INSTANCE(RPSportsLytTopMenu)->Init();

    mpMenuFrame = new RPSportsLytMenuFrame(0);

    fn_801AF454(pRenderer);
}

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

void RPSportsMainScene::Reset() {
    mpBgModel->initCamera();
    mpLogoModel->initCamera();
    RP_GET_INSTANCE(RPSportsLytTopMenu)->SetScreen(mpScreen);
    RP_GET_INSTANCE(RPSportsLytTopMenu)->Reset(mpMenuFrame);

    RP_GET_INSTANCE(RPSysCursorDrawMgr)->startDpdCheck();
    RP_GET_INSTANCE(RPSysCursorDrawMgr)->createActiveCursor();

    RPSportsStaticMem::instance()->Reset();
    RPSportsStaticMem::instance()->mMode = 2;
}

void RPSportsMainScene::Calculate() {
    mpBgModel->calcView();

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

void RPSportsMainScene::UserDraw() {
    if (RPSportsRenderUtility::GetCurrentViewID() == 1 &&
        RPSportsRenderUtility::GetDrawPass() == 5) {
        mpBgLayout->draw();
        RP_GET_INSTANCE(RPSportsLytTopMenu)->Draw();
    }
}

void RPSportsMainScene::Exit() {
    RP_GET_INSTANCE(RPSportsLytTopMenu)->Exit();
    RPSportsLytTopMenu::DestroyInstance();
}

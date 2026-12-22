#include <Pack/RPGraphics/RPGrpModelManager.h>
#include <Pack/RPGraphics/RPGrpModelResManager.h>
#include <Pack/RPGraphics/RPGrpRenderer.h>
#include <Pack/RPGraphics/RPGrpScreen.h>
#include <Pack/RPKernel/RPSysCursorDrawMgr.h>
#include <Pack/RPKernel/RPSysLayout.h>
#include <Pack/RPKernel/RPSysLytResAccessor.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsMenuBgModel.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPhysicalResultScene/RPSportsPhysicalResultScene.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsRenderUtility.h>
#include <Pack/RPSystem/RPSysResourceManager.h>
#include <Pack/RPSystem/RPSysSceneCreator.h>

// NOTE: RPSportsLytPhysicalResult's unit is not decompiled yet, so only what
// this scene uses is declared here. RPUtlLytFrameCursor has a real header, but
// its base declares a pure virtual VF_0x1C (really vtable padding), so it can't
// be a member. Use the real class once that is gone.

//! Frame cursor (RPUtlLytFrameCursor)
class RPUtlLytFrameCursor {
public:
    RPUtlLytFrameCursor();

private:
    char _00[0x258];
};

//! Fitness test results layout (RPSportsLytPhysicalResult)
class RPSportsLytPhysicalResult {
public:
    virtual void Init(); // at 0x8
    virtual void LoadResource(EGG::Archive* pCommon, EGG::Archive* pLocal,
                              EGG::Archive* pStaticLocal); // at 0xC
    virtual void Reset(RPGrpScreen* pScreen);              // at 0x10
    virtual void Calc();                                   // at 0x14
    virtual void Draw();                                   // at 0x18
    virtual void Exit();                                   // at 0x1C

private:
    char _04[0xA4 - 0x4];
    RPUtlLytFrameCursor mCursor; // at 0xA4
    char _2FC[0x348 - 0x2FC];
};

extern "C" void fn_8020F7C0(RPSportsLytPhysicalResult* pLyt);
extern "C" void fn_8020F808(RPSportsLytPhysicalResult* pLyt);
extern "C" void fn_8020F81C(RPSportsLytPhysicalResult* pLyt);
extern "C" void fn_8021013C(RPSportsLytPhysicalResult* pLyt);
extern "C" bool fn_8021146C(RPSportsLytPhysicalResult* pLyt);
extern "C" void fn_80211480(RPSportsLytPhysicalResult* pLyt);

extern "C" void fn_801AE1B4(RPGrpModelManager* pManager, u8 scene, int, int,
                            int, int);
extern "C" void fn_801AF58C(RPGrpRenderer* pRenderer, int id,
                            RPGrpScreen* pScreen);
extern "C" void fn_801AF454(RPGrpRenderer* pRenderer);

RPSportsPhysicalResultScene* RPSportsPhysicalResultScene::spInstance = NULL;

RPSportsPhysicalResultScene::~RPSportsPhysicalResultScene() {}

void RPSportsPhysicalResultScene::Configure() {
    spInstance = this;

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

    mpResultLyt = new RPSportsLytPhysicalResult();
    mpResultLyt->Init();

    mpBgModel = new RPSportsMenuBgModel(0, 0, 1);

    RPGrpScreen* pScreen = new RPGrpScreen();
    pScreen->SetCanvasMode(RPGrpScreen::CANVAS_CC);
    fn_801AF58C(RPGrpRenderer::GetCurrent(), 4, pScreen);
    RPGrpRenderer::GetCurrent()->GetView(4)->SetDrawScene(4);

    pScreen = new RPGrpScreen();
    pScreen->SetCanvasMode(RPGrpScreen::CANVAS_CC);
    fn_801AF58C(RPGrpRenderer::GetCurrent(), 5, pScreen);
    RPGrpRenderer::GetCurrent()->GetView(5)->SetDrawScene(5);

    fn_801AF454(pRenderer);
}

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

void RPSportsPhysicalResultScene::Reset() {
    mpResultLyt->Reset(mpScreen);
    fn_80211480(mpResultLyt);

    RP_GET_INSTANCE(RPSysCursorDrawMgr)->startDpdCheck();
    RP_GET_INSTANCE(RPSysCursorDrawMgr)->createActiveCursor();

    mpBgModel->initCamera();
    setFadeFrame(60);
}

void RPSportsPhysicalResultScene::Calculate() {
    mpBgLayout->calc();

    fn_8021013C(mpResultLyt);
    mpResultLyt->Calc();

    if (fn_8021146C(mpResultLyt)) {
        RP_GET_INSTANCE(RPSysSceneCreator)
            ->changeSceneAfterFade(
                RPSysSceneCreator::ESceneID_RPSportsMainScene);
    }

    mpBgModel->calcView();
}

void RPSportsPhysicalResultScene::UserDraw() {
    if (RPSportsRenderUtility::GetCurrentViewID() == 1 &&
        RPSportsRenderUtility::GetDrawPass() ==
            RPGrpRenderer::RENDERPASS_DRAW2D) {
        mpBgLayout->draw();
        mpResultLyt->Draw();
    }

    if (RPSportsRenderUtility::GetCurrentViewID() == 2 &&
        RPSportsRenderUtility::GetDrawPass() ==
            RPGrpRenderer::RENDERPASS_3DOPA) {
        fn_8020F808(mpResultLyt);
    }

    if (RPSportsRenderUtility::GetCurrentViewID() == 3 &&
        RPSportsRenderUtility::GetDrawPass() ==
            RPGrpRenderer::RENDERPASS_DRAW2D) {
        fn_8020F7C0(mpResultLyt);
    }

    if (RPSportsRenderUtility::GetCurrentViewID() == 4 &&
        RPSportsRenderUtility::GetDrawPass() ==
            RPGrpRenderer::RENDERPASS_DRAW2D) {
        fn_8020F81C(mpResultLyt);
    }
}

void RPSportsPhysicalResultScene::Exit() {
    mpResultLyt->Exit();
}

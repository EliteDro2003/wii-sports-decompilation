#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPGraphics/RPGrpModelManager.h>
#include <Pack/RPGraphics/RPGrpModelResManager.h>
#include <Pack/RPGraphics/RPGrpRenderer.h>
#include <Pack/RPGraphics/RPGrpScreen.h>
#include <Pack/RPKernel/RPSysCursorDrawMgr.h>
#include <Pack/RPKernel/RPSysLayout.h>
#include <Pack/RPKernel/RPSysLytResAccessor.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsMenuBgModel.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPhysicalMenuScene/RPSportsPhysicalMenuScene.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsRenderUtility.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsStaticMem.h>
#include <Pack/RPSystem/RPSysResourceManager.h>
#include <Pack/RPSystem/RPSysSceneCreator.h>

// NOTE: The units of RPSportsLytPhysicalMenu and RPSportsLytMenuFrame are not
// decompiled yet, so only what this scene uses is declared here. RPUtlLytFrameCursor has a real header, but
// its base declares a pure virtual VF_0x1C (really vtable padding), so it can't
// be a member. Use the real class once that is gone.

//! Frame cursor (RPUtlLytFrameCursor)
class RPUtlLytFrameCursor {
public:
    RPUtlLytFrameCursor();

private:
    char _00[0x258];
};

//! Menu frame layout (RPSportsLytMenuFrame)
class RPSportsLytMenuFrame;

//! Fitness test menu layout (RPSportsLytPhysicalMenu)
class RPSportsLytPhysicalMenu {
public:
    virtual void Init(); // at 0x8
    virtual void LoadResource(EGG::Archive* pCommon, EGG::Archive* pLocal,
                              EGG::Archive* pStaticLocal); // at 0xC
    virtual void Reset(RPGrpScreen* pScreen);              // at 0x10
    virtual void Calc();                                   // at 0x14
    virtual void Draw();                                   // at 0x18
    virtual void Exit();                                   // at 0x1C

private:
    char _04[0x9C - 0x4];

public:
    //! Menu frame layout
    RPSportsLytMenuFrame* mpMenuFrame; // at 0x9C

private:
    char _A0[0xA8 - 0xA0];
    RPUtlLytFrameCursor mCursor; // at 0xA8
    char _300[0x340 - 0x300];
};

extern "C" void fn_80204254(RPSportsLytPhysicalMenu* pLyt);
extern "C" void fn_80204268(RPSportsLytPhysicalMenu* pLyt);
extern "C" void fn_8020427C(RPSportsLytPhysicalMenu* pLyt);
extern "C" void fn_8020489C(RPSportsLytPhysicalMenu* pLyt);
extern "C" bool fn_80205504(RPSportsLytPhysicalMenu* pLyt);
extern "C" bool fn_80205518(RPSportsLytPhysicalMenu* pLyt);
extern "C" void fn_8020552C(RPSportsLytPhysicalMenu* pLyt);

extern "C" RPSportsLytMenuFrame* fn_801D8654(void* pMem, int);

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

    void* pFrame = operator new(0x288);
    if (pFrame != NULL) {
        pFrame = fn_801D8654(pFrame, 0);
    }
    mpMenuFrame = static_cast<RPSportsLytMenuFrame*>(pFrame);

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
    mpMenuLyt->mpMenuFrame = mpMenuFrame;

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
    mpMenuLyt->mpMenuFrame = mpMenuFrame;
    fn_8020552C(mpMenuLyt);

    RP_GET_INSTANCE(RPSysCursorDrawMgr)->startDpdCheck();
    RP_GET_INSTANCE(RPSysCursorDrawMgr)->createActiveCursor();

    mpBgModel->initCamera();

    RP_GET_INSTANCE(RPSndAudioMgr)->startStreamOnce("STRM_Measurement_Start");
}

void RPSportsPhysicalMenuScene::Calculate() {
    mpBgLayout->calc();

    fn_8020489C(mpMenuLyt);
    mpMenuLyt->Calc();

    if (fn_80205504(mpMenuLyt)) {
        RP_GET_INSTANCE(RPSysSceneCreator)
            ->changeSceneAfterFade(
                RPSysSceneCreator::ESceneID_RPSportsPhysicalPreviewScene);
    } else if (fn_80205518(mpMenuLyt)) {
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
        fn_80204268(mpMenuLyt);
    }

    if (RPSportsRenderUtility::GetCurrentViewID() == 3 &&
        RPSportsRenderUtility::GetDrawPass() ==
            RPGrpRenderer::RENDERPASS_DRAW2D) {
        fn_80204254(mpMenuLyt);
    }

    if (RPSportsRenderUtility::GetCurrentViewID() == 4 &&
        RPSportsRenderUtility::GetDrawPass() ==
            RPGrpRenderer::RENDERPASS_DRAW2D) {
        fn_8020427C(mpMenuLyt);
    }
}

void RPSportsPhysicalMenuScene::Exit() {}

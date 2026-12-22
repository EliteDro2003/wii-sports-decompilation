#include <Pack/RPGraphics/RPGrpModelManager.h>
#include <Pack/RPGraphics/RPGrpModelResManager.h>
#include <Pack/RPGraphics/RPGrpRenderer.h>
#include <Pack/RPGraphics/RPGrpScreen.h>
#include <Pack/RPKernel/RPSysCursorDrawMgr.h>
#include <Pack/RPKernel/RPSysLayout.h>
#include <Pack/RPKernel/RPSysLytResAccessor.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsMainScene/RPSportsMainScene.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsMenuBgModel.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsRenderUtility.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsStaticMem.h>
#include <Pack/RPSystem/RPSysResourceManager.h>
#include <Pack/RPSystem/RPSysSceneCreator.h>

#include <egg/math.h>

// NOTE: The classes below live in units that are not decompiled yet
// (RPSportsLytTopMenu, RPSportsLogoModel, RPSportsLytMenuFrame). Only what
// this scene uses is declared here.

//! Top menu layout (RPSportsLytTopMenu)
class RPSportsLytTopMenu {
public:
    virtual ~RPSportsLytTopMenu();                         // at 0x8
    virtual void Init();                                   // at 0xC
    virtual void LoadResource(EGG::Archive* pLocal,
                              EGG::Archive* pStaticLocal); // at 0x10
    virtual void Reset(RPSportsLytMenuFrame* pFrame);      // at 0x14
    virtual void Calc();                                   // at 0x18
    virtual void Draw();                                   // at 0x1C
    virtual void Exit();                                   // at 0x20
};

//! Menu frame layout (RPSportsLytMenuFrame)
class RPSportsLytMenuFrame {
public:
    virtual void LoadResource(EGG::Archive* pArchive); // at 0x8
};

extern "C" RPSportsLytTopMenu* lbl_804BF748;
extern "C" void fn_801FABB0();
extern "C" void fn_801FAB6C();
extern "C" bool fn_801F96FC(RPSportsLytTopMenu* pTopMenu);
extern "C" s32 fn_801F96BC(RPSportsLytTopMenu* pTopMenu);
extern "C" void fn_801F96B4(RPSportsLytTopMenu* pTopMenu, RPGrpScreen* pScreen);

extern "C" RPSportsLogoModel* fn_801EAA34(void* pMem, int, int);
extern "C" void fn_801EA7CC(RPSportsLogoModel* pLogo, const EGG::Vector2f& rPos);
extern "C" void fn_801EA7EC(RPSportsLogoModel* pLogo);
extern "C" void fn_801EA890(RPSportsLogoModel* pLogo);
extern "C" void fn_801EA90C(RPSportsLogoModel* pLogo, EGG::Archive* pArchive);

extern "C" RPSportsLytMenuFrame* fn_801D8654(void* pMem, int);
extern "C" EGG::Vector2f fn_801D7960(RPSportsLytMenuFrame* pFrame);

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

    void* pLogo = operator new(0x28);
    if (pLogo != NULL) {
        pLogo = fn_801EAA34(pLogo, 2, 1);
    }
    mpLogoModel = static_cast<RPSportsLogoModel*>(pLogo);

    fn_801FABB0();
    lbl_804BF748->Init();

    void* pFrame = operator new(0x288);
    if (pFrame != NULL) {
        pFrame = fn_801D8654(pFrame, 0);
    }
    mpMenuFrame = static_cast<RPSportsLytMenuFrame*>(pFrame);

    fn_801AF454(pRenderer);
}

void RPSportsMainScene::LoadResource() {
    mpBgModel->createData(NULL);

    EGG::Archive* pCommon = RPSysResourceManager::LoadGameCommonArchive();
    EGG::Archive* pLocal = RPSysResourceManager::LoadGameLocalArchive();

    lbl_804BF748->LoadResource(
        pLocal, RP_GET_INSTANCE(RPSysResourceManager)->GetStaticLocalArchive());
    fn_801EA90C(mpLogoModel, pCommon);
    mpMenuFrame->LoadResource(pLocal);

    RPSysLytResAccessor* pAccessor = RPSysLytResAccessor::create(NULL);
    pAccessor->mountArchive(
        RPSysResourceManager::GetFileFromArchive(pLocal, "menuCommon.arc",
                                                 NULL),
        NULL);
    mpBgLayout = RPSysLayout::create(NULL, pAccessor, "menuBg_00.brlyt");
}

void RPSportsMainScene::Reset() {
    mpBgModel->initCamera();
    fn_801EA890(mpLogoModel);
    fn_801F96B4(lbl_804BF748, mpScreen);
    lbl_804BF748->Reset(mpMenuFrame);

    RP_GET_INSTANCE(RPSysCursorDrawMgr)->startDpdCheck();
    RP_GET_INSTANCE(RPSysCursorDrawMgr)->createActiveCursor();

    RPSportsStaticMem::instance()->Reset();
    RPSportsStaticMem::instance()->mMode = 2;
}

void RPSportsMainScene::Calculate() {
    mpBgModel->calcView();

    EGG::Vector2f pos = fn_801D7960(mpMenuFrame);
    fn_801EA7CC(mpLogoModel, pos);
    fn_801EA7EC(mpLogoModel);

    mpBgLayout->calc();

    if (fn_801F96FC(lbl_804BF748)) {
        s32 id = fn_801F96BC(lbl_804BF748);
        RP_GET_INSTANCE(RPSysSceneCreator)->changeSceneAfterFade(id);
    } else {
        lbl_804BF748->Calc();
    }
}

void RPSportsMainScene::UserDraw() {
    if (RPSportsRenderUtility::GetCurrentViewID() == 1 &&
        RPSportsRenderUtility::GetDrawPass() == 5) {
        mpBgLayout->draw();
        lbl_804BF748->Draw();
    }
}

void RPSportsMainScene::Exit() {
    lbl_804BF748->Exit();
    fn_801FAB6C();
}

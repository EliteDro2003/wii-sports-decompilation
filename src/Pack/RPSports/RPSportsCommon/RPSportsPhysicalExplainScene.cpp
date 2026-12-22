#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPGraphics/RPGrpModelManager.h>
#include <Pack/RPGraphics/RPGrpModelResManager.h>
#include <Pack/RPGraphics/RPGrpRenderer.h>
#include <Pack/RPGraphics/RPGrpScreen.h>
#include <Pack/RPKernel/RPSysCursorDrawMgr.h>
#include <Pack/RPKernel/RPSysLayout.h>
#include <Pack/RPKernel/RPSysLytResAccessor.h>
#include <Pack/RPKernel/RPSysSystemWinMgr.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsMenuBgModel.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPhysicalPreviewScene/RPSportsPhysicalPreviewScene.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsRenderUtility.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsStaticMem.h>
#include <Pack/RPSystem/RPSysResourceManager.h>
#include <Pack/RPSystem/RPSysSceneCreator.h>

// NOTE: The layout below is being decompiled in its own unit
// (RPSportsLytPhysicalExplain). Only what this scene uses is declared here.

//! Fitness test explanation layout (RPSportsLytPhysicalExplain)
class RPSportsLytPhysicalExplain {
public:
    virtual void Create();                                      // at 0x8
    virtual void Load(EGG::Archive* pLocal,
                      EGG::Archive* pStaticLocal);              // at 0xC
    virtual void Reset();                                       // at 0x10
    virtual void Calc();                                        // at 0x14
    virtual void Draw();                                        // at 0x18
    virtual void VF_0x1C();                                     // at 0x1C

private:
    char _04[0x78 - 0x4];
};

extern "C" void fn_80205D10(RPSportsLytPhysicalExplain* pLyt);
extern "C" bool fn_80205E84(RPSportsLytPhysicalExplain* pLyt);
extern "C" void fn_80205E98(RPSportsLytPhysicalExplain* pLyt, int event);
extern "C" void fn_80206030(RPSportsLytPhysicalExplain* pLyt, int no);

extern "C" void fn_801AE1B4(RPGrpModelManager* pManager, u8 scene, int, int,
                            int, int);
extern "C" void fn_801AF58C(RPGrpRenderer* pRenderer, int id,
                            RPGrpScreen* pScreen);
extern "C" void fn_801AF454(RPGrpRenderer* pRenderer);

RPSportsPhysicalPreviewScene::~RPSportsPhysicalPreviewScene() {}

void RPSportsPhysicalPreviewScene::Configure() {
    RPGrpRenderer* pRenderer = RPGrpRenderer::GetCurrent();

    RPGrpModelResManager::GetCurrent()->CreateResourceList(256);
    fn_801AE1B4(RPGrpModelManager::GetCurrent(), 0, 0, 1, 0, 0);

    mpScreen = new RPGrpScreen();
    mpScreen->SetCanvasMode(RPGrpScreen::CANVAS_CC);
    fn_801AF58C(pRenderer, 1, mpScreen);

    mpExplainLyt = new RPSportsLytPhysicalExplain();
    mpExplainLyt->Create();

    mpBgModel = new RPSportsMenuBgModel(0, 0, 1);

    fn_801AF454(pRenderer);

    mEventNo = RPSportsStaticMem::instance()->StartPhysicalEvent();
}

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

void RPSportsPhysicalPreviewScene::Reset() {
    mpExplainLyt->Reset();
    mpBgModel->initCamera();

    int event = GetEventIndex();
    fn_80206030(mpExplainLyt, mEventNo - 1);
    fn_80205E98(mpExplainLyt, event);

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

int RPSportsPhysicalPreviewScene::GetEventIndex() {
    RPSportsStaticMem* pStaticMem = RPSportsStaticMem::instance();
    int sport = 0;
    int level = 0;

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
        level = 0;
    } else if (pStaticMem->mUnkC == 1) {
        level = 1;
    } else if (pStaticMem->mUnkC == 2) {
        level = 2;
    }

    int event = level + sport * 3;
    if (event < 0 || event >= 15) {
        event = 0;
    }

    return event;
}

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
    } else if (fn_80205E84(mpExplainLyt)) {
        // The result is not used
        RP_GET_INSTANCE(RPSysSceneCreator)
            ->getSceneID(static_cast<RPSysSceneCreator::ESportID>(
                RPSportsStaticMem::instance()->mUnk4));
        RP_GET_INSTANCE(RPSysSceneCreator)
            ->changeSceneAfterFade(
                RPSysSceneCreator::ESceneID_RPSysNunchukCheckScene);
    } else {
        mpExplainLyt->Calc();
        fn_80205D10(mpExplainLyt);
    }
}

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

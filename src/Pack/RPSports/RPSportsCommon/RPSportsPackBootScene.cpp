#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPGraphics/RPGrpRenderer.h>
#include <Pack/RPGraphics/RPGrpScreen.h>
#include <Pack/RPKernel/RPSysControllerMgr.h>
#include <Pack/RPKernel/RPSysEffectMgr.h>
#include <Pack/RPKernel/RPSysHomeMenuMgr.h>
#include <Pack/RPKernel/RPSysKokeshiManager.h>
#include <Pack/RPKernel/RPSysLayout.h>
#include <Pack/RPKernel/RPSysLytAnmObj.h>
#include <Pack/RPKernel/RPSysLytResAccessor.h>
#include <Pack/RPKernel/RPSysSystemWinMgr.h>
#include <Pack/RPKernel/RPSysTextWriter.h>
#include <Pack/RPSystem/RPSysBootScene.h>
#include <Pack/RPSystem/RPSysPauseMgr.h>
#include <Pack/RPSystem/RPSysProjectLocal.h>
#include <Pack/RPSystem/RPSysResourceManager.h>
#include <Pack/RPSystem/RPSysSaveDataMgr.h>
#include <Pack/RPSystem/RPSysSceneCreator.h>
#include <Pack/RPSystem/RPSysSystem.h>

#include <egg/core.h>

#include <revolution/OS.h>

// Unnamed functions and objects from other units
extern "C" void fn_801832C8(RPSysSystem* pSystem);
extern "C" void fn_8019A268(void* pTutorialWinMgr);
extern "C" void fn_801A3AD8(RPSysSystemWinMgr* pWinMgr);
extern "C" void fn_8018D418(RPSysPauseMgr* pPauseMgr);
extern "C" void fn_801B0004(int r, int g, int b);
extern "C" void fn_801AF58C(RPGrpRenderer* pRenderer, int id,
                            RPGrpScreen* pScreen);
extern "C" void fn_801AF454(RPGrpRenderer* pRenderer);

extern "C" void* lbl_804BF560;
extern "C" u8 lbl_80355280[];

//! Whether the boot scene still has to load the static resources
bool lbl_804BDC60 = true;

RPSysBootScene::~RPSysBootScene() {}

void RPSysBootScene::Configure() {
    RPGrpRenderer* pRenderer = RPGrpRenderer::GetCurrent();

    RPGrpScreen* pScreen = new RPGrpScreen();
    pScreen->SetCanvasMode(RPGrpScreen::CANVAS_CC);
    fn_801AF58C(pRenderer, 1, pScreen);
    fn_801AF454(pRenderer);

    mState = 0;
    mTimer = 0;
    mpProjectLocal = RP_GET_INSTANCE(RPSysProjectLocal);
    mpLayout = NULL;
    mpAnmObj = NULL;

    u32 size = EGG::Decomp::getExpandSize(lbl_80355280);
    u8* pArcBin = new (32) u8[size];
    EGG::Decomp::decode(lbl_80355280, pArcBin);
    DCFlushRange(pArcBin, size);

    EGG::Archive* pArchive = EGG::Archive::mount(pArcBin, NULL, 4);
    void* pLytArc = pArchive->getFile("strap.arc", NULL);

    RPSysLytResAccessor* pAccessor = RPSysLytResAccessor::create(NULL);
    pAccessor->mountArchive(pLytArc, NULL);

    const char* pLytName = "strap_00_U.brlyt";
    const char* pAnmName = "strap_00_U.brlan";

    switch (mpProjectLocal->getRegion()) {
    case RPSysProjectLocal::ERegion_NTSC_J: {
        pLytName = "strap_00_J.brlyt";
        pAnmName = "strap_00_J.brlan";
        break;
    }

    case RPSysProjectLocal::ERegion_NTSC_U: {
        switch (mpProjectLocal->getLanguage()) {
        case RPSysProjectLocal::EArea_France: {
            pLytName = "strap_00_F.brlyt";
            pAnmName = "strap_00_F.brlan";
            break;
        }

        case RPSysProjectLocal::EArea_Spain: {
            pLytName = "strap_00_S_US.brlyt";
            pAnmName = "strap_00_S_US.brlan";
            break;
        }

        default: {
            pLytName = "strap_00_U.brlyt";
            pAnmName = "strap_00_U.brlan";
            break;
        }
        }
        break;
    }

    case RPSysProjectLocal::ERegion_PAL: {
        switch (mpProjectLocal->getLanguage()) {
        case RPSysProjectLocal::EArea_France: {
            pLytName = "strap_00_F.brlyt";
            pAnmName = "strap_00_F.brlan";
            break;
        }

        case RPSysProjectLocal::EArea_Germany: {
            pLytName = "strap_00_G.brlyt";
            pAnmName = "strap_00_G.brlan";
            break;
        }

        case RPSysProjectLocal::EArea_Italy: {
            pLytName = "strap_00_I.brlyt";
            pAnmName = "strap_00_I.brlan";
            break;
        }

        case RPSysProjectLocal::EArea_Spain: {
            pLytName = "strap_00_S.brlyt";
            pAnmName = "strap_00_S.brlan";
            break;
        }

        case RPSysProjectLocal::EArea_Netherlands: {
            pLytName = "strap_00_D.brlyt";
            pAnmName = "strap_00_D.brlan";
            break;
        }

        default: {
            pLytName = "strap_00_E.brlyt";
            pAnmName = "strap_00_E.brlan";
            break;
        }
        }
        break;
    }
    }

    mpLayout = RPSysLayout::create(NULL, pAccessor, pLytName);
    mpAnmObj = mpLayout->createAnmObj(NULL, pAccessor, pAnmName);
    mpLayout->bindAnmObj(mpAnmObj);
    mpAnmObj->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);
    mpAnmObj->stop();

    if (lbl_804BDC60) {
        setTaskAsync();
    }
}

void RPSysBootScene::LoadResource() {
    if (mpProjectLocal->getPack() == RPSysSceneCreator::EPackID_HealthPack) {
        RP_GET_INSTANCE(RPSndAudioMgr)
            ->attachArchive("rp_Health_sound.brsar", true, NULL);
    }
}

void RPSysBootScene::Reset() {
    fn_801B0004(255, 255, 255);
    setFadeFrame(30);

    if (mpProjectLocal->getPack() == RPSysSceneCreator::EPackID_HealthPack) {
        setFadeColor(nw4r::ut::Color(0x000000FF));
        RP_GET_INSTANCE(RPSysHomeMenuMgr)->disable(true);
    } else {
        setFadeColor(nw4r::ut::Color(0xFFFFFFFF));
    }

    mState = 0;
    mTimer = 0;

    if (mpLayout != NULL) {
        mpLayout->reset();
    }
}

void RPSysBootScene::calcWait() {
    bool finished = lbl_804BDC60 ? isTaskAsyncFinish() : true;

    if (mTimer < 1200) {
        mTimer++;
    }

    if (!finished) {
        return;
    }

    bool next = false;
    for (int i = 0; i < 4; i++) {
        if (EGG::CoreControllerMgr::instance()
                ->getNthController(i)
                ->downTrigger(0x1F1F)) {
            next = true;
            break;
        }
    }

    if (mTimer >= 1200) {
        next = true;
    }

    if (!next) {
        return;
    }

    s32 id = RP_GET_INSTANCE(RPSysSystem)->getBootScene();
    if (RP_GET_INSTANCE(RPSysSceneCreator)->changeSceneAfterFade(id)) {
        mState = 3;
        mTimer = 0;
    }
}

void RPSysBootScene::Calculate() {
    if (mpLayout != NULL) {
        mpLayout->calc();
    }

    switch (mState) {
    case 0: {
        if (isSceneDisplay()) {
            mState = 1;
            mTimer = 0;
            setFadeColor(nw4r::ut::Color(0xFFFFFFFF));
            RPSysLytAnmObj* pAnmObj = mpAnmObj;
            pAnmObj->setFrame(pAnmObj->getStartFrame());
            pAnmObj->setFlags(0);
            pAnmObj->setEnabled(1);
        }
        break;
    }

    case 1: {
        if (++mTimer >= 60) {
            mState = 2;
            mTimer = 0;
        }
        break;
    }

    case 2: {
        calcWait();
        break;
    }

    case 3: {
        lbl_804BDC60 = false;
        break;
    }
    }
}

void RPSysBootScene::UserDraw() {
    if (RPGrpRenderer::GetCurrentViewID() == 1 &&
        RPGrpRenderer::GetDrawPass() == 5) {
    switch (RP_GET_INSTANCE(RPSysProjectLocal)->getPack()) {
    case RPSysSceneCreator::EPackID_SportsPack:
    case RPSysSceneCreator::EPackID_PartyPack: {
        if (mpLayout != NULL) {
            mpLayout->draw();
        }
        break;
    }

    default: {
        RP_GET_INSTANCE(RPSysTextWriter)->Begin();
        RP_GET_INSTANCE(RPSysTextWriter)->SetDrawFlag(0);
        RP_GET_INSTANCE(RPSysTextWriter)->SetScale(1.5f, 1.5f);
        RP_GET_INSTANCE(RPSysTextWriter)
            ->SetTextColor(nw4r::ut::Color(0x000000FF));
        RP_GET_INSTANCE(RPSysTextWriter)
            ->PrintfZeroCenter(-0.4f, 0.0f,
                               "\x83\x58\x83\x67\x83\x89\x83\x62\x83\x76"
                               "\x8C\x78\x8D\x90\x89\xE6\x96\xCA");
        RP_GET_INSTANCE(RPSysTextWriter)->End();
        break;
    }
    }
    }
}

void RPSysBootScene::Exit() {
    fn_801B0004(0, 0, 0);

    if (mpProjectLocal->getPack() != RPSysSceneCreator::EPackID_HealthPack) {
        RP_GET_INSTANCE(RPSysCoreControllerMgr)->setSearchType(RPSysCoreControllerMgr::cSearchType_Address);
    }
}

void RPSysBootScene::taskAsync() {
    RPSysResourceManager* pResourceMgr = RP_GET_INSTANCE(RPSysResourceManager);

    pResourceMgr->LoadStaticArchives();
    fn_801832C8(RP_GET_INSTANCE(RPSysSystem));
    fn_8019A268(lbl_804BF560);
    fn_801A3AD8(RP_GET_INSTANCE(RPSysSystemWinMgr));
    RP_GET_INSTANCE(RPSysKokeshiManager)->LoadStaticResource();
    RP_GET_INSTANCE(RPSysEffectMgr)->LoadResource();
    fn_8018D418(RP_GET_INSTANCE(RPSysPauseMgr));
    RP_GET_INSTANCE(RPSysHomeMenuMgr)->initHomeButtonInfo();
    RP_GET_INSTANCE(RPSysSaveDataMgr)->initBanner();
    pResourceMgr->LoadCacheArchives();
}

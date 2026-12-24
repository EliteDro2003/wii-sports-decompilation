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
#include <Pack/RPKernel/RPSysMessageWinMgr.h>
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

//! Compressed archive that holds strap.arc (RPSportsStrapArchive.cpp)
extern "C" u8 lbl_80355280[];

/**
 * @brief States of the scene (RPSysBootScene::mState)
 */
enum {
    STATE_FADE_IN, //!< Waiting until the fade in has finished
    STATE_SHOW,    //!< Showing the warning, buttons do nothing
    STATE_WAIT,    //!< Waiting for a button and for the resources
    STATE_END,     //!< The change to the next scene has started
};

//! Shortest time that the warning is shown (frames)
static const int SHOW_FRAME = 60;
//! Time in STATE_WAIT until the scene changes without a button (frames)
static const int WAIT_FRAME = 1200;

//! Every button of the Wii Remote except HOME
static const u32 NEXT_BUTTONS =
    EGG::cCORE_BUTTON_A | EGG::cCORE_BUTTON_B | EGG::cCORE_BUTTON_1 |
    EGG::cCORE_BUTTON_2 | EGG::cCORE_BUTTON_PLUS | EGG::cCORE_BUTTON_MINUS |
    EGG::cCORE_BUTTON_UP | EGG::cCORE_BUTTON_DOWN | EGG::cCORE_BUTTON_LEFT |
    EGG::cCORE_BUTTON_RIGHT;

//! Whether the scene still has to load the resources that stay in memory. False
//! once the scene has ended for the first time
bool gIsBootLoadNeeded = true;

RPSysBootScene::~RPSysBootScene() {}

/**
 * @brief Creates the view and the warning layout for the region and language of
 * the console
 * @details The layout is a part of the program, so the scene can show it before
 * anything is loaded from the disc.
 */
void RPSysBootScene::Configure() {
    RPGrpRenderer* pRenderer = RPGrpRenderer::GetCurrent();

    RPGrpScreen* pScreen = new RPGrpScreen();
    pScreen->SetCanvasMode(RPGrpScreen::CANVAS_CC);
    pRenderer->CreateView2D(1, pScreen);
    pRenderer->Configure();

    mState = STATE_FADE_IN;
    mTimer = 0;
    mpProjectLocal = RP_GET_INSTANCE(RPSysProjectLocal);
    mpLayout = NULL;
    mpAnmObj = NULL;

    // Decompress the archive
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

    // Choose the version of the layout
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

    // The animation starts when the fade in has finished
    mpLayout = RPSysLayout::create(NULL, pAccessor, pLytName);
    mpAnmObj = mpLayout->createAnmObj(NULL, pAccessor, pAnmName);
    mpLayout->bindAnmObj(mpAnmObj);
    mpAnmObj->setPlayMode(RPSysFrameCtrl::cPlayMode_OneTime);
    mpAnmObj->stop();

    if (gIsBootLoadNeeded) {
        setTaskAsync();
    }
}

/**
 * @brief Opens the sound archive of the Health Pack
 * @details The other packs load nothing here.
 */
void RPSysBootScene::LoadResource() {
    if (mpProjectLocal->getPack() == RPSysSceneCreator::EPackID_HealthPack) {
        RP_GET_INSTANCE(RPSndAudioMgr)
            ->attachArchive("rp_Health_sound.brsar", true, NULL);
    }
}

/**
 * @brief Prepares the colors of the fade in and starts the state machine
 */
void RPSysBootScene::Reset() {
    RPGrpRenderer::SetClearColor(255, 255, 255);
    setFadeFrame(30);

    if (mpProjectLocal->getPack() == RPSysSceneCreator::EPackID_HealthPack) {
        setFadeColor(nw4r::ut::Color(0x000000FF));
        RP_GET_INSTANCE(RPSysHomeMenuMgr)->disable(true);
    } else {
        setFadeColor(nw4r::ut::Color(0xFFFFFFFF));
    }

    mState = STATE_FADE_IN;
    mTimer = 0;

    if (mpLayout != NULL) {
        mpLayout->reset();
    }
}

/**
 * @brief Changes to the title scene after a button of any controller, or after
 * WAIT_FRAME
 * @details The resources must be loaded first. A button that is pressed before
 * that does nothing, but the timer runs on.
 */
void RPSysBootScene::calcWait() {
    bool finished = gIsBootLoadNeeded ? isTaskAsyncFinish() : true;

    if (mTimer < WAIT_FRAME) {
        mTimer++;
    }

    if (!finished) {
        return;
    }

    bool next = false;
    for (int i = 0; i < 4; i++) {
        if (EGG::CoreControllerMgr::instance()
                ->getNthController(i)
                ->downTrigger(NEXT_BUTTONS)) {
            next = true;
            break;
        }
    }

    if (mTimer >= WAIT_FRAME) {
        next = true;
    }

    if (!next) {
        return;
    }

    s32 id = RP_GET_INSTANCE(RPSysSystem)->getBootScene();
    if (RP_GET_INSTANCE(RPSysSceneCreator)->changeSceneAfterFade(id)) {
        mState = STATE_END;
        mTimer = 0;
    }
}

/**
 * @brief Updates the layout and runs the state machine
 */
void RPSysBootScene::Calculate() {
    if (mpLayout != NULL) {
        mpLayout->calc();
    }

    switch (mState) {
    case STATE_FADE_IN: {
        if (isSceneDisplay()) {
            mState = STATE_SHOW;
            mTimer = 0;
            // For the fade out
            setFadeColor(nw4r::ut::Color(0xFFFFFFFF));

            // Play the animation from its start
            RPSysLytAnmObj* pAnmObj = mpAnmObj;
            pAnmObj->setFrame(pAnmObj->getStartFrame());
            pAnmObj->setFlags(0);
            pAnmObj->setEnabled(1);
        }
        break;
    }

    case STATE_SHOW: {
        if (++mTimer >= SHOW_FRAME) {
            mState = STATE_WAIT;
            mTimer = 0;
        }
        break;
    }

    case STATE_WAIT: {
        calcWait();
        break;
    }

    case STATE_END: {
        gIsBootLoadNeeded = false;
        break;
    }
    }
}

/**
 * @brief Draws the warning layout
 * @details The packs without a layout get a text on a white screen.
 */
void RPSysBootScene::UserDraw() {
    if (RPGrpRenderer::GetCurrentViewID() == 1 &&
        RPGrpRenderer::GetDrawPass() == RPGrpRenderer::RENDERPASS_DRAW2D) {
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
            // "Strap warning screen" in Japanese (Shift JIS)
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

/**
 * @brief Sets the clear color to black for the next scenes
 * @details From here on, a Wii Remote that connects again gets its old player
 * number back (not in the Health Pack).
 */
void RPSysBootScene::Exit() {
    RPGrpRenderer::SetClearColor(0, 0, 0);

    if (mpProjectLocal->getPack() != RPSysSceneCreator::EPackID_HealthPack) {
        RP_GET_INSTANCE(RPSysCoreControllerMgr)
            ->setSearchType(RPSysCoreControllerMgr::cSearchType_Address);
    }
}

/**
 * @brief Loads the resources that stay in memory, while the warning is shown
 * @details Runs on the DVD thread. calcWait waits until it has finished.
 */
void RPSysBootScene::taskAsync() {
    RPSysResourceManager* pResourceMgr = RP_GET_INSTANCE(RPSysResourceManager);

    pResourceMgr->LoadStaticArchives();
    RP_GET_INSTANCE(RPSysSystem)->createTimeStamp();
    RP_GET_INSTANCE(RPSysMessageWinMgr)->createMessageWindow();
    RP_GET_INSTANCE(RPSysSystemWinMgr)->createSystemWindow();
    RP_GET_INSTANCE(RPSysKokeshiManager)->LoadStaticResource();
    RP_GET_INSTANCE(RPSysEffectMgr)->LoadResource();
    RP_GET_INSTANCE(RPSysPauseMgr)->createLayout();
    RP_GET_INSTANCE(RPSysHomeMenuMgr)->initHomeButtonInfo();
    RP_GET_INSTANCE(RPSysSaveDataMgr)->initBanner();
    pResourceMgr->LoadCacheArchives();
}

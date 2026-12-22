#include <Pack/RPAudio.h>
#include <Pack/RPGraphics.h>
#include <Pack/RPKernel.h>
#include <Pack/RPSystem.h>
#include <Pack/RPUtility/RPUtlRandom.h>

#if defined(PACK_SPORTS)
#include <Pack/RPSports/RPSportsCommon/RPSportsStaticMem.h>
#endif

#include <egg/audio.h>
#include <egg/core.h>
#include <egg/gfxe.h>
#include <egg/util/eggException.h>

#include <revolution/DVD.h>
#include <revolution/OS.h>
#include <revolution/SC.h>
#include <revolution/VI.h>

// Unnamed functions from other units
extern "C" void fn_8019A658(EGG::Heap* pHeap); // Creates RPSysMessageWinMgr
extern "C" void fn_801B004C(u16 fbWidth, u16 efbHeight);
extern "C" void fn_801B0004(int r, int g, int b);
extern "C" void fn_801AFCE8(RPGrpRenderer* pRenderer);
extern "C" void fn_801AF6C0(RPGrpRenderer* pRenderer);

RPSysSystem* RPSysSystem::spInstance = NULL;
GXRenderModeObj* RPSysSystem::spRenderModeObj = NULL;
u32 RPSysSystem::sRenderModeFormat = RPSysRenderMode::EFormat_Ntsc;
u32 RPSysSystem::sRenderModeWaitStart = 0;

RPSysConfigData RPSysSystem::sConfigData(0);

/**
 * @brief Initializes the RP engine and its core components
 */
void RPSysSystem::initialize() {
    //! Buttons to press for the exception handler to display
    static const u16 PAD_INFO[] = {
        EGG::cCORE_BUTTON_HOME, EGG::cCORE_BUTTON_A,     EGG::cCORE_BUTTON_B,
        EGG::cCORE_BUTTON_1,    EGG::cCORE_BUTTON_2,     EGG::cCORE_BUTTON_MINUS,
        EGG::cCORE_BUTTON_PLUS, 0};

    EGG::BaseSystem::configure(&sConfigData);
    DVDInit();

    // This is based on EGG::ConfigurationData::initMemory
    void* pMem1Lo = OSGetMEM1ArenaLo();
    void* pMem1Hi = OSGetMEM1ArenaHi();
    void* pMem2Lo = OSGetMEM2ArenaLo();
    void* pMem2Hi = OSGetMEM2ArenaHi();

    void* pMem1Arena = OSInitAlloc(pMem1Lo, pMem1Hi, 2);
    void* pMem2Arena = OSInitAlloc(pMem2Lo, pMem2Hi, 2);

    pMem1Lo = ROUND_UP_PTR(pMem1Arena, 32);
    pMem2Lo = ROUND_UP_PTR(pMem2Arena, 32);

    pMem1Arena = ROUND_DOWN_PTR(pMem1Hi, 32);
    pMem2Arena = ROUND_DOWN_PTR(pMem2Hi, 32);

    OSBootInfo* pBootInfo =
        static_cast<OSBootInfo*>(OSPhysicalToCached(OS_PHYS_BOOT_INFO));

    sConfigData.mCodeStart = pBootInfo;
    sConfigData.mCodeEnd = pMem1Lo;

    sConfigData.mMem1Start = pMem1Lo;
    sConfigData.mMem1End = pMem1Arena;

    sConfigData.mMem2Start = pMem2Lo;
    sConfigData.mMem2End = pMem2Arena;

    sConfigData.mMemorySize = pBootInfo->physMemSize;

    OSSetMEM1ArenaLo(pMem1Arena);
    OSSetMEM1ArenaHi(pMem1Arena);

    OSSetMEM2ArenaLo(pMem2Arena);
    OSSetMEM2ArenaHi(pMem2Arena);

    EGG::Heap::initialize();

    u32 heapSizeMem1 = nw4r::ut::GetOffsetFromPtr(sConfigData.mMem1Start,
                                                  sConfigData.mMem1End);
    u32 heapSizeMem2 = nw4r::ut::GetOffsetFromPtr(sConfigData.mMem2Start,
                                                  sConfigData.mMem2End);

    u32 heapSizeDebug = 0;

    pMem1Lo = sConfigData.mMem1Start;
    pMem2Lo = sConfigData.mMem2Start;

    void* pMemDebugStart = static_cast<u8*>(pMem2Lo) + heapSizeMem2;

    sConfigData.mRootHeapMem1 = EGG::ExpHeap::create(pMem1Lo, heapSizeMem1);
    sConfigData.mRootHeapMem2 = EGG::ExpHeap::create(pMem2Lo, heapSizeMem2);
    if (heapSizeDebug > 0) {
        sConfigData.mRootHeapDebug =
            EGG::ExpHeap::create(pMemDebugStart, heapSizeDebug);
    } else {
        sConfigData.mRootHeapDebug = NULL;
    }

    sConfigData.mSystemHeap =
        EGG::ExpHeap::create(SYSTEM_HEAP_SIZE, sConfigData.mRootHeapMem1);
    sConfigData.mSystemHeap->becomeCurrentHeap();

    EGG::GraphicsFifo::create(FIFO_SIZE, NULL);

    setupTVMode();
    setupRenderMode();

    sConfigData.mpVideo = new EGG::Video(spRenderModeObj);
    sConfigData.mpXfbMgr = new EGG::XfbManager();

    for (int i = 0; i < XFB_NUM; i++) {
        sConfigData.mpXfbMgr->attach(new EGG::Xfb(sConfigData.mRootHeapMem2));
    }

    sConfigData.mpDisplay = new EGG::AsyncDisplay(1);

    EGG::Thread::initialize();
    sConfigData.mParentThread = new EGG::Thread(OSGetCurrentThread(), 4);

    sConfigData.mpPerfView = new EGG::ProcessMeter(true);

    EGG::DvdFile::initialize();

    EGG::Exception::create(64, 32, 4, NULL);
    EGG::Exception::setPadInfo(PAD_INFO);

    sConfigData.mRootHeapMem2->becomeCurrentHeap();
}

/**
 * @brief Creates this class's singleton instance
 */
void RPSysSystem::create() {
    //! Requires different code for rev 0. Doesn't match there.
    spInstance = new (sConfigData.mSystemHeap) RPSysSystem();
}

/**
 * @brief Prepares the engine for the first frame
 */
void RPSysSystem::setup() {
    mpResourceHeap =
        EGG::FrmHeap::create(RESOURCE_HEAP_SIZE, sConfigData.mRootHeapMem2);

    mpAssertHeap =
        EGG::ExpHeap::create(ASSERT_HEAP_SIZE, sConfigData.mRootHeapMem2);
    mpAssertHeap->disableAllocation();

    mpReserveHeap =
        EGG::ExpHeap::create(RESERVE_HEAP_SIZE, sConfigData.mRootHeapMem1);

    createFromSystemHeap();
    createEffectWork();

    RPSysSaveDataMgr::CreateInstance(sConfigData.mRootHeapMem2);
    RPSysHomeMenuMgr::CreateInstance(sConfigData.mRootHeapMem2);
    RPSysNwc24Manager::initialize();

#if defined(PACK_SPORTS)
    RPSportsStaticMem::CreateInstance();
#endif

    VISetTrapFilter(TRUE);
    VISetTrapFilter(FALSE);

    sConfigData.mpPerfView->setVisible(false);

    RPUtlRandom::initialize();
    fn_801B0004(255, 255, 255);

    EGG::SceneManager::setHeapOptionFlg(1);
    RP_GET_INSTANCE(RPSysFontManager)->LoadRomFont();

    u8 soundMode = SCGetSoundMode();
    RP_GET_INSTANCE(RPSndAudioMgr)->setOutputMode(soundMode);

    RPSysCoreController::applySetting();

    waitRenderModeChange();

    RP_GET_INSTANCE(RPSysSceneCreator)
        ->changeSceneAfterFade(RPSysSceneCreator::ESceneID_RPSysBootScene);

    setCallBack();
}

/**
 * @brief Enters the engine's main loop
 */
void RPSysSystem::mainLoop() {
    while (true) {
        sConfigData.mpDisplay->beginFrame();
        sConfigData.mpPerfView->measureBeginFrame();
        RP_GET_INSTANCE(RPSysDvdStatus)->update();

        fn_801AFCE8(
            RP_GET_INSTANCE(RPSysSceneMgr)->getCurrentSceneRP()->getRenderer());

        sConfigData.mpDisplay->beginRender();
        sConfigData.mpPerfView->measureBeginRender();
        {
            RP_GET_INSTANCE(RPSysSceneMgr)->draw();
            sConfigData.mpPerfView->draw();
        }
        sConfigData.mpPerfView->measureEndRender();

        EGG_GET_INSTANCE(EGG::CoreControllerMgr)->beginFrame();
        RP_GET_INSTANCE(RPSysSceneMgr)->calc();
        EGG_GET_INSTANCE(EGG::CoreControllerMgr)->endFrame();

        RP_GET_INSTANCE(RPSndAudioMgr)->calc();

        RP_GET_INSTANCE(RPSysDvdStatus)->draw();
        RP_GET_INSTANCE(RPSysHomeMenuMgr)->drawBanIcon();

        fn_801AF6C0(
            RP_GET_INSTANCE(RPSysSceneMgr)->getCurrentSceneRP()->getRenderer());

        sConfigData.mpDisplay->endRender();
        sConfigData.mpDisplay->endFrame();
        sConfigData.mpPerfView->measureEndFrame();
    }
}

/**
 * @brief Updates the system state during resource loading
 *
 * @param hide Disable "Now Loading" text
 */
void RPSysSystem::loadFrameWork(bool hide) {
    EGG_GET_INSTANCE(EGG::CoreControllerMgr)->endFrame();

    RP_GET_INSTANCE(RPSysDvdStatus)->draw();
    RP_GET_INSTANCE(RPSysHomeMenuMgr)->drawBanIcon();

    sConfigData.mpDisplay->endRender();
    sConfigData.mpDisplay->endFrame();
    sConfigData.mpDisplay->beginFrame();
    RP_GET_INSTANCE(RPSysDvdStatus)->update();
    sConfigData.mpDisplay->beginRender();

    if (hide) {
        RP_GET_INSTANCE(RPSysSceneMgr)->drawMgrFader();
    } else {
        RPGrpRenderer::Begin();

        RP_GET_INSTANCE(RPSysTextWriter)->Begin();
        {
            RP_GET_INSTANCE(RPSysTextWriter)->SetDrawFlag(0);
            RP_GET_INSTANCE(RPSysTextWriter)->SetScale(1.5f, 1.5f);
            RP_GET_INSTANCE(RPSysTextWriter)
                ->SetTextColor(nw4r::ut::Color(nw4r::ut::Color::WHITE));
            RP_GET_INSTANCE(RPSysTextWriter)
                ->Printf(10.0f, 410.0f, "Now Loading");
        }
        RP_GET_INSTANCE(RPSysTextWriter)->End();

        RPGrpRenderer::End();
        RP_GET_INSTANCE(RPSysSceneMgr)->drawSceneFader();
    }

    EGG_GET_INSTANCE(EGG::CoreControllerMgr)->beginFrame();

    mLoadCount += mFrameRate;

    if (RP_GET_INSTANCE(RPSysSceneMgr)->isShutDownReserved()) {
        systemShutDown();
    }
}

/**
 * @brief Auto-detects the screen's aspect ratio
 */
void RPSysSystem::setupTVMode() {
    VIInit();

    for (int i = 0; i < 60; i++) {
        if (SCCheckStatus() == SC_STATUS_OK) {
            break;
        }

        VIWaitForRetrace();
    }

    if (SCGetAspectRatio() == SC_ASPECT_WIDE) {
        EGG::Screen::SetTVMode(EGG::Screen::TV_MODE_WIDE);
    } else {
        EGG::Screen::SetTVMode(EGG::Screen::TV_MODE_STD);
    }
}

/**
 * @brief Auto-detects the render mode and progressive setting
 */
void RPSysSystem::setupRenderMode() {
    if (VIGetDTVStatus() == 1 && SCGetProgressiveMode() == 1) {
        sRenderModeFormat = RPSysRenderMode::EFormat_NtscProg;
    } else {
        sRenderModeFormat = RPSysRenderMode::EFormat_Ntsc;
    }

    spRenderModeObj = RPSysRenderMode::getRenderMode(
        static_cast<RPSysRenderMode::EFormat>(sRenderModeFormat));

    RPSysRenderMode::adjust(
        &spRenderModeObj->viXOrigin, &spRenderModeObj->viWidth,
        static_cast<RPSysRenderMode::EFormat>(sRenderModeFormat),
        EGG::Screen::GetTVMode() == EGG::Screen::TV_MODE_WIDE);

    if (sRenderModeFormat == RPSysRenderMode::EFormat_NtscProg ||
        sRenderModeFormat == RPSysRenderMode::EFormat_PalProg) {

        if (static_cast<u32>(VIGetScanMode()) == VI_SCANMODE_PROG) {
            sRenderModeWaitStart = 0;
        } else {
            sRenderModeWaitStart = OS_TICKS_TO_MSEC(OSGetTime());
        }
    } else if (sRenderModeFormat == RPSysRenderMode::EFormat_Pal60) {
        if (static_cast<u32>(VIGetTvFormat()) == VI_TVFORMAT_EURGB60) {
            sRenderModeWaitStart = 0;
        } else {
            sRenderModeWaitStart = OS_TICKS_TO_MSEC(OSGetTime());
        }
    } else {
        sRenderModeWaitStart = 0;
    }
}

/**
 * @brief Gets the number of ticks per frame
 */
u8 RPSysSystem::getFrameRate() const {
    return mFrameRate;
}

/**
 * @brief Gets the modify ratio of the display
 */
f32 RPSysSystem::getModifyRatio() const {
    return sConfigData.mpDisplay->getTimeScale();
}

/**
 * @brief Gets the width of the framebuffer, in pixels
 */
u16 RPSysSystem::getFBWidth() const {
    return spRenderModeObj->fbWidth;
}

/**
 * @brief Gets the height of the framebuffer, in pixels
 */
u16 RPSysSystem::getFBHeight() const {
    return spRenderModeObj->efbHeight;
}

/**
 * @brief Sets the background clear color of the EFB
 *
 * @param color Clear color
 */
void RPSysSystem::setDisplayClearColor(nw4r::ut::Color color) {
    sConfigData.mpDisplay->setClearColor(color);
}

/**
 * @brief Gets the ID of the boot scene
 */
RPSysSceneCreator::ESceneID RPSysSystem::getBootScene() {
#if defined(PACK_SPORTS)
    return RPSysSceneCreator::ESceneID_RPSportsPackTitleScene;
#elif defined(PACK_PARTY)
    return RPSysSceneCreator::ESceneID_RPPartyPackTitleScene;
#endif
}

/**
 * @brief Destroys the specified heap
 *
 * @param pHeap Heap to destroy
 */
void RPSysSystem::destroyHeap(EGG::Heap* pHeap) {
    pHeap->destroy();
}

/**
 * @brief Gets the current clock time represented as a 32-bit calendar time
 */
RPTime32 RPSysSystem::getCalendarTime32() {
    OSCalendarTime cal;
    OSTicksToCalendarTime(OSGetTime(), &cal);

    return cal.min | ((cal.hour << 6 | cal.mday << 11) |
                      (cal.year << 20 | cal.month << 16));
}

/**
 * @brief Gets the current clock time represented as a 16-bit calendar time
 */
RPTime16 RPSysSystem::getCalendarTime16() {
    OSCalendarTime cal;
    OSTicksToCalendarTime(OSGetTime(), &cal);

    return cal.mday | ((cal.year - 2000) << 9 | cal.month << 5);
}

/**
 * @brief Splits 32-bit calendar time into parts
 * @note If no input time is specified, this function operates on the
 * current clock time.
 *
 * @param pTime32 Input time
 * @param[out] rYear Year
 * @param[out] rMon Month (one-indexed)
 * @param[out] rMDay Day of the month
 * @param[out] rHour Hour
 * @param[out] rMin Minute
 */
void RPSysSystem::getCalendarTime(const RPTime32* pTime32, u32& rYear,
                                  u32& rMon, u32& rMDay, u32& rHour,
                                  u32& rMin) {
    if (pTime32 != NULL) {
        rYear = *pTime32 >> 20;
        rMon = (*pTime32 >> 16 & 0xF) + 1;
        rMDay = *pTime32 >> 11 & 0x1F;
        rHour = *pTime32 >> 6 & 0x1F;
        rMin = *pTime32 & 0x3F;
    } else {
        OSCalendarTime cal;
        OSTicksToCalendarTime(OSGetTime(), &cal);

        rYear = cal.year;
        rMon = cal.month + 1;
        rMDay = cal.mday;
        rHour = cal.hour;
        rMin = cal.min;
    }
}

/**
 * @brief Splits 16-bit calendar time into parts
 * @note If no input time is specified, this function operates on the
 * current clock time.
 *
 * @param pTime16 Input time
 * @param[out] rYear Year
 * @param[out] rMon Month (one-indexed)
 * @param[out] rMDay Day of the month
 */
void RPSysSystem::getCalendarTime(const RPTime16* pTime16, u32& rYear,
                                  u32& rMon, u32& rMDay) {
    if (pTime16 != NULL) {
        rYear = (*pTime16 >> 9 & 0x7F) + 2000;
        rMon = (*pTime16 >> 5 & 0xF) + 1;
        rMDay = *pTime16 & 0x1F;
    } else {
        OSCalendarTime cal;
        OSTicksToCalendarTime(OSGetTime(), &cal);

        rYear = cal.year;
        rMon = cal.month + 1;
        rMDay = cal.mday;
    }
}

/**
 * @brief Initializes the load count to zero frames
 */
void RPSysSystem::startLoadCount() {
    mLoadCount = 0;
}

/**
 * @brief Tests whether the current load count is over five seconds (300f)
 */
bool RPSysSystem::isLoadCountEnd() const {
    return mLoadCount > 300;
}

/**
 * @brief Loads the Pack Project build timestamp from the disc
 */
void RPSysSystem::createTimeStamp() {
    EGG::DvdRipper::loadToMainRAM("timeStamp.txt",
                                  reinterpret_cast<u8*>(mpTimeStampString),
                                  NULL, EGG::DvdRipper::ALLOC_DIR_HEAD);
}

/**
 * @brief Shuts down the engine and exits the application
 * @details Depending on the instructions from the scene manager, this will
 * either exit to the system menu or shutdown the console.
 */
void RPSysSystem::systemShutDown() {
    RPSysCoreController::stopMotorAll();
    VISetBlack(TRUE);

    for (int i = 0; i < 300; i++) {
        bool finish = false;

        VIFlush();
        VIWaitForRetrace();

        if (i < 10) {
            if (RP_GET_INSTANCE(RPSysSaveDataMgr)->isNandAccessFinish() &&
                RP_GET_INSTANCE(RPSndAudioMgr)->isShutDownFinish()) {
                finish = true;
            }
        } else {
            if (!mpNandThread->isTaskExist()) {
                finish = true;
            }
        }

        if (finish) {
            break;
        }
    }

    if (RP_GET_INSTANCE(RPSysSceneMgr)->isShutDownReserved()) {
        RPSysCoreController::shutdownSystem(false);
        OSShutdownSystem();
    } else {
        RPSysCoreController::shutdownSystem(true);
        OSReturnToMenu();
    }
}

/**
 * @brief Turns on/off screen dimming
 * @note If "Screen Saver Mode" is disabled, dimming is always OFF.
 *
 * @param dim Whether to dim the screen
 */
void RPSysSystem::setDimming(BOOL dim) {
    VIEnableDimming(dim);
}

/**
 * @brief Gets the thread for asynchronous NAND operations
 */
EGG::TaskThread* RPSysSystem::getNandThread() {
    return mpNandThread;
}

/**
 * @brief Gets the thread for asynchronous disc operations
 */
EGG::TaskThread* RPSysSystem::getDvdThread() {
    return mpDvdThread;
}

/**
 * @brief Gets the thread for asynchronous WiiConnect24 operations
 */
EGG::TaskThread* RPSysSystem::getNWC24Thread() {
    return mpWc24Thread;
}

/**
 * @brief Gets the task-end thread message for asynchronous NAND operations
 */
OSMessage RPSysSystem::getNandEndMessage() const {
    return (OSMessage)&mNandEndMessage;
}

/**
 * @brief Gets the task-end thread message for asynchronous disc operations
 */
OSMessage RPSysSystem::getDvdEndMessage() const {
    return (OSMessage)&mDvdEndMessage;
}

/**
 * @brief Gets the Pack Project build information
 */
const char* RPSysSystem::getTimeStampString() {
    return mpTimeStampString;
}

/**
 * @brief Destructor
 */
RPSysSystem::~RPSysSystem() {}

/**
 * @brief Constructor
 */
RPSysSystem::RPSysSystem() : mEffectWorkSize(0) {
    mpResourceHeap = NULL;
    mpReserveHeap = NULL;
    mpAssertHeap = NULL;
    HEAP_0x14 = NULL;

    mpCurrentHeap = NULL;
    OSInitMutex(&mCurrentHeapMutex);

    mpNandThread = NULL;
    mpDvdThread = NULL;
    mpWc24Thread = NULL;

    mNandEndMessage = FOURCC('n', 'a', 'n', 'd');
    mDvdEndMessage = FOURCC('d', 'i', 's', 'k');  // "disk"
    mWc24EndMessage = FOURCC('w', 'c', '2', '4'); // "wc24"

    mFrameRate = 1;
    sConfigData.mpDisplay->setFrameRate(mFrameRate);

    mLoadCount = 0;
    mpTimeStampString = NULL;
    mFrameTime = mFrameRate / 60.0f;
}

/**
 * @brief Creates the engine's core components using the system heap
 */
void RPSysSystem::createFromSystemHeap() {
    EGG::Heap* pHeap = sConfigData.mSystemHeap;

    OSLockMutex(&mCurrentHeapMutex);
    mpCurrentHeap = EGG::Heap::getCurrentHeap();
    pHeap->becomeCurrentHeap();

    RPSysGameConfig::CreateInstance(sConfigData.mSystemHeap);
    RPSysHostIOSocketManager::CreateInstance();
    RPSysCoreController::initialize();

    sConfigData.mpSceneMgr =
        RPSysSceneMgr::CreateInstance(sConfigData.mSystemHeap);
    RPSysSceneCreator* pSceneCreator =
        RPSysSceneCreator::CreateInstance(sConfigData.mSystemHeap);
    RP_GET_INSTANCE(RPSysSceneMgr)->setCreator(pSceneCreator);

    RPSysProjectLocal::CreateInstance(sConfigData.mSystemHeap);
    setupLocalSettings();

    RPSysDvdStatus::CreateInstance(sConfigData.mSystemHeap);
    fn_801B004C(spRenderModeObj->fbWidth, spRenderModeObj->efbHeight);

    RPSysResourceManager::CreateInstance();
    RPSysFontManager::CreateInstance();
    RPSysTextWriter::CreateInstance();
    RPSysTagProcessor::CreateInstance();
    RPSysWideTextWriter::Initialize();
    RPSysLayout::initialize();

    RPSysPauseMgr::CreateInstance(sConfigData.mSystemHeap);
    RPSysPlayerMgr::CreateInstance(sConfigData.mSystemHeap);
    RPSysGameOption::CreateInstance(sConfigData.mSystemHeap);
    RPSysEffectMgr::CreateInstance(sConfigData.mSystemHeap);
    RPSysKokeshiManager::CreateInstance();
    fn_8019A658(sConfigData.mSystemHeap);
    RPSysSystemWinMgr::CreateInstance(sConfigData.mSystemHeap);

    sConfigData.mpAudioMgr =
        RPSndAudioMgr::CreateInstance(sConfigData.mSystemHeap);
    RPSndSpeakerMgr::CreateInstance(sConfigData.mSystemHeap);
    RPSysCursorDrawMgr::CreateInstance(sConfigData.mSystemHeap);

    mpNandThread = EGG::TaskThread::create(TASK_NUM, NAND_THREAD_PRIO,
                                           TASK_THREAD_STACK_SIZE, NULL);
    mpDvdThread = EGG::TaskThread::create(TASK_NUM, DVD_THREAD_PRIO,
                                          TASK_THREAD_STACK_SIZE, NULL);
    mpWc24Thread = EGG::TaskThread::create(TASK_NUM, WC24_THREAD_PRIO,
                                           TASK_THREAD_STACK_SIZE, NULL);

    OSMessageQueue* pEndQueue =
        EGG::TaskThread::createTaskEndMessageQueue(TASK_NUM, NULL);
    mpNandThread->setEndMessageQueue(pEndQueue);
    mpDvdThread->setEndMessageQueue(pEndQueue);
    mpWc24Thread->setEndMessageQueue(pEndQueue);

    mpTimeStampString =
        static_cast<char*>(EGG::Heap::alloc(TIME_STAMP_SIZE, 32, NULL));

    mpCurrentHeap->becomeCurrentHeap();
    mpCurrentHeap = NULL;
    OSUnlockMutex(&mCurrentHeapMutex);
}

/**
 * @brief Creates a work buffer for the effect manager
 */
void RPSysSystem::createEffectWork() {
    EGG::Heap* pHeap = sConfigData.mRootHeapMem1;

    OSLockMutex(&mCurrentHeapMutex);
    mpCurrentHeap = EGG::Heap::getCurrentHeap();
    pHeap->becomeCurrentHeap();

    EGG::ExpAudioMgr::ExpAudioMgrArg audioArg;
    audioArg.pHeap = sConfigData.mRootHeapMem1;
    audioArg.soundHeapSize = SOUND_HEAP_SIZE;
    RP_GET_INSTANCE(RPSndAudioMgr)->initialize(&audioArg);

    RPSysEffectMgr::EffectArg effectArg;
    effectArg.pHeap = NULL;
    effectArg.maxEffect = 100;
    effectArg.maxEmitter = 250;
    effectArg.maxParticleManager = 250;
    effectArg.maxParticle = 1500;
    effectArg.pHeap = sConfigData.mRootHeapMem1;
    mEffectWorkSize =
        RP_GET_INSTANCE(RPSysEffectMgr)->createMemoryManager(&effectArg);

    RP_GET_INSTANCE(RPSysEffectMgr)
        ->setCreator(new (effectArg.pHeap) RPSysEffectCreator(
                         RPSysEffectMgr::cCreatorType_Cursor),
                     RPSysEffectMgr::cCreatorType_Cursor);
    RP_GET_INSTANCE(RPSysEffectMgr)
        ->setCreator(new (effectArg.pHeap) RPSysEffectCreator(
                         RPSysEffectMgr::cCreatorType_Shared),
                     RPSysEffectMgr::cCreatorType_Shared);

    mpCurrentHeap->becomeCurrentHeap();
    mpCurrentHeap = NULL;
    OSUnlockMutex(&mCurrentHeapMutex);
}

/**
 * @brief Auto-detects project locale settings
 */
void RPSysSystem::setupLocalSettings() {
    u8 sysLanguage = SCGetLanguage();

    if (sysLanguage == SC_LANG_EN) {
        RP_GET_INSTANCE(RPSysProjectLocal)
            ->setLocale(RPSysProjectLocal::EArea_USA);
        RP_GET_INSTANCE(RPSysProjectLocal)
            ->setLanguage(RPSysProjectLocal::EArea_USA);
    } else if (sysLanguage == SC_LANG_FR) {
        RP_GET_INSTANCE(RPSysProjectLocal)
            ->setLocale(RPSysProjectLocal::EArea_USA);
        RP_GET_INSTANCE(RPSysProjectLocal)
            ->setLanguage(RPSysProjectLocal::EArea_France);
    } else if (sysLanguage == SC_LANG_SP) {
        RP_GET_INSTANCE(RPSysProjectLocal)
            ->setLocale(RPSysProjectLocal::EArea_USA);
        RP_GET_INSTANCE(RPSysProjectLocal)
            ->setLanguage(RPSysProjectLocal::EArea_Spain);
    }
    //! Requires ifdef for non Americas versions
    else {
        RP_GET_INSTANCE(RPSysProjectLocal)
            ->setLocale(RPSysProjectLocal::EArea_USA);
        RP_GET_INSTANCE(RPSysProjectLocal)
            ->setLanguage(RPSysProjectLocal::EArea_USA);
    }
}

/**
 * @brief Blocks the main thread until it is safe to change the render mode
 * @details Waits for either 100 frames or 1.6 seconds to pass.
 */
void RPSysSystem::waitRenderModeChange() {
    if (sRenderModeWaitStart != 0) {
        VISetBlack(TRUE);

        u32 end = sRenderModeWaitStart + 1600;

        for (int i = 0; i < 100; i++) {
            u32 now = OS_TICKS_TO_MSEC(OSGetTime());

            if (now > end) {
                break;
            }

            VIFlush();
            VIWaitForRetrace();
        }
    }
}

/**
 * @brief Installs reset and shutdown callbacks to the OS
 */
void RPSysSystem::setCallBack() {
    OSSetResetCallback(softResetCallBack);
    OSSetPowerCallback(shutdownSystemCallBack);
}

/**
 * @brief Controls whether the game restarts or returns to the Wii Menu upon a
 * soft reset.
 */
void RPSysSystem::softResetCallBack() {
    if (RP_GET_INSTANCE(RPSysDvdStatus)->isErrorOccured()) {
        RP_GET_INSTANCE(RPSysSceneMgr)->returnToMenu(FALSE);

    } else {
        VIEnableDimming(FALSE);

        if (RP_GET_INSTANCE(RPSysSceneMgr)->isNormalState() &&
            !RP_GET_INSTANCE(RPSysHomeMenuMgr)->softReset()) {

            RP_GET_INSTANCE(RPSysSceneMgr)->softReset(FALSE);
        }
    }
}

/**
 * @brief OS shutdown callback
 */
void RPSysSystem::shutdownSystemCallBack() {
    RP_GET_INSTANCE(RPSysSceneMgr)->shutdownSystem(FALSE);
}

DECOMP_FORCEACTIVE(RPSysSystem_cpp,
                  "gameConfig.ini");

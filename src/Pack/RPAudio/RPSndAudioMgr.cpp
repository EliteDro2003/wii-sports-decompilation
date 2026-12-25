#include <Pack/RPAudio.h>
#include <Pack/RPKernel.h>
#include <Pack/RPSystem.h>

#include <egg/audio.h>
#include <egg/core.h>

#include <nw4r/snd.h>

#include <revolution/CNT.h>
#include <revolution/DVD.h>
#include <revolution/OS.h>
#include <revolution/SC.h>

#include <cstring>

/**
 * @brief MemDeallocCallback user argument
 */
static void* MemDeallocCallbackArg = NULL;

RP_SINGLETON_IMPL_EX(RPSndAudioMgr);

/**
 * @brief 3D sound manager of each camera, for the 3D actors of the sound
 * objects
 */
template <>
nw4r::snd::Sound3DManager*
    EGG::AudioSoundActorBaseWithCamera<4>::smCommon3DManager[4];

/**
 * @brief Constructor
 *
 * @param pHeap Parent heap
 */
RPSndAudioMgr::RPSndAudioMgr(EGG::Heap* pHeap) : mpParentHeap(pHeap) {
    mSoundHeapLevel = 1;
    unk948 = 0;
    mArchivePath[0] = '\0';
    mState = EState_Exited;
    mShutDownStatusRP = SHUTDOWN_STATUS_NONE;
    mResetTimer = 0;
    mPlayerNum = RP_MAX_CONTROLLERS;
    mFlags = 0;
    mIsPauseSe = false;
    mFanfareLength = 0;
    mFanfareStart = 0;
    mIsDvdError = false;
    mStreamPlayTick = 0;
    mpSetFxCallback = NULL;
    mMenuPauseFrame = 20;
    mMenuPauseFadeInTimer = 0;
    mIsDisableBgm = false;
}

/**
 * @brief Destructor
 */
RPSndAudioMgr::~RPSndAudioMgr() {}

/**
 * @brief Callback for sound heap deallocation. It does nothing.
 *
 * @param pBuffer Memory block buffer
 * @param size Buffer size
 * @param pCallbackArg Callback user argument
 */
static void MemDeallocCallback(void* /* pBuffer */, u32 /* size */,
                               void* /* pCallbackArg */) {}

/**
 * @brief Set to 0 by startPauseSe and not read. Its use is unknown.
 */
static u32 DAT_804bf648 = 0;

/**
 * @brief Starts the sound system, creates the sound heap and loads the static
 * archive
 *
 * @param pArg Audio system configuration (an ExpAudioMgrArg)
 */
void RPSndAudioMgr::initialize(Arg* pArg) {
    ExpAudioMgrArg* pArgExp = static_cast<ExpAudioMgrArg*>(pArg);

    pArgExp->maxVolumeDistance = 10000.0f;

    RPSysSceneCreator::EPackID pack =
        RP_GET_INSTANCE(RPSysProjectLocal)->getPack();

    // TODO(kiwi) How are these calculated?
    if (pack == RPSysSceneCreator::EPackID_SportsPack) {
        pArgExp->heapSize[nw4r::snd::AUX_A] = 0x31400;
        pArgExp->heapSize[nw4r::snd::AUX_B] = 0x400;
        pArgExp->heapSize[nw4r::snd::AUX_C] = 0x400;
    } else if (pack == RPSysSceneCreator::EPackID_PartyPack) {
        pArgExp->heapSize[nw4r::snd::AUX_A] = 0x25000;
        pArgExp->heapSize[nw4r::snd::AUX_B] = 0x9A80;
        pArgExp->heapSize[nw4r::snd::AUX_C] = 0x4080;
    } else {
        pArgExp->heapSize[nw4r::snd::AUX_A] = 0x2D000;
        pArgExp->heapSize[nw4r::snd::AUX_B] = 0x2D000;
        pArgExp->heapSize[nw4r::snd::AUX_C] = 0x2D000;
    }

    // With a size of 0 the base class does not create the sound heap. It is
    // created below, so that the first saved state includes the static archive.
    u32 soundHeapSize = pArgExp->soundHeapSize;
    pArgExp->soundHeapSize = 0;

    if (RP_GET_INSTANCE(RPSysProjectLocal)->getPack() ==
        RPSysSceneCreator::EPackID_SportsPack) {

        pArgExp->streamBlocks = 3;
    }

    ExpAudioMgr::initialize(pArgExp);
    createSoundHeap(pArgExp->pHeap, soundHeapSize);
    initializeFx(&getSoundHeap(), pArgExp);

    if (RP_GET_INSTANCE(RPSysProjectLocal)->getPack() ==
        RPSysSceneCreator::EPackID_HealthPack) {

        setDefaultFx();
    }

    mStaticMgr.setupArchive();
    saveState();

    for (int i = 0; i < RP_MAX_CONTROLLERS; i++) {
        RPSndObject::setCommonManager(&getSound3DManager(i), i);
    }
    RPSndObject::initList();

    mpBgmVolume = new (pArg->pHeap)
        RPSndMoveParam(RPSndMoveParam::ParamCategory_TrackVolume, mHandleBgm);

    RP_GET_INSTANCE(RPSndSpeakerMgr)->updateMasterVolume();

    // exitAudio goes back to this state
    mSoundHeapLevel = SoundHeapMgr::getCurrentLevel();
    saveState();
}

/**
 * @brief Opens the specified sound archive in the way that RPSysProjectLocal
 * asks for
 *
 * This version of the game always reads from the DVD as needed
 * (EStorage_DVDStream). Nothing happens when the archive is open already.
 *
 * @param pPath Sound archive path
 * @param pHeap Sound heap (NULL for the one of the manager)
 * @param pMultiHandle Content handle of the archive (EStorage_NANDBuffer only)
 * @return Archive player, or NULL if the archive cannot be opened
 */
nw4r::snd::SoundArchivePlayer*
RPSndAudioMgr::openArchiveRP(const char* pPath, nw4r::snd::SoundHeap* pHeap,
                             void* pMultiHandle) {

    if (getPlayer().IsAvailable() && std::strcmp(mArchivePath, pPath) == 0) {
        return &getPlayer();
    }

    // @bug The length is not checked. A longer path would run into the handles
    // after mArchivePath. The game does not reach this: attachArchive, the only
    // caller, uses buffers of the same size, and its paths are much shorter.
#if defined(BUG_FIX)
    std::strncpy(mArchivePath, pPath, ARRAY_SIZE(mArchivePath));
#else
    std::strcpy(mArchivePath, pPath);
#endif

    if (pHeap == NULL) {
        pHeap = &getSoundHeap();
    }

    nw4r::snd::SoundArchivePlayer* pPlayer;

    switch (RP_GET_INSTANCE(RPSysProjectLocal)->getSoundStorage()) {
    case RPSysProjectLocal::EStorage_DVDStream: {
        pPlayer =
            ExpAudioMgr::openArchive(pPath, pHeap, SARC_STORAGE_DVD, NULL);
        break;
    }

    case RPSysProjectLocal::EStorage_NANDBuffer: {
        EGG::CntFile file;
        file.initiate();

        file.open(pPath, static_cast<CNTHandle*>(pMultiHandle));
        u32 fileSize = file.getFileSize();

        void* pBuffer = getSoundHeap().Alloc(fileSize, MemDeallocCallback,
                                             MemDeallocCallbackArg);

        file.readData(pBuffer, fileSize, 0);
        file.close();

        pPlayer = ExpAudioMgr::setupMemoryArchive(pBuffer, pHeap);
        break;
    }

    case RPSysProjectLocal::EStorage_DVDBuffer: {
        EGG::DvdFile file;
        file.initiate();

        file.open(pPath);
        u32 fileSize = file.getFileSize();

        void* pBuffer = getSoundHeap().Alloc(fileSize, MemDeallocCallback,
                                             MemDeallocCallbackArg);

        file.readData(pBuffer, fileSize, 0);
        file.close();

        pPlayer = ExpAudioMgr::setupMemoryArchive(pBuffer, pHeap);
        break;
    }
    }

    setArcVolume(1.0f, 0);
    RPSndUtility::setPlayer(&getPlayer());

    return pPlayer;
}

/**
 * @brief Finds the specified sound archive in the sound directories and opens
 * it
 *
 * The common directory comes first, then the one of the region.
 *
 * @param pPath File name of the archive
 * @param staticPath Whether to look in the static sound directories instead of
 * those of the current scene
 * @param pHeap Sound heap (NULL for the one of the manager)
 * @return Archive player, or NULL if there is no such file
 */
nw4r::snd::SoundArchivePlayer*
RPSndAudioMgr::attachArchive(const char* pPath, bool staticPath,
                             nw4r::snd::SoundHeap* pHeap) {

    char commonPath[PATH_MAX];
    char localPath[PATH_MAX];
    char expPath[PATH_MAX];

    RPSysResourceManager* pResMgr = RP_GET_INSTANCE(RPSysResourceManager);

    if (staticPath) {
        pResMgr->GetStaticSoundCommonPath(commonPath, ARRAY_SIZE(commonPath));
        pResMgr->GetStaticSoundLocalPath(localPath, ARRAY_SIZE(localPath));
    } else {
        pResMgr->GetGameSoundCommonPath(commonPath, ARRAY_SIZE(commonPath));
        pResMgr->GetGameSoundLocalPath(localPath, ARRAY_SIZE(localPath));
    }

    std::strcat(commonPath, pPath);
    std::strcat(localPath, pPath);

    void* pMultiHandle = pResMgr->GetMultiHandle();

    if (pResMgr->IsExist(commonPath)) {
        return openArchiveRP(commonPath, pHeap, pMultiHandle);
    }

    if (pResMgr->IsExist(localPath)) {
        return openArchiveRP(localPath, pHeap, pMultiHandle);
    }

    // Last try: the directory of the music experiment scenes
    std::strcpy(expPath, "Sound/RPMpeScene/");
    std::strcat(expPath, pPath);

    if (pResMgr->IsExist(expPath)) {
        return openArchiveRP(expPath, pHeap, pMultiHandle);
    }

    return NULL;
}

/**
 * @brief Updates fades, timers and sound players, and pauses the sounds while
 * the disc is missing or wrong
 */
void RPSndAudioMgr::calc() {
    // shutdownSystem: shut down when the master volume has faded out
    if (mShutDownStatusRP == SHUTDOWN_STATUS_QUEUED) {
        if (nw4r::snd::SoundSystem::GetMasterVolume() == 0.0f) {
            nw4r::snd::SoundSystem::ShutdownSoundSystem();
            nw4r::snd::SoundSystem::PrepareReset();
            nw4r::snd::SoundSystem::WaitForResetReady();

            mShutDownStatusRP = SHUTDOWN_STATUS_FINISH;
        }
    }

    if (mShutDownStatusRP == SHUTDOWN_STATUS_FINISH) {
        return;
    }

    // resetSystem: stop everything when the sounds have faded out
    if (mResetTimer > 0 && --mResetTimer == 0) {
        stopAllSound();
        resetArcVolume();
    }

    if (mHandleStream.IsAttachedSound()) {
        mStreamPlayTick++;
    }

    // Start the sound of the pause menu that startPauseSe has requested
    if (mIsPauseSe) {
        bool startSe = false;

        if (mPauseSeWaitForDpd) {
            if (RPSysCoreControllerMgr::isDpdCtrlEnable(mPauseSeChan)) {
                startSe = true;
            }
        } else {
            startSe = true;
        }

        if (startSe) {
            startSystemSeWithRemote(mpPauseSeNameRemote, mPauseSePlayerFlag);
            startSystemSe(mpPauseSeName);

            mIsPauseSe = false;
        }
    }

    // Update the fades and the sounds of the archive
    if (getPlayer().IsAvailable()) {
        RPSndObjMgr::update();
        RPSndMoveParamMgr::update();

        if (mArcVolume.update()) {
            for (u32 i = 0; i < getPlayer().GetSoundPlayerCount(); i++) {
                getPlayer().GetSoundPlayer(i).SetVolume(mArcVolume.getValue());
            }
        }

        EGG::SimpleAudioMgr::calc();
    }

    RP_GET_INSTANCE(RPSndSpeakerMgr)->calc();
    mStaticMgr.calc();

    // Bring the music back when the fanfare is over
    if (mFanfareLength > 0) {
        if (mHandleFanfare.IsAttachedSound()) {
            if (OS_TICKS_TO_MSEC(OSGetTick() - mFanfareStart) >=
                mFanfareLength) {

                mFanfareLength = 0;
            }
        } else {
            mFanfareLength = 0;
        }

        if (mFanfareLength == 0) {
            RPSysSceneCreator::EPackID pack =
                RP_GET_INSTANCE(RPSysProjectLocal)->getPack();

            if (pack == RPSysSceneCreator::EPackID_PartyPack) {
                setBgmVolume(1.0f, 80);
                setStreamVolume(1.0f, 80);
            } else if (pack == RPSysSceneCreator::EPackID_SportsPack) {
                setStreamVolume(1.0f, 72);
            } else if (pack == RPSysSceneCreator::EPackID_HealthPack) {
                setStreamVolume(1.0f, 72);
            }
        }
    }

    // Pause the sounds while the disc is missing or wrong
    bool dvdErrorChange = false;
    s32 dvdStatus = DVDGetDriveStatus();

    switch (dvdStatus) {
    case DVD_STATE_NO_DISK:
    case DVD_STATE_WRONG_DISK_ID: {
        if (!mIsDvdError) {
            dvdErrorChange = true;
        }

        mIsDvdError = true;
        break;
    }

    case DVD_STATE_COVER_OPENED:
    default: {
        if (mIsDvdError) {
            dvdErrorChange = true;
        }

        mIsDvdError = false;
        break;
    }
    }

    if (dvdErrorChange) {
        if (mIsDvdError) {
            onDvdError();
        } else {
            exitDvdError();
        }
    }

    RPSndMoveParamMgr::update();

    // Go on after a pause. Not reached, see mMenuPauseFadeInTimer.
    if (mMenuPauseFadeInTimer > 0 && --mMenuPauseFadeInTimer == 0) {
        for (u32 i = 0; i < getPlayer().GetSoundPlayerCount(); i++) {
            // Ignore pause players so the buttons can still be heard
            u32 idx = getSoundArchive().ConvertLabelStringToPlayerId(
                "RP_COM_GAME_PLAYER_PAUSE");

            if (i != idx) {
                getPlayer().GetSoundPlayer(i).PauseAllSound(false,
                                                            EXIT_FADE_TIME);
            }
        }
    }
}

/**
 * @brief Configures the audio system for a scene that uses the common archive,
 * like the title and the menus
 *
 * After a sport it closes the archive first.
 */
void RPSndAudioMgr::configureTitle() {
    if (mState == EState_MiniGame) {
        exitAudio();
    }

    if (mState != EState_Title) {
        setDefaultFx();
        setArcVolume(1.0f, 1);
        mState = EState_Title;
    }

    mPlayerNum = RP_MAX_CONTROLLERS;
    RP_GET_INSTANCE(RPSndSpeakerMgr)->reset();
}

/**
 * @brief Configures the audio system for a scene without BGM
 *
 * It stops all sounds, but keeps the archive open. Only the scene of the
 * Nunchuk check uses it.
 */
void RPSndAudioMgr::configureNoBgm() {
    for (u32 i = 0; i < getPlayer().GetSoundPlayerCount(); i++) {
        getPlayer().GetSoundPlayer(i).StopAllSound(0);
    }

    mState = EState_NoBgm;

    mPlayerNum = RP_MAX_CONTROLLERS;
    RP_GET_INSTANCE(RPSndSpeakerMgr)->reset();

    setArcVolume(1.0f, 1);
}

/**
 * @brief Configures the audio system for a sport
 *
 * After a scene with the common archive, or one without BGM, it closes the
 * archive first.
 *
 * @param cameraNum Number of cameras that hear the 3D sounds
 */
void RPSndAudioMgr::configureMiniGame(s32 cameraNum) {
    if (mState == EState_Title || mState == EState_NoBgm) {
        exitAudio();
    }

    mState = EState_MiniGame;
    setCameraCount(cameraNum);

    mPlayerNum = RP_MAX_CONTROLLERS;
    RP_GET_INSTANCE(RPSndSpeakerMgr)->reset();
}

/**
 * @brief Fades out all sounds before a scene with another kind of sound archive
 *
 * The Music Pack and the Health Pack do not fade out.
 *
 * @param frames Fade out length
 */
void RPSndAudioMgr::fadeOutAllSound(u16 frames) {
    RPSysSceneCreator::EPackID pack =
        RP_GET_INSTANCE(RPSysProjectLocal)->getPack();

    if (pack == RPSysSceneCreator::EPackID_MusicPack) {
        return;
    }

    if (pack == RPSysSceneCreator::EPackID_HealthPack) {
        return;
    }

    setArcVolume(0.0f, frames);
}

/**
 * @brief Fades out and stops all sounds, except those of the pause menu, before
 * the game starts again
 *
 * RPSportsLytButton calls it when it is pressed, and RPSportsResultSequence
 * before the next player takes the fitness test.
 */
void RPSndAudioMgr::setAutoFadeOnRetry() {
    for (u32 i = 0; i < getPlayer().GetSoundPlayerCount(); i++) {
        // Ignore pause players so the buttons can still be heard
        if (i == getSoundArchive().ConvertLabelStringToPlayerId(
                     "RP_COM_GAME_PLAYER_PAUSE")) {
            continue;
        }

        getPlayer().GetSoundPlayer(i).StopAllSound(RETRY_FADE_TIME);
    }
}

/**
 * @brief Closes the audio of a sport scene when it ends
 */
void RPSndAudioMgr::changeScene() {
    exitAudio();
    mState = EState_Exited;
}

/**
 * @brief Stops all sounds, closes the sound archive and brings the sound heap
 * back to its state after initialize
 *
 * It also sets the default 3D parameters, turns off the remote speakers and
 * ends a pause.
 */
void RPSndAudioMgr::exitAudio() {
    for (u32 i = 0; i < getPlayer().GetSoundPlayerCount(); i++) {
        getPlayer().GetSoundPlayer(i).StopAllSound(0);
    }

    ArcPlayer::closeArchive();

    loadState(mSoundHeapLevel);
    saveState();

    TAudioSound3DMgrArg arg;
    arg.maxPrioReduction = 32;
    arg.interiorSize = 1.0f;
    arg.unitDistance = 1.0f;
    arg.maxVolumeDistance = 10000.0f;
    setParam3D(&arg);

    RP_GET_INSTANCE(RPSndSpeakerMgr)->exit();
    exitMenu();
    exitPause();

    mFanfareLength = 0;
    mIsPauseSe = false;
}

/**
 * @brief Frees everything that was allocated in the sound heap after the
 * specified state
 *
 * @param id State ID
 * @return Whether the state was restored
 */
bool RPSndAudioMgr::loadState(s32 id) {
    nw4r::snd::SoundHeap* pHeap = &getSoundHeap();
    s32 level = pHeap->GetCurrentLevel();

    // The version of EGG also accepts the current state (level == id)
    if (id > 0 && level > id) {
        pHeap->LoadState(id);
        return true;
    }

    return false;
}

/**
 * @brief Attempts to start the specified sound
 *
 * @param pHandle Sound handle
 * @param id Sound ID
 * @return Success
 */
bool RPSndAudioMgr::startSound(nw4r::snd::SoundHandle* pHandle, u32 id) {
    return getPlayer().StartSound(pHandle, id);
}

/**
 * @brief Attempts to start the specified sound
 *
 * @param pHandle Sound handle
 * @param id Sound ID
 * @return Success
 */
bool RPSndAudioMgr::startSound(nw4r::snd::SoundHandle* pHandle,
                               unsigned int id) {
    return getPlayer().StartSound(pHandle, id);
}

/**
 * @brief Attempts to start the specified sound
 *
 * @param pHandle Sound handle
 * @param pName Sound name
 * @return Success
 */
bool RPSndAudioMgr::startSound(nw4r::snd::SoundHandle* pHandle,
                               const char* pName) {
    u32 id = changeNameToIdRP(pName);
    return getPlayer().StartSound(pHandle, id);
}

/**
 * @brief Fades the volume of all sound players
 *
 * calc passes the volume on to the players during the fade only. With 0 frames
 * they keep their volume, so use at least 1 (or resetArcVolume).
 *
 * @param volume New volume
 * @param frames Fade length
 */
void RPSndAudioMgr::setArcVolume(f32 volume, u32 frames) {
    mArcVolume.moveValue(volume, frames);
}

/**
 * @brief Sets all sound players to full volume at once
 */
void RPSndAudioMgr::resetArcVolume() {
    setArcVolume(1.0f, 0);

    for (u32 i = 0; i < getPlayer().GetSoundPlayerCount(); i++) {
        getPlayer().GetSoundPlayer(i).SetVolume(1.0f);
    }
}

/**
 * @brief Sets the volume of the current BGM
 *
 * @param volume New volume
 * @param frames Interpolation time
 */
void RPSndAudioMgr::setBgmVolume(f32 volume, int frames) {
    mHandleBgm.SetVolume(volume, frames);
}

/**
 * @brief Sets the volume of the current stream
 *
 * @param volume New volume
 * @param frames Interpolation time
 */
void RPSndAudioMgr::setStreamVolume(f32 volume, int frames) {
    mHandleStream.SetVolume(volume, frames);
}

/**
 * @brief Gets how long the current stream has been playing, in seconds
 *
 * The time goes on while the stream is paused.
 *
 * @return Seconds, or 0 when there is no stream
 */
u32 RPSndAudioMgr::getStreamPlaySecond() {
    if (mHandleStream.IsAttachedSound()) {
        return mStreamPlayTick / STREAM_TICKRATE;
    }

    return 0;
}

/**
 * @brief Attempts to start a cursor sound effect
 *
 * @param pName Sound name
 * @param rDpdPos Cursor DPD/IR position
 * @param panScale How far the sound moves to the side with the cursor
 * @param playerFlag Players that hear the sound on their remote (one bit each)
 * @return Success
 */
bool RPSndAudioMgr::startPointCursorSe(const char* pName,
                                       const nw4r::math::VEC2& rDpdPos,
                                       f32 panScale, u32 playerFlag) {
    bool success = startSound(&mHandleSystemSe, pName);

    if (success) {
        RPSndUtility::setHandleDpdPan(mHandleSystemSe, rDpdPos, panScale);
        setRemote(playerFlag);
    }

    return success;
}

/**
 * @brief Requests a sound of the pause menu. calc starts it.
 *
 * @param pNameRemote Name of the sound for the remote speaker
 * @param pNameTV Name of the sound for the TV
 * @param waitForDpd Whether to wait until the pointer of the remote is on
 * @param player Player whose remote plays the sound
 */
void RPSndAudioMgr::startPauseSe(const char* pNameRemote, const char* pNameTV,
                                 bool waitForDpd, s32 player) {

    mpPauseSeNameRemote = pNameRemote;
    mPauseSeWaitForDpd = waitForDpd;
    mIsPauseSe = true;
    mpPauseSeName = pNameTV;

    s32 chan = EGG_GET_INSTANCE(EGG::CoreControllerMgr)
                   ->getNthController(player)
                   ->getChannelID();

    mPauseSePlayerFlag = 1 << player;
    mPauseSeChan = chan;
    mPauseSePrevDpdEnable = RP_GET_CORE_CTRL(player)->isPrevDpdCtrlEnable();

    DAT_804bf648 = 0;
}

/**
 * @brief Sets the default audio effects of the pack
 *
 * The Sports Pack has a reverb on bus A only.
 */
void RPSndAudioMgr::setDefaultFx() {
    RPSysSceneCreator::EPackID pack =
        RP_GET_INSTANCE(RPSysProjectLocal)->getPack();

    if (pack == RPSysSceneCreator::EPackID_PartyPack) {
        static const nw4r::snd::FxReverbHi::ReverbHiParam reverbHiParam = {
            0.03f, // preDelayTime
            1.5f,  // fusedTime
            0.0f,  // coloration
            0.1f,  // damping
            0.2f,  // crossTalk
            0.5f   // outGain
        };

        static const nw4r::snd::FxChorus::ChorusParam chorusParam = {
            5.0f, // delayTime
            1.0f, // depth
            0.6f  // rate
        };

        static const nw4r::snd::FxDelay::DelayParam delayParam = {
            40.0f, // delay
            0.0f,  // feedback
            0.6f   // outGain
        };

        setFxReverbHi(nw4r::snd::AUX_A, &reverbHiParam);
        setFxChorus(nw4r::snd::AUX_B, &chorusParam);
        setFxDelay(nw4r::snd::AUX_C, &delayParam);

    } else if (pack == RPSysSceneCreator::EPackID_SportsPack) {
        if (nw4r::snd::SoundSystem::GetOutputMode() ==
            nw4r::snd::OUTPUT_MODE_DPL2) {

            setFxReverbHiDpl2(nw4r::snd::AUX_A, getDefaultFxReverbHiDpl2());
        } else {
            setFxReverbHi(nw4r::snd::AUX_A, getDefaultFxReverbHi());
        }

        clearFx(nw4r::snd::AUX_B);
        clearFx(nw4r::snd::AUX_C);

    } else /* EPackID_HealthPack, EPackID_MusicPack */ {
        setFxReverbHi(nw4r::snd::AUX_A, getDefaultFxReverbHi());
        setFxChorus(nw4r::snd::AUX_B, getDefaultFxChorus());
        setFxDelay(nw4r::snd::AUX_C, getDefaultFxDelay());
    }
}

/**
 * @brief Loads a sound group into the sound heap of the manager
 *
 * The heap and the block size of the caller are not used.
 *
 * @param id Group ID
 * @return Success (also when the archive is not on the DVD, so that there is
 * nothing to load)
 */
bool RPSndAudioMgr::loadGroup(unsigned int id,
                              nw4r::snd::SoundHeap* /* pHeap */,
                              u32 /* blockSize */) {
    if (mStorage != SARC_STORAGE_DVD) {
        return true;
    }

    (void)mHeap.GetFreeSize(); // unused

    return getPlayer().LoadGroup(id, &getSoundHeap(), 0);
}

/**
 * @brief Loads a sound group into the sound heap of the manager
 *
 * The heap and the block size of the caller are not used.
 *
 * @param id Group ID
 * @return Success (also when the archive is not on the DVD, so that there is
 * nothing to load)
 */
bool RPSndAudioMgr::loadGroup(int id, nw4r::snd::SoundHeap* /* pHeap */,
                              u32 /* blockSize */) {
    if (mStorage != SARC_STORAGE_DVD) {
        return true;
    }

    (void)mHeap.GetFreeSize(); // unused

    return getPlayer().LoadGroup(id, &getSoundHeap(), 0);
}

/**
 * @brief Loads a sound group into the sound heap of the manager
 *
 * The heap and the block size of the caller are not used.
 *
 * @param pName Group name
 * @return Success (also when the archive is not on the DVD, so that there is
 * nothing to load)
 */
bool RPSndAudioMgr::loadGroup(const char* pName,
                              nw4r::snd::SoundHeap* /* pHeap */,
                              u32 /* blockSize */) {
    if (mStorage != SARC_STORAGE_DVD) {
        return true;
    }

    (void)mHeap.GetFreeSize(); // unused

    u32 id = getSoundArchive().ConvertLabelStringToGroupId(pName);
    return getPlayer().LoadGroup(id, &getSoundHeap(), 0);
}

/**
 * @brief Sends the current system sound effect to the remote speakers, if its
 * user parameter says so
 *
 * @param playerFlag Players that hear the sound on their remote (one bit each)
 */
void RPSndAudioMgr::setRemote(u32 playerFlag) {
    if (!mHandleSystemSe.IsAttachedSound()) {
        return;
    }

    u32 param = getSoundArchive().GetSoundUserParam(mHandleSystemSe.GetId());
    if (!(param & 0xFFFF0000)) {
        return;
    }

    f32 mainOut =
        static_cast<f32>(param >> 16 & 0x7F) / WPAD_MAX_SPEAKER_VOLUME;
    f32 muteOut = static_cast<f32>(param >> 8 & 0x7F) / WPAD_MAX_SPEAKER_VOLUME;
    f32 remoteOut = static_cast<f32>(param >> 24) / WPAD_MAX_SPEAKER_VOLUME;

    RP_GET_INSTANCE(RPSndSpeakerMgr)
        ->setRemoteSend(&mHandleSystemSe, playerFlag, mainOut, remoteOut,
                        muteOut);
}

/**
 * @brief Pauses the sounds, clears the audio effects and turns off the remote
 * speakers when the HOME Menu opens
 */
void RPSndAudioMgr::enterMenu() {
    if (mFlags == 0) {
        mMenuPauseFadeInTimer = 0;

        for (u32 i = 0; i < getPlayer().GetSoundPlayerCount(); i++) {
            // Ignore pause players so the buttons can still be heard
            if (i == getSoundArchive().ConvertLabelStringToPlayerId(
                         "RP_COM_GAME_PLAYER_PAUSE")) {
                continue;
            }

            getPlayer().GetSoundPlayer(i).PauseAllSound(true, mMenuPauseFrame);
        }
    }

    setFlag(EFlag_IsMenu);

    nw4r::snd::SoundSystem::ClearEffect(nw4r::snd::AUX_A, MENU_FX_CLEAR_TIME);
    nw4r::snd::SoundSystem::ClearEffect(nw4r::snd::AUX_B, MENU_FX_CLEAR_TIME);
    nw4r::snd::SoundSystem::ClearEffect(nw4r::snd::AUX_C, MENU_FX_CLEAR_TIME);

    RP_GET_INSTANCE(RPSndSpeakerMgr)->disconnectAll();
}

/**
 * @brief Undoes enterMenu when the HOME Menu closes
 *
 * The sounds stay paused while the pause menu is open or the disc is missing.
 */
void RPSndAudioMgr::exitMenu() {
    if (!testFlag(EFlag_IsMenu)) {
        return;
    }

    clearFlag(EFlag_IsMenu);

    if (mFlags == 0) {
        if (mMenuPauseFrame > 0) {
            for (u32 i = 0; i < getPlayer().GetSoundPlayerCount(); i++) {
                // Ignore pause players so the buttons can still be heard
                if (i == getSoundArchive().ConvertLabelStringToPlayerId(
                             "RP_COM_GAME_PLAYER_PAUSE")) {
                    continue;
                }

                getPlayer().GetSoundPlayer(i).PauseAllSound(false,
                                                            EXIT_FADE_TIME);
            }
        } else {
            mMenuPauseFadeInTimer = 1;
        }
    }

    // Re-apply original audio effect configuration
    if (mpSetFxCallback != NULL) {
        mpSetFxCallback();
    } else {
        setDefaultFx();
    }

    RP_GET_INSTANCE(RPSndSpeakerMgr)->updateMasterVolume();
    RP_GET_INSTANCE(RPSndSpeakerMgr)->connectAll();
}

/**
 * @brief Pauses the sounds when the pause menu opens
 */
void RPSndAudioMgr::enterPause() {
    if (testFlag(EFlag_IsPause)) {
        return;
    }

    if (mFlags == 0) {
        mMenuPauseFadeInTimer = 0;

        for (u32 i = 0; i < getPlayer().GetSoundPlayerCount(); i++) {
            // Ignore pause players so the buttons can still be heard
            if (i == getSoundArchive().ConvertLabelStringToPlayerId(
                         "RP_COM_GAME_PLAYER_PAUSE")) {
                continue;
            }

            getPlayer().GetSoundPlayer(i).PauseAllSound(true, mMenuPauseFrame);
        }
    }

    setFlag(EFlag_IsPause);
}

/**
 * @brief Lets the sounds go on when the pause menu closes
 *
 * They stay paused while the HOME Menu is open or the disc is missing.
 */
void RPSndAudioMgr::exitPause() {
    if (!testFlag(EFlag_IsPause)) {
        return;
    }

    clearFlag(EFlag_IsPause);

    if (mFlags == 0) {
        if (mMenuPauseFrame > 0) {
            for (u32 i = 0; i < getPlayer().GetSoundPlayerCount(); i++) {
                // Ignore pause players so the buttons can still be heard
                if (i == getSoundArchive().ConvertLabelStringToPlayerId(
                             "RP_COM_GAME_PLAYER_PAUSE")) {
                    continue;
                }

                getPlayer().GetSoundPlayer(i).PauseAllSound(false, 0);
            }
        } else {
            mMenuPauseFadeInTimer = 1;
        }
    }
}

/**
 * @brief Pauses or unpauses every sound player except the pause menu's
 *
 * @param flag Whether to pause
 * @param frame Fade length
 */
void RPSndAudioMgr::pauseGamePlayers(bool flag, int frame) {
    for (u32 i = 0; i < getPlayer().GetSoundPlayerCount(); i++) {
        // Ignore pause players so the buttons can still be heard
        if (i == getSoundArchive().ConvertLabelStringToPlayerId(
                     "RP_COM_GAME_PLAYER_PAUSE")) {
            continue;
        }

        getPlayer().GetSoundPlayer(i).PauseAllSound(flag, frame);
    }
}

/**
 * @brief Pauses the sounds when the disc is missing or wrong
 */
void RPSndAudioMgr::onDvdError() {
    if (mFlags == 0) {
        pauseGamePlayers(true, 0);
    }

    setFlag(EFlag_IsDvdError);
}

/**
 * @brief Lets the sounds go on when the disc is back, unless a menu is open
 */
void RPSndAudioMgr::exitDvdError() {
    clearFlag(EFlag_IsDvdError);

    if (mFlags == 0) {
        pauseGamePlayers(false, 0);
    }
}

/**
 * @brief Stops all sounds, except those of the pause menu, when the player
 * retries or quits in the pause menu, or resets the game in the HOME Menu
 */
void RPSndAudioMgr::stopAllSoundOnPauseOff() {
    for (u32 i = 0; i < getPlayer().GetSoundPlayerCount(); i++) {
        // Ignore pause players so the buttons can still be heard
        if (i == getSoundArchive().ConvertLabelStringToPlayerId(
                     "RP_COM_GAME_PLAYER_PAUSE")) {
            continue;
        }

        getPlayer().GetSoundPlayer(i).StopAllSound(0);
    }
}

/**
 * @brief Fades out the master volume. Then calc shuts down the sound system.
 *
 * @param frames Time to fade out the master volume
 */
void RPSndAudioMgr::shutdownSystem(int frames) {
    mShutDownStatusRP = SHUTDOWN_STATUS_QUEUED;
    nw4r::snd::SoundSystem::SetMasterVolume(0.0f, frames);
}

/**
 * @brief Fades out all sounds for a reset. Then calc stops them and sets the
 * volume back.
 *
 * @param frames Time to fade out the sounds
 */
void RPSndAudioMgr::resetSystem(int frames) {
    setArcVolume(0.0f, frames);
    mResetTimer = frames;
    RP_GET_INSTANCE(RPSndSpeakerMgr)->updateMasterVolume();
}

/**
 * @brief Starts a fanfare and turns the music down
 *
 * @param id Sound ID
 * @return Success
 */
bool RPSndAudioMgr::startFanfare(u32 id) {
    const char* pName = getSoundArchive().GetSoundLabelString(id);
    return pName != NULL ? startFanfare(pName) : false;
}

/**
 * @brief Gets the length of a fanfare in milliseconds
 *
 * Defined here and not in the class, so that its strings come before those of
 * setCameraCount in .data, as in the original.
 *
 * @param pName Fanfare sound effect name
 */
inline u32 RPSndAudioMgr::getFanfareLength(const char* pName) {
    if (std::strcmp("RP_COM_BGM_GET_COPPER", pName) == 0) {
        return 1900;
    }
    if (std::strcmp("RP_COM_BGM_GET_SILVER", pName) == 0) {
        return 3400;
    }
    if (std::strcmp("RP_COM_BGM_GET_GOLD", pName) == 0) {
        return 3100;
    }
    if (std::strcmp("RP_COM_BGM_GET_PLATINA", pName) == 0) {
        return 4900;
    }

    if (std::strcmp("RP_COMMON_BGM_RANK_COMPLETE", pName) == 0) {
        return 3300;
    }

    if (std::strcmp("RP_PNP_BGM_FANFARE_WIN", pName) == 0) {
        return 3000;
    }

    if (std::strcmp("FANFARE_HomeRun", pName) == 0) {
        return 1736;
    }
    if (std::strcmp("FANFARE_OutOfTheParkHomer", pName) == 0) {
        return 2576;
    }

    if (std::strcmp("FANFARE_Strike", pName) == 0) {
        return 1760;
    }
    if (std::strcmp("FANFARE_SpareGet", pName) == 0) {
        return 2192;
    }

    // Assume it runs until the sound is detached
    return 0xFFFFFFFF;
}

/**
 * @brief Starts a fanfare and turns the music down
 *
 * calc brings the music back after the time from getFanfareLength, or when the
 * sound ends before.
 *
 * @param pName Sound name
 * @return Success
 */
bool RPSndAudioMgr::startFanfare(const char* pName) {
    if (mIsDisableBgm) {
        return false;
    }

    bool success = startSound(&mHandleFanfare, pName);

    if (success) {
        mFanfareStart = OSGetTick();
        mFanfareLength = getFanfareLength(pName);

        RPSysSceneCreator::EPackID pack =
            RP_GET_INSTANCE(RPSysProjectLocal)->getPack();

        if (pack == RPSysSceneCreator::EPackID_PartyPack) {
            setBgmVolume(0.3f, 3);
            setStreamVolume(0.3f, 3);

        } else if (pack == RPSysSceneCreator::EPackID_SportsPack) {
            u32 param = getUserParam(getSoundArchive(), mHandleFanfare.GetId());

            // @bug The user parameter is read, but then replaced by zero. The
            // stream goes silent for the fanfare, like the background sound
            // of Bowling at a strike. Bits 8-14 seem to be the volume that was
            // meant for it (guess): 40 of 127 for the fanfares of Bowling, 80
            // for the hits in Baseball. The change can also be on purpose.
#if defined(BUG_FIX)
            param = param >> 8 & 0x7F;
#else
            param = 0;
#endif

            f32 volume = param / 127.0f;
            setStreamVolume(volume, 3);

        } else if (pack == RPSysSceneCreator::EPackID_HealthPack) {
            setStreamVolume(0.3f, 20);
        }
    }

    return success;
}

/**
 * @brief Gets the user parameter of a sound. RPSndAudioMgr says what it holds.
 *
 * @param rArchive Sound archive
 * @param id Sound ID
 */
u32 RPSndAudioMgr::getUserParam(const nw4r::snd::SoundArchive& rArchive,
                                u32 id) {
    return rArchive.GetSoundUserParam(id);
}

/**
 * @brief Sets the output mode of the sound system
 *
 * The sequences of the Sports Pack can read the mode from global variable 0
 * (0: stereo, 1: surround, 2: mono).
 *
 * @param confMode Sound mode of the console settings (SC_SND)
 */
void RPSndAudioMgr::setOutputMode(u8 confMode) {
    nw4r::snd::OutputMode outputMode = nw4r::snd::OUTPUT_MODE_STEREO;

    switch (confMode) {
    case SC_SND_MONO: {
        outputMode = nw4r::snd::OUTPUT_MODE_MONO;
        break;
    }

    case SC_SND_STEREO: {
        outputMode = nw4r::snd::OUTPUT_MODE_STEREO;
        break;
    }

    case SC_SND_SURROUND: {
        if (RP_GET_INSTANCE(RPSysProjectLocal)->getPack() ==
                RPSysSceneCreator::EPackID_PartyPack ||
            RP_GET_INSTANCE(RPSysProjectLocal)->getPack() ==
                RPSysSceneCreator::EPackID_HealthPack) {

            outputMode = nw4r::snd::OUTPUT_MODE_STEREO;
        } else {
            outputMode = nw4r::snd::OUTPUT_MODE_DPL2;
        }
        break;
    }
    }

    nw4r::snd::SoundSystem::SetOutputMode(outputMode);

    if (RP_GET_INSTANCE(RPSysProjectLocal)->getPack() ==
        RPSysSceneCreator::EPackID_SportsPack) {

        s16 variable = 0;
        if (outputMode == nw4r::snd::OUTPUT_MODE_DPL2) {
            variable = 1;
        } else if (outputMode == nw4r::snd::OUTPUT_MODE_MONO) {
            variable = 2;
        }

        nw4r::snd::SeqSoundHandle::WriteGlobalVariable(0, variable);
    }
}

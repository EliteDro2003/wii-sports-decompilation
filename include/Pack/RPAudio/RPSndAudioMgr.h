#ifndef RP_AUDIO_SND_AUDIO_MGR_H
#define RP_AUDIO_SND_AUDIO_MGR_H
#include <Pack/types_pack.h>

#include <Pack/RPAssert.h>
#include <Pack/RPAudio/RPSndMoveParam.h>
#include <Pack/RPAudio/RPSndStaticMgr.h>
#include <Pack/RPSingleton.h>
#include <Pack/RPSystem/RPSysProjectLocal.h>

#include <egg/audio.h>

#include <nw4r/math.h>
#include <nw4r/snd.h>

#include <cstring>

//! @addtogroup rp_audio
//! @{

/**
 * @brief Plays the sounds of the game
 *
 * RPSysSystem creates the instance and updates it once per pass of the main
 * loop. The manager owns the sound heap and has one sound archive open at a
 * time: the common one of the menus (openArchive) or the one of a sport
 * (attachArchive).
 *
 * There is one handle for each kind of sound: BGM, stream, system sound effect,
 * wave sound and fanfare. A new sound takes the handle of its kind, so
 * functions like stopStream reach only the newest one.
 *
 * The HOME Menu, the pause menu and disc errors each raise a flag. The sound
 * players pause with the first flag and go on when all flags are cleared. The
 * player of the pause menu sounds is left out.
 *
 * The user parameter of a sound in the archive says how to play it:
 * - Bits 24-31: volume on the remote speakers (127 is full volume)
 * - Bits 16-22: volume on the TV
 * - Bits 8-14: volume on the TV when the remote speakers are off
 * - Bits 0-7: effect send of a stream (restartStream)
 * - Bit 31, for a BGM sequence: play slower in 50 Hz mode (startBgmOnce)
 *
 * When the upper half is zero, the sound does not go to the remote speakers.
 */
class RPSndAudioMgr : public EGG::ExpAudioMgr {
    RP_SINGLETON_DECL_EX(RPSndAudioMgr);

public:
    /**
     * @brief Sets the audio effects again after the HOME Menu
     */
    typedef void (*SetFxCallback)();

public:
    virtual void initialize(Arg* pArg); // at 0x8

    virtual nw4r::snd::SoundArchivePlayer*
    openArchiveRP(const char* pPath, nw4r::snd::SoundHeap* pHeap,
                  void* pMultiHandle); // at 0xB0

    virtual void calc(); // at 0xC

    virtual bool loadState(s32 id); // at 0x18

    virtual bool loadGroup(unsigned int id, nw4r::snd::SoundHeap* pHeap = NULL,
                           u32 blockSize = 0); // at 0x28
    virtual bool loadGroup(int id, nw4r::snd::SoundHeap* pHeap = NULL,
                           u32 blockSize = 0); // at 0x2C
    virtual bool loadGroup(const char* pName,
                           nw4r::snd::SoundHeap* pHeap = NULL,
                           u32 blockSize = 0); // at 0x30

    virtual bool startSound(nw4r::snd::SoundHandle* pHandle, u32 id); // at 0x38
    virtual bool startSound(nw4r::snd::SoundHandle* pHandle,
                            unsigned int id); // at 0x3C
    virtual bool startSound(nw4r::snd::SoundHandle* pHandle,
                            const char* pName); // at 0x40

    nw4r::snd::SoundArchivePlayer*
    attachArchive(const char* pPath, bool staticPath,
                  nw4r::snd::SoundHeap* pHeap = NULL);

    /**
     * @brief Attempts to start the specified BGM ("BGM_") sound
     *
     * @param id Sound ID
     * @return Success
     */
    bool startBgm(u32 id) {
        return startSound(&mHandleBgm, id);
    }
    /**
     * @brief Attempts to start the specified BGM ("BGM_") sound
     *
     * @param pName Sound name
     * @return Success
     */
    bool startBgm(const char* pName) {
        return startBgm(changeNameToIdRP(pName));
    }

    /**
     * @brief Starts the specified BGM unless it is already playing
     * @details A sequence that asks for it (highest bit of the user parameter)
     * plays slower in 50 Hz mode.
     *
     * @param pName Sound name
     */
    void startBgmOnce(const char* pName) {
        if (mIsDisableBgm) {
            return;
        }

        u32 id = changeNameToIdRP(pName);

        if (mHandleBgm.IsAttachedSound() && mHandleBgm.GetId() == id) {
            return;
        }

        mHandleBgm.Stop(0);
        startSound(&mHandleBgm, id);

        if (RP_GET_INSTANCE(RPSysProjectLocal)->getFrameRate() ==
                RPSysProjectLocal::EFrameRate_50Hz &&
            getSoundArchive().GetSoundType(id) == nw4r::snd::SOUND_TYPE_SEQ &&
            mHandleBgm.IsAttachedSound() &&
            getSoundArchive().GetSoundUserParam(id) & 0x80000000) {
            nw4r::snd::SeqSoundHandle handle(&mHandleBgm);
            handle.SetTempoRatio(50.0f / 60.0f);
        }
    }

    /**
     * @brief Stops the BGM
     *
     * @param frames Fade out length, in frames
     */
    void stopBgm(int frames) {
        if (mHandleBgm.IsAttachedSound()) {
            mHandleBgm.Stop(frames);
        }
    }

    /**
     * @brief Attempts to start the specified stream ("STRM_") sound
     *
     * @param id Sound ID
     * @return Success
     */
    bool startStream(u32 id) {
        return startSound(&mHandleStream, id);
    }
    /**
     * @brief Attempts to start the specified stream ("STRM_") sound
     *
     * @param pName Sound name
     * @return Success
     */
    bool startStream(const char* pName) {
        return startStream(changeNameToIdRP(pName));
    }

    /**
     * @brief Attempts to start the specified system sound effect
     *
     * @param id Sound ID
     * @return Success
     */
    bool startSystemSe(unsigned int id) {
        if (mIsDisableBgm) {
            const char* pName = getSoundArchive().GetSoundLabelString(id);
            // Labels like RP_COM_BGM_GET_GOLD
            if (pName[7] == 'B' && pName[8] == 'G' && pName[9] == 'M') {
                return false;
            }
        }

        return startSound(&mHandleSystemSe, id);
    }
    /**
     * @brief Attempts to start the specified system sound effect
     * @details Same as startSystemSe, but calls the u32 overload of startSound,
     * which has its own vtable slot.
     *
     * @param id Sound ID
     * @return Success
     */
    bool playSystemSe(u32 id) {
        if (mIsDisableBgm) {
            const char* pName = getSoundArchive().GetSoundLabelString(id);
            // Labels like RP_COM_BGM_GET_GOLD
            if (pName[7] == 'B' && pName[8] == 'G' && pName[9] == 'M') {
                return false;
            }
        }

        return startSound(&mHandleSystemSe, id);
    }
    /**
     * @brief Attempts to start the specified system sound effect
     *
     * @param pName Sound name
     * @return Success
     */
    bool startSystemSe(const char* pName) {
        if (mIsDisableBgm) {
            // Labels like RP_COM_BGM_GET_GOLD
            if (pName[7] == 'B' && pName[8] == 'G' && pName[9] == 'M') {
                return false;
            }
        }

        return startSound(&mHandleSystemSe, pName);
    }

    /**
     * @brief Attempts to start the specified system sound effect through the
     * remote speaker(s)
     *
     * @param id Sound ID
     * @param playerFlag Player output line flags
     * @return Success
     */
    bool startSystemSeWithRemote(u32 id, u32 playerFlag) {
        bool success = startSound(&mHandleSystemSe, id);
        if (success) {
            setRemote(playerFlag);
        }

        return success;
    }
    /**
     * @brief Attempts to start the specified system sound effect through the
     * remote speaker(s)
     * @details Uses the "unsigned int" overload of startSound, which has its
     * own vtable slot.
     *
     * @param id Sound ID
     * @param playerFlag Player output line flags
     * @return Success
     */
    bool startSystemSeWithRemote(unsigned int id, u32 playerFlag) {
        bool success = startSound(&mHandleSystemSe, id);
        if (success) {
            setRemote(playerFlag);
        }

        return success;
    }
    /**
     * @brief Attempts to start the specified system sound effect through the
     * remote speaker(s)
     *
     * @param pName Sound name
     * @param playerFlag Player output line flags
     * @return Success
     */
    bool startSystemSeWithRemote(const char* pName, u32 playerFlag) {
        return startSystemSeWithRemote(changeNameToIdRP(pName), playerFlag);
    }

    /**
     * @brief Attempts to start the specified wave sound
     *
     * @param id Sound ID
     * @return Success
     */
    bool startWaveSound(unsigned int id) {
        if (mIsDisableBgm) {
            const char* pName = getSoundArchive().GetSoundLabelString(id);
            // Labels like Bgm_Tutorial
            if (pName[0] == 'B' && pName[1] == 'g' && pName[2] == 'm') {
                return false;
            }
        }

        return startSound(&mHandleWaveSound, id);
    }
    /**
     * @brief Attempts to start the specified wave sound
     * @details Same as startWaveSound, but calls the u32 overload of
     * startSound, which has its own vtable slot.
     *
     * @param id Sound ID
     * @return Success
     */
    bool playWaveSound(u32 id) {
        if (mIsDisableBgm) {
            const char* pName = getSoundArchive().GetSoundLabelString(id);
            // Labels like Bgm_Tutorial
            if (pName[0] == 'B' && pName[1] == 'g' && pName[2] == 'm') {
                return false;
            }
        }

        return startSound(&mHandleWaveSound, id);
    }
    /**
     * @brief Stops the current wave sound
     *
     * @param frames Fade-out length
     */
    void stopWaveSound(int frames) {
        if (mHandleWaveSound.IsAttachedSound()) {
            mHandleWaveSound.Stop(frames);
        }
    }
    /**
     * @brief Tests whether a stream sound is attached
     */
    bool isStreamPlaying() const {
        return mHandleStream.IsAttachedSound();
    }
    /**
     * @brief Stops the current stream sound
     *
     * @param frames Fade-out length
     */
    void stopStream(int frames) {
        if (mHandleStream.IsAttachedSound()) {
            mHandleStream.Stop(frames);
        }
    }
    /**
     * @brief Starts the specified stream sound unless it is already playing
     *
     * @param id Sound ID
     */
    void startStreamOnce(unsigned int id) {
        if (mHandleStream.IsAttachedSound() && mHandleStream.GetId() == id) {
            return;
        }

        if (mIsDisableBgm) {
            return;
        }

        mHandleStream.Stop(0);
        mStreamStart = OSGetTick();
        mStreamPlayTick = 0;
        startSound(&mHandleStream, id);
    }
    /**
     * @brief Starts the specified stream sound unless it is already playing
     *
     * @param pName Sound name
     */
    void startStreamOnce(const char* pName) {
        u32 id = changeNameToIdRP(pName);

        if (mHandleStream.IsAttachedSound() && mHandleStream.GetId() == id) {
            return;
        }

        if (mIsDisableBgm) {
            return;
        }

        mHandleStream.Stop(0);
        mStreamStart = OSGetTick();
        mStreamPlayTick = 0;
        startStream(pName);
    }
    /**
     * @brief Starts the specified stream sound unless it is already playing
     * @details Same as startStreamOnce, but calls the u32 overload of
     * startSound, which has its own vtable slot.
     *
     * @param id Sound ID
     */
    void playStreamOnce(u32 id) {
        if (mHandleStream.IsAttachedSound() && mHandleStream.GetId() == id) {
            return;
        }

        if (mIsDisableBgm) {
            return;
        }

        mHandleStream.Stop(0);
        mStreamStart = OSGetTick();
        mStreamPlayTick = 0;
        startSound(&mHandleStream, id);
    }
    /**
     * @brief Starts the specified stream sound unless it is already playing,
     * and applies the effect send from its user parameter
     * @details The lowest byte of the parameter is the send to bus A. Zero
     * leaves the send as it is.
     *
     * @param id Sound ID
     */
    void restartStream(unsigned int id) {
        if (mHandleStream.IsAttachedSound() && mHandleStream.GetId() == id) {
            return;
        }

        if (mIsDisableBgm) {
            return;
        }

        mHandleStream.Stop(0);
        mStreamStart = OSGetTick();
        mStreamPlayTick = 0;
        startSound(&mHandleStream, id);

        if (mHandleStream.IsAttachedSound()) {
            f32 send = static_cast<u8>(getSoundArchive().GetSoundUserParam(
                           mHandleStream.GetId())) /
                       127.0f;
            if (send && mHandleStream.IsAttachedSound()) {
                mHandleStream.detail_GetAttachedSound()->SetFxSend(
                    nw4r::snd::AUX_A, send);
            }
        }
    }
    /**
     * @brief Attempts to start the specified wave sound
     *
     * @param pName Sound name
     * @return Success
     */
    bool startWaveSound(const char* pName) {
        if (mIsDisableBgm) {
            // Labels like Bgm_Tutorial
            if (pName[0] == 'B' && pName[1] == 'g' && pName[2] == 'm') {
                return false;
            }
        }

        return startSound(&mHandleWaveSound, pName);
    }

    /**
     * @brief Converts a sound effect name to its corresponding ID
     *
     * @param pName Sound effect name
     * @return Sound effect ID
     */
    u32 changeNameToIdRP(const char* pName) {
        u32 id = mArchive->ConvertLabelStringToSoundId(pName);

#line 206
        EGG_ASSERT_MSG(id != nw4r::snd::SoundArchive::INVALID_ID, "Wrong Sound Name < %s >\n", pName);
        return id;
    }

    void configureTitle();
    void configureNoBgm();
    void configureMiniGame(s32 cameraNum);

    void fadeOutAllSound(u16 frames);
    void setAutoFadeOnRetry();

    void changeScene();
    void exitAudio();

    void setArcVolume(f32 volume, u32 frames);
    void resetArcVolume();
    void setBgmVolume(f32 volume, int frames);
    void setStreamVolume(f32 volume, int frames);

    u32 getStreamPlaySecond();

    bool startPointCursorSe(const char* pName, const nw4r::math::VEC2& rDpdPos,
                            f32 panScale, u32 playerFlag);

    void startPauseSe(const char* pNameRemote, const char* pNameTV,
                      bool waitForDpd, s32 player);

    void setDefaultFx();
    void setRemote(u32 playerFlag);

    void enterMenu();
    void exitMenu();
    void enterPause();
    void exitPause();
    void pauseGamePlayers(bool flag, int frame); // the name is a guess
    void onDvdError();
    void exitDvdError();
    void stopAllSoundOnPauseOff();

    void shutdownSystem(int frames);
    void resetSystem(int frames);

    bool startFanfare(u32 id);
    bool startFanfare(const char* pName);

    u32 getUserParam(const nw4r::snd::SoundArchive& rArchive, u32 id);

    void setOutputMode(u8 confMode);

    /**
     * @brief Gets the number of players that can use their remote speaker
     */
    u32 getPlayerNum() const {
        return mPlayerNum;
    }

    /**
     * @brief Tests whether the audio system has finished shutting down
     */
    bool isShutDownFinish() const {
        return mShutDownStatusRP == SHUTDOWN_STATUS_FINISH;
    }

    /**
     * @brief Accesses the static sound archive manager
     */
    RPSndStaticMgr& getStaticMgr() {
        return mStaticMgr;
    }

private:
    /**
     * @brief Reasons to pause the sound players
     */
    enum {
        EFlag_IsPause = 1 << 0,    //!< The pause menu is open
        EFlag_IsMenu = 1 << 1,     //!< The HOME Menu is open
        EFlag_IsDvdError = 1 << 2, //!< The disc is missing or wrong
    };

    /**
     * @brief Kind of scene that the audio system is configured for
     */
    enum EState {
        EState_Exited,   //!< Not configured for a scene yet
        EState_Title,    //!< Configured for a scene with the common archive
        EState_MiniGame, //!< Configured for a sport
        EState_NoBgm,    //!< Configured for a scene without BGM
    };

    //! Maximum file path length
    static const u32 PATH_MAX = 128;

    //! Fade out of all sounds on a retry (in frames)
    static const u32 RETRY_FADE_TIME = 60;
    //! Fade in after the HOME Menu (in frames)
    static const u32 EXIT_FADE_TIME = 20;

    //! Time to clear the audio effects for the HOME Menu (in frames)
    static const u32 MENU_FX_CLEAR_TIME = 15;

    //! Frames per second of the stream time
    static const u32 STREAM_TICKRATE = 60;

private:
    /**
     * @brief Sets the specified bitflags
     *
     * @param flag Bitflags
     */
    void setFlag(u8 flag) {
        mFlags |= flag;
    }
    /**
     * @brief Clears the specified bitflags
     *
     * @param flag Bitflags
     */
    void clearFlag(u8 flag) {
        mFlags &= static_cast<u8>(~flag);
    }
    /**
     * @brief Tests whether the specified bitflags are set
     *
     * @param flag Bitflags
     */
    bool testFlag(u8 flag) {
        return mFlags & flag;
    }

    u32 getFanfareLength(const char* pName);

private:
    //! Sound archive file path
    char mArchivePath[PATH_MAX]; // at 0x8A0

    //! BGM sound handle
    nw4r::snd::SoundHandle mHandleBgm; // at 0x920
    //! Stream sound handle
    nw4r::snd::SoundHandle mHandleStream; // at 0x924
    //! System sound effect handle
    nw4r::snd::SoundHandle mHandleSystemSe; // at 0x928
    //! Wave sound handle
    nw4r::snd::SoundHandle mHandleWaveSound; // at 0x92C
    //! Fanfare sound handle
    nw4r::snd::SoundHandle mHandleFanfare; // at 0x930

    //! Sound heap state that exitAudio goes back to: the one after
    //! initialize, without an archive of a scene
    s32 mSoundHeapLevel; // at 0x934
    //! Progress of shutdownSystem
    EShutDownStatus mShutDownStatusRP; // at 0x938

    //! Reasons for the current pause (EFlag bits)
    u8 mFlags; // at 0x93C

    //! OS tick at the start of the stream. Not read.
    u32 mStreamStart; // at 0x940
    //! Frames that a stream has been playing or paused. startStreamOnce,
    //! playStreamOnce and restartStream reset it, startStream does not.
    u32 mStreamPlayTick; // at 0x944

    u32 unk948; // set to 0, not read

    //! Volume of all sound players
    RPSndMoveValueF32 mArcVolume; // at 0x94C

    //! Number of players that can use their remote speaker. All scenes set the
    //! maximum.
    u32 mPlayerNum; // at 0x968

    //! Frames until resetSystem stops all sounds (0: no reset)
    u32 mResetTimer; // at 0x96C

    //! Keeps music from starting: BGM, streams, fanfares and other sounds with
    //! a BGM label. startBgm and startStream ignore it. Nothing sets it. The
    //! name is a guess.
    bool mIsDisableBgm; // at 0x970

    //! Player of the static archive, which stays in memory
    RPSndStaticMgr mStaticMgr; // at 0x974

    //! Whether a sound of the pause menu waits for calc to start it
    bool mIsPauseSe; // at 0xF7C
    //! Whether the pause sound waits until the pointer of the remote is on
    bool mPauseSeWaitForDpd; // at 0xF7D
    //! Whether the disc is missing or wrong
    bool mIsDvdError; // at 0xF7E
    //! Whether the pointer was enabled one level down on its stack when the
    //! pause sound was requested. Not read.
    bool mPauseSePrevDpdEnable; // at 0xF7F
    //! Remote speaker pause sound effect name
    const char* mpPauseSeNameRemote; // at 0xF80
    //! TV speaker pause sound effect name
    const char* mpPauseSeName; // at 0xF84

    //! OS tick at the start of the fanfare
    u32 mFanfareStart; // at 0xF88
    //! Player whose remote plays the pause sound (one bit)
    u32 mPauseSePlayerFlag; // at 0xF8C
    //! Remote channel of that player
    u32 mPauseSeChan; // at 0xF90
    //! Length of the current fanfare in milliseconds (0: no fanfare)
    u32 mFanfareLength; // at 0xF94

    //! Fade out for the pause menu and the HOME Menu (in frames). It is always
    //! 20.
    u32 mMenuPauseFrame; // at 0xF98
    //! Frames until the sound players go on after a pause. Not used, because
    //! exitMenu and exitPause need a fade of 0 frames for it.
    u32 mMenuPauseFadeInTimer; // at 0xF9C

    //! Sets the audio effects after the HOME Menu, instead of setDefaultFx.
    //! Nothing sets it.
    SetFxCallback mpSetFxCallback; // at 0xFA0

    //! Volume control of the BGM. Created, but not used.
    RPSndMoveParam* mpBgmVolume; // at 0xFA4

    //! Kind of the current scene
    EState mState; // at 0xFA8
};

//! @}

#endif

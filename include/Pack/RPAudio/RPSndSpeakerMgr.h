#ifndef RP_AUDIO_SND_SPEAKER_MGR_H
#define RP_AUDIO_SND_SPEAKER_MGR_H
#include <Pack/types_pack.h>

#include <Pack/RPSingleton.h>

#include <egg/core.h>

#include <nw4r/snd.h>

//! @addtogroup rp_audio
//! @{

/**
 * @brief Turns the speakers of the Wii Remotes on and off, and sends sounds to
 * them
 *
 * RPSysSystem creates the instance. RPSndAudioMgr updates it, connects the
 * speakers for each scene and disconnects them for the home button menu.
 * Remotes that connect or disconnect in between go through a task queue: calc
 * runs one task at a time.
 */
class RPSndSpeakerMgr : public EGG::Disposer {
    RP_SINGLETON_DECL_EX(RPSndSpeakerMgr);

public:
    void reset();
    void calc();
    void exit();

    void updateMasterVolume();

    bool setEnableSw(s32 chan, bool enable);

    void setRemoteSend(nw4r::snd::SoundHandle* pHandle, u32 playerFlag,
                       f32 mainOut, f32 remoteOut, f32 muteOut);

    static void setSpeakerOnCallback(s32 chan, s32 result);
    static void setSpeakerOffCallback(s32 chan, s32 result);
    static void setSpeakerSetupCallback(s32 chan, s32 result);
    static void setSpeakerShutdownCallback(s32 chan, s32 result);

    void connectAll();
    void disconnectAll();
    bool isDisconnectAllFinished();

private:
    /**
     * @brief Speaker connection task
     */
    struct ConnectTask {
        //! Whether to turn the speaker on or off
        bool on; // at 0x0
        //! Whether the speaker has answered. The callbacks and isTaskFinished
        //! index the queue by remote channel for this member, not by task.
        bool finish; // at 0x1
        //! Frames left until the manager gives up on this task
        u16 timeOut; // at 0x2
        //! Remote channel index
        s32 chan; // at 0x4
    };

    //! Task queue size
    static const int QUEUE_SIZE = 20;
    //! Time that a task may take (in frames)
    static const int TIMEOUT = 180;

private:
    u32 changeBitPlayerToChannel(u32 playerFlag);

    static void setSpeakerSw(s32 chan, bool on);
    void taskSpeakerSw(s32 chan, bool on);
    static bool isTaskFinished(s32 chan);

private:
    //! 1 mutes the remote speakers in setRemoteSend. Nothing sets it. The name
    //! is a guess.
    s32 mMuteRemote; // at 0x14
    u8 unk18;        // not used

    //! Whether the current task is in progress
    bool mIsBusy; // at 0x19
    //! Whether the speakers are disconnected on purpose (disconnectAll)
    bool mIsDisconnected; // at 0x1A

    //! Speaker volume of the console settings (0: speakers off)
    u8 mMasterVolume; // at 0x1B

    //! Cleared when the output of the speaker stops. Nothing raises it, so its
    //! meaning is unknown.
    u32 unk1C[RP_MAX_CONTROLLERS];
    //! The output cannot be enabled while this is not zero. Nothing raises it.
    u32 unk2C[RP_MAX_CONTROLLERS];
    //! Highest value of unk1C so far
    u32 unk3C[RP_MAX_CONTROLLERS];
    //! Cleared with unk1C, but not read
    u32 unk4C[RP_MAX_CONTROLLERS];

    //! Whether each speaker has been initialized
    bool mIsSpeakerSetUp[RP_MAX_CONTROLLERS]; // at 0x5C
    //! Whether each remote is connected, noted while the speakers are
    //! disconnected on purpose. disconnectAll sets all of them. Not read.
    bool mIsSpeakerOn[RP_MAX_CONTROLLERS]; // at 0x60
    //! Whether the output of each speaker was enabled at the last calc
    bool mIsEnabledOutput[RP_MAX_CONTROLLERS]; // at 0x64

    u8 unk68[RP_MAX_CONTROLLERS]; // not used

    //! Speaker connection tasks (ring buffer)
    ConnectTask mTaskQueue[QUEUE_SIZE]; // at 0x6C
    //! Index of the current task, or of the next one when idle
    u32 mTaskFinishCount; // at 0x10C
    //! Index at which the next request goes into the queue
    u32 mTaskRequestCount; // at 0x110

    u32 unk114; // not used
};

//! @}

#endif

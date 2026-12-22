#ifndef RP_AUDIO_SND_ACTOR_2D_H
#define RP_AUDIO_SND_ACTOR_2D_H
#include <Pack/types_pack.h>

#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPAudio/RPSndObject.h>
#include <Pack/RPAudio/RPSndSpeakerMgr.h>
#include <Pack/RPAudio/RPSndUtility.h>

#include <nw4r/snd.h>

#include <revolution/WPAD.h>

//! @addtogroup rp_audio
//! @{

// NOTE: No official symbols exist for this class. Names are guesses.

/**
 * @brief Sound actor without a 3D position
 * @note RPSndActor2D (RPBowSequenceActor.h) has the same functions for eight
 * handles.
 */
template <int N1, int N2>
class TRPSndActor2D : public TRPSndAudioActorBaseWithHandles<N1, N2> {
public:
    TRPSndActor2D(UNKWORD arg0)
        : TRPSndAudioActorBaseWithHandles<N1, N2>(arg0) {}

    virtual void calc() { // at 0x38
        if (this->mVolume.doUpdate()) {
            for (int i = 0; i < this->mHandleCount; i++) {
                if (this->mSoundHandles[i].IsAttachedSound()) {
                    nw4r::snd::SeqSoundHandle handle(&this->mSoundHandles[i]);
                    handle.SetTrackVolume(0xFFFF, this->mVolume.getValue());
                }
            }
        }
    }
    virtual void update() { // at 0x20
        if (this->mVolume.doUpdate()) {
            for (int i = 0; i < this->mHandleCount; i++) {
                if (this->mSoundHandles[i].IsAttachedSound()) {
                    nw4r::snd::SeqSoundHandle handle(&this->mSoundHandles[i]);
                    handle.SetTrackVolume(0xFFFF, this->mVolume.getValue());
                }
            }
        }
    }

    /**
     * @brief Starts a sound in a free handle
     */
    virtual nw4r::snd::SoundHandle* startSound(u32 id) { // at 0x3C
        if (this->mIsSilenced) {
            return NULL;
        }

        nw4r::snd::SoundHandle* pHandle = this->findFreeHandle();
        if (pHandle != NULL) {
            RPSndUtility::getPlayer()->StartSound(pHandle, id);
            this->setHandleVolume(pHandle, 1.0f);
            this->setHandlePitch(pHandle, 1.0f);

            u32 param = getUserParam(id);
            sendRemote(pHandle, param);
            return pHandle;
        }

        return NULL;
    }
    /**
     * @brief Starts a sound in a free handle
     *
     * @param id Sound ID
     * @param remoteFlag Controllers whose speakers play the sound
     */
    virtual nw4r::snd::SoundHandle* startSound(u32 id,
                                               u32 remoteFlag) { // at 0x40
        if (this->mIsSilenced) {
            return NULL;
        }

        nw4r::snd::SoundHandle* pHandle = this->findFreeHandle();
        if (pHandle != NULL) {
            RPSndUtility::getPlayer()->StartSound(pHandle, id);
            this->setHandleVolume(pHandle, 1.0f);
            this->setHandlePitch(pHandle, 1.0f);

            u32 param = getUserParam(id);
            sendRemote(pHandle, param, remoteFlag);
            return pHandle;
        }

        return NULL;
    }
    /**
     * @brief Starts a sound in the specified handle
     */
    virtual nw4r::snd::SoundHandle* startSound(u32 id, int index) { // at 0x44
        if (this->mIsSilenced) {
            return NULL;
        }

        nw4r::snd::SoundHandle* pHandle = this->getStoppedHandle(index);
        if (pHandle != NULL) {
            RPSndUtility::getPlayer()->StartSound(pHandle, id);
            this->setHandleVolume(pHandle, 1.0f);
            this->setHandlePitch(pHandle, 1.0f);

            u32 param = getUserParam(id);
            sendRemote(pHandle, param);
            return pHandle;
        }

        return NULL;
    }

    /**
     * @brief Starts a sound, or keeps it playing for one more frame
     */
    virtual nw4r::snd::SoundHandle* holdSound(unsigned int id) { // at 0x48
        nw4r::snd::SoundHandle* pHandle = this->findHandle(id);
        if (pHandle == NULL) {
            if (this->mIsSilenced) {
                return NULL;
            }
            pHandle = this->findFreeHandle();
        }

        if (pHandle != NULL) {
            RPSndUtility::getPlayer()->HoldSound(pHandle, id);

            u32 param = getUserParam(id);
            sendRemote(pHandle, param);
            return pHandle;
        }

        return NULL;
    }
    virtual nw4r::snd::SoundHandle* holdSound(u32 id) { // at 0x4C
        nw4r::snd::SoundHandle* pHandle = this->findHandle(id);
        if (pHandle == NULL) {
            if (this->mIsSilenced) {
                return NULL;
            }
            pHandle = this->findFreeHandle();
        }

        if (pHandle != NULL) {
            RPSndUtility::getPlayer()->HoldSound(pHandle, id);

            u32 param = getUserParam(id);
            sendRemote(pHandle, param);
            return pHandle;
        }

        return NULL;
    }
    virtual nw4r::snd::SoundHandle* holdSound(const char* pName) { // at 0x50
        u32 id = getSoundId(pName);
        if (id != 0xFFFFFFFF) {
            nw4r::snd::SoundHandle* pHandle = this->findHandle(id);
            if (pHandle == NULL) {
                if (this->mIsSilenced) {
                    return NULL;
                }
                pHandle = this->findFreeHandle();
            }

            if (pHandle != NULL) {
                RPSndUtility::getPlayer()->HoldSound(pHandle, id);

                u32 param = getUserParam(pName);
                sendRemote(pHandle, param);
                return pHandle;
            }
        }

        return NULL;
    }
    virtual nw4r::snd::SoundHandle* holdSound(u32 id,
                                              u32 remoteFlag) { // at 0x54
        nw4r::snd::SoundHandle* pHandle = this->findHandle(id);
        if (pHandle == NULL) {
            if (this->mIsSilenced) {
                return NULL;
            }
            pHandle = this->findFreeHandle();
        }

        if (pHandle != NULL) {
            RPSndUtility::getPlayer()->HoldSound(pHandle, id);

            u32 param = getUserParam(id);
            sendRemote(pHandle, param, remoteFlag);
            return pHandle;
        }

        return NULL;
    }
    virtual nw4r::snd::SoundHandle* holdSound(const char* pName,
                                              u32 remoteFlag) { // at 0x58
        u32 id = getSoundId(pName);
        if (id != 0xFFFFFFFF) {
            nw4r::snd::SoundHandle* pHandle = this->findHandle(id);
            if (pHandle == NULL) {
                if (this->mIsSilenced) {
                    return NULL;
                }
                pHandle = this->findFreeHandle();
            }

            if (pHandle != NULL) {
                RPSndUtility::getPlayer()->HoldSound(pHandle, id);

                u32 param = getUserParam(pName);
                sendRemote(pHandle, param, remoteFlag);
                return pHandle;
            }
        }

        return NULL;
    }

    /**
     * @brief Prepares a sound in a free handle
     */
    virtual nw4r::snd::SoundHandle* prepareSound(u32 id) { // at 0x5C
        if (this->mIsSilenced) {
            return NULL;
        }

        nw4r::snd::SoundHandle* pHandle = this->findFreeHandle();
        if (pHandle != NULL) {
            RPSndUtility::getPlayer()->PrepareSound(pHandle, id);
            this->setHandleVolume(pHandle, 1.0f);
            this->setHandlePitch(pHandle, 1.0f);

            u32 param = getUserParam(id);
            sendRemote(pHandle, param);
            return pHandle;
        }

        return NULL;
    }
    /**
     * @brief Prepares a sound in the specified handle
     */
    virtual nw4r::snd::SoundHandle* prepareSound(u32 id,
                                                 int index) { // at 0x60
        if (this->mIsSilenced) {
            return NULL;
        }

        nw4r::snd::SoundHandle* pHandle = this->getStoppedHandle(index);
        if (pHandle != NULL) {
            RPSndUtility::getPlayer()->PrepareSound(pHandle, id);
            this->setHandleVolume(pHandle, 1.0f);
            this->setHandlePitch(pHandle, 1.0f);

            u32 param = getUserParam(id);
            sendRemote(pHandle, param);
            return pHandle;
        }

        return NULL;
    }

    virtual void stopSound(u32 id, int frames) { // at 0xC
        for (int i = 0; i < this->mHandleCount; i++) {
            if (this->mSoundHandles[i].IsAttachedSound() &&
                id == this->mSoundHandles[i].GetId()) {
                this->mSoundHandles[i].Stop(frames);
            }
        }
    }
    virtual void stopSound(unsigned int id, int frames) { // at 0x10
        for (int i = 0; i < this->mHandleCount; i++) {
            if (this->mSoundHandles[i].IsAttachedSound() &&
                id == this->mSoundHandles[i].GetId()) {
                this->mSoundHandles[i].Stop(frames);
            }
        }
    }
    virtual void stopSound(const char* pName, int frames) { // at 0x14
        u32 id = getSoundId(pName);
        if (id == 0xFFFFFFFF) {
            return;
        }

        for (int i = 0; i < this->mHandleCount; i++) {
            if (this->mSoundHandles[i].IsAttachedSound() &&
                id == this->mSoundHandles[i].GetId()) {
                this->mSoundHandles[i].Stop(frames);
            }
        }
    }
    virtual void stopAllSound(int frames) { // at 0x18
        for (int i = 0; i < this->mHandleCount; i++) {
            if (this->mSoundHandles[i].IsAttachedSound()) {
                this->mSoundHandles[i].Stop(frames);
            }
        }
    }

    virtual void setActorVolume(f32 volume, int frames) { // at 0x1C
        this->mVolume.moveValue(volume, frames);
    }
    virtual f32 getOuterVolume() { // at 0x64
        return this->mVolume.getValue();
    }

private:
    static u32 getSoundId(const char* pName) {
        return RPSndUtility::getPlayer()
            ->GetSoundArchive()
            .ConvertLabelStringToSoundId(pName);
    }

    static u32 getUserParam(u32 id) {
        return RPSndAudioMgr::GetInstance()->getUserParam(
            RPSndUtility::getPlayer()->GetSoundArchive(), id);
    }
    static u32 getUserParam(const char* pName) {
        u32 id = getSoundId(pName);
        u32 param = 0;
        if (id != 0xFFFFFFFF) {
            param = getUserParam(id);
        }

        return param;
    }

    /**
     * @brief Sends a sound to the controller speakers
     *
     * @param pHandle Sound handle
     * @param param User parameter of the sound, with the volumes
     */
    void sendRemote(nw4r::snd::SoundHandle* pHandle, u32 param) {
        if (!(param & 0xFFFF0000)) {
            return;
        }

        f32 mainOut =
            static_cast<f32>(param >> 16 & 0x7F) / WPAD_MAX_SPEAKER_VOLUME;
        f32 muteOut =
            static_cast<f32>(param >> 8 & 0x7F) / WPAD_MAX_SPEAKER_VOLUME;
        f32 remoteOut =
            static_cast<f32>(param >> 24) / WPAD_MAX_SPEAKER_VOLUME;

        RPSndSpeakerMgr::GetInstance()->setRemoteSend(
            pHandle, mRemoteFlag, mainOut, remoteOut, muteOut);
    }
    /**
     * @brief Sends a sound to the speakers of the specified controllers
     *
     * @param pHandle Sound handle
     * @param param User parameter of the sound, with the volumes
     * @param remoteFlag Controllers whose speakers play the sound
     */
    static void sendRemote(nw4r::snd::SoundHandle* pHandle, u32 param,
                           u32 remoteFlag) {
        if (!(param & 0xFFFF0000)) {
            return;
        }

        f32 mainOut =
            static_cast<f32>(param >> 16 & 0x7F) / WPAD_MAX_SPEAKER_VOLUME;
        f32 muteOut =
            static_cast<f32>(param >> 8 & 0x7F) / WPAD_MAX_SPEAKER_VOLUME;
        f32 remoteOut =
            static_cast<f32>(param >> 24) / WPAD_MAX_SPEAKER_VOLUME;

        RPSndSpeakerMgr::GetInstance()->setRemoteSend(
            pHandle, remoteFlag, mainOut, remoteOut, muteOut);
    }

public:
    u32 mRemoteFlag; // Controllers whose speakers play the sounds
};

//! @}

#endif

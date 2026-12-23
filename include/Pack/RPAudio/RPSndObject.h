#ifndef RP_AUDIO_SND_OBJECT_H
#define RP_AUDIO_SND_OBJECT_H
#include <Pack/types_pack.h>

#include <Pack/RPAssert.h>
#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPAudio/RPSndMoveParam.h>
#include <Pack/RPAudio/RPSndSpeakerMgr.h>
#include <Pack/RPAudio/RPSndUtility.h>

#include <egg/audio.h>
#include <egg/core.h>

#include <nw4r/snd.h>
#include <nw4r/ut.h>

//! @addtogroup rp_audio
//! @{

/******************************************************************************
 *
 * RPSndAudioActorBase
 *
 ******************************************************************************/

/**
 * @brief Base class for managed audio actors
 */
class RPSndAudioActorBase : public EGG::Disposer {
    friend class RPSndObjMgr;

public:
    RPSndAudioActorBase(UNKWORD arg0) {
        mIsSilenced = false;
        WORD_0x14 = arg0;
        nw4r::ut::List_Append(&sActorList, this);
    }

    virtual ~RPSndAudioActorBase() { // at 0x8
        nw4r::ut::List_Remove(&sActorList, this);
    }

    virtual void stopSound(u32 id, int frames) = 0;            // at 0xC
    virtual void stopSound(unsigned int id, int frames) = 0;   // at 0x10
    virtual void stopSound(const char* pName, int frames) = 0; // at 0x14
    virtual void stopAllSound(int frames) = 0;                 // at 0x18

    virtual void setActorVolume(f32 volume, int frames) = 0; // at 0x1C
    virtual void update() = 0;                               // at 0x20

    static void initList() {
        NW4R_UT_LIST_INIT(sActorList, RPSndAudioActorBase);
    }

    static nw4r::ut::List& getActorList() {
        return sActorList;
    }

protected:
    bool mIsSilenced;  // at 0x10
    UNKWORD WORD_0x14; // at 0x14

public:
    NW4R_UT_LIST_LINK_DECL(); // at 0x18

protected:
    RPSndMoveValueF32 mVolume; // at 0x20

private:
    static nw4r::ut::List sActorList;
};

/******************************************************************************
 *
 * TRPSndAudioHandles
 *
 ******************************************************************************/

template <int N> class TRPSndAudioHandles {
public:
    TRPSndAudioHandles() {
        mHandleCount = N;
        unkC = N;
    }

    ~TRPSndAudioHandles() {
        mHandleCount = 0;
        unkC = 0;
    }

    virtual f32 getOuterVolume() {
        return 1.0f;
    } // at 0x8

    virtual f32 getOuterPitch() {
        return 1.0f;
    } // at 0xC

    // NOTE: The names of these functions are guesses.

    /**
     * @brief Gets a handle and stops its sound
     *
     * @param index Handle index
     */
    nw4r::snd::SoundHandle* getStoppedHandle(int index) {
#line 159
        EGG_ASSERT(index<mHandleCount);

        if (index < mHandleCount) {
            if (mSoundHandles[index].IsAttachedSound()) {
                mSoundHandles[index].Stop(0);
            }
            return &mSoundHandles[index];
        }
        return NULL;
    }

    /**
     * @brief Gets a handle
     *
     * @param index Handle index
     */
    nw4r::snd::SoundHandle* getHandle(int index) {
#line 172
        EGG_ASSERT(index<mHandleCount);

        if (index < mHandleCount) {
            return &mSoundHandles[index];
        }
        return NULL;
    }

    /**
     * @brief Finds the ID of a sound by its name
     */
    static u32 convertSoundId(const char* pName) {
        // The variable is needed for the register allocation of the callers
        u32 id = RPSndUtility::getPlayer()
                     ->GetSoundArchive()
                     .ConvertLabelStringToSoundId(pName);
        return id;
    }

    /**
     * @brief Finds the handle that plays a sound
     *
     * @param id Sound ID
     */
    nw4r::snd::SoundHandle* findHandle(u32 id) {
        for (int i = 0; i < mHandleCount; i++) {
            if (mSoundHandles[i].IsAttachedSound() &&
                id == mSoundHandles[i].GetId()) {
                return &mSoundHandles[i];
            }
        }
        return NULL;
    }

    /**
     * @brief Finds a handle without a sound
     */
    nw4r::snd::SoundHandle* findFreeHandle() {
        for (int i = 0; i < mHandleCount; i++) {
            if (!mSoundHandles[i].IsAttachedSound()) {
                return &mSoundHandles[i];
            }
        }
        return NULL;
    }

    /**
     * @brief Finds the handle whose sound has the lowest priority
     *
     * @param id Sound that needs a handle
     * @return Handle, or NULL if the new sound has a lower priority
     */
    nw4r::snd::SoundHandle* findLowPriorityHandle(u32 id) {
        int priority;
        int index;
        int i;

        const nw4r::snd::SoundArchive& rArchive =
            RPSndUtility::getPlayer()->GetSoundArchive();

        nw4r::snd::SoundArchive::SoundInfo info;
        rArchive.ReadSoundInfo(mSoundHandles[0].GetId(), &info);
        priority = info.playerPriority;
        index = 0;

        for (i = 1; i < mHandleCount; i++) {
            rArchive.ReadSoundInfo(mSoundHandles[i].GetId(), &info);
            if (priority > info.playerPriority) {
                priority = info.playerPriority;
                index = i;
            }
        }

        rArchive.ReadSoundInfo(id, &info);
        if (priority > info.playerPriority) {
            return &mSoundHandles[index];
        }
        return NULL;
    }

    /**
     * @brief Sets the volume of a handle, scaled by the outer volume
     */
    void setHandleVolume(nw4r::snd::SoundHandle* pHandle, f32 volume) {
        if (pHandle != NULL) {
            pHandle->SetVolume(volume * getOuterVolume(), 0);
        }
    }

    /**
     * @brief Sets the pitch of a handle, scaled by the outer pitch
     */
    void setHandlePitch(nw4r::snd::SoundHandle* pHandle, f32 pitch) {
        if (pHandle != NULL) {
            pHandle->SetPitch(pitch * getOuterPitch());
        }
    }

protected:
    s32 mHandleCount;
    s32 unkC;
    nw4r::snd::SoundHandle mSoundHandles[N];
};

/******************************************************************************
 *
 * TRPSndAudioActorBaseWithHandles
 *
 ******************************************************************************/

template <int N1, int N2>
class TRPSndAudioActorBaseWithHandles : public RPSndAudioActorBase,
                                        public TRPSndAudioHandles<N1 + N2> {
public:
    TRPSndAudioActorBaseWithHandles(UNKWORD arg0) : RPSndAudioActorBase(arg0) {}

    // NOTE: Must be declared here, to match the order of the thunks
    virtual ~TRPSndAudioActorBaseWithHandles() {} // at 0x8

    virtual const nw4r::math::VEC3* get3DPosition(int /* idx */) { // at 0x10
        return NULL;
    }
};

/******************************************************************************
 *
 * TRPSndAudio3DActor
 *
 ******************************************************************************/

template <int N>
class TRPSndAudio3DActor : public EGG::AudioSoundActorBaseWithCamera<N> {
public:
    TRPSndAudio3DActor(nw4r::snd::SoundArchivePlayer& rPlayer) {
        for (int i = 0; i < N; i++) {
#line 375
            EGG_ASSERT(smCommon3DManager[i]);

            mSound3DActors[i] =
                new nw4r::snd::Sound3DActor(rPlayer, *smCommon3DManager[i]);
        }
    }

protected:
    nw4r::snd::Sound3DActor* mSound3DActors[N];
};

/******************************************************************************
 *
 * TRPSndObject
 *
 ******************************************************************************/

/**
 * @brief Sound object with a position for each controller
 * @note Boxing uses it with eight more handles, the other sports with four.
 */
template <int N, int M = N>
class TRPSndObject : public TRPSndAudio3DActor<N>,
                     public TRPSndAudioActorBaseWithHandles<N, M> {
public:
    enum RemoteFlag {
        FLAG_REMOTE_1 = 1 << 0,
        FLAG_REMOTE_2 = 1 << 1,
        FLAG_REMOTE_3 = 1 << 2,
        FLAG_REMOTE_4 = 1 << 3,

        FLAG_REMOTE_ALL =
            FLAG_REMOTE_1 | FLAG_REMOTE_2 | FLAG_REMOTE_3 | FLAG_REMOTE_4
    };

public:
    TRPSndObject(nw4r::snd::SoundArchivePlayer& rPlayer,
                 nw4r::snd::Sound3DManager& /* rManager */,
                 u32 remoteFlag = FLAG_REMOTE_ALL)
        : TRPSndAudio3DActor<N>(rPlayer),
          TRPSndAudioActorBaseWithHandles<N, M>(0),
          BOOL_0x7C(false),
          mRemoteFlag(remoteFlag) {}

    /**
     * @brief Sets the remote speakers for sounds without their own flags
     */
    void setRemoteFlag(u32 remoteFlag) {
        mRemoteFlag = remoteFlag;
    }

    // The offsets are in the vtable of this class. The tables of the base
    // classes come first.

    virtual ~TRPSndObject() {} // at 0x40

    virtual const nw4r::math::VEC3* get3DPosition(int idx) { // at 0x44
        return &this->mSound3DActors[idx]->GetPosition();
    }

    virtual void set3DPosition(const nw4r::math::VEC3& rPos) { // at 0x48
        for (int i = 0; i < N; i++) {
            this->mSound3DActors[i]->SetPosition(rPos);
        }
    }

    virtual void update() { // at 0x4C
        if (this->mVolume.doUpdate()) {
            for (int i = 0; i < this->mHandleCount; i++) {
                if (this->mSoundHandles[i].IsAttachedSound()) {
                    nw4r::snd::SeqSoundHandle handle(&this->mSoundHandles[i]);
                    handle.SetTrackVolume(0xFFFF, this->mVolume.getValue());
                }
            }
        }
    }

    virtual nw4r::snd::SoundHandle*
    startSoundWithRemotePlayer(u32 id, u32 remoteFlag, int actor) { // at 0x50
        if (this->mIsSilenced) {
            return NULL;
        }
        RPSndAudioMgr::GetInstance()->getPlayer().IsAvailable();

        nw4r::snd::SoundHandle* pHandle = NULL;
        if (!BOOL_0x7C) {
            pHandle = this->findHandle(id);
        }
        if (pHandle == NULL) {
            pHandle = this->findFreeHandle();
        }
        if (pHandle == NULL) {
            pHandle = this->findLowPriorityHandle(id);
        }
        if (pHandle != NULL) {
            startHandleWithRemotePlayer(pHandle, id, remoteFlag, actor);
            return pHandle;
        }
        return NULL;
    }

    virtual nw4r::snd::SoundHandle*
    startSoundWithRemotePlayer(unsigned int id, u32 remoteFlag, int actor) {
        // at 0x54
        if (this->mIsSilenced) {
            return NULL;
        }
        RPSndAudioMgr::GetInstance()->getPlayer().IsAvailable();

        nw4r::snd::SoundHandle* pHandle = NULL;
        if (!BOOL_0x7C) {
            pHandle = this->findHandle(id);
        }
        if (pHandle == NULL) {
            pHandle = this->findFreeHandle();
        }
        if (pHandle == NULL) {
            pHandle = this->findLowPriorityHandle(id);
        }
        if (pHandle != NULL) {
            startHandleWithRemotePlayer(pHandle, id, remoteFlag, actor);
            return pHandle;
        }
        return NULL;
    }

    virtual nw4r::snd::SoundHandle*
    startSoundWithRemotePlayer(const char* pName, u32 remoteFlag, int actor) {
        // at 0x58
        if (this->mIsSilenced) {
            return NULL;
        }
        RPSndAudioMgr::GetInstance()->getPlayer().IsAvailable();
        u32 id = this->convertSoundId(pName);
        if (id != nw4r::snd::SoundArchive::INVALID_ID) {
            nw4r::snd::SoundHandle* pHandle = NULL;
            if (!BOOL_0x7C) {
                pHandle = this->findHandle(id);
            }
            if (pHandle == NULL) {
                pHandle = this->findFreeHandle();
            }
            if (pHandle == NULL) {
                pHandle = this->findLowPriorityHandle(id);
            }
            if (pHandle != NULL) {
                startHandleWithRemotePlayer(pHandle, id, remoteFlag, actor);
                return pHandle;
            }
        }
        return NULL;
    }

    virtual nw4r::snd::SoundHandle* startSound(u32 id, int actor) { // at 0x5C
        if (this->mIsSilenced) {
            return NULL;
        }
        RPSndAudioMgr::GetInstance()->getPlayer().IsAvailable();

        nw4r::snd::SoundHandle* pHandle = NULL;
        if (!BOOL_0x7C) {
            pHandle = this->findHandle(id);
        }
        if (pHandle == NULL) {
            pHandle = this->findFreeHandle();
        }
        if (pHandle == NULL) {
            pHandle = this->findLowPriorityHandle(id);
        }
        if (pHandle != NULL) {
            startHandle(pHandle, id, actor);
            return pHandle;
        }
        return NULL;
    }

    virtual nw4r::snd::SoundHandle* startSound(unsigned int id, int actor) {
        // at 0x60
        if (this->mIsSilenced) {
            return NULL;
        }
        RPSndAudioMgr::GetInstance()->getPlayer().IsAvailable();

        nw4r::snd::SoundHandle* pHandle = NULL;
        if (!BOOL_0x7C) {
            pHandle = this->findHandle(id);
        }
        if (pHandle == NULL) {
            pHandle = this->findFreeHandle();
        }
        if (pHandle == NULL) {
            pHandle = this->findLowPriorityHandle(id);
        }
        if (pHandle != NULL) {
            startHandle(pHandle, id, actor);
            return pHandle;
        }
        return NULL;
    }

    virtual nw4r::snd::SoundHandle* startSoundIndex(u32 id, int index,
                                                    int actor) { // at 0x64
        if (this->mIsSilenced) {
            return NULL;
        }
        RPSndAudioMgr::GetInstance()->getPlayer().IsAvailable();

        nw4r::snd::SoundHandle* pHandle = this->getStoppedHandle(index);
        if (pHandle != NULL) {
            startHandle(pHandle, id, actor);
            return pHandle;
        }
        return NULL;
    }

    virtual nw4r::snd::SoundHandle* startSound(const char* pName, int actor) {
        // at 0x68
        if (this->mIsSilenced) {
            return NULL;
        }
        RPSndAudioMgr::GetInstance()->getPlayer().IsAvailable();
        u32 id = this->convertSoundId(pName);
        if (id != nw4r::snd::SoundArchive::INVALID_ID) {
            nw4r::snd::SoundHandle* pHandle = NULL;
            if (!BOOL_0x7C) {
                pHandle = this->findHandle(id);
            }
            if (pHandle == NULL) {
                pHandle = this->findFreeHandle();
            }
            if (pHandle == NULL) {
                pHandle = this->findLowPriorityHandle(id);
            }
            if (pHandle != NULL) {
                startHandle(pHandle, id, actor);
                return pHandle;
            }
        }
        return NULL;
    }

    virtual nw4r::snd::SoundHandle* startSoundIndex(const char* pName,
                                                    int index, int actor) {
        // at 0x6C
        if (this->mIsSilenced) {
            return NULL;
        }
        RPSndAudioMgr::GetInstance()->getPlayer().IsAvailable();
        u32 id = this->convertSoundId(pName);
        if (id != nw4r::snd::SoundArchive::INVALID_ID) {
            nw4r::snd::SoundHandle* pHandle = this->getStoppedHandle(index);
            if (pHandle != NULL) {
                startHandle(pHandle, id, actor);
                return pHandle;
            }
        }
        return NULL;
    }

    virtual nw4r::snd::SoundHandle* holdSoundWithRemotePlayer(u32 id,
                                                              u32 remoteFlag,
                                                              int actor) {
        // at 0x70
        nw4r::snd::SoundHandle* pHandle = this->findHandle(id);
        if (pHandle == NULL) {
            if (this->mIsSilenced) {
                return NULL;
            }
            pHandle = this->findFreeHandle();
        }
        if (pHandle != NULL) {
            holdHandleWithRemotePlayer(pHandle, id, remoteFlag, actor);
            return pHandle;
        }
        return NULL;
    }

    virtual nw4r::snd::SoundHandle* holdSoundWithRemotePlayer(unsigned int id,
                                                              u32 remoteFlag,
                                                              int actor) {
        // at 0x74
        nw4r::snd::SoundHandle* pHandle = this->findHandle(id);
        if (pHandle == NULL) {
            if (this->mIsSilenced) {
                return NULL;
            }
            pHandle = this->findFreeHandle();
        }
        if (pHandle != NULL) {
            holdHandleWithRemotePlayer(pHandle, id, remoteFlag, actor);
            return pHandle;
        }
        return NULL;
    }

    virtual nw4r::snd::SoundHandle* holdSoundWithRemotePlayer(const char* pName,
                                                              u32 remoteFlag,
                                                              int actor) {
        // at 0x78
        u32 id = this->convertSoundId(pName);
        if (id != nw4r::snd::SoundArchive::INVALID_ID) {
            nw4r::snd::SoundHandle* pHandle = this->findHandle(id);
            if (pHandle == NULL) {
                if (this->mIsSilenced) {
                    return NULL;
                }
                pHandle = this->findFreeHandle();
            }
            if (pHandle != NULL) {
                holdHandleWithRemotePlayer(pHandle, id, remoteFlag, actor);
                return pHandle;
            }
        }
        return NULL;
    }

    virtual nw4r::snd::SoundHandle* holdSound(u32 id, int actor) { // at 0x7C
        nw4r::snd::SoundHandle* pHandle = this->findHandle(id);
        if (pHandle == NULL) {
            if (this->mIsSilenced) {
                return NULL;
            }
            pHandle = this->findFreeHandle();
        }
        if (pHandle != NULL) {
            holdHandle(pHandle, id, actor);
            return pHandle;
        }
        return NULL;
    }

    virtual nw4r::snd::SoundHandle* holdSound(unsigned int id, int actor) {
        // at 0x80
        nw4r::snd::SoundHandle* pHandle = this->findHandle(id);
        if (pHandle == NULL) {
            if (this->mIsSilenced) {
                return NULL;
            }
            pHandle = this->findFreeHandle();
        }
        if (pHandle != NULL) {
            holdHandle(pHandle, id, actor);
            return pHandle;
        }
        return NULL;
    }

    virtual nw4r::snd::SoundHandle* holdSoundIndex(u32 id, int index, int actor) {
        // at 0x84
        nw4r::snd::SoundHandle* pHandle = this->getHandle(index);
        if (pHandle != NULL) {
            holdHandle(pHandle, id, actor);
            return pHandle;
        }
        return NULL;
    }

    virtual nw4r::snd::SoundHandle* holdSound(const char* pName, int actor) {
        // at 0x88
        u32 id = this->convertSoundId(pName);
        if (id != nw4r::snd::SoundArchive::INVALID_ID) {
            nw4r::snd::SoundHandle* pHandle = this->findHandle(id);
            if (pHandle == NULL) {
                if (this->mIsSilenced) {
                    return NULL;
                }
                pHandle = this->findFreeHandle();
            }
            if (pHandle != NULL) {
                holdHandle(pHandle, id, actor);
                return pHandle;
            }
        }
        return NULL;
    }

    virtual nw4r::snd::SoundHandle* holdSoundIndex(const char* pName, int index,
                                                   int actor) { // at 0x8C
        u32 id = this->convertSoundId(pName);
        if (id != nw4r::snd::SoundArchive::INVALID_ID) {
            nw4r::snd::SoundHandle* pHandle = this->getHandle(index);
            if (pHandle != NULL) {
                holdHandle(pHandle, id, actor);
                return pHandle;
            }
        }
        return NULL;
    }

    virtual nw4r::snd::SoundHandle* prepareSound(u32 id, int actor) { // at 0x90
        if (this->mIsSilenced) {
            return NULL;
        }

        nw4r::snd::SoundHandle* pHandle = NULL;
        if (!BOOL_0x7C) {
            pHandle = this->findHandle(id);
        }
        if (pHandle == NULL) {
            pHandle = this->findFreeHandle();
        }
        if (pHandle == NULL) {
            pHandle = this->findLowPriorityHandle(id);
        }
        if (pHandle != NULL) {
            prepareHandle(pHandle, id, actor);
            return pHandle;
        }
        return NULL;
    }

    virtual nw4r::snd::SoundHandle* prepareSound(unsigned int id, int actor) {
        // at 0x94
        if (this->mIsSilenced) {
            return NULL;
        }

        nw4r::snd::SoundHandle* pHandle = NULL;
        if (!BOOL_0x7C) {
            pHandle = this->findHandle(id);
        }
        if (pHandle == NULL) {
            pHandle = this->findFreeHandle();
        }
        if (pHandle == NULL) {
            pHandle = this->findLowPriorityHandle(id);
        }
        if (pHandle != NULL) {
            prepareHandle(pHandle, id, actor);
            return pHandle;
        }
        return NULL;
    }

    virtual nw4r::snd::SoundHandle* prepareSoundIndex(u32 id, int index,
                                                      int actor) { // at 0x98
        if (this->mIsSilenced) {
            return NULL;
        }

        nw4r::snd::SoundHandle* pHandle = this->getStoppedHandle(index);
        if (pHandle != NULL) {
            prepareHandle(pHandle, id, actor);
            return pHandle;
        }
        return NULL;
    }

    virtual nw4r::snd::SoundHandle* prepareSound(const char* pName, int actor) {
        // at 0x9C
        if (this->mIsSilenced) {
            return NULL;
        }
        u32 id = this->convertSoundId(pName);
        if (id != nw4r::snd::SoundArchive::INVALID_ID) {
            nw4r::snd::SoundHandle* pHandle = NULL;
            if (!BOOL_0x7C) {
                pHandle = this->findHandle(id);
            }
            if (pHandle == NULL) {
                pHandle = this->findFreeHandle();
            }
            if (pHandle == NULL) {
                pHandle = this->findLowPriorityHandle(id);
            }
            if (pHandle != NULL) {
                prepareHandle(pHandle, id, actor);
                return pHandle;
            }
        }
        return NULL;
    }

    // NOTE: Must be an overload of prepareSound, to match the function order
    virtual nw4r::snd::SoundHandle* prepareSound(const char* pName, int index,
                                                 int actor) { // at 0xA0
        if (this->mIsSilenced) {
            return NULL;
        }
        u32 id = this->convertSoundId(pName);
        if (id != nw4r::snd::SoundArchive::INVALID_ID) {
            nw4r::snd::SoundHandle* pHandle = this->getStoppedHandle(index);
            if (pHandle != NULL) {
                prepareHandle(pHandle, id, actor);
                return pHandle;
            }
        }
        return NULL;
    }

    virtual void stopSound(u32 id, int frames) { // at 0xA4
        for (int i = 0; i < this->mHandleCount; i++) {
            if (this->mSoundHandles[i].IsAttachedSound() &&
                id == this->mSoundHandles[i].GetId()) {
                this->mSoundHandles[i].Stop(frames);
            }
        }
    }

    virtual void stopSound(unsigned int id, int frames) { // at 0xA8
        for (int i = 0; i < this->mHandleCount; i++) {
            if (this->mSoundHandles[i].IsAttachedSound() &&
                id == this->mSoundHandles[i].GetId()) {
                this->mSoundHandles[i].Stop(frames);
            }
        }
    }

    virtual void stopSound(const char* pName, int frames) { // at 0xAC
        u32 id = this->convertSoundId(pName);
        if (id != nw4r::snd::SoundArchive::INVALID_ID) {
            for (int i = 0; i < this->mHandleCount; i++) {
                if (this->mSoundHandles[i].IsAttachedSound() &&
                    id == this->mSoundHandles[i].GetId()) {
                    this->mSoundHandles[i].Stop(frames);
                }
            }
        }
    }

    virtual void stopAllSound(int frames) { // at 0xB0
        for (int i = 0; i < this->mHandleCount; i++) {
            if (this->mSoundHandles[i].IsAttachedSound()) {
                this->mSoundHandles[i].Stop(frames);
            }
        }
    }

    virtual void setActorVolume(f32 volume, int frames) { // at 0xB4
        this->mVolume.moveValue(volume, frames);
    }

    virtual f32 getOuterVolume() { // at 0xB8
        return this->mVolume.getValue();
    }

    virtual void startHandle(nw4r::snd::SoundHandle* pHandle, u32 id, int actor) {
        // at 0xBC
        if (pHandle->IsAttachedSound()) {
            pHandle->Stop(0);
        }
        this->mSound3DActors[actor]->StartSound(pHandle, id);
        setRemoteSend(pHandle, id, mRemoteFlag);
    }

    virtual void holdHandle(nw4r::snd::SoundHandle* pHandle, u32 id, int actor) {
        // at 0xC0
        this->mSound3DActors[actor]->HoldSound(pHandle, id);
        setRemoteSend(pHandle, id, mRemoteFlag);
    }

    virtual void prepareHandle(nw4r::snd::SoundHandle* pHandle, u32 id,
                               int actor) { // at 0xC4
        if (pHandle->IsAttachedSound()) {
            pHandle->Stop(0);
        }
        this->mSound3DActors[actor]->PrepareSound(pHandle, id);
        setRemoteSend(pHandle, id, mRemoteFlag);
    }

    virtual void startHandleWithRemotePlayer(nw4r::snd::SoundHandle* pHandle,
                                             u32 id, u32 remoteFlag, int actor) {
        // at 0xC8
        if (pHandle->IsAttachedSound()) {
            pHandle->Stop(0);
        }
        this->mSound3DActors[actor]->StartSound(pHandle, id);
        setRemoteSend(pHandle, id, remoteFlag);
    }

    virtual void holdHandleWithRemotePlayer(nw4r::snd::SoundHandle* pHandle,
                                            u32 id, u32 remoteFlag, int actor) {
        // at 0xCC
        this->mSound3DActors[actor]->HoldSound(pHandle, id);
        setRemoteSend(pHandle, id, remoteFlag);
    }

private:
    /**
     * @brief Sends a sound to the remote speakers, if its user parameter says so
     */
    void setRemoteSend(nw4r::snd::SoundHandle* pHandle, u32 id,
                       const u32& rRemoteFlag) {
        u32 param = RPSndAudioMgr::GetInstance()->getUserParam(
            RPSndUtility::getPlayer()->GetSoundArchive(), id);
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
            pHandle, rRemoteFlag, mainOut, remoteOut, muteOut);
    }

protected:
    bool BOOL_0x7C;  // at 0x7C, never reuses the handle of the same sound
    u32 mRemoteFlag; // at 0x80
};

//! Shorthand for default specialization
typedef TRPSndObject<RP_MAX_CONTROLLERS> RPSndObject;

/******************************************************************************
 *
 * RPSndObjMgr
 *
 ******************************************************************************/

/**
 * @brief Sound object/actor manager
 */
class RPSndObjMgr {
public:
    /**
     * @brief Fades out all active sounds in the specified number of frames
     *
     * @param frames Fade out time
     */
    static void stopAllActorSound(int frames);

    /**
     * @brief Updates the state of all active sounds
     */
    static void update() {
        RP_NW4R_LIST_FOREACH (RPSndAudioActorBase, it,
                              RPSndAudioActorBase::sActorList) {
            if (it->mVolume.getFrame() > 0) {
                it->update();
            }
        }
    }
};

//! @}

#endif

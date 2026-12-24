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
 * @brief Base class of the sound actors
 *
 * An actor plays the sounds of one thing in the game, like a player, a ball or
 * the crowd. All actors are in one list, so that RPSndObjMgr can fade their
 * volumes and stop their sounds.
 */
class RPSndAudioActorBase : public EGG::Disposer {
    friend class RPSndObjMgr;

public:
    /**
     * @brief Constructor
     *
     * @param arg0 0 for an actor with a position, 1 for one without. Not used.
     */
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
    //! Keeps new sounds from starting. Nothing sets it.
    bool mIsSilenced; // at 0x10
    //! Argument of the constructor. Not read.
    UNKWORD WORD_0x14; // at 0x14

public:
    NW4R_UT_LIST_LINK_DECL(); // at 0x18

protected:
    //! Volume of the actor (setActorVolume)
    RPSndMoveValueF32 mVolume; // at 0x20

private:
    //! List of all actors
    static nw4r::ut::List sActorList;
};

/******************************************************************************
 *
 * TRPSndAudioHandles
 *
 ******************************************************************************/

/**
 * @brief The sound handles of an actor, and the functions that choose one
 *
 * An actor can play one sound with each of its N handles.
 */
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

    /**
     * @brief Gets the factor that setHandleVolume applies to a volume
     */
    virtual f32 getOuterVolume() {
        return 1.0f;
    } // at 0x8

    /**
     * @brief Gets the factor that setHandlePitch applies to a pitch
     */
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
     *
     * @return Sound ID, or INVALID_ID if there is no such sound
     */
    static u32 convertSoundId(const char* pName) {
        // MATCH: Without the variable, the registers of the callers change
        u32 id = RPSndUtility::getPlayer()
                     ->GetSoundArchive()
                     .ConvertLabelStringToSoundId(pName);
        return id;
    }

    /**
     * @brief Finds the first handle that plays a sound
     *
     * @param id Sound ID
     * @return Handle, or NULL if the sound does not play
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
     *
     * @return Handle, or NULL if all of them are in use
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
     * @brief Finds the handle whose sound has the lowest priority, for a new
     * sound. All handles must be in use.
     *
     * A higher number is more important.
     *
     * @bug The last comparison is the wrong way around. A sound does not start
     * when it is as important as the least important one that plays, or more.
     * One that is less important than all of them replaces that sound. The
     * player does not hear this: the objects that could fill all their handles
     * play only sounds of the same priority (64). There a new sound does not
     * start, whichever way the comparison goes.
     *
     * @param id Sound that needs a handle
     * @return Handle, or NULL if the new sound is as important as the one that
     * plays there, or more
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
    s32 unkC; // set to the handle count, not read
    nw4r::snd::SoundHandle mSoundHandles[N];
};

/******************************************************************************
 *
 * TRPSndAudioActorBaseWithHandles
 *
 ******************************************************************************/

/**
 * @brief Sound actor with N1 + N2 handles
 */
template <int N1, int N2>
class TRPSndAudioActorBaseWithHandles : public RPSndAudioActorBase,
                                        public TRPSndAudioHandles<N1 + N2> {
public:
    TRPSndAudioActorBaseWithHandles(UNKWORD arg0) : RPSndAudioActorBase(arg0) {}

    // NOTE: Must be declared here, to match the order of the thunks
    virtual ~TRPSndAudioActorBaseWithHandles() {} // at 0x8

    /**
     * @brief Gets the position of the sounds, or NULL for an actor without one
     */
    virtual const nw4r::math::VEC3* get3DPosition(int /* idx */) { // at 0x10
        return NULL;
    }
};

/******************************************************************************
 *
 * TRPSndAudio3DActor
 *
 ******************************************************************************/

/**
 * @brief The nw4r sound actors of an object with a position, one for each of
 * the N cameras
 */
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
 * @brief Sound object with a position in the scene
 *
 * It is at the same place for all N cameras. The "actor" argument chooses the
 * camera that hears a sound, for the split screen.
 *
 * It has N + M handles, one for each sound that plays at the same time. Boxing
 * has 12 of them, the other sports eight. The functions that start a sound
 * choose its handle, except for the "Index" versions, where the caller does.
 *
 * A sound can also go to the remote speakers, with the volumes in its user
 * parameter (see RPSndAudioMgr). The "WithRemotePlayer" versions take the
 * players that hear it. The others use setRemoteFlag.
 */
template <int N, int M = N>
class TRPSndObject : public TRPSndAudio3DActor<N>,
                     public TRPSndAudioActorBaseWithHandles<N, M> {
public:
    /**
     * @brief Players that hear a sound on their remote
     */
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
          mIsAllowOverlap(false),
          mRemoteFlag(remoteFlag) {}

    /**
     * @brief Sets the remote speakers for sounds without their own flags
     *
     * @param remoteFlag Players that hear the sounds (RemoteFlag bits)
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

    /**
     * @brief Moves the volume of the actor on, and applies it to the sequences
     * that play. Other kinds of sound keep their volume.
     */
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

    /**
     * @brief Starts a sound, or starts it over if it already plays
     *
     * With all handles in use, findLowPriorityHandle decides.
     *
     * @param id Sound ID
     * @param remoteFlag Players that hear it on their remote (RemoteFlag bits)
     * @param actor Camera that hears the sound
     * @return Handle, or NULL if there is none for the sound
     */
    virtual nw4r::snd::SoundHandle*
    startSoundWithRemotePlayer(u32 id, u32 remoteFlag, int actor) { // at 0x50
        if (this->mIsSilenced) {
            return NULL;
        }
        // The result is not used here and in the functions below
        RPSndAudioMgr::GetInstance()->getPlayer().IsAvailable();

        nw4r::snd::SoundHandle* pHandle = NULL;
        if (!mIsAllowOverlap) {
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
        if (!mIsAllowOverlap) {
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
            if (!mIsAllowOverlap) {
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

    /**
     * @brief Starts a sound, or starts it over if it already plays
     *
     * With all handles in use, findLowPriorityHandle decides.
     *
     * @param id Sound ID
     * @param actor Camera that hears the sound
     * @return Handle, or NULL if there is none for the sound
     */
    virtual nw4r::snd::SoundHandle* startSound(u32 id, int actor) { // at 0x5C
        if (this->mIsSilenced) {
            return NULL;
        }
        RPSndAudioMgr::GetInstance()->getPlayer().IsAvailable();

        nw4r::snd::SoundHandle* pHandle = NULL;
        if (!mIsAllowOverlap) {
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
        if (!mIsAllowOverlap) {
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

    /**
     * @brief Stops the sound of a handle and starts another one in it
     *
     * @param id Sound ID
     * @param index Handle index
     * @param actor Camera that hears the sound
     */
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
            if (!mIsAllowOverlap) {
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

    /**
     * @brief Keeps a sound playing, and starts it if needed
     *
     * The sound stops when it is not held again in the next frame. It does not
     * start when all handles are in use.
     *
     * @param id Sound ID
     * @param remoteFlag Players that hear it on their remote (RemoteFlag bits)
     * @param actor Camera that hears the sound
     * @return Handle, or NULL if there is none for the sound
     */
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

    /**
     * @brief Keeps a sound playing, and starts it if needed
     *
     * The sound stops when it is not held again in the next frame. It does not
     * start when all handles are in use.
     *
     * @param id Sound ID
     * @param actor Camera that hears the sound
     * @return Handle, or NULL if there is none for the sound
     */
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

    /**
     * @brief Keeps a sound playing in the specified handle, and starts it if
     * needed. mIsSilenced has no effect here.
     *
     * @param id Sound ID
     * @param index Handle index
     * @param actor Camera that hears the sound
     */
    virtual nw4r::snd::SoundHandle* holdSoundIndex(u32 id, int index,
                                                   int actor) { // at 0x84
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

    /**
     * @brief Prepares a sound, but does not start it. The caller does that with
     * SoundHandle::StartPrepared.
     *
     * With all handles in use, findLowPriorityHandle decides.
     *
     * @param id Sound ID
     * @param actor Camera that hears the sound
     * @return Handle, or NULL if there is none for the sound
     */
    virtual nw4r::snd::SoundHandle* prepareSound(u32 id, int actor) { // at 0x90
        if (this->mIsSilenced) {
            return NULL;
        }

        nw4r::snd::SoundHandle* pHandle = NULL;
        if (!mIsAllowOverlap) {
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
        if (!mIsAllowOverlap) {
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

    /**
     * @brief Stops the sound of a handle and prepares another one in it
     *
     * @param id Sound ID
     * @param index Handle index
     * @param actor Camera that hears the sound
     */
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
            if (!mIsAllowOverlap) {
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

    // MATCH: Must be an overload of prepareSound, not named prepareSoundIndex.
    // Otherwise the order of the functions changes.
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

    /**
     * @brief Stops a sound in all handles that play it
     *
     * @param id Sound ID
     * @param frames Fade out length
     */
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

    // The functions above start, hold and prepare their sounds with these ones

    virtual void startHandle(nw4r::snd::SoundHandle* pHandle, u32 id,
                             int actor) { // at 0xBC
        if (pHandle->IsAttachedSound()) {
            pHandle->Stop(0);
        }
        this->mSound3DActors[actor]->StartSound(pHandle, id);
        setRemoteSend(pHandle, id, mRemoteFlag);
    }

    virtual void holdHandle(nw4r::snd::SoundHandle* pHandle, u32 id,
                            int actor) { // at 0xC0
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
                                             u32 id, u32 remoteFlag,
                                             int actor) { // at 0xC8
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
     * @brief Sends a sound to the remote speakers, if its user parameter says
     * so
     *
     * @param pHandle Handle of the sound
     * @param id Sound ID
     * @param rRemoteFlag Players that hear it on their remote (RemoteFlag bits)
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
    //! Lets a sound start again in another handle while it plays, instead of
    //! starting over in the same one. Nothing sets it. The name is a guess.
    bool mIsAllowOverlap; // at 0x7C
    //! Players that hear the sounds on their remote (RemoteFlag bits)
    u32 mRemoteFlag; // at 0x80
};

//! Sound object with the usual eight handles
typedef TRPSndObject<RP_MAX_CONTROLLERS> RPSndObject;

/******************************************************************************
 *
 * RPSndObjMgr
 *
 ******************************************************************************/

/**
 * @brief Functions for all sound actors at once. RPSndAudioMgr updates them.
 */
class RPSndObjMgr {
public:
    static void stopAllActorSound(int frames);

    /**
     * @brief Updates the actors whose volume is moving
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

#ifndef RP_UTILITY_REPLAY_H
#define RP_UTILITY_REPLAY_H
#include <Pack/types_pack.h>

#include <nw4r/math.h>

#include <revolution/MTX.h>

//! @addtogroup rp_utility
//! @{

// NOTE: No official symbols exist for these classes. Names are guesses.

/**
 * @brief Pose of one thing in one frame
 * @details Rotation and position are fixed point numbers with 1/64 as the unit.
 * The position can go from -512 to 512.
 */
struct RPUtlMotionKey {
    u16 id;   // at 0x0, chosen by the user, 0xFFFF for an empty key
    s8 qx;    // at 0x2
    s8 qy;    // at 0x3
    s8 qz;    // at 0x4
    s8 qw;    // at 0x5
    u16 tx;   // at 0x6, holds an s16, as do the next two
    u16 ty;   // at 0x8
    u16 tz;   // at 0xA
    u32 data; // at 0xC, meaning depends on the id

    RPUtlMotionKey();
    void GetMtx(Mtx mtx) const;

    void Clear() {
        id = 0xFFFF;
        qx = qy = qz = qw = 0;
        tx = ty = tz = 0;
        data = 0;
    }
};

/**
 * @brief Base of the frame storage: a list of key arrays, one per frame
 */
class RPUtlMotionKeyBuffer {
public:
    u16 mFrameNum;              // at 0x0
    RPUtlMotionKey** mppFrames; // at 0x4
    // vtable                   // at 0x8

public:
    RPUtlMotionKeyBuffer(u16 frameNum) DECOMP_DONT_INLINE;
    virtual ~RPUtlMotionKeyBuffer(); // at 0x8
    virtual void Copy(RPUtlMotionKey** ppDst,
                      RPUtlMotionKey** ppSrc) = 0;   // at 0xC
    virtual void Set(RPUtlMotionKey** ppDst,
                     RPUtlMotionKey** ppSrc) = 0;    // at 0x10
    virtual void Clear(RPUtlMotionKey** ppKeys) = 0; // at 0x14
};

/**
 * @brief Frame storage where every frame has the same number of keys
 */
class RPUtlMotionKeyFrames : public RPUtlMotionKeyBuffer {
public:
    RPUtlMotionKeyFrames(u16 frameNum, int keyNum)
        : RPUtlMotionKeyBuffer(frameNum), mKeyNum(keyNum) {
        u16 i = 0;
        do {
            mppFrames[i] = new RPUtlMotionKey[keyNum];
        } while (++i < mFrameNum);
    }

    virtual ~RPUtlMotionKeyFrames(); // at 0x8
    virtual void Copy(RPUtlMotionKey** ppDst,
                      RPUtlMotionKey** ppSrc);   // at 0xC
    virtual void Set(RPUtlMotionKey** ppDst,
                     RPUtlMotionKey** ppSrc);    // at 0x10
    virtual void Clear(RPUtlMotionKey** ppKeys); // at 0x14

    int mKeyNum; // at 0xC
};

/**
 * @brief Records poses frame by frame and plays them back
 * @details RPTnsReplay, the replay of Tennis, derives from it.
 *
 * The frames are a ring: mStart is the oldest frame and mEnd is the one behind
 * the newest. Both are equal when there is none, so the ring holds one frame
 * less than it has. While it records, the user adds the poses of a frame with
 * AddKey, and Update stores them. During playback ApplyKey gets every pose of a
 * frame.
 */
class RPUtlMotionRecorder {
public:
    enum EState { STATE_RECORD, STATE_PLAY, STATE_STOP };

    RPUtlMotionRecorder(u16 frameNum, int keyNum);
    virtual void ApplyKey(u16 id, Mtx mtx, u32 data); // at 0x8

    void Reset();
    void Update();
    void AddKey(u16 id, const Mtx mtx, u32 data);
    /**
     * @brief Adds a pose without a rotation, that of the key is undefined
     */
    void AddKey(u16 id, const nw4r::math::VEC3& rPos, u32 data) {
        Mtx mtx;
        mtx[0][3] = rPos.x;
        mtx[1][3] = rPos.y;
        mtx[2][3] = rPos.z;
        AddKey(id, mtx, data);
    }
    void SeekLast();
    bool SeekKey(u16 id);
    void Play();
    void StartRecord();
    void Stop();
    bool IsLastFrame();
    void SetSpeed(f32 speed);
    void Advance(f32 delta);
    void Seek(f32 delta);

    u16 GetFrameNum() const {
        return mFrameNum;
    }
    u16 GetEnd() const {
        return mEnd;
    }
    f32 GetFrame() const {
        return mFrame;
    }
    int GetState() const {
        return mState;
    }

protected:
    /**
     * @brief Gets the frame before another one in the ring
     */
    u16 Prev(u16 frame) {
        int prev = frame - 1;
        if (prev < 0) {
            prev += mFrameNum;
        }
        return prev;
    }

    /**
     * @brief Gets the frame after another one in the ring
     */
    u16 Next(u16 frame) {
        int next = frame + 1;
        if (next > mFrameNum - 1) {
            next -= mFrameNum;
        }
        return next;
    }

    /**
     * @brief Passes all keys of a frame to ApplyKey
     */
    void ApplyFrame(RPUtlMotionKey** ppKeys) {
        int i = mKeyNum - 1;
        do {
            RPUtlMotionKey* pKey = &(*ppKeys)[i];
            if (pKey->id != 0xFFFF) {
                Mtx mtx;
                pKey->GetMtx(mtx);
                ApplyKey(pKey->id, mtx, pKey->data);
            }
        } while (--i >= 0);
    }

    /**
     * @brief Forgets the keys that were added in this frame
     */
    void ClearCurrent() {
        int i = mKeyNum - 1;
        do {
            mpCurrent[i].Clear();
        } while (--i >= 0);

        mAddNum = 0;
    }

    u16 mFrameNum; // at 0x4
    u16 mStart;    // at 0x6
    u16 mEnd;      // at 0x8
    f32 mFrame;    // at 0xC, playback position in the ring
    f32 mSpeed;    // at 0x10, frames per update, negative to play backward
    int mState;    // at 0x14, see EState
    BOOL mLoop;    // at 0x18, whether to overwrite the oldest frame when full
    RPUtlMotionKeyFrames* mpFrames; // at 0x1C
    RPUtlMotionKey* mpCurrent;      // at 0x20, keys of the next frame
    int mKeyNum;                    // at 0x24, keys per frame
    int mAddNum;                    // at 0x28, keys in mpCurrent
};

//! @}

#endif

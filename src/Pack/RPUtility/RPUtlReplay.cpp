#include <Pack/types_pack.h>

#include <nw4r/math.h>

#include <revolution/MTX.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.
// Tennis records poses (a quaternion and a position per key, packed into
// fixed point) frame by frame and plays them back later, for example for
// replays.

struct RPUtlMotionKey {
    u16 id;   // at 0x0
    s8 qx;    // at 0x2
    s8 qy;    // at 0x3
    s8 qz;    // at 0x4
    s8 qw;    // at 0x5
    u16 tx;   // at 0x6
    u16 ty;   // at 0x8
    u16 tz;   // at 0xA
    u32 data; // at 0xC

    RPUtlMotionKey();
    void GetMtx(Mtx mtx) const;

    void Clear() {
        id = 0xFFFF;
        qx = qy = qz = qw = 0;
        tx = ty = tz = 0;
        data = 0;
    }
};

class RPUtlMotionKeyBuffer {
public:
    u16 mFrameNum;              // at 0x0
    RPUtlMotionKey** mppFrames; // at 0x4
    // vtable                   // at 0x8

public:
    RPUtlMotionKeyBuffer(u16 frameNum) DECOMP_DONT_INLINE;
    virtual ~RPUtlMotionKeyBuffer(); // at 0x8
    virtual void Copy(RPUtlMotionKey** ppDst,
                      RPUtlMotionKey** ppSrc) = 0;           // at 0xC
    virtual void Set(RPUtlMotionKey** ppDst,
                     RPUtlMotionKey** ppSrc) = 0;            // at 0x10
    virtual void Clear(RPUtlMotionKey** ppKeys) = 0;         // at 0x14
};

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
                      RPUtlMotionKey** ppSrc); // at 0xC
    virtual void Set(RPUtlMotionKey** ppDst,
                     RPUtlMotionKey** ppSrc);  // at 0x10
    virtual void Clear(RPUtlMotionKey** ppKeys); // at 0x14

    int mKeyNum; // at 0xC
};

class RPUtlMotionRecorder {
public:
    enum EState { STATE_RECORD, STATE_PLAY, STATE_STOP };

    RPUtlMotionRecorder(u16 frameNum, int keyNum);
    virtual void ApplyKey(u16 id, const Mtx mtx, u32 data); // at 0x8
    virtual void VF_0xC() = 0;                              // at 0xC

    void Reset();
    void Update();
    void AddKey(u16 id, const Mtx mtx, u32 data);
    void SeekLast();
    bool SeekKey(u16 id);
    void Play();
    void StartRecord();
    void Stop();
    bool IsLastFrame();
    void SetSpeed(f32 speed);
    void Advance(f32 delta);
    void Seek(f32 delta);

private:
    u16 Prev(u16 frame) {
        int prev = frame - 1;
        if (prev < 0) {
            prev += mFrameNum;
        }
        return prev;
    }

    u16 Next(u16 frame) {
        int next = frame + 1;
        if (next > mFrameNum - 1) {
            next -= mFrameNum;
        }
        return next;
    }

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

    void ClearCurrent() {
        int i = mKeyNum - 1;
        do {
            mpCurrent[i].Clear();
        } while (--i >= 0);

        mAddNum = 0;
    }

    u16 mFrameNum;                 // at 0x4
    u16 mStart;                    // at 0x6
    u16 mEnd;                      // at 0x8
    f32 mFrame;                    // at 0xC
    f32 mSpeed;                    // at 0x10
    int mState;                    // at 0x14
    BOOL mLoop;                    // at 0x18
    RPUtlMotionKeyFrames* mpFrames; // at 0x1C
    RPUtlMotionKey* mpCurrent;     // at 0x20
    int mKeyNum;                   // at 0x24
    int mAddNum;                   // at 0x28
};

RPUtlMotionKeyBuffer::RPUtlMotionKeyBuffer(u16 frameNum)
    : mFrameNum(frameNum), mppFrames(NULL) {
    mppFrames = new RPUtlMotionKey*[frameNum];
}

RPUtlMotionKeyFrames::~RPUtlMotionKeyFrames() {}

RPUtlMotionRecorder::RPUtlMotionRecorder(u16 frameNum, int keyNum)
    : mFrameNum(frameNum), mKeyNum(keyNum) {
    mpFrames = new RPUtlMotionKeyFrames(frameNum, keyNum);
    mpCurrent = new RPUtlMotionKey[keyNum];
}

void RPUtlMotionRecorder::Reset() {
    mFrame = 0.0f;
    mSpeed = 1.0f;
    mStart = 0;
    mEnd = 0;
    mState = STATE_STOP;
    mLoop = FALSE;
    ClearCurrent();
}

void RPUtlMotionRecorder::Update() {
    switch (mState) {
    case STATE_PLAY:
        if (mStart == mEnd) {
            mFrame = mStart;
        } else {
            Advance(mSpeed);
        }
        break;
    case STATE_RECORD:
        mpFrames->Copy(&mpFrames->mppFrames[mEnd], &mpCurrent);

        mEnd = Next(mEnd);

        if (mEnd == mStart) {
            if (mLoop) {
                mStart = Next(mStart);
            } else {
                mEnd = Prev(mEnd);
                mState = STATE_STOP;
            }
        }
        break;
    case STATE_STOP:
        break;
    }

    ClearCurrent();
}

static inline f32 GetFixedScale() { return 64.0f; }

void RPUtlMotionRecorder::AddKey(u16 id, const Mtx mtx, u32 data) {
    if (mState == STATE_RECORD && mAddNum < mKeyNum) {
        RPUtlMotionKey* pKey = &mpCurrent[mAddNum];
        mAddNum++;
        pKey->id = id;

        if (mtx != NULL) {
            Quaternion q;
            C_QUATMtx(&q, mtx);

            nw4r::math::VEC3 pos(mtx[0][3], mtx[1][3], mtx[2][3]);
            pKey->tx = pos.x * GetFixedScale();
            pKey->ty = pos.y * GetFixedScale();
            pKey->tz = pos.z * GetFixedScale();

            pKey->qx = q.x * GetFixedScale();
            pKey->qy = q.y * GetFixedScale();
            pKey->qz = q.z * GetFixedScale();
            pKey->qw = q.w * GetFixedScale();
        }

        pKey->data = data;
    }
}

void RPUtlMotionRecorder::SeekLast() {
    if (mStart == mEnd) {
        mFrame = mStart;
    } else {
        mFrame = Prev(mEnd);
    }
}

static inline bool HasKey(RPUtlMotionKey* pKeys, int num, u16 id) {
    RPUtlMotionKey* pKey = &pKeys[num - 1];
    int i = num - 1;
    do {
        if (id == pKey->id) {
            return true;
        }
        pKey--;
    } while (--i >= 0);

    return false;
}

bool RPUtlMotionRecorder::SeekKey(u16 id) {
    if (mStart == mEnd) {
        return false;
    }

    u16 frame = mFrame;
    u16 first = Prev(mStart);

    while ((frame = Prev(frame)) != first) {
        if (HasKey(mpFrames->mppFrames[frame], mKeyNum, id)) {
            mFrame = frame;
            return true;
        }
    }

    return false;
}

void RPUtlMotionRecorder::Play() {
    mState = STATE_PLAY;
}

void RPUtlMotionRecorder::StartRecord() {
    Reset();
    mState = STATE_RECORD;
    mLoop = TRUE;
}

void RPUtlMotionRecorder::Stop() {
    mState = STATE_STOP;
}

bool RPUtlMotionRecorder::IsLastFrame() {
    return Prev(mEnd) == (u16)mFrame;
}

void RPUtlMotionRecorder::SetSpeed(f32 speed) {
    mSpeed = speed;
}

void RPUtlMotionRecorder::Advance(f32 delta) {
    if (delta >= 0.0f) {
        u16 last = Prev(mEnd);
        if ((u16)mFrame == last) {
            mFrame = last;
            return;
        }

        do {
            f32 step = delta > 1.0f ? 1.0f : delta;
            u16 frame = mFrame;

            mFrame += step;
            if (mFrame >= mFrameNum) {
                mFrame -= mFrameNum;
            }

            if ((u16)mFrame != frame) {
                ApplyFrame(&mpFrames->mppFrames[frame]);
            }

            if ((u16)mFrame == last) {
                mFrame = last;
                return;
            }

            delta -= step;
        } while (delta > 0.0f);
    } else {
        if (mFrame == mStart) {
            return;
        }

        u16 first = Prev(mStart);

        do {
            f32 step = delta < -1.0f ? -1.0f : delta;
            u16 frame = mFrame;

            mFrame += step;
            if (mFrame < 0.0f) {
                mFrame += mFrameNum;
            }

            if ((u16)mFrame != frame) {
                ApplyFrame(&mpFrames->mppFrames[frame]);
            }

            if ((u16)mFrame == first) {
                mFrame = mStart;
                return;
            }

            delta -= step;
        } while (delta < 0.0f);
    }
}

void RPUtlMotionRecorder::Seek(f32 delta) {
    if (delta >= 0.0f) {
        u16 last = Prev(mEnd);
        if ((u16)mFrame == last) {
            mFrame = last;
            return;
        }

        do {
            f32 step = delta > 1.0f ? 1.0f : delta;

            mFrame += step;
            if (mFrame >= mFrameNum) {
                mFrame -= mFrameNum;
            }

            if ((u16)mFrame == last) {
                mFrame = last;
                return;
            }

            delta -= step;
        } while (delta > 0.0f);
    } else {
        if (mFrame == mStart) {
            return;
        }

        u16 first = Prev(mStart);

        do {
            f32 step = delta < -1.0f ? -1.0f : delta;

            mFrame += step;
            if (mFrame < 0.0f) {
                mFrame += mFrameNum;
            }

            if ((u16)mFrame == first) {
                mFrame = mStart;
                return;
            }

            delta -= step;
        } while (delta < 0.0f);
    }
}

RPUtlMotionKey::RPUtlMotionKey() {
    Clear();
}

RPUtlMotionKeyBuffer::~RPUtlMotionKeyBuffer() {}

void RPUtlMotionKeyFrames::Copy(RPUtlMotionKey** ppDst,
                                RPUtlMotionKey** ppSrc) {
    int i = mKeyNum - 1;
    do {
        (*ppDst)[i] = (*ppSrc)[i];
    } while (--i >= 0);
}

void RPUtlMotionKeyFrames::Set(RPUtlMotionKey** ppDst,
                               RPUtlMotionKey** ppSrc) {
    Copy(ppDst, ppSrc);
}

void RPUtlMotionKeyFrames::Clear(RPUtlMotionKey** ppKeys) {
    int i = mKeyNum - 1;
    do {
        (*ppKeys)[i].Clear();
    } while (--i >= 0);
}

void RPUtlMotionRecorder::ApplyKey(u16 /* id */, const Mtx /* mtx */,
                                   u32 /* data */) {}

static inline f32 FromFixed(int v) { return v / 64.0f; }

// Not in the final game (stripped by the linker), but inlined into Advance and
// needed to order the float constants.
void RPUtlMotionKey::GetMtx(Mtx mtx) const {
    f32 x = (s16)tx / 64.0f;
    f32 y = (s16)ty / 64.0f;
    f32 z = (s16)tz / 64.0f;
    nw4r::math::VEC3 pos(x, y, z);
    Quaternion q;
    q.x = FromFixed(qx);
    q.y = FromFixed(qy);
    q.z = FromFixed(qz);
    q.w = FromFixed(qw);
    PSMTXQuat(mtx, &q);
    mtx[0][3] = pos.x;
    mtx[1][3] = pos.y;
    mtx[2][3] = pos.z;
}

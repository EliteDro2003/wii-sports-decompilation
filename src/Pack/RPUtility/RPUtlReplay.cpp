#include <Pack/RPUtility/RPUtlReplay.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

RPUtlMotionKeyBuffer::RPUtlMotionKeyBuffer(u16 frameNum)
    : mFrameNum(frameNum), mppFrames(NULL) {
    mppFrames = new RPUtlMotionKey*[frameNum];
}

RPUtlMotionKeyFrames::~RPUtlMotionKeyFrames() {}

/**
 * @brief Allocates the ring, Reset must follow
 */
RPUtlMotionRecorder::RPUtlMotionRecorder(u16 frameNum, int keyNum)
    : mFrameNum(frameNum), mKeyNum(keyNum) {
    mpFrames = new RPUtlMotionKeyFrames(frameNum, keyNum);
    mpCurrent = new RPUtlMotionKey[keyNum];
}

/**
 * @brief Stops and forgets all frames
 */
void RPUtlMotionRecorder::Reset() {
    mFrame = 0.0f;
    mSpeed = 1.0f;
    mStart = 0;
    mEnd = 0;
    mState = STATE_STOP;
    mLoop = FALSE;
    ClearCurrent();
}

/**
 * @brief Plays or records one update
 * @details When the ring is full, a recording either drops the oldest frame or
 * stops and drops the new one.
 */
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

/**
 * @brief Gets the factor from a number to the fixed point format of the keys
 */
static inline f32 GetFixedScale() { return 64.0f; }

/**
 * @brief Adds a pose to the frame that is being recorded
 * @details Does nothing if the recorder does not record or the frame is full.
 *
 * @param id Number that ApplyKey gets back, not 0xFFFF
 * @param mtx Rotation and position, or NULL for none
 * @param data Any other value to keep
 */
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

/**
 * @brief Moves the playback to the newest frame
 */
void RPUtlMotionRecorder::SeekLast() {
    if (mStart == mEnd) {
        mFrame = mStart;
    } else {
        mFrame = Prev(mEnd);
    }
}

/**
 * @brief Whether a frame has a key with an id
 */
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

/**
 * @brief Moves the playback back to the last frame that has a key with an id
 * @details The search starts at the frame before the present one.
 *
 * @return Whether there is one. The playback does not move otherwise.
 */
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

/**
 * @brief Starts the playback at the present frame
 */
void RPUtlMotionRecorder::Play() {
    mState = STATE_PLAY;
}

/**
 * @brief Starts a new recording that keeps the newest frames
 */
void RPUtlMotionRecorder::StartRecord() {
    Reset();
    mState = STATE_RECORD;
    mLoop = TRUE;
}

void RPUtlMotionRecorder::Stop() {
    mState = STATE_STOP;
}

/**
 * @brief Whether the playback is at the newest frame
 */
bool RPUtlMotionRecorder::IsLastFrame() {
    return Prev(mEnd) == (u16)mFrame;
}

/**
 * @brief Sets the speed of the playback in frames per update
 */
void RPUtlMotionRecorder::SetSpeed(f32 speed) {
    mSpeed = speed;
}

/**
 * @brief Moves the playback and applies every frame that it leaves
 * @details It stops at the newest or the oldest frame. It does not apply the
 * newest one.
 *
 * @param delta Frames to move, negative to go backward
 */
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

/**
 * @brief Moves the playback like Advance, but applies nothing
 *
 * @param delta Frames to move, negative to go backward
 */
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

/**
 * @brief Copies all keys of a frame
 */
void RPUtlMotionKeyFrames::Copy(RPUtlMotionKey** ppDst,
                                RPUtlMotionKey** ppSrc) {
    int i = mKeyNum - 1;
    do {
        (*ppDst)[i] = (*ppSrc)[i];
    } while (--i >= 0);
}

/**
 * @brief The same as Copy
 */
void RPUtlMotionKeyFrames::Set(RPUtlMotionKey** ppDst,
                               RPUtlMotionKey** ppSrc) {
    Copy(ppDst, ppSrc);
}

/**
 * @brief Empties all keys of a frame
 */
void RPUtlMotionKeyFrames::Clear(RPUtlMotionKey** ppKeys) {
    int i = mKeyNum - 1;
    do {
        (*ppKeys)[i].Clear();
    } while (--i >= 0);
}

/**
 * @brief Does nothing by default, gets a pose of the frame that plays
 */
void RPUtlMotionRecorder::ApplyKey(u16 /* id */, Mtx /* mtx */,
                                   u32 /* data */) {}

static inline f32 FromFixed(int v) { return v / 64.0f; }

// Not in the final game (stripped by the linker), but inlined into Advance and
// needed to order the float constants.
/**
 * @brief Gets the pose as a matrix
 */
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

#include <RPSports/RPSportsCommon/RPSportsLinerAnimVEC2.h>

// MATCH: The functions are written in reverse address order (-inline deferred).

/**
 * @brief Constructor
 *
 * @param keyCapacity Number of keys to allocate, at most KEY_MAX
 */
RPSportsLinerAnimVEC2::RPSportsLinerAnimVEC2(s32 keyCapacity) {
    for (int i = 0; i < keyCapacity; i++) {
        mpKeys[i] = new Key;
        mpKeys[i]->isUsed = false;
    }

    mKeyCapacity = keyCapacity;
    mKeyNum = 0;
    mFrame = 0;
    mLastFrame = 0;
    mState = EState_Stop;
    mPlayMode = EPlayMode_Once;
}

/**
 * @brief Advances the animation by one frame
 * @details It stops one frame before the last key, so GetValue never quite
 * reaches the value of that key.
 */
void RPSportsLinerAnimVEC2::Calc() {
    if (mState == EState_Stop || mKeyNum == 0) {
        return;
    }

    if (mFrame >= mLastFrame - 1) {
        if (mPlayMode == EPlayMode_Loop) {
            mFrame = 0;
        } else if (mPlayMode == EPlayMode_Once) {
            return;
        }
    }

    mFrame++;
}

/**
 * @brief Gets the value at the current frame
 * @details The value is on the line between the keys around the frame. Before
 * the first key, the line through the first two keys goes on. Without keys the
 * result is the value of an unused key, which nothing has set.
 */
nw4r::math::VEC2 RPSportsLinerAnimVEC2::GetValue() {
    nw4r::math::VEC2 value(0.0f, 0.0f);

    if (mKeyNum <= 1) {
        return mpKeys[0]->value;
    }

    // Find the first key after the current frame
    int i;
    for (i = 1; i < mKeyNum; i++) {
        if (mpKeys[i] == NULL) {
            return value;
        }

        if (mpKeys[i]->frame > mFrame) {
            break;
        }
    }

    Key* pPrev = mpKeys[i - 1];
    Key* pNext = mpKeys[i];

    nw4r::math::VEC2 from = pPrev->value;
    nw4r::math::VEC2 to = pNext->value;
    f32 length = pNext->frame - pPrev->frame;
    f32 elapsed = mFrame - pPrev->frame;

    value.x = from.x + elapsed * (to.x - from.x) / length;
    value.y = from.y + elapsed * (to.y - from.y) / length;
    return value;
}

/**
 * @brief Adds a key
 * @details Keys must come in frame order, and at most as many as the constructor
 * allocated. Nothing checks this.
 *
 * @param frame Key frame
 * @param value Key value
 */
void RPSportsLinerAnimVEC2::AddKey(s32 frame, nw4r::math::VEC2 value) {
    int i;
    for (i = 0; i < mKeyCapacity; i++) {
        if (!mpKeys[i]->isUsed) {
            break;
        }
    }

    mpKeys[i]->isUsed = true;
    mpKeys[i]->frame = frame;
    mpKeys[i]->value = value;
    mKeyNum++;

    if (frame > mLastFrame) {
        mLastFrame = frame;
    }
}

void RPSportsLinerAnimVEC2::Play() {
    mState = EState_Play;
}

bool RPSportsLinerAnimVEC2::IsPlaying() const {
    return mState == EState_Play;
}

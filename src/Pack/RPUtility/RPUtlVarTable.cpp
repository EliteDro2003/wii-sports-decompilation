#include <Pack/RPUtility/RPUtlLytButton.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

RPUtlLytButtonFrameTable::RPUtlLytButtonFrameTable() {
    for (int i = 0; i < 8; i++) {
        mEntries[i].mIsSet = false;
        mEntries[i].mFrame = 0;
    }
}

/**
 * @brief Sets the frame of an animation
 */
void RPUtlLytButtonFrameTable::Set(int idx, s32 frame) {
    mEntries[idx].mIsSet = true;
    mEntries[idx].mFrame = frame;
}

/**
 * @brief Whether an animation has a frame
 */
bool RPUtlLytButtonFrameTable::IsSet(int idx) const {
    return mEntries[idx].mIsSet;
}

/**
 * @brief Gets the frame of an animation, or -1 if it has none
 */
s32 RPUtlLytButtonFrameTable::Get(int idx) const {
    if (mEntries[idx].mIsSet) {
        return mEntries[idx].mFrame;
    }

    return -1;
}

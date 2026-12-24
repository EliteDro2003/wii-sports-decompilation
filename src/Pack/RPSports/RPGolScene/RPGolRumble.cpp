#include <Pack/RPSports/RPGolScene/RPGolRumble.h>

/**
 * @brief Sets the pattern
 *
 * @param pPattern 32 characters, '*' for on. Any other one is off
 * @param frame Length in frames. The pattern repeats when it is shorter
 * @param pParent Parent in the debug menu (not used)
 * @param pName Name in the debug menu (not used)
 */
void RPGolRumble::Setup(const char* pPattern, int frame,
                        RP_DEBUG_STUB_1* /* pParent */,
                        const char* /* pName */, int /* unused */) {
    mBits[0] = 0;
    mBits[1] = 0;

    // Pack the pattern into bits
    for (int i = 0; i < 16; i++) {
        if (pPattern[i] == '*') {
            mBits[0] |= 1 << i;
        }
    }
    for (int i = 0; i < 16; i++) {
        if (pPattern[16 + i] == '*') {
            mBits[1] |= 1 << i;
        }
    }

    // Make the string from the bits
    for (int i = 0; i < 16; i++) {
        mPattern[i] = mBits[0] & 1 << i ? '*' : '-';
    }
    int idx;
    for (int i = 0; i < 16; i++) {
        idx = i + 16;
        mPattern[idx] = mBits[1] & 1 << i ? '*' : '-';
    }

    mFrameNum = frame;
}

void RPGolRumble::Start(EGG::CoreController* pController) {
    pController->startPatternRumble(mPattern, mFrameNum, false);
}

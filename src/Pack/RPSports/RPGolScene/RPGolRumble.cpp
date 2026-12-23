#include <Pack/RPSports/RPGolScene/RPGolRumble.h>

void RPGolRumble::Setup(const char* pPattern, int num,
                        RP_DEBUG_STUB_1* /* pParent */,
                        const char* /* pName */, int /* unused */) {
    mBits[0] = 0;
    mBits[1] = 0;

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

    for (int i = 0; i < 16; i++) {
        mPattern[i] = mBits[0] & 1 << i ? '*' : '-';
    }
    int idx;
    for (int i = 0; i < 16; i++) {
        idx = i + 16;
        mPattern[idx] = mBits[1] & 1 << i ? '*' : '-';
    }

    mPatternLen = num;
}

void RPGolRumble::Start(EGG::CoreController* pController) {
    pController->startPatternRumble(mPattern, mPatternLen, false);
}

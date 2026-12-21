#include <Pack/RPKernel/RPSysLytAnmObj.h>
#include <Pack/RPUtility/RPUtlLytAnmSocket.h>
#include <Pack/RPUtility/RPUtlLytFrameBase.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.
// The helpers below have unknown owners, so they keep their address names.

void RPUtlLytFrameBase::VF_0x18() {}

// Two unknown layout objects that each pick one animation from a table and
// start it from the beginning.
struct RPUtlLytAnmSetA {
    char UNK_0x0[0x8];
    int mAnmIdx;   // at 0x8
    bool mIsPlaying; // at 0xC
    bool mIsDone;    // at 0xD
    char UNK_0xE[0x9C - 0xE];
    RPSysLytAnmObj* mpAnms[5];   // at 0x9C
    RPUtlLytAnmSocket* mpSocket; // at 0xB0
};

struct RPUtlLytAnmSetB {
    char UNK_0x0[0x8];
    int mAnmIdx; // at 0x8
    char UNK_0xC[0xA4 - 0xC];
    RPSysLytAnmObj* mpAnms[2]; // at 0xA4
    bool mIsPlaying;           // at 0xAC
    bool mIsDone;              // at 0xAD
};

inline void RewindAnm(RPSysLytAnmObj* pAnmObj) {
    pAnmObj->setFrame(pAnmObj->getStartFrame());
    pAnmObj->setFlags(0);
    pAnmObj->setEnabled(1);
}

extern "C" void fn_801C33F0(RPUtlLytAnmSetA* pSet, int idx) {
    if (pSet->mIsPlaying) {
        return;
    }

    pSet->mAnmIdx = idx;
    pSet->mIsPlaying = true;
    pSet->mIsDone = false;

    RewindAnm(pSet->mpAnms[idx]);
    pSet->mpAnms[pSet->mAnmIdx]->setFrame(0.0f);

    if (pSet->mpSocket != NULL) {
        pSet->mpSocket->Start();
    }
}

extern "C" void fn_801C3374(RPUtlLytAnmSetB* pSet) {
    if (pSet->mIsPlaying) {
        return;
    }

    RewindAnm(pSet->mpAnms[pSet->mAnmIdx]);
    pSet->mpAnms[pSet->mAnmIdx]->setFrame(0.0f);

    pSet->mIsPlaying = true;
    pSet->mIsDone = false;
}

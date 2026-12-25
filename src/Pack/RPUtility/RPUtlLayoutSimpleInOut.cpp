#include <Pack/RPUtility/RPUtlLayoutSimpleInOut.h>

#include <Pack/RPKernel/RPSysLytAnmObj.h>
#include <Pack/RPUtility/RPUtlLytAnmSocket.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

void RPUtlLytFrameBase::VF_0x18() {}

//! Starts an animation from its first frame
inline void RewindAnm(RPSysLytAnmObj* pAnmObj) {
    pAnmObj->setFrame(pAnmObj->getStartFrame());
    pAnmObj->setFlags(0);
    pAnmObj->setEnabled(1);
}

/**
 * @brief Starts an opening animation, unless one is already playing
 *
 * @param idx Index of the animation pair
 */
void RPUtlLayoutSimpleInOut::StartIn(int idx) {
    if (mIsInPlaying) {
        return;
    }

    mAnmIdx = idx;
    mIsInPlaying = true;
    mIsInDone = false;

    RewindAnm(mpInAnms[idx]);
    mpInAnms[mAnmIdx]->setFrame(0.0f);

    if (mpSocket != NULL) {
        mpSocket->Start();
    }
}

/**
 * @brief Starts the closing animation, unless it is already playing
 */
void RPUtlLayoutSimpleInOut::StartOut() {
    if (mIsOutPlaying) {
        return;
    }

    RewindAnm(mpOutAnms[mAnmIdx]);
    mpOutAnms[mAnmIdx]->setFrame(0.0f);

    mIsOutPlaying = true;
    mIsOutDone = false;
}

#include <Pack/RPKernel/RPSysLytAnmObj.h>
#include <Pack/RPUtility/RPUtlLytAnmSocket.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

void RPUtlLytAnmSocket::Start() {
    if (!mIsStarted) {
        ListenPropertyEvent();

        RPSysLytAnmObj* pAnmObj = mpAnmObj;
        pAnmObj->setFrame(pAnmObj->getStartFrame());
        pAnmObj->setFlags(0);
        pAnmObj->setEnabled(1);

        mIsStarted = TRUE;
    }
}

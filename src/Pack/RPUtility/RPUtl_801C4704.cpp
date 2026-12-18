#include <Pack/RPKernel/RPSysLytAnmObj.h>
#include <Pack/RPUtility/RPUtlLytAnmSocket.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

RPUtlLytAnmSocket::~RPUtlLytAnmSocket() {}

RPUtlLytAnmSocket::RPUtlLytAnmSocket(s32 /* arg0 */, u32 /* arg1 */,
                                     u32 /* arg2 */) {}

void RPUtlLytAnmSocket::Register(s32 /* arg0 */, const char* /* pName */,
                                 void* /* pValue */, s32 /* arg3 */) {
    // Stubbed for release
}

BOOL RPUtlLytAnmSocket::VF_0x14() {
    return FALSE;
}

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

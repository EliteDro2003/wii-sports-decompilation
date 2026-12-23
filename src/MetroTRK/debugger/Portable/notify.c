#include <MetroTRK.h>

DSError TRKDoNotifyStopped(int command) {
    int id;
    int replyId;
    TRKMessageBuffer* buf;
    DSError err;

    err = TRKGetFreeBuffer(&id, &buf);

    if (err == kNoError) {
        if (err == kNoError) {
            if (command == kDSNotifyStopped) {
                TRKTargetAddStopInfo(buf);
            } else {
                TRKTargetAddExceptionInfo(buf);
            }
        }

        err = TRKRequestSend(buf, &replyId, 2, 3, TRUE);

        if (err == kNoError) {
            TRKReleaseBuffer(replyId);
        }

        TRKReleaseBuffer(id);
    }

    return err;
}

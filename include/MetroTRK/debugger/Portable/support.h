#ifndef METROTRK_DEBUGGER_PORTABLE_SUPPORT_H
#define METROTRK_DEBUGGER_PORTABLE_SUPPORT_H
#include <types.h>

#include <MetroTRK/debugger/Portable/dserror.h>
#include <MetroTRK/debugger/Portable/msgbuf.h>
#ifdef __cplusplus
extern "C" {
#endif

DSError TRKSuppAccessFile(u32 handle, u8* data, size_t* count, TRKIOResult* ioResult,
                          BOOL wait, BOOL read);
DSError TRKRequestSend(TRKMessageBuffer* buf, int* replyId, u32 minLength,
                       int retries, BOOL timeout);
DSError HandleOpenFileSupportRequest(const char* path, u8 mode, u32* handle,
                                     TRKIOResult* ioResult);
DSError HandleCloseFileSupportRequest(u32 handle, TRKIOResult* ioResult);
DSError HandlePositionFileSupportRequest(u32 handle, u32* position, u8 mode,
                                         TRKIOResult* ioResult);

#ifdef __cplusplus
}
#endif
#endif
